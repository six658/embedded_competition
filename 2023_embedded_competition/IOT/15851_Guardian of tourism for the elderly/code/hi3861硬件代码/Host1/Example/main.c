/*
 * Copyright (c) 2020, HiHope Community.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 *    list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its
 *    contributors may be used to endorse or promote products derived from
 *    this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <stdio.h>
#include <unistd.h>
#include <hi_types_base.h>
#include <hi_adc.h>
#include <hi_stdlib.h>
#include <math.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_pwm.h"
#include "iot_i2c.h"
#include "iot_errno.h"
#include "ssd1306.h"
#include "hi_io.h"
#include "uart2.h"
#include "nfc_test.h"
#include "configwifi.h"

// #include "mydtu.h"

#include "mymain0.h"
#include "hi_uart.h"

#include "uart_control.h"
#include "udp_demo.h"
#include "configwifi.h"

#define OLED_I2C_BAUDRATE 400 * 1000
#define S1_GPIO_PIN 5
#define S2_GPIO_PIN 5

#define APP_DEMO_ADC
#define KEY_EVENT_NONE 0
#define KEY_EVENT_S1 1
#define KEY_EVENT_S2 2
#define KEY_EVENT_S3 3
#define KEY_EVENT_S4 4

#define ADC_TEST_LENGTH 64
#define VLT_MIN 100
#define NAME "Guide"
#define gps_msg "{\"services\":[{\"service_id\":\"GPS\",\"properties\":{\"Name\":\"%s\",\"Longitude\":\"%s\",\"Latitude\":\"%s\",\"Height\":\"%s\",\"Hr\":\"%s\",\"Spo2\":\"%s\"}}]}"
#define IOT_PWM_PORT_PWM0 0
// extern unsigned char uartReadBuff[2048];
// extern int len;

char high[13];
char lat[13];
char lon[13];
char Hr[10];
char Sp[10];
char originalName[10];
char originalName1[10];
char originalSlave[10] = "Slave1";
char user1[30];
char user2[30];
extern char name1[50];
extern char name2[50];
extern char flagepee1[20];
extern char flagepee2[20];


hi_u16 g_adc_buf[ADC_TEST_LENGTH] = {0};
int key_status = KEY_EVENT_NONE;
char key_flg = 0;
// 用于按钮的定义
static int g_option_index = 0;
static int page_index = 0;
static int g_option2_index = 0;
// 定义当前选中的选项索引

void changechar()
{
    sprintf(high, "%.2f", g_height);
    sprintf(lat, "%.4f", latitude);
    sprintf(lon, "%.4f", longitude);
    sprintf(Hr, "%u", dis_hr);
    sprintf(Sp, "%u", dis_spo2);
}

void tojson(char *rule, char *p1, char *p2, char *p3, char *p4, char *p5, char *p6)
{
    char *ret = NULL;
    int len;
    len = strlen(rule);
    if (p6)
        len += strlen(p6) + strlen(p5) + strlen(p4) + strlen(p3) + strlen(p2) + strlen(p1);
    else if (p5)
        len += strlen(p5) + strlen(p4) + strlen(p3) + strlen(p2) + strlen(p1);
    else if (p4)
        len += strlen(p4) + strlen(p3) + strlen(p2) + strlen(p1);
    else if (p3)
        len += strlen(p3) + strlen(p2) + strlen(p1);
    else if (p2)
        len += strlen(p2) + strlen(p1);
    else if (p1)
        len += strlen(p1);
    ret = malloc(len);
    if (ret != NULL)
    {
        (void)snprintf_s(ret, len, len, rule, p1, p2, p3, p4, p5, p6);
        hi_uart_write(HI_UART_IDX_1, ret, strlen(ret));
        printf("%s\n", ret);
        // printf("\n");
    }
    free(ret);
}

int get_key_event(void)
{
    int tmp = key_status;
    key_status = KEY_EVENT_NONE;
    return tmp;
} // 获取当前的按键时间状态，采取同步措施

hi_void convert_to_voltage(hi_u32 data_len)
{
    hi_u32 i;
    float vlt_max = 0;
    float vlt_min = VLT_MIN;

    float vlt_val = 0;

    hi_u16 vlt;
    for (i = 0; i < data_len; i++)
    {
        vlt = g_adc_buf[i];
        float voltage = (float)vlt * 1.8 * 4 / 4096.0; /* vlt * 1.8 * 4 / 4096.0: Convert code into voltage */
        vlt_max = (voltage > vlt_max) ? voltage : vlt_max;
        vlt_min = (voltage < vlt_min) ? voltage : vlt_min;
    }
    vlt_val = (vlt_min + vlt_max) / 2.0;

    if ((vlt_val > 0.4) && (vlt_val < 0.6))
    {
        if (key_flg == 0)
        {
            key_flg = 1;
            key_status = KEY_EVENT_S1;
        }
    }
    if ((vlt_val > 0.8) && (vlt_val < 1.1))
    {
        if (key_flg == 0)
        {
            key_flg = 1;
            key_status = KEY_EVENT_S2;
        }
    }

    if ((vlt_val > 0.01) && (vlt_val < 0.3))
    {
        if (key_flg == 0)
        {
            key_flg = 1;
            key_status = KEY_EVENT_S3;
        }
    }

    if (vlt_val > 3.0)
    {
        key_flg = 0;
        key_status = KEY_EVENT_NONE;
    }
} // 对按键的状态进行判断

