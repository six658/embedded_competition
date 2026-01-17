#include "udp_server.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <mqueue.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <mqueue.h>
#include <errno.h>

#include "sdk.h"
#include "sample_comm.h"
#include "sample_audio.h"


static pthread_t send_tid;
static pthread_t recv_tid;
static pthread_t audi_tid;

static mqd_t udp_send_mqd;
static mqd_t udp_recv_mqd;

static HI_U8 udpConnFlag = 0;

static UdpAckType lastUdpAckType = UDP_ACK_TYPE_MAX;

HI_U8 udp_get_conn_flag(void)
{
    return udpConnFlag;
}

HI_U8 udp_set_conn_flag(HI_U8 val)
{
    udpConnFlag = val;
}

// 获取图像总大小
static uint32_t UdpGetImageSize(IVE_IMAGE_S *img) {
    switch (img->enType) {
        case IVE_IMAGE_TYPE_U8C1:
        case IVE_IMAGE_TYPE_S8C1:
        case IVE_IMAGE_TYPE_S16C1:
        case IVE_IMAGE_TYPE_U16C1:
        case IVE_IMAGE_TYPE_S32C1:
        case IVE_IMAGE_TYPE_U32C1:
        case IVE_IMAGE_TYPE_S64C1:
        case IVE_IMAGE_TYPE_U64C1:
            return img->u32Width * img->u32Height;

        case IVE_IMAGE_TYPE_YUV420SP:
        case IVE_IMAGE_TYPE_YUV420P:
            return img->u32Width * img->u32Height * 3 / 2;

        case IVE_IMAGE_TYPE_YUV422SP:
        case IVE_IMAGE_TYPE_YUV422P:
            return img->u32Width * img->u32Height * 2;

        case IVE_IMAGE_TYPE_U8C3_PACKAGE:
        case IVE_IMAGE_TYPE_U8C3_PLANAR:
            return img->u32Width * img->u32Height * 3;

        default:
            SAMPLE_PRT("Unsupported image types 0x%02X\n", img->enType);
            return 0;
    }
}

static inline void udp_busy_wait_ms(int ms)
{
    struct timespec start, now;
    clock_gettime(CLOCK_MONOTONIC, &start);

    long wait_ns = ms * 1000000L;
    do {
        clock_gettime(CLOCK_MONOTONIC, &now);
        long elapsed_ns = (now.tv_sec - start.tv_sec) * 1000000000L + (now.tv_nsec - start.tv_nsec);
        if (elapsed_ns >= wait_ns)
            break;
    } while (1);
}

static inline void udp_busy_wait_us(int us)
{
    struct timespec start, now;
    clock_gettime(CLOCK_MONOTONIC, &start);

    long wait_ns = us * 1000L; // 微秒转纳秒
    do {
        clock_gettime(CLOCK_MONOTONIC, &now);
        long elapsed_ns = (now.tv_sec - start.tv_sec) * 1000000000L + (now.tv_nsec - start.tv_nsec);
        if (elapsed_ns >= wait_ns)
            break;
    } while (1);
}

/**
 * @brief 将图像数据img打包成多个UdpPacket结构体，并通过mq_send发送。
 * @param img 输入的IVE图像，默认只处理U8C1灰度图（单通道）
 */
