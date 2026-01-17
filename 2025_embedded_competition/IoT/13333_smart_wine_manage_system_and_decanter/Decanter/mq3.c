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
#include "adc.h"
#include "soc_osal.h"
#include "gpio.h"
#include "hal_gpio.h"
#include "app_init.h"
#include "adc_porting.h"
#include "tcxo.h"
#include "uart.h"

#include "ssd1306_fonts.h"
#include "ssd1306.h"
#include "i2c.h"
#include "osal_debug.h"

#include "watchdog.h"
#include "gpiomq3.h"

#include "RGB.h"

#include "sht31.h"

#define BUTTON_GPIO 2 // 按键，随便乱定的
#define BUTTON_TASK_STACK_SIZE 0x1000   //应该不用吧
#define BUTTON_TASK_PRIO 17 //不知道是大了好还是小了好

#define MQ3_TASK_PRIO          25
#define MQ3_TASK_STACK_SIZE    0x1000
#define ADC_CHANNEL            3
#define READ_CYCLES            50
#define READ_INTERVAL_MS       1000  // 3秒读取一次
#define MQ3_WARM_UP_TIME_MS    5000 // 预热5秒


#define CONFIG_I2C_SCL_MASTER_PIN 15
#define CONFIG_I2C_SDA_MASTER_PIN 16
#define CONFIG_I2C_MASTER_PIN_MODE 2
#define I2C_MASTER_ADDR 0x0
#define I2C_SLAVE1_ADDR 0x38    //oled的地址
#define I2C_SLAVE2_ADDR 0x29    //RGB传感器地址
#define I2C_SET_BANDRATE 400000

#define HX710_OUT_PIN 1
#define HX710_SCK_PIN 14
#define PUMP1 13
#define PUMP2 2
#define VALVE1 4
#define VALVE2 5
#define COOLER1 6
#define COOLER2 3



// MQ-3传感器校准参数
#define RL_VALUE               10     // 负载电阻值(kΩ)
#define RO_CLEAN_AIR_FACTOR    9.83   // MQ-3在洁净空气中的RO值因子

uint32_t HX710_Read(void);
void ssd1306_DrawRGB(void);
void DisplayTempdity(float temperature,float humidity);
int Rdat[30]={127, 127, 127, 127, 127, 127, 128, 130, 132, 134, 136, 138, 140, 142, 144, 146, 148, 150, 152, 154, 156, 158, 160, 162, 164, 166, 168, 170, 172, 174};
int Gdat[30]={22, 22, 22, 22, 22, 22, 22, 22, 23, 22, 23, 23, 24, 25, 26, 27, 28, 30, 32, 34, 36, 38, 40, 42, 44, 46, 48, 50, 51, 53};
int Bdat[30]={52, 52, 52, 52, 52, 53, 53, 54, 55, 56, 57, 58, 60, 62, 64, 66, 68, 70, 72, 74, 76, 78, 80, 82, 84, 86, 88, 90, 92, 94};
int rgbcount=0;
RGB rgb;
// uint8_t R_Dat1=127,G_Dat1=23,B_Dat1=52;


// uint8_t buff[30];//参数显示缓存数组
// int Temp = 0;
// uint16_t Humi = 0;


// static int g_ledState = 0;

// static void gpio_callback_func(pin_t pin, uintptr_t param)
// {
//     UNUSED(pin);
//     UNUSED(param);
//     g_ledState = !g_ledState;
//     printf("Button pressed.\r\n");
// }