void app_demo_adc_test(void)
{
    hi_u32 ret, i;
    hi_u16 data; /* 10 */

    memset_s(g_adc_buf, sizeof(g_adc_buf), 0x0, sizeof(g_adc_buf));

    for (i = 0; i < ADC_TEST_LENGTH; i++)
    {
        ret = hi_adc_read((hi_adc_channel_index)HI_ADC_CHANNEL_2, &data, HI_ADC_EQU_MODEL_1, HI_ADC_CUR_BAIS_DEFAULT, 0);
        if (ret != HI_ERR_SUCCESS)
        {
            printf("ADC Read Fail\n");
            return;
        }
        g_adc_buf[i] = data;
    }
    convert_to_voltage(ADC_TEST_LENGTH);
}

void I2cGpioInit()
{
    // gpio引脚初始化，设置复用为i2c
    IoTGpioInit(HI_IO_NAME_GPIO_13);
    IoTGpioInit(HI_IO_NAME_GPIO_14);
    hi_io_set_func(HI_IO_NAME_GPIO_13, HI_IO_FUNC_GPIO_13_I2C0_SDA);
    hi_io_set_func(HI_IO_NAME_GPIO_14, HI_IO_FUNC_GPIO_14_I2C0_SCL);
    IoTI2cInit(0, OLED_I2C_BAUDRATE);
    printf("I2C init ....\n");

    // ssd1306屏幕初始化
    ssd1306_Init();
    printf("ssd1306 init ....\n");
    usleep(20 * 1000);

    //pwm蜂鸣器初始化
    IoTGpioInit(HI_IO_NAME_GPIO_9);
    hi_io_set_func(HI_IO_NAME_GPIO_9,HI_IO_FUNC_GPIO_9_PWM0_OUT);
    IoTGpioSetDir(HI_IO_NAME_GPIO_9, IOT_GPIO_DIR_OUT);
    IoTPwmInit(IOT_PWM_PORT_PWM0);
    usleep(20 * 1000);
}
void ButtonInit()
{
    // 按钮初始化
    IoTGpioInit(HI_IO_NAME_GPIO_5);
    hi_io_set_func(HI_IO_NAME_GPIO_5, HI_IO_FUNC_GPIO_5_GPIO);
    hi_gpio_set_dir(HI_IO_NAME_GPIO_5, IOT_GPIO_DIR_IN);

    printf("button init ....\n");
}