HI_VOID udp_img_send_mqd_write(IVE_IMAGE_S *img)
{
    if (img == NULL || img->au64VirAddr[0] == 0) {
        SAMPLE_PRT("Image is empty or unsupported image type\n");
        return;
    }

    // 获取图像数据（仅平面0，例如Y分量）
    uint8_t *base_ptr = (uint8_t *)(uintptr_t)img->au64VirAddr[0];
    uint32_t img_size = UdpGetImageSize(img);
    if (img_size == 0)
    {
        SAMPLE_PRT("The actual data size calculated based on the image type failed.\n");
        return;
    } 

    // 计算总包数（向上取整）
    uint32_t total_packets = (img_size + UDP_PACK_DATA_SIZE - 1) / UDP_PACK_DATA_SIZE;

    HI_S32 send_ok_coun = 0;
    UdpPacket packet;

    for (uint32_t i = 0; i < total_packets; ++i) 
    {
        //初始化数据包内容
        memset(packet.payload, 0, UDP_PACK_DATA_SIZE);

        // 基本包头信息（每包都需要填）
        packet.head          = UDP_FRAME_HEAD;
        packet.frame_len     = sizeof(UdpPacket);
        packet.img_width     = img->u32Width;
        packet.img_height    = img->u32Height;
        packet.packet_index  = i;
        packet.packet_count  = total_packets;
        packet.img_type      = (HI_U16)img->enType;
        packet.end           = UDP_FRAME_TAIL;
        // 计算偏移与有效长度
        uint32_t offset      = i * UDP_PACK_DATA_SIZE;
        uint32_t data_len    = ((offset + UDP_PACK_DATA_SIZE) > img_size) ? (img_size - offset) : UDP_PACK_DATA_SIZE;
        memcpy(packet.payload, base_ptr + offset, data_len);
        packet.valid_len     = data_len;
        // 实际 frame_len = header + payload(实际有效) + tail
        packet.frame_len     = sizeof(UdpPacket) - (UDP_PACK_DATA_SIZE - data_len);
        // 写入消息队列
        int mq_ret = mq_send(udp_send_mqd, (const char *)&packet, sizeof(UdpPacket), 0);
        if (mq_ret != 0) 
        {
            perror("udp_img_send_mqd_write failed ->");
            SAMPLE_PRT("packet send failed : %d/%d send fail.\n", i, total_packets);
            continue;
        }
        udp_busy_wait_us(500);
        send_ok_coun++;
    }

    // 总结输出
    if (send_ok_coun != total_packets) {
        SAMPLE_PRT("send failed at packet(S/F/T): %d/%d/%d.\n", 
                    send_ok_coun, total_packets - send_ok_coun, total_packets);
    } else {
        SAMPLE_PRT("send all packets data succeeded.\n");
    }
}

HI_VOID *udp_send_thread(HI_VOID *arg)
{
    UdpThreadArg *threadArg = (UdpThreadArg *)arg;
    int sockfd = threadArg->sockfd;
    SAMPLE_PRT("udp_send_thread start sockFd: %d.\n", sockfd);

    struct sockaddr_in dest_addr;
    memset(&dest_addr, 0, sizeof(dest_addr));
    dest_addr.sin_family = AF_INET;
    dest_addr.sin_port = htons(UDP_REMOT_PORT);
    inet_pton(AF_INET, UDP_REMOT_IPV4_ADDR, &dest_addr.sin_addr);

    char buffer[UDP_MSG_BUF_MAX_LEN];
    HI_U32 msg_prio;

    while (1) 
    {
        ssize_t n = mq_receive(udp_send_mqd, buffer, UDP_MSG_BUF_MAX_LEN, &msg_prio);
        if (n > 0) 
        {
            sendto(sockfd, buffer, n, 0, (struct sockaddr *)&dest_addr, sizeof(dest_addr));
        } 
        else 
        {
            perror("udp_send_thread udp_send_mqd receive failed\n");
        }
    }

    mq_close(udp_send_mqd);
    pthread_exit(NULL);
}

/**
 * @brief 处理接收到的 UDP ACK 数据，根据接收类型生成对应的应答并写入消息队列。
 *
 * @param buff     接收到的数据缓冲区
 * @param buffLen  缓冲区长度（应等于 UdpAckDataPacket 大小）
 */
