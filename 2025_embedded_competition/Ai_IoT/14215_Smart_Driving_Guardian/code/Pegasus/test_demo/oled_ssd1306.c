/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <stddef.h>
#include <stdio.h>
#include <stdint.h>
#include "ohos_types.h"
#include "iot_errno.h"
#include "iot_gpio.h"
#include "iot_i2c.h"
#include "iot_gpio_ex.h"
#include "oled_fonts.h"
#include "oled_ssd1306.h"

#define OLED_I2C_IDX 0

#define OLED_WIDTH    (128)
#define OLED_I2C_ADDR 0x78 // 默认地址为 0x78
#define OLED_I2C_CMD 0x00 // 0000 0000       写命令
#define OLED_I2C_DATA 0x40 // 0100 0000(0x40) 写数据
#define OLED_I2C_BAUDRATE (400 * 1000) // 400k

#define DELAY_100_MS (100 * 1000)

typedef struct {
    /** Pointer to the buffer storing data to send */
    unsigned char *sendBuf;
    /** Length of data to send */
    unsigned int  sendLen;
    /** Pointer to the buffer for storing data to receive */
    unsigned char *receiveBuf;
    /** Length of data received */
    unsigned int  receiveLen;
} IotI2cData;

static uint32_t I2cWiteByte(uint8_t regAddr, uint8_t byte)
{
    unsigned int id = OLED_I2C_IDX;
    uint8_t buffer[] = {regAddr, byte};
    IotI2cData i2cData = {0};

    i2cData.sendBuf = buffer;
    i2cData.sendLen = sizeof(buffer) / sizeof(buffer[0]);

    return IoTI2cWrite(id, OLED_I2C_ADDR, i2cData.sendBuf, i2cData.sendLen);
}

/**
 * @brief Write a command byte to OLED device.
 *
 * @param cmd the commnad byte to be writen.
 * @return Returns {@link IOT_SUCCESS} if the operation is successful;
 * returns an error code defined in {@link wifiiot_errno.h} otherwise.
 */
static uint32_t WriteCmd(uint8_t cmd)
{
    return I2cWiteByte(OLED_I2C_CMD, cmd);
}

/**
 * @brief Write a data byte to OLED device.
 *
 * @param cmd the data byte to be writen.
 * @return Returns {@link IOT_SUCCESS} if the operation is successful;
 * returns an error code defined in {@link wifiiot_errno.h} otherwise.
 */
static uint32_t WriteData(uint8_t data)
{
    return I2cWiteByte(OLED_I2C_DATA, data);
}

/**
 * @brief ssd1306 OLED Initialize.
 */
uint32_t OledInit(void)
{
    static const uint8_t initCmds[] = {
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
        0x00,
        0xD5, // set osc division
        0x80,
        0xD8, // set area color mode off
        0x05,
        0xD9, // Set Pre-Charge Period
        0xF1,
        0xDA, // set com pin configuartion
        0x12,
        0xDB, // set Vcomh
        0x30,
        0x8D, // set charge pump enable
        0x14,
        0xAF, // --turn on oled panel
    };

    IoTGpioInit(13); /* 初始化gpio13 */
    IoSetFunc(13, 6); /* gpio13使用6功能 */
    IoTGpioInit(14); /* 初始化gpio14 */
    IoSetFunc(14, 6); /* gpio14使用6功能 */

    IoTI2cInit(0, OLED_I2C_BAUDRATE);

    for (size_t i = 0; i < ARRAY_SIZE(initCmds); i++) {
        uint32_t status = WriteCmd(initCmds[i]);
        if (status != IOT_SUCCESS) {
            return status;
        }
    }
    return IOT_SUCCESS;
}

void OledSetPosition(uint8_t x, uint8_t y)
{
    WriteCmd(0xb0 + y);
    WriteCmd(((x & 0xf0) >> 4) | 0x10); /* 在0xf0右移4位，与0x10或，实现了写数据 */
    WriteCmd(x & 0x0f);
}

/* 全屏填充 */
void OledFillScreen(uint8_t fillData)
{
    for (uint8_t m = 0; m < 8; m++) { /* 循环8次实现横屏填充 */
        WriteCmd(0xb0 + m);
        WriteCmd(0x00);
        WriteCmd(0x10);

        for (uint8_t n = 0; n < 128; n++) { /* 循环128次实现竖屏填充 */
            WriteData(fillData);
        }
    }
}
/* 小数转字符串
 * 输入：double 小数
 * 输出：转换后的字符串
*/
unsigned char *FlaotToString(double d, unsigned char *str)
{
    unsigned char str1[40] = {0};
    double data = d;
    unsigned char *floatString = str;
    int j = 0;
    int m;

    if (str == NULL) {
        return;
    }

    m = (int)data; /* 浮点数的整数部分 */
    while (m > 0) {
        str1[j++] = m % 10 + '0'; /* 10 : 对10求余 */
        m = m / 10; /* 10 : 对10求模 */
    }

    for (int k = 0; k < j; k++) {
        floatString[k] = str1[j - 1 - k]; /* 1： 被提取的整数部分正序存放到另一个数组 */
    }
    floatString[j++] = '.';
 
    data = data - (int)data; /* 小数部分提取 */
    for (int i = 0; i < 1; i++) { /* 1: 取小数点1位 */
        data = data * 10; /* 10：取整数 */
        floatString[j++] = (int)data + '0';
        data = data - (int)d;
    }

    while (floatString[--j] == '0') {
        if (j == 0) {
            break;
        }
    }
    floatString[++j] = '\0';

    return floatString;
}


