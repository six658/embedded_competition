/*
 * Copyright (C) 2021 HiHope Open Source Organization .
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
 *
 * limitations under the License.
 */

#include <stddef.h>
#include <stdio.h>
#include "iot_gpio.h"
#include "iot_i2c.h"
#include "iot_errno.h"
#include "oled_fonts.h"
#include "hi_io.h"
#include "oled_ssd1306.h"

#define OLED_I2C_IDX 0
#define offset 16

#define OLED_WIDTH    (128)
#define OLED_I2C_ADDR 0x78 // 默认地址为 0x78
#define OLED_I2C_CMD  0x00 // 0000 0000       写命令
#define OLED_I2C_DATA 0x40 // 0100 0000(0x40) 写数据
#define OLED_I2C_BAUDRATE (400 * 1000) // 400k

#define IOT_GPIO_IDX_13    13
#define IOT_GPIO_IDX_14    14

#define DELAY_100_MS (100 * 1000)
#define NUM_2    2
#define NUM_4    4
#define NUM_6    6
#define NUM_8    8
#define NUM_12   12
#define NUM_16   16
#define NUM_120  120
#define NUM_128  128
static char line[32] = {0}; 
static char smk_number[8] = {0};


// unsigned int I2cSetBaudrate(WifiIotI2cIdx id, unsigned int baudrate);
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
    // unsigned int id = OLED_I2C_IDX;
    uint8_t buffer[] = {regAddr, byte};
    // IotI2cData i2cData = {0};

    // i2cData.sendBuf = buffer;
    // i2cData.sendLen = sizeof(buffer) / sizeof(buffer[0]);

    // return IoTI2cWrite(id, OLED_I2C_ADDR, i2cData.sendBuf, i2cData.sendLen);


    hi_i2c_data data = { 0 };
    data.send_buf = buffer;
    data.send_len = sizeof(buffer) / sizeof(buffer[0]);
    uint32_t retval = hi_i2c_write(HI_I2C_IDX_0, OLED_I2C_ADDR, &data);
    return retval;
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

    // IoTGpioInit(IOT_GPIO_IDX_13);
    // hi_io_set_func(IOT_GPIO_IDX_13, HI_IO_FUNC_GPIO_13_I2C0_SDA);
    // IoTGpioInit(IOT_GPIO_IDX_14);
    // hi_io_set_func(IOT_GPIO_IDX_14, HI_IO_FUNC_GPIO_14_I2C0_SCL);

    // IoTI2cInit(OLED_I2C_IDX, OLED_I2C_BAUDRATE);

    uint32_t arraySize = (sizeof(initCmds) / sizeof((initCmds)[0]));
    // for (size_t i = 0; i < ARRAY_SIZE(initCmds); i++) {
    for (size_t i = 0; i < arraySize; i++) {
        uint32_t status = WriteCmd(initCmds[i]);
        if (status != IOT_SUCCESS) {
            printf("wrong at oled_init\n");
            return status;
        }
    }
    return IOT_SUCCESS;
}

void OledSetPosition(uint8_t x, uint8_t y)
{
    WriteCmd(0xb0 + y);
    WriteCmd(((x & 0xf0) >> NUM_4) | 0x10);
    WriteCmd(x & 0x0f);
}

/* 全屏填充 */
void OledFillScreen(uint8_t fillData)
{
    uint8_t m = 0;
    uint8_t n = 0;

    for (m = 0; m < NUM_8; m++) {
        WriteCmd(0xb0 + m);
        WriteCmd(0x00);
        WriteCmd(0x10);

        for (n = 0; n < NUM_128; n++) {
            WriteData(fillData);
        }
    }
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
    uint8_t c = 0;
    uint8_t i = 0;
    uint8_t tempx = x;
    uint8_t tempy = y;

    c = ch - ' '; // 得到偏移后的值
    if (tempx > OLED_WIDTH - 1) {
        tempx = 0;
        tempy = tempy + NUM_2;
    }

    if (font == FONT8x16) {
        OledSetPosition(tempx, tempy);
        for (i = 0; i < NUM_8; i++) {
            WriteData(F8X16[c * NUM_16 + i]);
        }

        OledSetPosition(tempx, tempy + 1);
        for (i = 0; i < NUM_8; i++) {
            WriteData(F8X16[c * NUM_16 + i + NUM_8]);
        }
    } else {
        OledSetPosition(tempx, tempy);
        for (i = 0; i < NUM_6; i++) {
            WriteData(F6x8[c][i]);
        }
    }
}