void moveDecimalPoint(char* str) {
    int len = strlen(str);
    
    // 找到小数点的位置
    int dotIndex = -1;
    for (int i = 0; i < len; i++) {
        if (str[i] == '.') {
            dotIndex = i;
            break;
        }
    }

    // 如果找到小数点，并且小数点位置大于等于2，则进行移动
    if (dotIndex != -1 && dotIndex >= 2) {
        // 将小数点及小数点前面的字符向前移动两位
        for (int i = dotIndex - 1; i >= 2; i--) {
            str[i] = str[i - 2];
        }

        // 前两个位置设置为 '0'
        str[0] = '0';
        str[1] = '0';
        
        // 移动后的小数点位置
        dotIndex -= 2;
        
        // 如果小数点后面的字符被移动到了数组开头，需要更新小数点位置
        if (dotIndex < 0) {
            dotIndex = 0;
        }
        
        // 更新小数点位置
        str[dotIndex] = '.';
    }
}
void move_option_box()
{
    switch (g_option_index)
    {
    case 0:
        ssd1306_DrawRectangle(0, 15, 55, 30, Black);
        g_option_index = 1;
        ssd1306_DrawRectangle(0, 30, 55, 45, White);
        ssd1306_UpdateScreen();
        break;
    case 1:
        ssd1306_DrawRectangle(0, 30, 55, 45, Black);
        g_option_index = 2;
        ssd1306_DrawRectangle(0, 45, 55, 60, White);
        ssd1306_UpdateScreen();
        break;
    case 2:
        ssd1306_DrawRectangle(0, 45, 55, 60, Black);
        g_option_index = 3;
        ssd1306_DrawRectangle(60, 15, 115, 30, White);
        ssd1306_UpdateScreen();
        break;
    case 3:
        ssd1306_DrawRectangle(60, 15, 115, 30, Black);
        g_option_index = 4;
        ssd1306_DrawRectangle(60, 30, 115, 45, White);
        ssd1306_UpdateScreen();
        break;
    case 4:
        ssd1306_DrawRectangle(60, 30, 115, 45, Black);
        g_option_index = 0;
        ssd1306_DrawRectangle(0, 15, 55, 30, White);
        ssd1306_UpdateScreen();
    default:
        break;
    }
}
void move_option_box2()
{
    switch (g_option2_index)
    {
    case 0:
        ssd1306_DrawRectangle(0, 15, 45, 30, Black);
        g_option2_index = 1;
        ssd1306_DrawRectangle(0, 35, 45, 50, White);
        ssd1306_UpdateScreen();
        break;
    case 1:
        ssd1306_DrawRectangle(0, 35, 45, 50, Black);
        g_option2_index = 0;
        ssd1306_DrawRectangle(0, 15, 45, 30, White);
        ssd1306_UpdateScreen();
        break;
    default:
        break;
    }
}


void user_information()
{
    ssd1306_Fill(Black);
    ssd1306_SetCursor(5, 0);
    ssd1306_DrawString("User Information:", Font_7x10, White);

    if (strcmp(slave, originalSlave) == 0)
    {
        if (strcmp(name, originalName) != 0)
        {
            // 当收到slave1且name不一样时更新user1的信息
            strcpy(user1, slave);
            strcat(user1, ":");
            strcat(user1, name);
            strcpy(originalName, name); // 更新originalName
        }

        // 显示user1的信息
        ssd1306_SetCursor(5, 20);
        ssd1306_DrawString(user1, Font_6x8, White);
        ssd1306_DrawRectangle(0, 15, 45, 30, White);

        // 显示user2的信息
        ssd1306_SetCursor(5, 40);
        ssd1306_DrawString(user2, Font_6x8, White);
    }
    else
    {
        if (strcmp(name, originalName1) != 0)
        {
            // 当收到slave2且name不一样时更新user2的信息
            strcpy(user2, slave);
            strcat(user2, ":");
            strcat(user2, name);
            strcpy(originalName1, name); // 更新originalName
        }

        // 显示之前保存的slave1的信息
        printf("%s\n", user1);
        if (strlen(user1) > 0)
        {
            ssd1306_SetCursor(5, 20);
            ssd1306_DrawString(user1, Font_6x8, White);
            ssd1306_DrawRectangle(0, 15, 45, 30, White);
        }

        // 显示user2的信息
        ssd1306_SetCursor(5, 40);
        ssd1306_DrawString(user2, Font_6x8, White);
    }

    if (strlen(user1) == 0 && strlen(user2) == 0)
    {
        ssd1306_SetCursor(5, 20);
        ssd1306_DrawString("No user information.", Font_6x8, White);
    }

    ssd1306_UpdateScreen();
    page_index = 1;
}