HI_VOID udp_recv_ack_data_exc(HI_S8 *buff, HI_S32 buffLen)
{
    HI_S32 packSize = sizeof(UdpAckDataPacket);

    // 检查指针是否为空，或数据长度是否匹配
    if (buff == NULL || buffLen != packSize)
    {
        SAMPLE_PRT("The parsing of the UDP response message failed: buffer is null or length mismatch.\n");
        return;
    }

    UdpAckDataPacket RecvFrameData, SendFrameData;

    // 清空结构体
    memset(&RecvFrameData, 0, packSize);
    memset(&SendFrameData, 0, packSize);

    // 拷贝接收到的 ACK 数据到结构体中
    memcpy(&RecvFrameData, buff, buffLen);

    // 校验帧头和帧尾
    if (RecvFrameData.head != UDP_ACK_PACK_HEAD || RecvFrameData.end != UDP_ACK_PACK_TAIL)
    {
        SAMPLE_PRT("ACK message frame header or tail error. head: 0x%04X, end: 0x%04X\n", 
                    RecvFrameData.head, RecvFrameData.end);
        return;
    }

    if((lastUdpAckType == RecvFrameData.ack_type) && (RecvFrameData.ack_type <= UDP_DEVC_DISC_ACK))
    {
        SAMPLE_PRT("udp repetition of response types.");
        return ;
    }

    // 构造响应 ACK 包头尾
    SendFrameData.head = UDP_ACK_PACK_HEAD;
    SendFrameData.end  = UDP_ACK_PACK_TAIL;

    int ret;
    AudioThreadArg *arg;
    arg = malloc(sizeof(AudioThreadArg));
    if (!arg) {
        SAMPLE_PRT("malloc failed\n");
    }

    // 根据接收类型生成对应的回应类型
    switch (RecvFrameData.ack_type)
    {
        case UDP_HOST_CONN_ACK:
            SendFrameData.ack_type = UDP_DEVC_CONN_ACK;
            arg->fileIndex = 1;
            break;

        case UDP_HOST_DISC_ACK:
            SendFrameData.ack_type = UDP_DEVC_DISC_ACK;
            arg->fileIndex = 2;
            break;
        case UDP_GAIN_IMAG_ACK:
            udpConnFlag = 1;
            arg->fileIndex = 3;
            break;
        default:
            SAMPLE_PRT("Unknown ACK type: 0x%04X\n", RecvFrameData.ack_type);
            return;
    }
    ret = pthread_create(&audi_tid, NULL, QHMU_AUDIO_AdecAo, (void *)arg);
    if (ret != 0) {
        SAMPLE_PRT("pthread_create audi_tid failed\n");
    }

    if(RecvFrameData.ack_type == UDP_GAIN_IMAG_ACK)
    {
        return;
    }

    // 记录应答历史，防止连续触发
    lastUdpAckType = RecvFrameData.ack_type;

    // 将回应包写入消息队列
    int mq_ret = mq_send(udp_send_mqd, (const char *)&SendFrameData, packSize, 0);
    if (mq_ret != 0)
    {
        perror("The connection to the ACK message write queue failed");
        SAMPLE_PRT("ACK send mq_send failed for ack_type: 0x%04X\n", SendFrameData.ack_type);
    }
    else
    {
        SAMPLE_PRT("ACK response (ack_type: 0x%04X) sent to mq successfully.\n", SendFrameData.ack_type);
    }
}

HI_VOID *udp_ack_data_exc_thread(HI_VOID *arg)
{
    unsigned msg_prio;

    HI_S8 buffer[UDP_MSG_BUF_MAX_LEN];

    SAMPLE_PRT("The data parsing task was successfully created.\n");
    while(1)
    {
        ssize_t n = mq_receive(udp_recv_mqd, buffer, UDP_MSG_BUF_MAX_LEN, &msg_prio);
        if (n > 0) 
        {
            udp_recv_ack_data_exc(buffer, n);
        } 
        else 
        {
            perror("udp_ack_data_exc_thread udp_recv_mqd receive failed\n");
        }
    }
}

