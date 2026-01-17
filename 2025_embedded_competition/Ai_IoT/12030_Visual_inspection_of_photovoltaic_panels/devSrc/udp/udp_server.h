#ifndef UDP_SERVER_H
#define UDP_SERVER_H

#include "hi_type.h"
#include "hi_ive.h"

#define RET_FAIL    -1

typedef int UDP_SOCKET_FD;

#define UDP_LOCAL_IPV4_ADDR         "192.168.200.200"
#define UDP_LOCAL_PORT          12020

#define UDP_REMOT_IPV4_ADDR         "192.168.200.100"
#define UDP_REMOT_PORT          12021


#define UDP_FRAME_HEAD      0x5AA5              // 帧头标识
#define UDP_FRAME_TAIL      0x6BB6              // 帧尾标识
#define UDP_PACK_DATA_SIZE  1024                // 每包数据大小
#define UDP_MQ_MSG_MAX_LEN  (18 + UDP_PACK_DATA_SIZE) // 最大消息长度
#define UDP_MSG_BUF_MAX_LEN 2048

#define UDP_ACK_PACK_HEAD 0x6AA6
#define UDP_ACK_PACK_TAIL 0x7BB7

typedef enum em_UdpAckType{
    UDP_HOST_CONN_ACK = 0x0,
    UDP_DEVC_CONN_ACK = 0x1,
    UDP_HOST_DISC_ACK = 0x2,
    UDP_DEVC_DISC_ACK = 0x3,
    UDP_GAIN_IMAG_ACK = 0x4,
    UDP_ACK_TYPE_MAX
}UdpAckType;

typedef struct ts_UdpAckDataPacket{
    HI_U16 head;
	HI_U16 ack_type;
    HI_U16 end;
}UdpAckDataPacket;

#pragma pack(1)
typedef struct ts_UdpPacket {
    HI_U16 head;             // 帧头标志（固定值 0x5A5A）
    HI_U16 frame_len;        // 当前这个数据包（整个结构体）的实际长度（单位：字节）
    HI_U32 packet_index;     // 当前包的序号（从0开始）
    HI_U32 packet_count;     // 当前帧总共被拆分成多少个包
    HI_U32 img_width;        // 图像的宽
    HI_U32 img_height;       // 图像的高
    HI_U16 img_type;         // 图像类型
    HI_U16 valid_len;        //payload中有效数据长度，可能存在最后一包并没有存满的情况
    HI_U8  payload[UDP_PACK_DATA_SIZE];         // 实际图像数据内容（最多 PACK_DATA_SIZE 字节）
    HI_U16 end;              // 帧尾标志（固定值 0x6B6B）
} UdpPacket;
#pragma pack()

typedef struct {
    int sockfd;
} UdpThreadArg;

HI_U8 udp_get_conn_flag(void);
HI_U8 udp_set_conn_flag(HI_U8 val);

HI_VOID udp_img_send_mqd_write(IVE_IMAGE_S* img);

UDP_SOCKET_FD UdpPvClassifyTransInit(HI_VOID);

#endif