void warning_information()
{
    ssd1306_Fill(Black);
    ssd1306_SetCursor(5, 0);
    ssd1306_DrawString("WarnInformation:", Font_7x10, White);
    
    // ssd1306_SetCursor(5,12);
    // ssd1306_DrawString("lvfuyuan",Font_6x8, White);
    // ssd1306_SetCursor(5,22);
    // ssd1306_DrawString("Distance to far.", Font_6x8, White);

    // 对 saved_ispee1 进行判断并显示相应的文本
    if (strcmp(flagepee1, "1") == 0)
    {
        ssd1306_SetCursor(5,12);
        ssd1306_DrawString(name1,Font_6x8, White);
        ssd1306_SetCursor(5,22);
        ssd1306_DrawString("Fell down.", Font_6x8, White);
    }
    else if (strcmp(flagepee1, "2") == 0)
    {
        ssd1306_SetCursor(5,12);
        ssd1306_DrawString(name1,Font_6x8, White);
        ssd1306_SetCursor(5,22);
        ssd1306_DrawString("Automatic alarm.", Font_6x8, White);
    }
    else if (strcmp(flagepee1, "3") == 0)
    {
        ssd1306_SetCursor(5,12);
        ssd1306_DrawString(name1,Font_6x8, White); 
        ssd1306_SetCursor(5,22);  
        ssd1306_DrawString("Heart rate abnormal.", Font_6x8, White);
    }
    
    // 对 saved_ispee2 进行判断并显示相应的文本
    if (strcmp(flagepee2, "1") == 0)
    {
        ssd1306_SetCursor(5, 32);
        ssd1306_DrawString(name2,Font_6x8, White);
        ssd1306_SetCursor(5,42);
        ssd1306_DrawString("Fell down.", Font_6x8, White);
    }
    else if (strcmp(flagepee2, "2") == 0)
    {
        ssd1306_SetCursor(5, 32);
        ssd1306_DrawString(name2,Font_6x8, White);
        ssd1306_SetCursor(5,42);
        ssd1306_DrawString("Automatic alarm.", Font_6x8, White);
    }
    else if (strcmp(flagepee2, "3") == 0)
    {
        ssd1306_SetCursor(5, 32);
        ssd1306_DrawString(name2,Font_6x8, White);
        ssd1306_SetCursor(5,42);
        ssd1306_DrawString("Heart rate abnormal.", Font_6x8, White);
    }
    
    // 当两个条件都不满足时打印 "no warning"
    if (strcmp(flagepee1, "1") != 0 && strcmp(flagepee1, "2") != 0 && strcmp(flagepee1, "3") != 0 &&
        strcmp(flagepee2, "1") != 0 && strcmp(flagepee2, "2") != 0 && strcmp(flagepee2, "3") != 0)
    {
        ssd1306_SetCursor(5,12);
        ssd1306_DrawString("No warning", Font_7x10, White);
    }
    ssd1306_UpdateScreen();
    page_index = 1;
}