HI_VOID *udp_recv_thread(HI_VOID *arg)
{
    UdpThreadArg *threadArg = (UdpThreadArg *)arg;
    int sockfd = threadArg->sockfd;
    SAMPLE_PRT("udp_recv_thread start sockFd: %d.\n", sockfd);

    char buffer[UDP_MSG_BUF_MAX_LEN];
    struct sockaddr_in src_addr;
    socklen_t addrlen = sizeof(src_addr);

    pthread_t data_exc_tid;
    int thread_ret = pthread_create(&data_exc_tid, NULL, udp_ack_data_exc_thread, (void *)arg);
    if (thread_ret != 0) {
        SAMPLE_PRT("udp pthread_create analysis of response messages failed.\n");
    }

    while (1) 
    {
        ssize_t len = recvfrom(sockfd, buffer, sizeof(buffer) - 1, 0,
                               (struct sockaddr *)&src_addr, &addrlen);
        if ((len > 0) && (!thread_ret)) 
        {
            buffer[len] = '\0';  // NULL terminate if receiving string
            SAMPLE_PRT("[UDP Recv] From %s:%d\n", inet_ntoa(src_addr.sin_addr), ntohs(src_addr.sin_port));
            int mq_ret = mq_send(udp_recv_mqd, buffer, len, 0);
            if (mq_ret != 0) 
            {
                perror("The UDP failed to write to the queue after receiving the message: -> ");
                continue;
            }
        } 
        else 
        {
            perror("udp recvfrom\n");
        }
    }
    mq_close(udp_recv_mqd);
    pthread_exit(NULL);
}

UDP_SOCKET_FD UdpPvClassifyTransInit(HI_VOID)
{
    int ret;
    
    UdpThreadArg *arg;

    // 1. 创建消息队列
    struct mq_attr attr = {
        .mq_flags = 0,
        .mq_maxmsg = 24,
        .mq_msgsize = UDP_MSG_BUF_MAX_LEN,
        .mq_curmsgs = 0
    };
    mq_unlink("/udp_send_mqd");  // 清理旧消息队列
    mq_unlink("/udp_recv_mqd");  // 清理旧消息队列

    udp_send_mqd = mq_open("/udp_send_mqd", O_CREAT | O_RDWR, 0777, &attr);
    if (udp_send_mqd == (mqd_t)-1) {
        SAMPLE_PRT("udp_send_mqd open failed\n");
       goto UDP_EXIT1;
    }

    udp_recv_mqd = mq_open("/udp_recv_mqd", O_CREAT | O_RDWR, 0777, &attr);
    if (udp_recv_mqd == (mqd_t)-1) {
        SAMPLE_PRT("udp_recv_mqd open failed\n");
        goto UDP_EXIT1;
    }

    // 2. 创建 UDP socket
    UDP_SOCKET_FD sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        SAMPLE_PRT("socket create failed\n");
        goto UDP_EXIT2;
    }

    // 3. 分配线程参数结构体
    arg = malloc(sizeof(UdpThreadArg));
    if (!arg) {
        SAMPLE_PRT("malloc failed\n");
        goto UDP_EXIT3;
    }
    arg->sockfd = sockfd;

    struct sockaddr_in local_addr;
    memset(&local_addr, 0, sizeof(local_addr));
    local_addr.sin_family = AF_INET;
    local_addr.sin_port = htons(UDP_LOCAL_PORT);
    inet_pton(AF_INET, UDP_LOCAL_IPV4_ADDR, &local_addr.sin_addr);

    if (bind(sockfd, (struct sockaddr *)&local_addr, sizeof(local_addr)) < 0) {
        SAMPLE_PRT("udp bind failed\n");
        goto UDP_EXIT3;
    }

    // 4. 创建发送线程
    ret = pthread_create(&send_tid, NULL, udp_send_thread, (void *)arg);
    if (ret != 0) {
        SAMPLE_PRT("pthread_create udp send failed\n");
        goto UDP_EXIT3;
    }

    // 5. 创建接收线程
    ret = pthread_create(&recv_tid, NULL, udp_recv_thread, (void *)arg);
    if (ret != 0) {
        SAMPLE_PRT("pthread_create udp recv failed\n");
        goto UDP_EXIT3;
    }

    SAMPLE_PRT("UDP init OK\n");
    free(arg);
    return sockfd;
UDP_EXIT3:
    close(sockfd);
    free(arg);
UDP_EXIT2:    
    mq_close(udp_send_mqd);
    mq_close(udp_recv_mqd);
UDP_EXIT1:
    return RET_FAIL;
}