void OledShowString(uint8_t x, uint8_t y, const char* str, Font font)
{
    uint8_t j = 0;
    if (str == NULL) {
        printf("param is NULL,Please check!!!\r\n");
        return;
    }

    uint8_t tempx = x;
    uint8_t tempy = y;
    while (str[j]) {
        OledShowChar(tempx, tempy, str[j], font);
        tempx += NUM_8;
        if (tempx > NUM_120) {
            tempx = 0;
            tempy += NUM_2;
        }
        j++;
    }
}

void OLEDShowCHinese(uint8_t x,uint8_t y,uint8_t no)
{      			    
	uint8_t t,adder=0;
	OledSetPosition(x,y);	
    for(t=0;t<16;t++)
	{
        WriteData(Hzk[2*no][t]);
        adder+=1;
    }

	OledSetPosition(x,y+1);	
    for(t=0;t<16;t++)
	{	
        WriteData(Hzk[2*no+1][t]);
        adder+=1;
    }					
}

void show_init(E53ST1Data* Data){
    if(Data->m_t.tm_year != 2023){
        OLEDShowCHinese(0+offset,0,0+6);
        OLEDShowCHinese(16+offset,0,1+6);
        OLEDShowCHinese(32+offset,0,2+6);
        OLEDShowCHinese(48+offset,0,3+6);
        OLEDShowCHinese(64+offset,0,4+6);
        OLEDShowCHinese(80+offset,0,5+6);
    }
    else{
        OLEDShowCHinese(0+offset,0,0);
        OLEDShowCHinese(16+offset,0,1);
        OLEDShowCHinese(32+offset,0,2);
        OLEDShowCHinese(48+offset,0,3);
        OLEDShowCHinese(64+offset,0,4);
        OLEDShowCHinese(80+offset,0,5);
        sprintf(line, "    %d/%d/%d   ", Data->m_t.tm_year,  Data->m_t.tm_mon,  Data->m_t.tm_mday);
        OledShowString(0, IDX_2, line, 2);
        sprintf(line, "      %d:%02d  ",  Data->m_t.tm_hour,  Data->m_t.tm_min,  Data->m_t.tm_sec);
        OledShowString(0, IDX_4, line, 2);
    }   
}

void show_env(E53ST1Data* Data){
    sprintf(line, "TEMP: %.1f", Data->tmp);
    OledShowString(3, IDX_0, line, 2);
    OLEDShowCHinese(64 + 3, 0, 12);
    OledShowString(85, IDX_0, " SMK", 2);

    sprintf(line, "RH: %d%%", (int)Data->hum);
    OledShowString(3, IDX_2, line, 2);
    sprintf(smk_number, "%.1f", Data->mq2);
    OledShowString(100, IDX_2, smk_number, 2);
    

    sprintf(line, "CH4: %.1fppm", Data->mq4);
    OledShowString(3, IDX_4, line, 2);
    OledShowString(100, IDX_4, "ppm", 2);

    sprintf(line, "CO: %.1fppm", Data->mq7);
    OledShowString(3, IDX_6, line, 2);

}

void show_body(E53ST1Data* Data){
    sprintf(line, "T: %.1f", Data->hu_tmp);
    OledShowString(3, IDX_0, line, 2);
    OLEDShowCHinese(56+3, 0, 12);

    sprintf(line, "HR: %d BPM", Data->spo2);
    OledShowString(3, IDX_2, line, 2);       

    sprintf(line, "SpO2: %d%%", Data->spo2);
    OledShowString(3, IDX_4, line, 2);
}

void show_pos(E53ST1Data* Data){
    sprintf(line, "A_RGN: %.2f m", (double)Data->AnchorA / 100);
    OledShowString(3, IDX_0, line, 2);

    sprintf(line, "B_RGN: %.2f m", (double)Data->AnchorB / 100);
    OledShowString(3, IDX_2, line, 2);

    sprintf(line, "C_RGN: %.2f m", (double)Data->AnchorC / 100);
    OledShowString(3, IDX_4, line, 2);

    sprintf(line, "D_RGN: %.2f m",(double) Data->AnchorD / 100);
    OledShowString(3, IDX_6, line, 2);
}