/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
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

#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "i2c.h"
#include "osal_debug.h"
#include "ssd1306_fonts.h"
#include "ssd1306.h"
#include "app_init.h"
#include "sht31.h"
#include "tcxo.h"

#include "gpio.h"
#include "systick.h"
#include "watchdog.h"

#include "aht20_test.h"


#define CONFIG_I2C_SCL_MASTER_PIN 15
#define CONFIG_I2C_SDA_MASTER_PIN 16
#define CONFIG_I2C_MASTER_PIN_MODE 2
#define I2C_MASTER_ADDR 0x0
#define I2C_SLAVE1_ADDR 0x38
#define I2C_SET_BANDRATE 400000
#define I2C_TASK_STACK_SIZE 0x1000
#define I2C_TASK_PRIO 17
#define COOLER1 3
#define COOLER2 6
#define SetTemp 20

#define COUNT 10 // 通过计算舵机转到对应角度需要发送10个左右的波形
#define SG92R_TASK_STACK_SIZE 0x1000
#define SG92R_TASK_PRIO 17
#define BSP_SG92R 2
#define FREQ_TIME 20000


uint32_t baudrate = I2C_SET_BANDRATE;
uint32_t hscode = I2C_MASTER_ADDR;
uint8_t sht30state=0;


void SetAngle(unsigned int duty)
{
    unsigned int time = FREQ_TIME;

    uapi_gpio_set_val(BSP_SG92R, GPIO_LEVEL_HIGH);
    uapi_systick_delay_us(duty);
    uapi_gpio_set_val(BSP_SG92R, GPIO_LEVEL_LOW);
    uapi_systick_delay_us(time - duty);

}

/* The steering gear is centered
 * 1、依据角度与脉冲的关系，设置高电平时间为1500微秒
 * 2、不断地发送信号，控制舵机居中
 */
void RegressMiddle(void)
{
    unsigned int angle = 1500;
    for (int i = 0; i < COUNT; i++) {
        SetAngle(angle);
    }
}

/* Turn 90 degrees to the right of the steering gear
 * 1、依据角度与脉冲的关系，设置高电平时间为500微秒
 * 2、不断地发送信号，控制舵机向右旋转90度
 */
/*  Steering gear turn right */
void EngineTurnUp(void)
{
    unsigned int angle = 500;
    for (int i = 0; i < COUNT; i++) {
        SetAngle(angle);
    }
}

void EngineTurnUp1(void)
{
    unsigned int angle = 1000;
    for (int i = 0; i < COUNT; i++) {
        SetAngle(angle);
    }
}

/* Turn 90 degrees to the left of the steering gear
 * 1、依据角度与脉冲的关系，设置高电平时间为2500微秒
 * 2、不断地发送信号，控制舵机向左旋转90度
 */
/* Steering gear turn left */
void EngineTurnLeft(void)
{
    unsigned int angle = 2500;
    for (int i = 0; i < COUNT; i++) {
        SetAngle(angle);
    }
}

void EngineTurnLeft1(void)
{
    unsigned int angle = 2000;
    for (int i = 0; i < COUNT; i++) {
        SetAngle(angle);
    }
}

void S92RInit(void)
{
    uapi_pin_set_mode(BSP_SG92R, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(BSP_SG92R, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(BSP_SG92R, GPIO_LEVEL_LOW);
}


void DisplayTemperatureAndHumidity(float temperature, float humidity);

void GPIO_SetPin(void)
{
    uapi_pin_set_mode(COOLER1, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(COOLER1, GPIO_DIRECTION_OUTPUT);

    uapi_pin_set_mode(COOLER2, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(COOLER2, GPIO_DIRECTION_OUTPUT);
}

void app_i2c_init_pin(void)
{
    uapi_pin_set_mode(CONFIG_I2C_SCL_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    uapi_pin_set_mode(CONFIG_I2C_SDA_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
}


void aht20_test_task(environment_msg *msg)
{

    sht30state=SHT30_Read_Humiture(&msg->temperature, &msg->humidity);
    DisplayTemperatureAndHumidity(msg->temperature,msg->humidity);
  
    // uapi_gpio_set_val(COOLER1,GPIO_LEVEL_HIGH);
    // uapi_gpio_set_val(COOLER2,GPIO_LEVEL_HIGH);  
    
    if(msg->temperature>SetTemp)
    {
        uapi_gpio_set_val(COOLER1,GPIO_LEVEL_HIGH);
        uapi_gpio_set_val(COOLER2,GPIO_LEVEL_HIGH);       
    }
    else
    {
        uapi_gpio_set_val(COOLER1,GPIO_LEVEL_HIGH);
        uapi_gpio_set_val(COOLER2,GPIO_LEVEL_HIGH);  
    }

}

// void oled_entry(void)
// {
//     uint32_t ret;
//     osal_task *taskid;
//     // 创建任务调度
//     osal_kthread_lock();
//     // 创建任务1
//     taskid = osal_kthread_create((osal_kthread_handler)OledTask, NULL, "OledTask", I2C_TASK_STACK_SIZE);
//     ret = osal_kthread_set_priority(taskid, I2C_TASK_PRIO);
//     if (ret != OSAL_SUCCESS) {
//         printf("create task1 failed .\n");
//     }
//     osal_kthread_unlock();
// }

// app_run(oled_entry);




void DisplayTemperatureAndHumidity(float temperature, float humidity)
{
    char buffer[32];
    
    // 显示标题
    ssd1306_SetCursor(0, 0);
    ssd1306_DrawString("Environment", Font_11x18, White);
    
    // 显示温度
    ssd1306_SetCursor(0, 20);
    ssd1306_DrawString("Temp: ", Font_7x10, White);
    
    // 格式化温度值（保留1位小数）
    sprintf(buffer, "%.1f C", temperature);
    ssd1306_SetCursor(50, 20);
    ssd1306_DrawString(buffer, Font_7x10, White);
    
    // 显示湿度
    ssd1306_SetCursor(0, 40);
    ssd1306_DrawString("Humi: ", Font_7x10, White);
    
    // 格式化湿度值（保留1位小数）
    sprintf(buffer, "%.1f %%", humidity);
    ssd1306_SetCursor(50, 40);
    ssd1306_DrawString(buffer, Font_7x10, White);
    
    // 更新屏幕
    ssd1306_UpdateScreen();
}


