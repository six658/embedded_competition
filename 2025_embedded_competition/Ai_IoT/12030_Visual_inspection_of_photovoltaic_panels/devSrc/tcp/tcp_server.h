#ifndef TCP_SERVER_H
#define TCP_SERVER_H

#include "hi_type.h"
#include "hi_ive.h"

#define TCP_RET_FAIL    -1

#define TCP_LOCAL_IPV4_ADDR     "192.168.200.200"
#define TCP_LOCAL_PORT          13020
#define TCP_REMOT_IPV4_ADDR     "192.168.200.100"
#define TCP_REMOT_PORT          13021

#define TCP_FRAME_HEAD      0x5AA5              // 帧头标识
#define TCP_FRAME_TAIL      0x6BB6              // 帧尾标识
#define TCP_PACK_DATA_SIZE  1024                // 每包数据大小
#define TCP_MQ_MSG_MAX_LEN  (18 + TCP_PACK_DATA_SIZE) // 最大消息长度
#define TCP_MSG_BUF_MAX_LEN 2048

#define TCP_ACK_PACK_HEAD 0x6AA6
#define TCP_ACK_PACK_TAIL 0x7BB7

typedef enum em_TcpAckType{
    TCP_HOST_CONN_ACK = 0x0,
    TCP_DEVC_CONN_ACK = 0x1,
    TCP_HOST_DISC_ACK = 0x2,
    TCP_DEVC_DISC_ACK = 0x3,
    TCP_GAIN_IMAG_ACK = 0x4,
    TCP_ACK_TYPE_MAX
}TcpAckType;

typedef int TCP_SOCKET_FD;

typedef struct{
    int sock_fd;
}TcpThreadArg;

typedef struct ts_TcpAckDataPacket{
    HI_U16 head;
	HI_U16 ack_type;
    HI_U16 end;
}TcpAckDataPacket;

typedef struct ts_TcpPacket {
    HI_U16 head;             // 帧头标志（固定值 0x5A5A）
    HI_U16 frame_len;        // 当前这个数据包（整个结构体）的实际长度（单位：字节）
    HI_U32 packet_index;     // 当前包的序号（从0开始）
    HI_U32 packet_count;     // 当前帧总共被拆分成多少个包
    HI_U32 img_width;        // 图像的宽
    HI_U32 img_height;       // 图像的高
    HI_U16 img_type;         // 图像类型
    HI_U16 valid_len;        //payload中有效数据长度，可能存在最后一包并没有存满的情况
    HI_U8  payload[TCP_PACK_DATA_SIZE];         // 实际图像数据内容（最多 PACK_DATA_SIZE 字节）
    HI_U16 end;              // 帧尾标志（固定值 0x6B6B）
} TcpPacket;


HI_U8 tcp_client_get_conn_flag(HI_VOID);
HI_U8 tcp_client_set_conn_flag(HI_U8 val);

HI_U8 tcp_client_get_image_flag(HI_VOID);
HI_U8 tcp_client_set_image_flag(HI_U8 val);

HI_VOID tcp_img_send_mqd_write(IVE_IMAGE_S *img);

TCP_SOCKET_FD TcpPvClassifyClientInit(HI_VOID);

#endif