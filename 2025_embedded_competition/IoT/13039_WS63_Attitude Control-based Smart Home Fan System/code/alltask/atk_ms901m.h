#ifndef __ATM_MS901M_H
#define __ATM_MS901M_H

#include "atk901.h"
/* ATK-MS901M UART通讯帧数据最大长度 */
#define ATK_MS901M_FRAME_DAT_MAX_SIZE       28

/* ATK-MS901M主动上传帧ID */
#define ATK_MS901M_FRAME_ID_ATTITUDE        0x01    /* 姿态角 */


/* 姿态角数据结构体 */
typedef struct
{
    float roll;                                     /* 横滚角，单位：° */
    float pitch;                                    /* 俯仰角，单位：° */
    float yaw;                                      /* 航向角，单位：° */
} atk_ms901m_attitude_data_t;

typedef struct
{
    unsigned char head_l;                                 /* 低位帧头 */
    unsigned char head_h;                                 /* 高位帧头 */
    unsigned char id;                                     /* 帧ID */
    unsigned char len;                                    /* 数据长度 */
    unsigned char dat[ATK_MS901M_FRAME_DAT_MAX_SIZE];     /* 数据 */
    unsigned char check_sum;                              /* 校验和 */
} atk_ms901m_frame_t;                               /* ATK-MS901M UART通讯帧结构体 */

/* ATK-MS901M帧类型 */
#define ATK_MS901M_FRAME_ID_TYPE_UPLOAD     0       /* ATK-MS901M主动上传帧ID */
#define ATK_MS901M_FRAME_ID_TYPE_ACK        1       /* ATK-MS901M应答帧ID */


/* 错误代码 */
#define ATK_MS901M_EOK      0                       /* 没有错误 */
#define ATK_MS901M_ERROR    1                       /* 错误 */
#define ATK_MS901M_EINVAL   2                       /* 错误函数参数 */
#define ATK_MS901M_ETIMEOUT 3                       /* 超时错误 */

//static unsigned char atk_ms901m_get_frame_by_id(atk_ms901m_frame_t *frame, unsigned char id, unsigned char id_type, unsigned int timeout);
unsigned char atk_ms901m_get_attitude(atk_ms901m_attitude_data_t *attitude_dat, unsigned int timeout);
uint8_t atk_ms901m_init(uint32_t baudrate);
#endif
