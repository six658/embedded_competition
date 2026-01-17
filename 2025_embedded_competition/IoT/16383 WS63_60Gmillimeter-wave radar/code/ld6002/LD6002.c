#include "LD6002.h"
#include "stdio.h"
#include "string.h"
#include "gpio.h"
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>


#include "soc_osal.h"
#include "app_init.h"
#include "osal_msgqueue.h"
#include "osal_string.h"
#include "errcode.h"
#include "gpio.h"





//雷达数据
static ld6002_data ld_data;
uint8_t Point_Head;//帧解析函数中帧头位置
uint8_t Point_Tail=-1;//帧解析函数中帧尾位置
uint8_t Type_13[12]={0};
uint8_t Type_14[4]={0};
uint8_t Type_15[4]={0};



float bytesToFloat(uint8_t b0, uint8_t b1, uint8_t b2, uint8_t b3) {
    // 小端序组合：b0是低字节，b3是高字节
    uint32_t combined = ((uint32_t)b3 << 24) | ((uint32_t)b2 << 16) | ((uint32_t)b1 << 8) | b0;
    return *(float*)&combined;  // 内存解释方式的类型转换
}

unsigned char getCksum(unsigned char *data, unsigned char len)
{
    unsigned char ret = 0;
    for (int i = 0; i < len; i++)
    ret = ret ^ data[i];
    ret = ~ret;
    return ret;
}

static uint8_t* LD6002_DataIn(uint8_t Point_Head,uint8_t* Point_Tail, uint16_t Type,uint8_t *data,uint8_t *data_len)
{
    
    switch(Type)
    {
        // case 0x13:memcpy_s(data_temp,sizeof(uint8_t)*12,data+Point_Head+8,sizeof(uint8_t)*12);
        // Point_Tail=Point_Head+19;
        // break;
        case 0x0A13:
        *data_len=12;
        memcpy(Type_13, data + Point_Head + 8, sizeof(uint8_t) * 12);
        *Point_Tail=Point_Head+20;
        return Type_13;
        case 0x0A14:

        *data_len=4;
        memcpy(Type_14, data + Point_Head + 8, sizeof(uint8_t) * 4);
        *Point_Tail=Point_Head+12;
        return Type_14;
        break;
        case 0x0A15:
        *data_len=4;
        memcpy(Type_15, data + Point_Head + 8, sizeof(uint8_t) * 4);
        *Point_Tail=Point_Head+12;
        return Type_15;
        break;
        case 0x16:
        break;
    }
    return NULL;
}

void ld6002_save_data(uint16_t Type,uint8_t *data,float* Breath_Rate,float* Heart_Rate)
{
    float t1=0,t2=0;
    switch(Type)
    {
        case 0x0A14:
        t1=bytesToFloat(Type_14[0], Type_14[1], Type_14[2], Type_14[3]);
        if(t1>0) *Breath_Rate=t1;
       
        // osal_printk("Breath_Rate:%d\n",(int)*Breath_Rate);
        break;

        case 0x0A15:
        t2=bytesToFloat(Type_15[0], Type_15[1], Type_15[2], Type_15[3]);
        if(t2>0)*Heart_Rate=t2;
        // osal_printk("Heart_Rate:%d\n",(int)*Heart_Rate);
        break;
        
    }
}

// 帧数据解析
/**
 * @brief 解析LD6002传感器数据帧
 * @param data 指向待解析数据的指针
 */
void ld6002_parse_frame(uint8_t *data,uint8_t len,float* Breath_Rate,float* Heart_Rate)
{
    // 解析数据
    LD6002_Frame frame;
    uint8_t data_len=0;
    uint8_t Point_Head;//帧解析函数中帧头位置
    uint8_t Point_Tail=-1;//帧解析函数中帧尾位置
    for(int i = 0; i < len; i++)
    {
        Point_Head=0;
        if(data[i] == 0x01)//找到帧头则开始解析
        {
            printf("1\n");
            Point_Head=i;
            frame.Type=(data[Point_Head+5]<<8)|data[Point_Head+6];//大端序
            if(frame.Type==0x0a13)
            {
                i=Point_Head+20;
                continue;
            }
            if(frame.Type==0x0a16)
            {
                i=Point_Head+12;
                continue;
            }
            printf("type:%02x\n",frame.Type);
            frame.Head_Cksum=data[Point_Head+7];
            if(frame.Head_Cksum!=getCksum(data+Point_Head,7))
            {
                i=Point_Head+8;//跳过当前帧
                printf("头校验不通过\n");
                continue;//头校验不通过，退出找下一帧帧头
            }
            frame.Data=LD6002_DataIn(Point_Head,&Point_Tail,frame.Type,data,&data_len);
            // printf("data_len:%d\n",data_len);
            frame.Data_Cksum=data[Point_Tail];
            if(frame.Data_Cksum!=getCksum(data+Point_Head+8,data_len))
            {
                i=Point_Tail;//跳过当前帧
                printf("ckusm:%02x\n",frame.Data_Cksum);
                printf("帧尾%02x\n",getCksum(data+Point_Head+8,data_len));
                printf("尾校验不通过\n");
                continue;//尾校验不通过，退出找下一帧
            }
            ld6002_save_data(frame.Type,frame.Data,Breath_Rate,Heart_Rate);
            //----------------------------------
            i=Point_Tail;//开始下一帧
        }      
    }
}

/**
 * @brief 计算数据的校验和
 *
 * @param data 数据指针
 * @param len 数据长度
 * @return unsigned char 计算得到的校验和
 *
 * @note 校验和计算方式为: 对数据逐字节异或后取反
 */


// int main()
// {
//     uint8_t test_data[] = {
//         // 帧4: 报告呼吸速率 (0x0A14) - 呼吸=20.0次/分
//         0x01, 0x00, 0x03,       // SOF + ID (0x0003)
//         0x00, 0x04,             // LEN = 4字节
//         0x0A, 0x14,             // TYPE = 0x0A14
//         0xE7,                   // HEAD_CKSUM
//         // DATA: 呼吸速率=20.0f (小端: 00 00 A0 41)
//         0x00, 0x00, 0xA0, 0x41,
//         0x1E,                   // DATA_CKSUM (计算值)               // DATA_CKSUM (计算值)

//             // 帧6: 报告心跳速率 (0x0A15) - 心率=70.0次/分
//         0x01, 0x00, 0x05,       // SOF + ID (0x0005)
//         0x00, 0x04,             // LEN = 4字节
//         0x0A, 0x15,             // TYPE = 0x0A15
//         0xE0,                   // HEAD_CKSUM
//         // DATA: 心跳速率=70.0f (小端: 00 00 8C 42)
//         0x00, 0x00, 0x8C, 0x42,
//         0x31,                   // DATA_CKSUM (计算值)
//     };
    

//     ld6002_parse_frame(test_data);


// return 0;
// }