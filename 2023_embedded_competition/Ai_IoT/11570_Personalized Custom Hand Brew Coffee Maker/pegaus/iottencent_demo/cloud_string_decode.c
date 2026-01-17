#include <stdio.h>
#include <unistd.h>
#include <string.h>

#include "iot_gpio_ex.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_uart.h"
#include "hi_uart.h"
#include "iot_watchdog.h"
#include "iot_errno.h"
#include "cloud_string_decode.h"

#define DECODE_SLEEP 100000

extern uint8_t decode_flag=0;
extern char OLED_show_raw1[50];
make_coffee_struct decode_buffer;
extern uint8_t UART2_Tx_flag;

static void DecodeTask(void)
{
    while (1) {
        if(decode_flag == 1)
        {
            if(OLED_show_raw1[0]=='m')
            {
                switch (OLED_show_raw1[1])
                {
                case '1':
                    decode_buffer.mode = 1;
                    decode_buffer.temp_1 = (OLED_show_raw1[3]-'0')*10+(OLED_show_raw1[4]-'0');
                    decode_buffer.water_1 = (OLED_show_raw1[6]-'0')*100+(OLED_show_raw1[7]-'0')*10+(OLED_show_raw1[8]-'0');
                    decode_buffer.powder = (OLED_show_raw1[10]-'0')*10+(OLED_show_raw1[11]-'0');
                    decode_buffer.speed = (OLED_show_raw1[13]-'0')+(OLED_show_raw1[14]-'0')/10.0f;
                    UART2_Tx_flag = 1;
                    printf("mode:%d temp:%d water:%d powder:%d speed:%f",decode_buffer.mode,decode_buffer.temp_1
                    ,decode_buffer.water_1,decode_buffer.powder,decode_buffer.speed);
                    break;
                case '2':
                    decode_buffer.mode = 2;
                    decode_buffer.temp_1 =  (OLED_show_raw1[3]-'0')*10+(OLED_show_raw1[4]-'0');
                    decode_buffer.water_1 = (OLED_show_raw1[6]-'0')*100+(OLED_show_raw1[7]-'0')*10+(OLED_show_raw1[8]-'0');
                    decode_buffer.powder = (OLED_show_raw1[10]-'0')*10+(OLED_show_raw1[11]-'0');
                    decode_buffer.speed = (OLED_show_raw1[13]-'0')+(OLED_show_raw1[14]-'0')/10.0f;
                    UART2_Tx_flag = 1;
                    printf("mode:%d temp:%d water:%d powder:%d speed:%f",decode_buffer.mode,decode_buffer.temp_1
                    ,decode_buffer.water_1,decode_buffer.powder,decode_buffer.speed);
                    break;
                case '3':
                    decode_buffer.mode = 3;
                    decode_buffer.temp_1 = (OLED_show_raw1[3]-'0')*10+(OLED_show_raw1[4]-'0');
                    decode_buffer.water_1 = (OLED_show_raw1[6]-'0')*10+(OLED_show_raw1[7]-'0');
                    decode_buffer.temp_2 = (OLED_show_raw1[9]-'0')*10+(OLED_show_raw1[10]-'0');
                    decode_buffer.water_2 = (OLED_show_raw1[12]-'0')*10+(OLED_show_raw1[13]-'0');
                    decode_buffer.temp_3 = (OLED_show_raw1[15]-'0')*10+(OLED_show_raw1[16]-'0');
                    decode_buffer.water_3 = (OLED_show_raw1[18]-'0')*10+(OLED_show_raw1[19]-'0');
                    decode_buffer.powder = (OLED_show_raw1[21]-'0')*10+(OLED_show_raw1[22]-'0');
                    decode_buffer.speed = (OLED_show_raw1[24]-'0')+(OLED_show_raw1[25]-'0')/10.0f;
                    printf("mode:%d temp_1:%d water_1:%d temp_2:%d water_2:%d temp_3:%d water_3:%d powder:%d speed:%f",decode_buffer.mode,decode_buffer.temp_1
                    ,decode_buffer.water_1,decode_buffer.temp_2,decode_buffer.water_2,decode_buffer.temp_3,decode_buffer.water_3,decode_buffer.powder,decode_buffer.speed);
                    UART2_Tx_flag = 1;
                    break;
                case '4':
                    decode_buffer.mode = 4;
                    decode_buffer.split = (OLED_show_raw1[3]-'0');
                    decode_buffer.temp_1 = (OLED_show_raw1[3+2]-'0')*10+(OLED_show_raw1[4+2]-'0');
                    decode_buffer.water_1 = (OLED_show_raw1[6+2]-'0')*100+(OLED_show_raw1[7+2]-'0')*10+(OLED_show_raw1[8+2]-'0');
                    decode_buffer.powder = (OLED_show_raw1[10+2]-'0')*10+(OLED_show_raw1[11+2]-'0');
                    decode_buffer.speed = (OLED_show_raw1[13+2]-'0')+(OLED_show_raw1[14+2]-'0')/10.0f;
                    UART2_Tx_flag = 1;
                    printf("mode:%d split:%d temp:%d water:%d powder:%d speed:%f",decode_buffer.mode,decode_buffer.split,decode_buffer.temp_1
                    ,decode_buffer.water_1,decode_buffer.powder,decode_buffer.speed);
                    break;
                default:
                    break;
                }
            }
            decode_flag = 0;
        }
        usleep(DECODE_SLEEP);
    }
}

void DecodeExampleEntry(void)
{
    osThreadAttr_t attr;
    IoTWatchDogDisable();

    attr.name = "DecodeTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 5 * 1024; // 任务栈大�?*1024 stack size 5*1024
    attr.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)DecodeTask, NULL, &attr) == NULL) {
        printf("[UartTask] Failed to create DecodeTask!\n");
    }
}

APP_FEATURE_INIT(DecodeExampleEntry);