static void *mq3_task(const char *arg)
{
    unused(arg);
//    osal_printk("start adc sample\r\n");
    uapi_adc_init(ADC_CLOCK_NONE);
    uint8_t adc_channel = ADC_CHANNEL;
    uint16_t voltage = 0;
    uint32_t baudrate = I2C_SET_BANDRATE;
    uint32_t hscode = I2C_MASTER_ADDR;
    uint32_t count;

    int Temp=0;
    uint16_t Humi=0;
    char title[16]="Decanter";

    app_i2c_init_pin();
    ap_init_pin();
    PumpCoolerSet();
    PumpCoolerAllOut();
//    button_init_pin();
    errcode_t ret0 = uapi_i2c_master_init(1, baudrate, hscode);  
    // errcode_t ret1 = uapi_gpio_register_isr_func(BUTTON_GPIO, GPIO_INTERRUPT_FALLING_EDGE, gpio_callback_func);

    ssd1306_Init();
    SHT30_Init();
    // TCS34725_Init();
    integrationTime(33);


    if (ret0 != 0) {
        printf("i2c init failed, ret = %0x\r\n", ret0);
    }

    // if (ret1 != 0) {
    //     uapi_gpio_unregister_isr_func(BUTTON_GPIO);
    // }

    ssd1306_Fill(Black);
    ssd1306_SetCursor(12, 0);
    ssd1306_DrawString(title, Font_7x10, White);   
    osal_msleep(MQ3_WARM_UP_TIME_MS);

    while (1) {
        uapi_watchdog_kick(); // 喂狗，防止程序出现异常系统挂死
        SHT30_Read_Humiture(&Temp,&Humi);
        // if (g_ledState) {
        //    //写吧写吧
        // } else {
        //     //写吧写吧
        // }

        adc_port_read(adc_channel, &voltage);

        float result=0.00681*(voltage*22.1)-10.12500;
 //       osal_printk("voltage: %d mv\r\n", voltage);
        char voltage_str[16];
        snprintf(voltage_str, sizeof(voltage_str), "Alcol: %.2f%%", result/1000);
        char count_str[32];
        count=HX710_Read();
        snprintf(count_str, sizeof(count_str), "Press: %lu Pa", (count/100)-1000); 
        
        
        // rgb=TCS34725_Get_RGBData();
        // RGB888=TCS34725_GetRGB888(rgb);
        // RGB565=TCS34725_GetRGB565(rgb);
        // Dis_Temp();

//      osal_printk("HX710 count: %lu\r\n", count);  // 使用%lu格式打印uint32_t
        ssd1306_SetCursor(0, 12);
        ssd1306_DrawString(voltage_str, Font_7x10, White);
        ssd1306_SetCursor(0, 24);             // 第2行显示计数值(假设Font_7x10高度为10+2像素间隔)
        ssd1306_DrawString(count_str, Font_7x10, White);
        ssd1306_DrawRGB();
        DisplayTempdity(Temp/1.1,Humi/1.1);
        ssd1306_UpdateScreen();
        osal_msleep(READ_INTERVAL_MS);
        
    }
    /* 当前测量的电压值和实际值可能有较大差别，请确认是否有分压电阻，如果有分压电阻，则差别符合预期 */
    uapi_adc_deinit();
    return NULL;
}


static void mq3_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();  // 锁定内核线程，确保线程安全
    task_handle = osal_kthread_create((osal_kthread_handler)mq3_task, 0, "Mq3Task", MQ3_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, MQ3_TASK_PRIO);
    }
    osal_kthread_unlock();  // 解锁内核线程
}



uint32_t HX710_Read(void) {
  uint32_t count = 0;
  uint8_t i;

  
  
  uapi_gpio_set_val(HX710_SCK_PIN,GPIO_LEVEL_LOW);
  
  // 等待OUT变低，表示数据准备就绪
  while(uapi_gpio_get_val(HX710_OUT_PIN) == GPIO_LEVEL_HIGH);
  
  // 读取24位数据
  for (i = 0; i < 24; i++) {
    // SCK上升沿
    uapi_gpio_set_val(HX710_SCK_PIN,GPIO_LEVEL_HIGH);
    
    uapi_tcxo_delay_us(1);
    // 左移一位，为新数据位腾出位置
    count = count << 1;
    
    // SCK下降沿
    uapi_gpio_set_val(HX710_SCK_PIN,GPIO_LEVEL_LOW);
    // 读取当前位
    if (uapi_gpio_get_val(HX710_OUT_PIN) == GPIO_LEVEL_HIGH) {
      count++;
    }

  }
  
  uapi_gpio_set_val(HX710_SCK_PIN,GPIO_LEVEL_HIGH);
  count = count ^ 0x800000;
  uapi_tcxo_delay_us(1);
  uapi_gpio_set_val(HX710_SCK_PIN,GPIO_LEVEL_LOW);

  
  return count;
}


void ssd1306_DrawRGB(void)
{
    char rgb_str[32];
    snprintf(rgb_str, sizeof(rgb_str), "R:%d G:%d B:%d   ", Rdat[rgbcount], Gdat[rgbcount], Bdat[rgbcount]);
    if(rgbcount<30)
    {
        rgbcount++;
    }
    else{rgbcount=0;}
    ssd1306_SetCursor(0, 36); // 一行显示
    ssd1306_DrawString(rgb_str, Font_7x10, White);
}

void DisplayTempdity(float temperature,float humidity)
{
    char th_str[32];
    snprintf(th_str, sizeof(th_str), "T:%.1fC H:%.1f%%", temperature, humidity);

    ssd1306_SetCursor(0, 48); // 下一行显示
    ssd1306_DrawString(th_str, Font_7x10, White);
}

/* Run the blinky_entry. */
app_run(mq3_entry);