/*
 * Copyright (c) 2024 Beijing HuaQingYuanJian Education Technology Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *    http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "hal_bsp_AGS10.h"
#include "stdio.h"
#include "pinctrl.h"
#include "gpio.h"
#include "i2c.h"
#include "securec.h"

// 读从机设备的数据
static uint32_t AGS10_RecvData(uint8_t *data, size_t size)
{
    i2c_data_t i2cData = {0};
    i2cData.receive_buf = data;
    i2cData.receive_len = size;

    return uapi_i2c_master_read(AGS10_I2C_IDX, 0X1A, &i2cData);
}

// 向从机设备 发送数据
uint32_t AGS10_WiteByteData(uint8_t byte)
{
    uint8_t buffer[] = {byte};
    i2c_data_t i2cData = {0};
    i2cData.send_buf = buffer;
    i2cData.send_len = sizeof(buffer);

    return uapi_i2c_master_write(AGS10_I2C_IDX, 0X1A, &i2cData);
}
#define READ_AIR_DATA_NUM 5

// 读空气质量的值
uint32_t AGS10_ReadData(uint32_t *Air)
{
    uint32_t result;
    uint8_t buffer[5] = {0};

    /* 发送读取数据命令 */
    result = AGS10_WiteByteData(0x00);
    if (result != ERRCODE_SUCC) {
        printf("I2C AGS10 status = 0x%x!!!\r\n", result);
        return result;
    }
    osDelay(8); /* datasheet: typ=66, max=85 */
    // 读数据
    result = AGS10_RecvData(buffer, READ_AIR_DATA_NUM);
    if (result != ERRCODE_SUCC) {
        printf("I2C  AGS10 status = 0x%x!!!\r\n", result);
        return result;
    }

    // 看芯片手册，手册中有转换公式的说明
    *Air = (buffer[1]<<16) | (buffer[2]<<8) | buffer[3];
    return ERRCODE_SUCC;
}

// 传感器 AGS10 的初始化
uint32_t AGS10_Init(void)
{
    /*零点恢复*/
    AGS10_WiteByteData(0x01);
    osDelay(3);
    AGS10_WiteByteData(0x00);
    osDelay(3);
    AGS10_WiteByteData(0x0C);
    osDelay(3);
    AGS10_WiteByteData(0xFF);
    osDelay(3);
    AGS10_WiteByteData(0xFE);
    osDelay(3);
    AGS10_WiteByteData(0x81);
    osDelay(3);

    printf("I2C AGS10 Init is succeeded!!!\r\n");
    return ERRCODE_SUCC;
}
