#include "tcp_server.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <mqueue.h>
#include <errno.h>
#include <time.h>

#include "sdk.h"
#include "sample_comm.h"
#include "sample_audio.h"

static pthread_t tcp_send_tid;
static pthread_t tcp_recv_tid;
static pthread_t tcp_audi_tid;
static pthread_t tcp_acpt_tid;

static mqd_t tcp_send_mqd;
static mqd_t tcp_recv_mqd;

static sem_t tcp_client_disc_sem;

static HI_U8 tcp_client_conn_flag = 0;
static HI_U8 tcp_thread_exit_flag = 0;

HI_U8 tcp_client_get_conn_flag(HI_VOID)
{
    return tcp_client_conn_flag;
}

HI_U8 tcp_client_set_conn_flag(HI_U8 val)
{
    tcp_client_conn_flag = val;
}

static HI_U8 user_image_conn_flag = 0;

HI_U8 tcp_client_get_image_flag(HI_VOID)
{
    return user_image_conn_flag;
}

HI_U8 tcp_client_set_image_flag(HI_U8 val)
{
    user_image_conn_flag = val;
}

// 获取图像总大小
static uint32_t TcpGetImageSize(IVE_IMAGE_S *img) {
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

HI_VOID tcp_img_send_mqd_write(IVE_IMAGE_S *img)
{
    if (img == NULL || img->au64VirAddr[0] == 0) {
        SAMPLE_PRT("Image is empty or unsupported image type\n");
        return;
    }

    // 获取图像数据（仅平面0，例如Y分量）
    uint8_t *base_ptr = (uint8_t *)(uintptr_t)img->au64VirAddr[0];
    uint32_t img_size = TcpGetImageSize(img);
    if (img_size == 0)
    {
        SAMPLE_PRT("The actual data size calculated based on the image type failed.\n");
        return;
    } 

    // 计算总包数（向上取整）
    uint32_t total_packets = (img_size + TCP_PACK_DATA_SIZE - 1) / TCP_PACK_DATA_SIZE;

    HI_S32 send_ok_coun = 0;
    TcpPacket packet;
    memset((char *)&packet, 0, sizeof(TcpPacket));

    for (uint32_t i = 0; i < total_packets; ++i) 
    {
        //初始化数据包内容
        memset(packet.payload, 0, TCP_PACK_DATA_SIZE);

        // 基本包头信息（每包都需要填）
        packet.head          = TCP_FRAME_HEAD;
        packet.frame_len     = sizeof(TcpPacket);
        packet.img_width     = img->u32Width;
        packet.img_height    = img->u32Height;
        packet.packet_index  = i;
        packet.packet_count  = total_packets;
        packet.img_type      = (HI_U16)img->enType;
        packet.end           = TCP_FRAME_TAIL;
        // 计算偏移与有效长度
        uint32_t offset      = i * TCP_PACK_DATA_SIZE;
        uint32_t data_len    = ((offset + TCP_PACK_DATA_SIZE) > img_size) ? (img_size - offset) : TCP_PACK_DATA_SIZE;
        memcpy(packet.payload, base_ptr + offset, data_len);
        packet.valid_len     = data_len;
        // 实际 frame_len = header + payload(实际有效) + tail
        packet.frame_len     = sizeof(TcpPacket) - (TCP_PACK_DATA_SIZE - data_len);
        // 写入消息队列
        int mq_ret = mq_send(tcp_send_mqd, (const char *)&packet, sizeof(TcpPacket), 0);
        if (mq_ret != 0) 
        {
            perror("tcp_img_send_mqd_write failed ->");
            SAMPLE_PRT("packet send failed : %d/%d send fail.\n", i, total_packets);
            continue;
        }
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

void* TcpSendThread(void* arg)
{
    TcpThreadArg *threadArg = (TcpThreadArg*)arg;
    int socketfd = threadArg->sock_fd;
    SAMPLE_PRT("TcpSendThread start sockFd: %d.\n", socketfd);

    char buffer[TCP_MSG_BUF_MAX_LEN];
    int ret;
    HI_U32 msg_prio;
    struct timespec ts;

    while (tcp_thread_exit_flag) {
        clock_gettime(CLOCK_REALTIME, &ts);
        ts.tv_sec += 1;
        ssize_t n = mq_timedreceive(tcp_send_mqd, buffer, TCP_MSG_BUF_MAX_LEN, &msg_prio, &ts);
        if (n < 0) {
            if (errno == ETIMEDOUT) {
                continue; 
            } else {
                perror("TcpSendThread mq_timedreceive failed");
                continue;
            }
        }
        ssize_t sent = send(socketfd, buffer, n, 0);
        if (sent < 0) 
        {
            perror("tcp send failed");
            continue; 
        } 
        else if (sent != n) 
        {
            SAMPLE_PRT("Partial data sent: expected %zd, sent %zd\n", n, sent);
        } 
    }
    SAMPLE_PRT("TcpSendThread exit ... ...\n");
    pthread_exit(NULL);
}

void* TcpRecvThread(void* arg)
{
    TcpThreadArg *threadArg = (TcpThreadArg*)arg;
    int socketfd = threadArg->sock_fd;
    SAMPLE_PRT("TcpRecvThread start sockFd: %d.\n", socketfd);
    
    char buf[TCP_MSG_BUF_MAX_LEN];
    int dataLen;

    while (tcp_thread_exit_flag) {
        // 接收数据
        dataLen = recv(threadArg->sock_fd, buf, sizeof(buf), 0);
        if (dataLen <= 0) {
            perror("TCP recvfrom");
            break;
        }

        int mq_ret = mq_send(tcp_recv_mqd, buf, dataLen, 0);
        if (mq_ret != 0) 
        {
            perror("The TCP failed to write to the queue after receiving the message: -> ");
            continue;
        }

    }
    SAMPLE_PRT("TcpRecvThread exit ... ...\n");
    pthread_exit(NULL);
}

static TcpAckType lastTcpAckType = TCP_ACK_TYPE_MAX;
HI_VOID tcp_recv_ack_data_exc(HI_S8 *buff, HI_S32 buffLen)
{
    HI_S32 packSize = sizeof(TcpAckDataPacket);

    // 检查指针是否为空，或数据长度是否匹配
    if (buff == NULL || buffLen != packSize)
    {
        SAMPLE_PRT("The parsing of the TCP response message failed: buffer is null or length mismatch.\n");
        return;
    }

    TcpAckDataPacket RecvFrameData, SendFrameData;

    // 清空结构体
    memset(&RecvFrameData, 0, packSize);
    memset(&SendFrameData, 0, packSize);

    // 拷贝接收到的 ACK 数据到结构体中
    memcpy(&RecvFrameData, buff, buffLen);

    // 校验帧头和帧尾
    if (RecvFrameData.head != TCP_ACK_PACK_HEAD || RecvFrameData.end != TCP_ACK_PACK_TAIL)
    {
        SAMPLE_PRT("ACK message frame header or tail error. head: 0x%04X, end: 0x%04X\n", 
                    RecvFrameData.head, RecvFrameData.end);
        return;
    }

    if((lastTcpAckType == RecvFrameData.ack_type) && (RecvFrameData.ack_type <= TCP_DEVC_DISC_ACK))
    {
        SAMPLE_PRT("tcp repetition of response types.");
        return ;
    }

    // 构造响应 ACK 包头尾
    SendFrameData.head = TCP_ACK_PACK_HEAD;
    SendFrameData.end  = TCP_ACK_PACK_TAIL;

    int ret;
    AudioThreadArg *arg;
    arg = malloc(sizeof(AudioThreadArg));
    if (!arg) {
        SAMPLE_PRT("malloc failed\n");
    }

    // 根据接收类型生成对应的回应类型
    switch (RecvFrameData.ack_type)
    {
        case TCP_HOST_CONN_ACK:
            SendFrameData.ack_type = TCP_DEVC_CONN_ACK;
            arg->fileIndex = 1;
            break;

        case TCP_HOST_DISC_ACK:
            SendFrameData.ack_type = TCP_DEVC_DISC_ACK;
            arg->fileIndex = 2;
            break;
        case TCP_GAIN_IMAG_ACK:
            tcp_client_set_image_flag(1);
            arg->fileIndex = 3;
            break;
        default:
            SAMPLE_PRT("Unknown ACK type: 0x%04X\n", RecvFrameData.ack_type);
            return;
    }
    ret = pthread_create(&tcp_audi_tid, NULL, QHMU_AUDIO_AdecAo, (void *)arg);
    if (ret != 0) {
        SAMPLE_PRT("pthread_create audi_tid failed\n");
    }

    if(RecvFrameData.ack_type == TCP_GAIN_IMAG_ACK)
    {
        return;
    }

    // 记录应答历史，防止连续触发
    lastTcpAckType = RecvFrameData.ack_type;

    // 将回应包写入消息队列
    int mq_ret = mq_send(tcp_send_mqd, (const char *)&SendFrameData, packSize, 0);
    if (mq_ret != 0)
    {
        perror("The connection to the ACK message write queue failed");
        SAMPLE_PRT("ACK send mq_send failed for ack_type: 0x%04X\n", SendFrameData.ack_type);
    }
    else
    {
        SAMPLE_PRT("ACK response (ack_type: 0x%04X) sent to mq successfully.\n", SendFrameData.ack_type);
    }

    if(RecvFrameData.ack_type == TCP_HOST_DISC_ACK)
    {
        sem_post(&tcp_client_disc_sem);
        SAMPLE_PRT("tcp_client_disc_sem successfully triggered\n");
    }
}

HI_VOID *tcp_ack_data_exc_thread(HI_VOID *arg)
{
    unsigned msg_prio;

    HI_S8 buffer[TCP_MSG_BUF_MAX_LEN];

    SAMPLE_PRT("The data parsing task was successfully created.\n");
    while(1)
    {
        ssize_t n = mq_receive(tcp_recv_mqd, buffer, TCP_MSG_BUF_MAX_LEN, &msg_prio);
        if (n > 0) 
        {
            tcp_recv_ack_data_exc(buffer, n);
        } 
        else 
        {
            perror("tcp_ack_data_exc_thread tcp_recv_mqd receive failed\n");
        }
    }
}

static void* TcpAcceptThread(void* arg)
{
    TcpThreadArg *threadArg = (TcpThreadArg*)arg;
    int listen_fd = threadArg->sock_fd;
    SAMPLE_PRT("TcpAcceptThread start sockFd: %d.\n", listen_fd);

    struct sockaddr_in clientAddr;
    socklen_t addrLen = sizeof(clientAddr);
    TCP_SOCKET_FD client_fd;

    int ret;

    if (sem_init(&tcp_client_disc_sem, 0, 0) != 0) {
        SAMPLE_PRT("TcpAcceptThread sem_init failed");
        return -1;
    }

    pthread_t data_exc_tid;
    int thread_ret = pthread_create(&data_exc_tid, NULL, tcp_ack_data_exc_thread, (void *)arg);
    if (thread_ret != 0) {
        SAMPLE_PRT("tcp pthread_create analysis of response messages failed.\n");
    }

    while (1) {
        tcp_client_set_conn_flag(0);
        client_fd = accept(listen_fd, (struct sockaddr*)&clientAddr, &addrLen);
        if (client_fd < 0) {
            SAMPLE_PRT("TcpAcceptThread accept");
            continue;
        }

        char client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &(clientAddr.sin_addr), client_ip, INET_ADDRSTRLEN);
        printf("Client connection successful, IP: %s, Port: %d\n", client_ip, ntohs(clientAddr.sin_port));

        // 创建线程参数
        TcpThreadArg* threadArg = malloc(sizeof(TcpThreadArg));
        if (!threadArg) {
            SAMPLE_PRT("TcpAcceptThread malloc");
            close(client_fd);
            continue;
        }
        threadArg->sock_fd = client_fd;
        tcp_thread_exit_flag = 1;

        ret = pthread_create(&tcp_recv_tid, NULL, TcpRecvThread, (void*)threadArg);
        if (ret != 0) {
        SAMPLE_PRT("pthread_create tcp recv failed\n");
        }
        ret = pthread_create(&tcp_send_tid, NULL, TcpSendThread, (void*)threadArg);
        if (ret != 0) {
        SAMPLE_PRT("pthread_create tcp send failed\n");
        }

        tcp_client_set_conn_flag(1);
        //客户端断开连接
        sem_wait(&tcp_client_disc_sem);
        SAMPLE_PRT("TCP client disconnects\n");

        tcp_thread_exit_flag = 0;

        pthread_join(tcp_recv_tid, NULL);
        SAMPLE_PRT("TCP client recv task exit completed.\n");
        pthread_join(tcp_send_tid, NULL);
        SAMPLE_PRT("TCP client send task exit completed.\n");
        close(client_fd);
        free(threadArg);
        SAMPLE_PRT("TCP client all task exit completed.\n");
    }

    close(listen_fd);
    return NULL;
}

TCP_SOCKET_FD TcpPvClassifyClientInit(HI_VOID)
{
    int ret;
    
    // 1. 创建消息队列
    struct mq_attr attr = {
        .mq_flags = 0,
        .mq_maxmsg = 24,
        .mq_msgsize = TCP_MSG_BUF_MAX_LEN,
        .mq_curmsgs = 0
    };
    mq_unlink("/tcp_send_mqd");  // 清理旧消息队列
    mq_unlink("/tcp_recv_mqd");  // 清理旧消息队列

    tcp_send_mqd = mq_open("/tcp_send_mqd", O_CREAT | O_RDWR, 0777, &attr);
    if (tcp_send_mqd == (mqd_t)-1) {
        SAMPLE_PRT("tcp_send_mqd open failed\n");
        goto TCP_EXIT1;
    }

    tcp_recv_mqd = mq_open("/tcp_recv_mqd", O_CREAT | O_RDWR, 0777, &attr);
    if (tcp_recv_mqd == (mqd_t)-1) {
        SAMPLE_PRT("tcp_recv_mqd open failed\n");
        goto TCP_EXIT1;
    }

    struct sockaddr_in serverAddr;
    // 2. 创建 TCP socket
    TCP_SOCKET_FD sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        SAMPLE_PRT("socket create failed\n");
        goto TCP_EXIT2;
    }

    int opt = 1;
    setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    // 初始化线程参数
    TcpThreadArg* arg = malloc(sizeof(TcpThreadArg));
    arg->sock_fd = sockfd;

    struct sockaddr_in servAddr;
    memset(&servAddr, 0, sizeof(servAddr));
    servAddr.sin_family = AF_INET;
    servAddr.sin_port = htons(TCP_LOCAL_PORT);
    inet_pton(AF_INET, TCP_LOCAL_IPV4_ADDR, &servAddr.sin_addr);

    if (bind(sockfd, (struct sockaddr*)&servAddr, sizeof(servAddr)) < 0) {
        SAMPLE_PRT("tcp bind failed\n");
        goto TCP_EXIT3;
    }

    if (listen(sockfd, 1) < 0) {
        SAMPLE_PRT("tcp listen failed\n");
        goto TCP_EXIT3;
    }

    // 启动非阻塞 accept 线程
    ret = pthread_create(&tcp_acpt_tid, NULL, TcpAcceptThread, (void*)arg);
    if (ret != 0) {
        SAMPLE_PRT("pthread_create tcp accept failed\n");
        goto TCP_EXIT3;
    }

    SAMPLE_PRT("TCP init OK\n");
    return sockfd;
TCP_EXIT3:
    close(sockfd);
    free(arg);
TCP_EXIT2:    
    mq_close(tcp_send_mqd);
    mq_close(tcp_recv_mqd);
TCP_EXIT1:
    return TCP_RET_FAIL;
}