/* 整数转字符串
 * 输入：int 整数
 * 输出：转换后的字符串
*/
unsigned char *IntToString(int num, unsigned char *str)
{
    unsigned char temp[40] = {0};
    unsigned char *result = str;
    int j = 0;
    int m;
    
    if (str == NULL) {
        return NULL;
    }
    
    // 处理0的特殊情况
    if (num == 0) {
        str[0] = '0';
        str[1] = '\0';
        return str;
    }
    
    // 处理负数
    int isNegative = 0;
    if (num < 0) {
        isNegative = 1;
        num = -num;
    }
    
    m = num;
    while (m > 0) {
        temp[j++] = m % 10 + '0';
        m = m / 10;
    }
    
    // 如果是负数，添加负号
    if (isNegative) {
        str[0] = '-';
        for (int k = 0; k < j; k++) {
            str[k + 1] = temp[j - 1 - k];
        }
        str[j + 1] = '\0';
    } else {
        for (int k = 0; k < j; k++) {
            str[k] = temp[j - 1 - k];
        }
        str[j] = '\0';
    }
    
    return result;
}


/**
 * @brief 8*16 typeface
 * @param x: write positon start from x axis
 * @param y: write positon start from y axis
 * @param ch: write data
 * @param font: selected font
 */
void OledShowChar(uint8_t x, uint8_t y, uint8_t ch, Font font)
{
    uint8_t c = ch - ' '; // 得到偏移后的值
    uint8_t b = x;
    uint8_t d = y;
    if (b > OLED_WIDTH - 1) {
        b = 0;
        d = d + 2; /* 得到偏移后的值2 */
    }

    if (font == FONT8_X16) {
        OledSetPosition(b, d);
        for (uint8_t i = 0; i < 8; i++) { /* 循环8次实现横屏填充 */
            WriteData(g_f8X16[c * 16 + i]); /* 循环16次实现横屏填充 */
        }

        OledSetPosition(b, d + 1);
        for (uint8_t i = 0; i < 8; i++) { /* 循环8次实现横屏填充 */
            WriteData(g_f8X16[c * 16 + i + 8]); /* 循环16次实现横屏填充8列 */
        }
    } else {
        OledSetPosition(b, d);
        for (uint8_t i = 0; i < 6; i++) { /* 循环6次实现横屏填充 */
            WriteData(g_f6X8[c][i]);
        }
    }
}

void OledShowString(uint8_t x, uint8_t y, const char* str, Font font)
{
    uint8_t j = 0;
    uint8_t b = x;
    uint8_t d = y;
    if (str == NULL) {
        printf("param is NULL,Please check!!!\r\n");
        return;
    }

    while (str[j]) {
        OledShowChar(b, d, str[j], font);
        b += 8; /* 循环8次实现横屏填充 */
        if (b > 120) { /* 循环120次实现横屏填充 */
            b = 0;
            d += 2; /* 循环2次实现横屏填充 */
        }
        j++;
    }
}

void OledShowLabelValue(uint8_t x, uint8_t y, const char* label, const char* value, Font font)
{
    OledShowString(x, y, label, font);
    uint8_t labelLength = strlen(label);
    uint8_t offset = x + labelLength * 8 + 8;  // 每字符 8 像素 + 一点空隙
    OledShowString(offset, y, value, font);
}


// 常用标签定义
typedef enum {
    LABEL_TEMPERATURE,  // 温度
    LABEL_HUMIDITY,     // 湿度
    LABEL_LIGHT,        // 光照
    LABEL_CUSTOM        // 自定义
} SensorLabel;

/**
 * @brief 通用汉字显示函数
 * @param x: 起始列 (0-127)
 * @param y: 起始页 (0-7)
 * @param index: 汉字索引
 * @param inverse: 是否反色显示
 */
void OLED_ShowChinese(uint8_t x, uint8_t y, HanziIndex index, uint8_t inverse)
{
    if (index >= HANZI_COUNT) {
        printf("Invalid hanzi index: %d\n", index);
        return;
    }

    const uint8_t *fontData = g_chineseFonts[index].font;

    // 显示上半部分（页 y）
    OledSetPosition(x, y);
    for (uint8_t i = 0; i < 16; i++) {
        WriteData(inverse ? ~fontData[i] : fontData[i]);
    }

    // 显示下半部分（页 y + 1）
    OledSetPosition(x, y + 1);
    for (uint8_t i = 16; i < 32; i++) {
        WriteData(inverse ? ~fontData[i] : fontData[i]);
    }
}
/**
 * @brief 显示汉字字符串
 * @param x: 起始列
 * @param y: 起始页
 * @param indices: 汉字索引数组
 * @param count: 汉字数量
 * @param inverse: 是否反色
 */
