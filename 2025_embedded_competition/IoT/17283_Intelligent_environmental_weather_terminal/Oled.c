#include <stddef.h>
#include <stdio.h>
#include "iot_gpio.h"
#include "iot_i2c.h"
#include "iot_errno.h"
#include "Fonts.h"
#include "hi_io.h"
#include "Oled.h"
//屏幕显示宏定义
#define OLED_I2C_IDX 0
#define OLED_WIDTH    (128)
#define OLED_I2C_ADDR 0x78 // 默认地址为 0x78
#define OLED_I2C_CMD  0x00 // 0000 0000       写命令
#define OLED_I2C_DATA 0x40 // 0100 0000(0x40) 写数据
#define OLED_I2C_BAUDRATE (400*1000) // 400k
#define IOT_GPIO_IDX_13    13
#define IOT_GPIO_IDX_14    14
#define DELAY_100_MS (100*1000)
//i2c数据缓冲区结构体
typedef struct{
    unsigned char *sendBuf;
    unsigned int  sendLen;
    unsigned char *receiveBuf;
    unsigned int  receiveLen;
}IotI2cData;
//通过i2c向寄存器写入但字节数据(屏幕)
static uint32_t I2cWiteByte(uint8_t regAddr,uint8_t byte){
    unsigned int id=OLED_I2C_IDX;
    uint8_t buffer[]={regAddr,byte};
    IotI2cData i2cData={0};
    i2cData.sendBuf=buffer;
    i2cData.sendLen=sizeof(buffer)/sizeof(buffer[0]);
    return IoTI2cWrite(id,OLED_I2C_ADDR,i2cData.sendBuf,i2cData.sendLen);
}
//向OLED屏发送单字节命令
static uint32_t WriteCmd(uint8_t cmd){
    return I2cWiteByte(OLED_I2C_CMD,cmd);
}
//向OLED屏发送写入数据
static uint32_t WriteData(uint8_t data){
    return I2cWiteByte(OLED_I2C_DATA,data);
}
//屏幕初始化
uint32_t OledInit(void){
    //初始化命令序列
    static const uint8_t initCmds[]={
        0xAE, // --display off
        0x00, // ---set low column address
        0x10, // ---set high column address
        0x40, // --set start line address
        0xB0, // --set page address
        0x81, // contract control
        0xFF, // --128
        0xA1, // set segment remap
        0xA6, // --normal / reverse
        0xA8, // --set multiplex ratio(1 to 64)
        0x3F, // --1/32 duty
        0xC8, // Com scan direction
        0xD3, // -set display offset
        0x00, //
        0xD5, // set osc division
        0x80, //
        0xD8, // set area color mode off
        0x05, //
        0xD9, // Set Pre-Charge Period
        0xF1, //
        0xDA, // set com pin configuartion
        0x12, //
        0xDB, // set Vcomh
        0x30, //
        0x8D, // set charge pump enable
        0x14, //
        0xAF, // --turn on oled panel
    };
    IoTGpioInit(IOT_GPIO_IDX_13);
    hi_io_set_func(IOT_GPIO_IDX_13,HI_IO_FUNC_GPIO_13_I2C0_SDA);
    IoTGpioInit(IOT_GPIO_IDX_14);
    hi_io_set_func(IOT_GPIO_IDX_14,HI_IO_FUNC_GPIO_14_I2C0_SCL);
    IoTI2cInit(OLED_I2C_IDX,OLED_I2C_BAUDRATE);
    uint32_t arraySize=(sizeof(initCmds)/sizeof((initCmds)[0]));
    for(size_t i=0;i<arraySize;i++){
        uint32_t status=WriteCmd(initCmds[i]);
        if(status!=IOT_SUCCESS){
            return status;
        }
    }
    return IOT_SUCCESS;
}
//设置显示器光标位置
void OledSetPosition(uint8_t x, uint8_t y){
    WriteCmd(0xb0+y);
    WriteCmd(((x&0xf0)>>4)|0x10);
    WriteCmd(x&0x0f);
}
//循环写入数据字节统一设置
void OledFillScreen(uint8_t fillData)
{
    uint8_t m=0;
    uint8_t n=0;
    for(m=0;m<8;m++){
        WriteCmd(0xb0+m);
        WriteCmd(0x00);
        WriteCmd(0x10);
        for (n=0;n<128;n++){
            WriteData(fillData);
        }
    }
}
//单字符显示
void OledShowChar(uint8_t x,uint8_t y,uint8_t ch,Font font)
{
    uint8_t c=0;
    uint8_t i=0;
    uint8_t tempx=x;
    uint8_t tempy=y;
    c=ch-' '; // 得到偏移后的值
    if(tempx>OLED_WIDTH-1){
        tempx=0;
        tempy=tempy+2;
    }
    if(font==FONT8x16){
        OledSetPosition(tempx,tempy);
        for(i=0;i<8;i++){
            WriteData(F8X16[c*16+i]);
        }
        OledSetPosition(tempx,tempy+1);
        for(i=0;i<8;i++){
            WriteData(F8X16[c*16+i+8]);
        }
    }else{
        OledSetPosition(tempx,tempy);
        for(i=0;i<6;i++){
            WriteData(F6x8[c][i]);
        }
    }
}
void OledShowString(uint8_t x,uint8_t y,const char* str,Font font)
{
    uint8_t j=0;
    if(str==NULL){
        printf("param is NULL,Please check!!!\r\n");
        return;
    }
    uint8_t tempx=x;
    uint8_t tempy=y;
    while(str[j]){
        OledShowChar(tempx,tempy,str[j],font);
        tempx+=8;
        if(tempx>120){
            tempx=0;
            tempy+=2;
        }
        j++;
    }
}