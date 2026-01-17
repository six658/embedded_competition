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

#include "hal_bsp_aw2013.h"
#include "stdio.h"
#include "pinctrl.h"
#include "gpio.h"
#include "i2c.h"
#include "securec.h"
#define RSTR_REG_ADDR 0x00
#define GCR_REG_ADDR 0x01
#define ISR_REG_ADDR 0x02
#define LCTR_REG_ADDR 0x30
#define LCFG0_REG_ADDR 0x31
#define LCFG1_REG_ADDR 0x32
#define LCFG2_REG_ADDR 0x33
#define PWM0_REG_ADDR 0x34
#define PWM1_REG_ADDR 0x35
#define PWM2_REG_ADDR 0x36
#define LED0T0_REG_ADDR 0x37
#define LED0T1_REG_ADDR 0x38
#define LED0T2_REG_ADDR 0x39
#define LED1T0_REG_ADDR 0x3A
#define LED1T1_REG_ADDR 0x3B
#define LED1T2_REG_ADDR 0x3C
#define LED2T0_REG_ADDR 0x3D
#define LED2T1_REG_ADDR 0x3E
#define LED2T2_REG_ADDR 0x3F
#define IADR_REG_ADDR 0x77

#define DELAY_TIME_MS 1
// 向aw2013的寄存器写数据
static uint32_t aw2013_WiteByte(uint8_t regAddr, uint8_t byte)
{
    uint32_t result = 0;
    uint8_t buffer[] = {regAddr, byte};
    i2c_data_t i2c_data = {0};
    i2c_data.send_buf = buffer;
    i2c_data.send_len = sizeof(buffer);

    result = uapi_i2c_master_write(AW2013_I2C_IDX, AW2013_I2C_ADDR, &i2c_data);
    if (result != ERRCODE_SUCC) {
        printf("I2C AW2013 Write result is 0x%x!!!\r\n", result);
        return result;
    }
    return result;
}