void select_box()
{
    switch (g_option_index)
    {
    case 0:
    {
        // float H = g_height;
        char buffer[20];
        sprintf(buffer, "Altitude: %.2f M", g_height);

        ssd1306_Fill(Black);
        ssd1306_SetCursor(5, 0);
        ssd1306_DrawString(buffer, Font_7x10, White);

        ssd1306_UpdateScreen();
        page_index = 0;
        break;
    }
    case 1:
    {   
        latitude = 0.01*latitude;
        longitude = 0.01*longitude;
        // latitude = 23.025760;
        // longitude = 114.249098;
        char buffer1[20];
        char buffer2[20];
        sprintf(buffer1, "Lat:%.4f", latitude);
        sprintf(buffer2, "Lon:%.4f", longitude);
        ssd1306_Fill(Black);

        ssd1306_SetCursor(5, 0);
        ssd1306_DrawString(buffer1, Font_7x10, White);

        ssd1306_SetCursor(5, 12);
        ssd1306_DrawString(buffer2, Font_7x10, White);

        ssd1306_UpdateScreen();

        page_index = 0;
        break;
    }
    case 2:
    {
        char buffer1[20];
        char buffer2[20];
        sprintf(buffer1, "Hr:%u times", dis_hr);
        sprintf(buffer2, "Spo2:%u%%", dis_spo2);
        ssd1306_Fill(Black);

        ssd1306_SetCursor(0, 0);
        ssd1306_DrawString(buffer1, Font_7x10, White);

        ssd1306_SetCursor(0, 12);
        ssd1306_DrawString(buffer2, Font_7x10, White);

        ssd1306_UpdateScreen();
        page_index = 0;
        break;
    }
    case 3:

        user_information();
        break;

    case 4:
        warning_information();
        break;
    default:
        break;
    }
}
void select_box2()
{
    switch ((g_option2_index))
    {
    case 0:
    {
        ssd1306_Fill(Black);
        ssd1306_SetCursor(5, 0);
        char buffer1[20];
        char buffer2[20];
        char buffer3[20];
        char buffer4[20];
        char buffer5[20];
        moveDecimalPoint(lat1);
        moveDecimalPoint(lon1);

        strcpy(buffer1, "Altitude:");
        strcat(buffer1, high1);
        strcat(buffer1, "M");
        ssd1306_DrawString(buffer1, Font_6x8, White);

        strcpy(buffer2, "Lat:");
        strcat(buffer2,  lat1);
        ssd1306_SetCursor(5, 10);
        ssd1306_DrawString(buffer2, Font_6x8, White);

        strcpy(buffer3, "Lon:");
        strcat(buffer3, lon1);
        ssd1306_SetCursor(5, 20);
        ssd1306_DrawString(buffer3, Font_6x8, White);

        strcpy(buffer4,"Hr:");
        strcat(buffer4,Hr1);
        ssd1306_SetCursor(5, 30);
        ssd1306_DrawString(buffer4, Font_6x8, White);

        strcpy(buffer5,"Spo2:");
        strcat(buffer5,Sp1);
        ssd1306_SetCursor(5,40);
        ssd1306_DrawString(buffer5, Font_6x8, White);

        ssd1306_UpdateScreen();
        page_index = 2;
        break;
    }
    case 1:
    {
        ssd1306_Fill(Black);
        ssd1306_SetCursor(5, 0);
        char buffer1[20];
        char buffer2[20];
        char buffer3[20];
        char buffer4[20];
        char buffer5[20];

        moveDecimalPoint(buffer2);
        moveDecimalPoint(buffer3);

        strcpy(buffer1, "Altitude:");
        strcat(buffer1, high2);
        strcat(buffer1, "M");
        ssd1306_DrawString(buffer1, Font_6x8, White);

        strcpy(buffer2, "Lat:");
        strcat(buffer2, lat2);
        ssd1306_SetCursor(5, 10);
        ssd1306_DrawString(buffer2, Font_6x8, White);

        strcpy(buffer3, "Lon:");
        strcat(buffer3, lon2);
        ssd1306_SetCursor(5, 20);
        ssd1306_DrawString(buffer2, Font_6x8, White);

        strcpy(buffer4,"Hr:");
        strcat(buffer4,Hr2);
        ssd1306_SetCursor(5, 30);
        ssd1306_DrawString(buffer4, Font_6x8, White);

        strcpy(buffer5,"Spo2:");
        strcat(buffer5,Sp2);
        ssd1306_SetCursor(5, 40);
        ssd1306_DrawString(buffer5, Font_6x8, White);

        ssd1306_UpdateScreen();
        page_index = 2;
        break;
    }
    default:
        break;
    }
}