void OLED_ShowHanziString(uint8_t x, uint8_t y, const HanziIndex *indices, uint8_t count, uint8_t inverse)
{
    uint8_t currentX = x;
    
    for (uint8_t i = 0; i < count; i++) {
        // 换行检查
        if (currentX > OLED_WIDTH - 16) {
            currentX = 0;
            y += 1; // 换行（汉字高度为1页）
            if (y > 7) break; // 超出屏幕底部
        }
        
        OLED_ShowChinese(currentX, y, indices[i], inverse);
        currentX += 16; // 每个汉字宽度16像素
    }
}



/**
 * @brief 显示传感器标签
 * @param x: 起始列
 * @param y: 起始页
 * @param label: 标签类型
 * @param inverse: 是否反色
 */
void OLED_ShowSensorLabel(uint8_t x, uint8_t y, SensorLabel label, uint8_t inverse)
{
    HanziIndex indices[2] = {0};
    
    switch (label) {
        case LABEL_TEMPERATURE:
            indices[0] = HANZI_WEN;  // 温
            indices[1] = HANZI_DU;   // 度
            OLED_ShowHanziString(x, y, indices, 2, inverse);
            break;
            
        case LABEL_HUMIDITY:
            indices[0] = HANZI_SHI;  // 湿
            indices[1] = HANZI_DU;   // 度
            OLED_ShowHanziString(x, y, indices, 2, inverse);
            break;
            
        case LABEL_LIGHT:
            indices[0] = HANZI_GUANG; // 光
            indices[1] = HANZI_ZHAO;  // 照
            OLED_ShowHanziString(x, y, indices, 2, inverse);
            break;
            
        case LABEL_CUSTOM:
            // 留给用户自定义
            break;
    }
}

/**
 * @brief 显示传感器值和单位
 * @param x: 起始列
 * @param y: 起始页
 * @param value: 传感器值
 * @param unit: 单位字符串
 * @param font: 字体
 */
void OLED_ShowSensorValue(uint8_t x, uint8_t y, float value, Font font)
{
    // 转换为字符串
    char valueStr[16];
    FlaotToString(value, (uint8_t *)valueStr);
    
    // 显示值
    OledShowString(x, y, valueStr, font);

}


/**
 * @brief 显示传感器数据面板
 * @param x: 起始列
 * @param y: 起始页
 * @param temperature: 温度值
 * @param humidity: 湿度值
 * @param light: 光照值
 * @param titleInverse: 标题是否反色
 */
void OLED_ShowSensorPanel(uint8_t x, uint8_t y, 
                         float temperature, float humidity, float light,
                         uint8_t titleInverse)
{
    // 显示标题
    uint8_t titleX = (OLED_WIDTH - 48) / 2; // 居中显示
    OLED_ShowSensorLabel(titleX, y, LABEL_TEMPERATURE, titleInverse);
    OLED_ShowSensorLabel(titleX, y, LABEL_HUMIDITY, titleInverse);
    OLED_ShowSensorLabel(titleX, y, LABEL_LIGHT, titleInverse);
    
    // 显示温度（不带单位）
    OLED_ShowSensorLabel(x, y + 2, LABEL_TEMPERATURE, 0);
    OLED_ShowSensorValue(x + 32, y + 2, temperature, FONT8_X16);
    
    // 显示湿度（不带单位）
    OLED_ShowSensorLabel(x, y + 4, LABEL_HUMIDITY, 0);
    OLED_ShowSensorValue(x + 32, y + 4, humidity, FONT8_X16);
    
    // 显示光照（不带单位）
    OLED_ShowSensorLabel(x, y + 6, LABEL_LIGHT, 0);
    OLED_ShowSensorValue(x + 32, y + 6, light, FONT6_X8);
}

/**
 * @brief 紧凑型传感器数据显示 (适配单页高度)
 * @param x: 起始列
 * @param y: 起始页
 * @param temperature: 温度值
 * @param humidity: 湿度值
 * @param light: 光照值
 */
void OLED_ShowCompactSensorData(uint8_t x, uint8_t y, float temperature, float humidity, float light)
{
    // 温度：0/1页（不带单位）
    OLED_ShowSensorLabel(x, y, LABEL_TEMPERATURE, 0);
    OLED_ShowSensorValue(x + 40, y, temperature, FONT8_X16);

    // 湿度：2/3页（不带单位）
    OLED_ShowSensorLabel(x, y + 2, LABEL_HUMIDITY, 0);
    OLED_ShowSensorValue(x + 40, y + 2, humidity, FONT8_X16);

    // 光照：4/5页（不带单位）
    OLED_ShowSensorLabel(x, y + 4, LABEL_LIGHT, 0);
    OLED_ShowSensorValue(x + 40, y + 4, light, FONT8_X16);
}