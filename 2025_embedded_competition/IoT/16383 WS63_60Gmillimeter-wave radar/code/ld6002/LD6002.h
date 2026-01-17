#ifndef LD6002_H
#define LD6002_H

#include <stdint.h>

#define UART_DATA_BITS    8 //数据位
#define LD6002_FRAME_MAX_LEN     180//帧最大长度


typedef struct 
{
    //总相位
    float total_phase;
    //呼吸相位
    float breath_phase;
    //心跳相位
    float heart_phase;


    //呼吸
    float breath;
    //心跳
    float heart;
    //距离
    float range;
    
}ld6002_data;

typedef struct
{
    uint16_t Type;
    uint8_t Head_Cksum;
    uint8_t* Data;
    uint8_t Data_Cksum;

}LD6002_Frame;


void ld6002_parse_frame(uint8_t *data,uint8_t len,float* Breath_Rate,float* Heart_Rate);

#endif