// 寄存器PWMx控制RGB灯的红色亮度
uint32_t AW2013_Control_Red(uint8_t PWM_Data)
{
    uint32_t result = 0;
    result = aw2013_WiteByte(PWM0_REG_ADDR, PWM_Data); // R
    if (result != ERRCODE_SUCC) {
        printf("I2C aw2013 Red PWM1_REG_ADDR status = 0x%x!!!\r\n", result);
        return result;
    }
    return result;
}
// 寄存器PWMx控制RGB灯的绿色亮度
uint32_t AW2013_Control_Green(uint8_t PWM_Data)
{
    uint32_t result = 0;
    result = aw2013_WiteByte(PWM1_REG_ADDR, PWM_Data); // G
    if (result != ERRCODE_SUCC) {
        printf("I2C aw2013 Green PWM0_REG_ADDR status = 0x%x!!!\r\n", result);
        return result;
    }
    return result;
}
// 寄存器PWMx控制RGB灯的蓝色亮度
uint32_t AW2013_Control_Blue(uint8_t PWM_Data)
{
    uint32_t result = 0;
    result = aw2013_WiteByte(PWM2_REG_ADDR, PWM_Data); // B
    if (result != ERRCODE_SUCC) {
        printf("I2C aw2013 Blue PWM2_REG_ADDR status = 0x%x!!!\r\n", result);
        return result;
    }
    return result;
}
// 寄存器PWMx控制RGB灯的值
uint32_t AW2013_Control_RGB(uint8_t R_Value, uint8_t G_Value, uint8_t B_Value)
{
    uint32_t result = 0;

    result = aw2013_WiteByte(PWM0_REG_ADDR, R_Value); //  R
    if (result != ERRCODE_SUCC) {
        printf("I2C aw2013 Green PWM0_REG_ADDR status = 0x%x!!!\r\n", result);
        return result;
    }

    result = aw2013_WiteByte(PWM1_REG_ADDR, G_Value); // G
    if (result != ERRCODE_SUCC) {
        printf("I2C aw2013 Red PWM1_REG_ADDR status = 0x%x!!!\r\n", result);
        return result;
    }

    result = aw2013_WiteByte(PWM2_REG_ADDR, B_Value); // B
    if (result != ERRCODE_SUCC) {
        printf("I2C aw2013 Blue PWM2_REG_ADDR status = 0x%x!!!\r\n", result);
        return result;
    }
    printf("Set RGB: R=%d G=%d B=%d\n", R_Value, G_Value, B_Value);

    return result;
}
uint32_t AW2013_Init(void)
{
    uint32_t result;

    printf("Starting AW2013 initialization...\n");

    // Step 1: 设置 I2C 引脚（如果其他模块没有设置过，可以打开）
    // uapi_pin_set_mode(I2C_SCL_MASTER_PIN, CONFIG_PIN_MODE);
    // uapi_pin_set_pull(I2C_SCL_MASTER_PIN, PIN_PULL_TYPE_UP);
    // uapi_pin_set_mode(I2C_SDA_MASTER_PIN, CONFIG_PIN_MODE);
    // uapi_pin_set_pull(I2C_SDA_MASTER_PIN, PIN_PULL_TYPE_UP);

    // Step 2: 发送复位命令
    result = aw2013_WiteByte(RSTR_REG_ADDR, 0x55);
    if (result != ERRCODE_SUCC) {
        printf("AW2013 Reset failed: 0x%x\n", result);
        return result;
    }
    osDelay(10); // 延迟确保芯片复位完成

    // Step 3: 启动全局控制
    result = aw2013_WiteByte(GCR_REG_ADDR, 0x01);
    if (result != ERRCODE_SUCC) {
        printf("Failed to enable global control: 0x%x\n", result);
        return result;
    }

    // Step 4: 开启 LED 通道（R/G/B）
    result = aw2013_WiteByte(LCTR_REG_ADDR, 0x07); // 0x07 = 0b00000111，启用所有三色通道
    if (result != ERRCODE_SUCC) {
        printf("Failed to enable LED channels: 0x%x\n", result);
        return result;
    }

    // Step 5: 设置每个通道为 PWM 模式
    result = aw2013_WiteByte(LCFG0_REG_ADDR, 0x01); // R
    if (result != ERRCODE_SUCC) {
        printf("Failed to set LCFG0 (R): 0x%x\n", result);
        return result;
    }

    result = aw2013_WiteByte(LCFG1_REG_ADDR, 0x01); // G
    if (result != ERRCODE_SUCC) {
        printf("Failed to set LCFG1 (G): 0x%x\n", result);
        return result;
    }

    result = aw2013_WiteByte(LCFG2_REG_ADDR, 0x01); // B
    if (result != ERRCODE_SUCC) {
        printf("Failed to set LCFG2 (B): 0x%x\n", result);
        return result;
    }

    // Step 6: 设置 LED 时间周期寄存器（T0/T1/T2）
    // T0：起始时间，T1：ON 时间，T2：OFF 时间
    result = aw2013_WiteByte(LED0T0_REG_ADDR, 0x00);
    result |= aw2013_WiteByte(LED0T1_REG_ADDR, 0xFF); // ON Time
    result |= aw2013_WiteByte(LED0T2_REG_ADDR, 0x00); // OFF Time
    if (result != ERRCODE_SUCC) {
        printf("Failed to configure LED0 timing registers\n");
        return result;
    }

    result = aw2013_WiteByte(LED1T0_REG_ADDR, 0x00);
    result |= aw2013_WiteByte(LED1T1_REG_ADDR, 0xFF);
    result |= aw2013_WiteByte(LED1T2_REG_ADDR, 0x00);
    if (result != ERRCODE_SUCC) {
        printf("Failed to configure LED1 timing registers\n");
        return result;
    }

    result = aw2013_WiteByte(LED2T0_REG_ADDR, 0x00);
    result |= aw2013_WiteByte(LED2T1_REG_ADDR, 0xFF);
    result |= aw2013_WiteByte(LED2T2_REG_ADDR, 0x00);
    if (result != ERRCODE_SUCC) {
        printf("Failed to configure LED2 timing registers\n");
        return result;
    }

    printf("AW2013 initialization succeeded!\n");
    return ERRCODE_SUCC;
}