void backpage()
{
    switch (page_index)
    {
    case 0:
        break;
    case 1:
        ssd1306show();
        g_option_index = 0;
        page_index = 0;
        break;
    case 2:
        user_information();
        g_option2_index = 0;
        page_index = 1;
    case 3:
        ssd1306show();
        g_option_index = 0;
        page_index = 0;
    default:
        break;
    }
}

void ssd1306show()
{
    // ssd1306_Init();
    // printf("ssd1306 init ....\n");
    ssd1306_Fill(Black);
    ssd1306_DrawRectangle(0, 15, 55, 30, White);
    ssd1306_UpdateScreen();

    ssd1306_SetCursor(5, 0);
    ssd1306_DrawString("Select an option:", Font_7x10, White);

    // 绘制选项
    ssd1306_SetCursor(5, 20);
    ssd1306_DrawString("Altitude", Font_6x8, White);

    ssd1306_SetCursor(5, 35);
    ssd1306_DrawString("Location", Font_6x8, White);

    ssd1306_SetCursor(5, 50);
    ssd1306_DrawString("Heartate", Font_6x8, White);

    ssd1306_SetCursor(65, 20);
    ssd1306_DrawString("Customer", Font_6x8, White);

    ssd1306_SetCursor(65,35);
    ssd1306_DrawString("Warning", Font_6x8, White);

    ssd1306_UpdateScreen();
    sleep(1);
}

void Ssd1306TestTask(void *arg)
{
    (void)arg;
    I2cGpioInit();
    ssd1306show();
    // WatchDogDisable();
    while (1)
    {
        changechar();
        printf("lon:%s lat:%s height:%s Hr:%s Spo2:%s\n", lon, lat, high, Hr, Sp);
        tojson(gps_msg, NAME, lon, lat, high, Hr, Sp);
        printf("\n");
        usleep(10000000);
    }
}

void button_task_entry(void *arg)
{
    (void)arg;
    ButtonInit();
    while (1)
    {
        osDelay(10); // 延时一段时间
        app_demo_adc_test();
        switch (get_key_event())
        {
        case KEY_EVENT_NONE:
        {
        }
        break;
        case KEY_EVENT_S1:
        {
            // osDelay(50);
            if (page_index == 0)
            {
                move_option_box(g_option_index);
            }
            else if (page_index == 1)
            {
                move_option_box2(g_option2_index);
            }
        }
        break;
        case KEY_EVENT_S2:
        {

            // osDelay(50);
            if (page_index == 0)
            {
                select_box();
            }
            else if (page_index == 1)
            {
                select_box2();
            }
        }
        break;
        case KEY_EVENT_S3:
        {
            // osDelay(50);
            backpage();
        }
        break;
        }
        ssd1306_UpdateScreen();
    }
}

