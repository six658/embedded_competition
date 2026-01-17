
#ifndef __PCA9685_H
#define __PCA9685_H


#include <stdio.h>
#include "pinctrl.h"
#include "i2c.h"
#include "soc_osal.h"
#include "app_init.h"

//#define PCA5555_I2C_IDX 0
#define IOT_I2C_IDX_BAUDRATE         100000 // 100k

//#define PCA9685_ADDRESS 0x40
#define PCA9685_WRITE_ADDR 0x40

#define LDD32_IIC_ADDR 0x0F  //语音识别模块地址
#define ASR_ADD_WORD_ADDR           0x01   //词条添加地址
#define ASR_MODE_ADDR               0x02   //识别模式设置地址，值为0-2，0:循环识别模式 1:口令模式 ,2:按键模式，默认为循环检测
#define ASR_RGB_ADDR                0x03   //RGB灯设置地址,需要发两位，第一个直接为灯号1：蓝 2:红 3：绿 ,
                                           //第二个字节为亮度0-255，数值越大亮度越高                                         
#define ASR_REC_GAIN                0x04   //识别灵敏度设置地址，灵敏度可设置为0x00-0x7f,值越高越容易检测但是越容易误判，
                                           //建议设置值为0x40-0x55,默认值为0x40                                  
#define ASR_CLEAR_ADDR              0x05   //清除掉电缓存操作地址，录入信息前均要清除下缓存区信息
#define ASR_KEY_FLAG                0x06   //用于按键模式下，设置启动识别模式
#define ASR_VOICE_FLAG              0x07   //用于设置是否开启识别结果提示音
#define ASR_RESULT                  0x08  //识别结果存放地址
#define ASR_BUZZER                  0x09 //蜂鸣器控制写1开启，写0关闭
#define ASR_NUM_CLECK               0x0a //录入词条数目校验
#define FIRMWARE_VERSION            0x0b //读取固件版本
#define ASR_BUSY                    0x0c//忙闲标志















//#define PCA_Addr 0x80
#define PCA_Model 0x00

#define LED0_ON_L 0x06
#define LED0_ON_H 0x07
#define LED0_OFF_L 0x08
#define LED0_OFF_H 0x09

#define PCA_Pre 0xFE

#define Servo_MAX   365
#define Servo_MIN   265

void PCA9685_Write(uint8_t addr,uint8_t data);
void PCA9685_setPWM(uint8_t num,uint32_t on,uint32_t off);
void InitPCA9685(void);

void LDD32_Write(uint8_t addr,uint8_t data);
void LDD32_Write_alone(uint8_t addr);//只写入寄存器地址
void LDD32_Write(uint8_t addr,uint8_t data);//写寄存器地址和需要写入的数据
uint8_t LDD32_Read(uint8_t addr);  //先写要读的寄存器地址，然后返回读取数据
void AsrAddWords(unsigned char idNum,const char * wordss);
void BusyWait(void);
void RGB_Set(unsigned char R,unsigned char G,unsigned char B);
void InitLDD32(void);


#endif 