void Ssd1306TestDemo(void)
{
   osThreadAttr_t attr1 = {"NfcTask", 0, NULL, 0, NULL, 1024 * 10, 30, 0, 0}; // nfc传感器线程
    osThreadId_t taskId = osThreadNew((osThreadFunc_t)NfcTask, NULL, &attr1);
    if (taskId == NULL)
    {
        printf("创建NFC线程失败！！ %s!\n", attr1.name);
    } 

    osThreadAttr_t attr2; // 按钮进程

    attr2.name = "button_task";
    attr2.attr_bits = 0U;
    attr2.cb_mem = NULL;
    attr2.cb_size = 0U;
    attr2.stack_mem = NULL;
    attr2.stack_size = 1024 * 5;
    attr2.priority = osPriorityNormal;

    if (osThreadNew(button_task_entry, NULL, &attr2) == NULL)
    {
        printf("创建按钮线程失败！！\n");
    }
    IoTGpioRegisterIsrFunc(S1_GPIO_PIN, IOT_INT_TYPE_EDGE, 0, NULL, button_task_entry);
    IoTGpioRegisterIsrFunc(S2_GPIO_PIN, IOT_INT_TYPE_EDGE, 0, NULL, button_task_entry);

    osThreadAttr_t attr3; // 海拔传感器进程

    attr3.name = "UartDemo_Task";
    attr3.attr_bits = 0U;
    attr3.cb_mem = NULL;
    attr3.cb_size = 0U;
    attr3.stack_mem = NULL;
    attr3.stack_size = 10240;          // 堆栈大小
    attr3.priority = osPriorityNormal; // 优先级

    if (osThreadNew((osThreadFunc_t)UartDemo_Task, NULL, &attr3) == NULL)
    {
        // printf("[UartDemo] Falied to create UartDemo_Task!\n");
        printf("创建海拔传感器线程失败！！");
    }

    
    osThreadAttr_t attr4; // 屏幕显示进程

    attr4.name = "Ssd1306Task";
    attr4.attr_bits = 0U;
    attr4.cb_mem = NULL;
    attr4.cb_size = 0U;
    attr4.stack_mem = NULL;
    attr4.stack_size = 10240;
    attr4.priority = osPriorityNormal;

    if (osThreadNew(Ssd1306TestTask, NULL, &attr4) == NULL)
    {
        printf("创建屏幕线程失败！！\n");
    }

    osThreadAttr_t attr5;

    attr5.name = "wifi_config_thread";
    attr5.attr_bits = 0U;
    attr5.cb_mem = NULL;
    attr5.cb_size = 0U;
    attr5.stack_mem = NULL;
    attr5.stack_size = 4096;
    attr5.priority = 36;

    if (osThreadNew((osThreadFunc_t)wifi_config_thread, NULL, &attr5) == NULL)
    {
        printf("创建WiFi线程失败!!\n");
    }

    osThreadAttr_t attr6; // gps线程
    // IoTWatchDogDisable();

    attr6.name = "GPSTask";
    attr6.attr_bits = 0U;
    attr6.cb_mem = NULL;
    attr6.cb_size = 0U;
    attr6.stack_mem = NULL;
    attr6.stack_size = 5 * 1024; // 任务栈大小*1024 stack size 5*1024
    attr6.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)GPSTask, NULL, &attr6) == NULL)
    {
        printf("创建GPS线程失败！！\n");
    }

    osThreadAttr_t attr7;

    attr7.name = "heartrateTask";
    attr7.attr_bits = 0U;
    attr7.cb_mem = NULL;
    attr7.cb_size = 0U;
    attr7.stack_mem = NULL;
    attr7.stack_size = 4096;
    attr7.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)heartrateTask, NULL, &attr7) == NULL)
    {
        printf("创建Heart线程失败！！\n");
    }
    printf("\r\n[HeartrateDemo] Succ to create heartrateTask!\n");

    // osThreadAttr_t attr8;

    // attr8.name = "DTUServerTask";
    // attr8.attr_bits = 0U;
    // attr8.cb_mem = NULL;
    // attr8.cb_size = 0U;
    // attr8.stack_mem = NULL;
    // attr8.stack_size = 10240;
    // attr8.priority = osPriorityNormal;

    // if (osThreadNew((osThreadFunc_t)mytodtu, NULL, &attr8) == NULL)
    // {
    //     printf("创建DTU线程失败！！\n");
    // }

    osThreadAttr_t attr9;

    attr9.name = "UDPServerTask";
    attr9.attr_bits = 0U;
    attr9.cb_mem = NULL;
    attr9.cb_size = 0U;
    attr9.stack_mem = NULL;
    attr9.stack_size = 10240;
    attr9.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)UDPServerTask, NULL, &attr9) == NULL)
    {
        printf("创建UDP线程失败！！\n");
    }
}

APP_FEATURE_INIT(Ssd1306TestDemo);