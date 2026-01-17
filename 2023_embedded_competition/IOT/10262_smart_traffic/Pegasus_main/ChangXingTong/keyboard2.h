#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>

#include "iot_uart.h"
#include "hi_uart.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_gpio_ex.h"
#include "ohos_init.h"
#include "hi_gpio.h"
#include "hi_io.h"
#include "stdlib.h"
#include "string.h"
#include "ssd1306.h"
#include "ssd1306_tests.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"

#include "net_demo.h"
#include "net_params.h"
#include "wifi_connecter.h"

#include "wifi_hotspot.h"
#include "lwip/netifapi.h"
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

#include "wifi_device.h"
#include "lwip/api_shell.h"

#define LED_GPIO 9
#define STACK_SIZE (102400)
#define DELAY_TICKS_50 (50)

#define LED_TASK_GPIO 9
#define IOT_GPIO_KEY 5
#define DELAY_TICKS_30 (30)
#define LED_TASK_STACK_SIZE 10240 * 5
#define LED_TASK_PRIO (25)
#define GPIO_HIGH (1)
#define GPIO_LOW (0)

#define OLED_I2C_BAUDRATE (400 * 1000)
#define STACK_SIZE (10240)
#define DELAY_1S (1)
#define DELAY_2S (2)
#define DELAY_25MS (25)
#define NUMBER_2 (2)
#define NUMBER_100 (100)
#define MAX_COUNT (20)

int font_black[] = {
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
};
int no1, no2, no3, no4, no5, no6, no7, no8;
int auto_label=0;
char button = '@';
int trfdirnum = 0;
int crsrdirnum = 0;
int funcword = 0;
int redperiod = 0;
int greenperiod = 0;
int naviswitch = 0;
int navicnt = 0;
int road1_label=0;
int road2_label=0;
int road3_label=0;
int road4_label=0;
int road5_label=0;
int road6_label=0;
int road7_label=0;
int road8_label=0;
char chfuncword[256] = "";
char changelights[256] = "10,07,10,07,10,07,10,07,"; // 加个黄灯周期吧
char initlights[256] = "10,07,10,07,10,07,10,07,";
char speclight1[256] ="20,17,20,17,20,17,20,17,20,17,";
char speclight2[256] ="7,4,7,4,7,4,7,4,";
char chredperiod[256] = "";
char chgreenperiod[256] = "";
char chcrsrdirnum[256] = "";
int traffic_1 = -1;
int traffic_2 = -1;
int traffic_3 = -1;
int traffic_4 = -1;
int traffic_5 = -1;
int nav_label = 0;

int sockfd = 0;
int sockfd_udp;
struct sockaddr_in clientAddr = {0};
socklen_t clientAddrLen = sizeof(clientAddr);
struct sockaddr_in clientAddr2 = {0};
socklen_t clientAddrLen2 = sizeof(clientAddr2);
struct sockaddr_in clientAddr3 = {0};
socklen_t clientAddrLen3 = sizeof(clientAddr3);
struct sockaddr_in clientAddr4 = {0};
socklen_t clientAddrLen4 = sizeof(clientAddr4);
struct sockaddr_in clientAddr5 = {0};
socklen_t clientAddrLen5 = sizeof(clientAddr5);
struct sockaddr_in clientAddr_udp = {0};
socklen_t clientAddrLen_udp = sizeof(clientAddr_udp);

struct sockaddr_in serverAddr = {0};


void initoledi2c()
{
    IoTGpioInit(HI_IO_NAME_GPIO_13);
    IoTGpioInit(HI_IO_NAME_GPIO_14);

    hi_io_set_func(HI_IO_NAME_GPIO_13, HI_IO_FUNC_GPIO_13_I2C0_SDA);
    hi_io_set_func(HI_IO_NAME_GPIO_14, HI_IO_FUNC_GPIO_14_I2C0_SCL);

    IoTI2cInit(0, OLED_I2C_BAUDRATE);

    // WatchDogDisable();

    // usleep(20 * 1000);
    usleep(NUMBER_2 * NUMBER_100 * NUMBER_100);
    ssd1306_Init();
    ssd1306_Fill(Black);
    ssd1306_UpdateScreen(); // 更新后才能看到前面改动的画面
    /*
    ssd1306_SetCursor(0, 0);
    ssd1306_DrawString("Hello CXT!", Font_7x10, White);
    uint32_t start = HAL_GetTick();
    ssd1306_UpdateScreen(); // 更新后才能看到前面改动的画面
    uint32_t end = HAL_GetTick();
    printf("ssd1306_UpdateScreen time cost: %u ms.\r\n", end - start);
    sleep(1);
    */
}

void gpioinit()
{
    IoTGpioInit(9);
    IoTGpioInit(11);
    IoTGpioInit(12);
    IoTGpioInit(5);
    IoTGpioInit(6);
    IoTGpioInit(8);
    IoTGpioInit(7);
    IoTGpioInit(2);

    IoTGpioSetDir(9, IOT_GPIO_DIR_IN);
    IoTGpioSetDir(11, IOT_GPIO_DIR_IN);
    IoTGpioSetDir(12, IOT_GPIO_DIR_IN);
    IoTGpioSetDir(5, IOT_GPIO_DIR_IN);

    hi_io_set_pull(9, GPIO_HIGH);
    hi_io_set_pull(11, GPIO_HIGH);
    hi_io_set_pull(12, GPIO_HIGH);
    hi_io_set_pull(5, GPIO_HIGH);

    IoTGpioSetDir(6, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(8, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(7, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(2, IOT_GPIO_DIR_OUT);
    IoTGpioSetOutputVal(6, 0);
    IoTGpioSetOutputVal(8, 0);
    IoTGpioSetOutputVal(7, 0);
    IoTGpioSetOutputVal(2, 0);

    Uart1GpioInit();
    Uart1Config();
}

char get_char(int column, int row)
{
    char info = 'n';
    if (column == 1)
    {
        if (row == 1)
        {
            info = '1';
        }
        else if (row == 2)
        {
            info = '4';
        }
        else if (row == 3)
        {
            info = '7';
        }
        else if (row == 4)
        {
            info = '*';
        }
    }
    else if (column == 2)
    {
        if (row == 1)
        {
            info = '2';
        }
        else if (row == 2)
        {
            info = '5';
        }
        else if (row == 3)
        {
            info = '8';
        }
        else if (row == 4)
        {
            info = '0';
        }
    }
    else if (column == 3)
    {
        if (row == 1)
        {
            info = '3';
        }
        else if (row == 2)
        {
            info = '6';
        }
        else if (row == 3)
        {
            info = '9';
        }

        else if (row == 4)
        {
            info = '#';
        }
    }
    else if (column == 4)
    {
        if (row == 1)
        {
            info = 'A';
        }
        else if (row == 2)
        {
            info = 'B';
        }

        else if (row == 3)
        {
            info = 'C';
        }
        else if (row == 4)
        {
            info = 'D';
        }
    }
    return info;
}

int get_row(int column_fun)
{
    int label = 0;
    int row = 0;
    int value_in1 = 1;
    int value_in2 = 1;
    int value_in3 = 1;
    int value_in4 = 1;
    int value_out1 = 1;
    int value_out2 = 1;
    int value_out3 = 1;
    int value_out4 = 1;

    if (column_fun == 1)
    {
        if (label == 0)
        {
            IoTGpioSetOutputVal(6, 1);
            IoTGpioGetInputVal(9, &value_in1);
            if (value_in1 == 1)
            {
                label = 1;
                row = 1;
            }
        }
        if (label == 0)
        {
            IoTGpioSetOutputVal(8, 1);
            IoTGpioGetInputVal(9, &value_in1);
            if (value_in1 == 1)
            {
                label = 1;
                row = 2;
            }
        }
        if (label == 0)
        {
            IoTGpioSetOutputVal(7, 1);
            IoTGpioGetInputVal(9, &value_in1);
            if (value_in1 == 1)
            {
                label = 1;
                row = 3;
            }
        }
        if (label == 0)
        {
            IoTGpioSetOutputVal(2, 1);
            IoTGpioGetInputVal(9, &value_in1);
            if (value_in1 == 1)
            {
                label = 1;
                row = 4;
            }
        }
    }
    else if (column_fun == 2)
    {
        if (label == 0)
        {
            IoTGpioSetOutputVal(6, 1);
            IoTGpioGetInputVal(11, &value_in2);
            if (value_in2 == 1)
            {
                label = 1;
                row = 1;
            }
        }
        if (label == 0)
        {
            IoTGpioSetOutputVal(8, 1);
            IoTGpioGetInputVal(11, &value_in2);
            if (value_in2 == 1)
            {
                label = 1;
                row = 2;
            }
        }
        if (label == 0)
        {
            IoTGpioSetOutputVal(7, 1);
            IoTGpioGetInputVal(11, &value_in2);
            if (value_in2 == 1)
            {
                label = 1;
                row = 3;
            }
        }
        if (label == 0)
        {
            IoTGpioSetOutputVal(2, 1);
            IoTGpioGetInputVal(11, &value_in2);
            if (value_in2 == 1)
            {
                label = 1;
                row = 4;
            }
        }
    }
    else if (column_fun == 3)
    {
        if (label == 0)
        {
            IoTGpioSetOutputVal(6, 1);
            IoTGpioGetInputVal(12, &value_in3);
            if (value_in3 == 1)
            {
                label = 1;
                row = 1;
            }
        }
        if (label == 0)
        {
            IoTGpioSetOutputVal(8, 1);
            IoTGpioGetInputVal(12, &value_in3);
            if (value_in3 == 1)
            {
                label = 1;
                row = 2;
            }
        }
        if (label == 0)
        {
            IoTGpioSetOutputVal(7, 1);
            IoTGpioGetInputVal(12, &value_in3);
            if (value_in3 == 1)
            {
                label = 1;
                row = 3;
            }
        }
        if (label == 0)
        {
            IoTGpioSetOutputVal(2, 1);
            IoTGpioGetInputVal(12, &value_in3);
            if (value_in3 == 1)
            {
                label = 1;
                row = 4;
            }
        }
    }
    else if (column_fun == 4)
    {
        if (label == 0)
        {
            IoTGpioSetOutputVal(6, 1);
            IoTGpioGetInputVal(5, &value_in4);
            if (value_in4 == 1)
            {
                label = 1;
                row = 1;
            }
        }
        if (label == 0)
        {
            IoTGpioSetOutputVal(8, 1);
            IoTGpioGetInputVal(5, &value_in4);
            if (value_in4 == 1)
            {
                label = 1;
                row = 2;
            }
        }
        if (label == 0)
        {
            IoTGpioSetOutputVal(7, 1);
            IoTGpioGetInputVal(5, &value_in4);
            if (value_in4 == 1)
            {
                label = 1;
                row = 3;
            }
        }
        if (label == 0)
        {
            IoTGpioSetOutputVal(2, 1);
            IoTGpioGetInputVal(5, &value_in4);
            if (value_in4 == 1)
            {
                label = 1;
                row = 4;
            }
        }
    }
    return row;
}

int get_column()
{
    int column = 0;
    int value_in1 = 1;
    int value_in2 = 1;
    int value_in3 = 1;
    int value_in4 = 1;
    int value_out1 = 1;
    int value_out2 = 1;
    int value_out3 = 1;
    int value_out4 = 1;
    IoTGpioSetOutputVal(6, 0);
    IoTGpioSetOutputVal(8, 0);
    IoTGpioSetOutputVal(7, 0);
    IoTGpioSetOutputVal(2, 0);
    IoTGpioGetOutputVal(6, &value_out1);
    IoTGpioGetOutputVal(8, &value_out2);
    IoTGpioGetOutputVal(7, &value_out3);
    IoTGpioGetOutputVal(2, &value_out4);
    IoTGpioGetInputVal(9, &value_in1);
    IoTGpioGetInputVal(11, &value_in2);
    IoTGpioGetInputVal(12, &value_in3);
    IoTGpioGetInputVal(5, &value_in4);
    if (value_in1 == 0)
    {
        column = 1;
    }
    else if (value_in2 == 0)
    {
        column = 2;
    }
    else if (value_in3 == 0)
    {
        column = 3;
    }
    else if (value_in4 == 0)
    {
        column = 4;
    }
    // printf("value_out1=%d value_out2=%d value_out3=%d value_out4=%d\n", value_out1, value_out2, value_out3, value_out4);
    // printf("value_in1=%d value_in2=%d value_in3=%d value_in4=%d\n", value_in1, value_in2, value_in3, value_in4);
    return column;
}

void keyboardtask(void)
{
    char get_input = 'n';
    int column_main = 0;
    int row_main = 0;
    column_main = get_column();
    if (column_main != 0)
    {
        row_main = get_row(column_main);
    }

    get_input = get_char(column_main, row_main);

    if (get_input != 'n')
    {
        printf("输入的字符是：%c\n", get_input);
        button = get_input;
        printf("button：%c\n", button);
    }
    // printf("column=%d row=%d\n",column_main,row_main);
    osDelay(18);
}

/*
 * 汉字字模在线： https://www.23bei.com/tool-223.html
 * 数据排列：从左到右从上到下
 * 取模方式：横向8位左高位
 **/

void enterword(int *alphaword)
{
    while (1)
    {
        while (1)
        {
            keyboardtask();
            if (button != '@')
            {
                break;
            }
        }
        if (button == 'A')
        {
            *alphaword = 1;
            break;
        }
        else if (button == 'B')
        {
            *alphaword = 2;
            break;
        }
        else if (button == '#')
        {
            *alphaword = 3;
            break;
        }
    }
    button = '@';
}
// 输入1234
int enternumbers_3(void)
{
    while (1)
    {
        keyboardtask();
        if (button == '1')
        {
            button = '@';
            return 1;
        }
        else if (button == '2')
        {
            button = '@';
            return 2;
        }
        else if (button == '3')
        {
            button = '@';
            return 3;
        }
        else if (button == '4')
        {
            button = '@';
            return 4;
        }
        else if (button == '5')
        {
            button = '@';
            return 5;
        }
        else if (button == '6')
        {
            button = '@';
            return 6;
        }
        else if (button == '7')
        {
            button = '@';
            return 7;
        }
        else if (button == '8')
        {
            button = '@';
            return 8;
        }
        else if (button == '9')
        {
            button = '@';
            return 9;
        }
        else if (button == '0')
        {
            button = '@';
            return 0;
        }
        else if (button == '#')
        {
            button ='@';
            return 10;
        }
    }
}
int enternumbers_2(void)
{
    while (1)
    {
        keyboardtask();
        if (button == '1')
        {
            while (1)
            {
                keyboardtask();
                if (button == '#')
                {
                    button = '@';
                    return 1;
                }
                else if (button == '*')
                {
                    break;
                }
            }
        }
        else if (button == '2')
        {
            while (1)
            {
                keyboardtask();
                if (button == '#')
                {
                    button = '@';
                    return 2;
                }
                else if (button == '*')
                {
                    break;
                }
            }
        }
        else if (button == '3')
        {
            while (1)
            {
                keyboardtask();
                if (button == '#')
                {
                    button = '@';
                    return 3;
                }
                else if (button == '*')
                {
                    break;
                }
            }
        }
        else if (button == '4')
        {
            while (1)
            {
                keyboardtask();
                if (button == '#')
                {
                    button = '@';
                    return 4;
                }
                else if (button == '*')
                {
                    break;
                }
            }
        }
        else if (button == '5')
        {
            while (1)
            {
                keyboardtask();
                if (button == '#')
                {
                    button = '@';
                    return 5;
                }
                else if (button == '*')
                {
                    break;
                }
            }
        }
        else if (button == '6')
        {
            while (1)
            {
                keyboardtask();
                if (button == '#')
                {
                    button = '@';
                    return 6;
                }
                else if (button == '*')
                {
                    break;
                }
            }
        }
        else if (button == '7')
        {
            while (1)
            {
                keyboardtask();
                if (button == '#')
                {
                    button = '@';
                    return 7;
                }
                else if (button == '*')
                {
                    break;
                }
            }
        }
        else if (button == '8')
        {
            while (1)
            {
                keyboardtask();
                if (button == '#')
                {
                    button = '@';
                    return 8;
                }
                else if (button == '*')
                {
                    break;
                }
            }
        }
        else if (button == '9')
        {
            while (1)
            {
                keyboardtask();
                if (button == '#')
                {
                    button = '@';
                    return 9;
                }
                else if (button == '*')
                {
                    break;
                }
            }
        }
        else if (button == '0')
        {
            while (1)
            {
                keyboardtask();
                if (button == '#')
                {
                    button = '@';
                    return 0;
                }
                else if (button == '*')
                {
                    break;
                }
            }
        }
    }
}
int enternumbers_period(void)
{
    int result = 0;
    int first_num = 0;
    int sec_num = 0;
    first_num = enternumbers_2();
    result = first_num * 10;
    sec_num = enternumbers_2();
    result = result + sec_num;
    return result;
}
void enternumbers(int *dirnum)
{
    int num1 = 0;
    int num1ok = 0;
    int num2ok = 0;
    while (1)
    {
        while (1)
        {
            while (1)
            {
                keyboardtask();
                if (button != '@')
                {
                    break;
                    // printf("hahaha\n");
                }
                // printf("还没break\n");
            }
            // printf("break出了keyboard的while\n");
            if (button == '1')
            {
                num1 = 1;
            }
            else if (button == '0')
            {
                num1 = 0;
                // printf("num1被赋值为：%d\n", num1);
            }
            else if (button == '2')
            {
                num1 = 2;
            }
            else if (button == '3')
            {
                num1 = 3;
            }
            else if (button == '4')
            {
                num1 = 4;
            }
            else if (button == '5')
            {
                num1 = 5;
            }
            else if (button == '6')
            {
                num1 = 6;
            }
            else if (button == '7')
            {
                num1 = 7;
            }
            else if (button == '8')
            {
                num1 = 8;
            }
            else if (button == '9')
            {
                num1 = 9;
            }
            while (1)
            {

                keyboardtask();
                if (button == '*')
                {
                    break; // 取消
                }
                if (button == '#')
                {
                    num1ok = num1;
                    break;
                }
                // 确认
            }
            // printf("1：break出了keyboard的while\n");
            if (button == '#')
            {

                break;
            }
        }
        // printf("1：break出了外面的while\n");
        button = '@';

        while (1)
        {
            while (1)
            {
                keyboardtask();
                if (button != '@')
                {
                    break;
                }
            }
            if (button == '1')
            {
                num1 = 1;
                // printf("lll%d\n", num1);
            }
            else if (button == '0')
            {
                num1 = 0;
            }
            else if (button == '2')
            {
                num1 = 2;
            }
            else if (button == '3')
            {
                num1 = 3;
            }
            else if (button == '4')
            {
                num1 = 4;
            }
            else if (button == '5')
            {
                num1 = 5;
            }
            else if (button == '6')
            {
                num1 = 6;
            }
            else if (button == '7')
            {
                num1 = 7;
            }
            else if (button == '8')
            {
                num1 = 8;
            }
            else if (button == '9')
            {
                num1 = 9;
            }
            while (1)
            {

                keyboardtask();
                if (button == '*')
                {
                    break; // 取消
                }
                if (button == '#')
                {
                    num2ok = num1;
                    break;
                }
                // 确认
            }

            if (button == '#')
            {
                break;
            }
        }
        // printf("2：break出了里面的while\n");
        if (button == '#')
        {

            break;
        }
        // printf("2：break出了外面的while\n");
    }
    button = '@';
    *dirnum = num1ok * 10 + num2ok;
    // printf("dirnum%d\n", *dirnum);
}

void TestDrawChinese1(void)
{
    const uint32_t W = 16, H = 16;
    uint8_t fonts[][32] = {
        {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
         0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
        {
            /* -- ID:0,字符:"你",ASCII编码:C4E3,对应字:宽x高=16x16,画布:宽W=16 高H=16,共32字节 */

            0x11,
            0x00,
            0x11,
            0x00,
            0x11,
            0x00,
            0x23,
            0xFC,
            0x22,
            0x04,
            0x64,
            0x08,
            0xA8,
            0x40,
            0x20,
            0x40,
            0x21,
            0x50,
            0x21,
            0x48,
            0x22,
            0x4C,
            0x24,
            0x44,
            0x20,
            0x40,
            0x20,
            0x40,
            0x21,
            0x40,
            0x20,
            0x80,
        },
        {
            /* -- ID:1,字符:"好",ASCII编码:BAC3,对应字:宽x高=16x16,画布:宽W=16 高H=16,共32字节 */
            0x10,
            0x00,
            0x11,
            0xFC,
            0x10,
            0x04,
            0x10,
            0x08,
            0xFC,
            0x10,
            0x24,
            0x20,
            0x24,
            0x24,
            0x27,
            0xFE,
            0x24,
            0x20,
            0x44,
            0x20,
            0x28,
            0x20,
            0x10,
            0x20,
            0x28,
            0x20,
            0x44,
            0x20,
            0x84,
            0xA0,
            0x00,
            0x40,
        },
        {
            /* -- ID:2,字符:"鸿成",ASCII编码:BAE8,对应字:宽x高=16x16,画布:宽W=16 高H=16,共32字节 */
            0x00,
            0x80,
            0x00,
            0xA0,
            0x00,
            0x90,
            0x3F,
            0xFC,
            0x20,
            0x80,
            0x20,
            0x80,
            0x20,
            0x84,
            0x3E,
            0x44,
            0x22,
            0x48,
            0x22,
            0x48,
            0x22,
            0x30,
            0x2A,
            0x20,
            0x24,
            0x62,
            0x40,
            0x92,
            0x81,
            0x0A,
            0x00,
            0x06,

        },
        {/* -- ID:3,字符:"蒙电",ASCII编码:C3C9,对应字:宽x高=16x16,画布:宽W=16 高H=16,共32字节 */
         0x02, 0x00, 0x02, 0x00, 0x02, 0x10, 0x7F, 0xF8, 0x42, 0x10, 0x42, 0x10, 0x7F, 0xF0, 0x42, 0x10,
         0x42, 0x10, 0x7F, 0xF0, 0x42, 0x10, 0x02, 0x00, 0x02, 0x04, 0x02, 0x04, 0x01, 0xFC, 0x00, 0x00}};

    ssd1306_Fill(Black);
    for (size_t i = 0; i < sizeof(fonts) / sizeof(fonts[0]); i++)
    {
        ssd1306_DrawRegion(i * W, 0, W, H, fonts[i], sizeof(fonts[0]), W); // 0,W,H，W 第二个是高度，
    }
    for (size_t i = 0; i < sizeof(fonts) / sizeof(fonts[0]); i++)
    {
        ssd1306_DrawRegion(i * W, 36, W, H, fonts[i], sizeof(fonts[0]), W); // 0,W,H，W 第二个是高度，
    }

    ssd1306_UpdateScreen();
    sleep(DELAY_1S);
}

void TestDrawChinese2(void)
{
    const uint32_t W = 12, H = 12, S = 16;
    uint8_t fonts[][24] = {
        {
            /* -- ID:0,字符:"你",ASCII编码:C4E3,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节 */
            0x12,
            0x00,
            0x12,
            0x00,
            0x27,
            0xF0,
            0x24,
            0x20,
            0x69,
            0x40,
            0xA1,
            0x00,
            0x25,
            0x40,
            0x25,
            0x20,
            0x29,
            0x10,
            0x31,
            0x10,
            0x25,
            0x00,
            0x22,
            0x00,
        },
        {
            /* -- ID:1,字符:"好",ASCII编码:BAC3,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节 */
            0x20,
            0x00,
            0x27,
            0xE0,
            0x20,
            0x40,
            0xF8,
            0x80,
            0x48,
            0x80,
            0x48,
            0xA0,
            0x57,
            0xF0,
            0x50,
            0x80,
            0x30,
            0x80,
            0x28,
            0x80,
            0x4A,
            0x80,
            0x81,
            0x00,
        },
        {
            /* -- ID:2,字符:"鸿",ASCII编码:BAE8,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节 */
            0x00,
            0x40,
            0x80,
            0x80,
            0x5D,
            0xE0,
            0x09,
            0x20,
            0xC9,
            0xA0,
            0x09,
            0x60,
            0x29,
            0x00,
            0xCD,
            0xF0,
            0x58,
            0x10,
            0x43,
            0xD0,
            0x40,
            0x10,
            0x40,
            0x60,
        },
        {/* -- ID:3,字符:"蒙",ASCII编码:C3C9,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节 */
         0x09, 0x00, 0x7F, 0xE0, 0x09, 0x00, 0x7F, 0xF0, 0x80, 0x10, 0x7F, 0xE0, 0x0C, 0x40, 0x32, 0x80,
         0xC7, 0x00, 0x0A, 0x80, 0x32, 0x70, 0xC6, 0x20}};

    ssd1306_Fill(Black);
    for (size_t i = 0; i < sizeof(fonts) / sizeof(fonts[0]); i++)
    {
        ssd1306_DrawRegion(i * H, 0, W, H, fonts[i], sizeof(fonts[0]), S);
    }

    ssd1306_UpdateScreen();
    sleep(DELAY_1S);
}

/******************************************人工手动调整秒数*********************************************************/
// 选自动或手动
int autoorhumman(void)
{
    const uint32_t W = 12, H = 12, S = 16;
    uint8_t fonts[][24] =
        {
            {
                /*-- ID:0,字符:"请",ASCII编码:C7EB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x01,
                0x20,
                0x4F,
                0xF0,
                0x21,
                0x00,
                0x07,
                0xE0,
                0xE1,
                0x00,
                0x2F,
                0xF0,
                0x24,
                0x20,
                0x27,
                0xE0,
                0x2C,
                0x20,
                0x37,
                0xE0,
                0x24,
                0x20,
                0x04,
                0x60,
            },
            {
                /*-- ID:1,字符:"选",ASCII编码:D1A1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x01,
                0x00,
                0x45,
                0x40,
                0x27,
                0xE0,
                0x09,
                0x00,
                0x01,
                0x20,
                0xEF,
                0xF0,
                0x22,
                0x80,
                0x22,
                0x90,
                0x24,
                0x90,
                0x28,
                0x70,
                0x50,
                0x00,
                0x8F,
                0xF0,
            },
            {/*-- ID:2,字符:"择",ASCII编码:D4F1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
             0x27, 0xE0, 0x22, 0x40, 0xFA, 0x80, 0x21, 0x00, 0x26, 0xC0, 0x39, 0x30, 0xE7, 0xC0, 0x21, 0x00,
             0x2F, 0xF0, 0x21, 0x00, 0xA1, 0x00, 0x41, 0x00}};

    uint8_t fonts2[][24] =
        {
            {
                /*-- ID:0,字符:"自",ASCII编码:D7D4,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x02,
                0x00,
                0x04,
                0x40,
                0x3F,
                0xE0,
                0x20,
                0x40,
                0x20,
                0x40,
                0x3F,
                0xC0,
                0x20,
                0x40,
                0x20,
                0x40,
                0x3F,
                0xC0,
                0x20,
                0x40,
                0x3F,
                0xC0,
                0x20,
                0x40,
            },
            {
                /*-- ID:1,字符:"动",ASCII编码:B6AF,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x80,
                0x78,
                0x80,
                0x00,
                0x80,
                0x03,
                0xF0,
                0xFC,
                0x90,
                0x10,
                0x90,
                0x20,
                0x90,
                0x49,
                0x10,
                0xFD,
                0x10,
                0x42,
                0x10,
                0x04,
                0x50,
                0x18,
                0x20,
            },
            {
                /*-- ID:2,字符:"［",ASCII编码:A3DB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x3C,
                0x00,
                0x30,
                0x00,
                0x30,
                0x00,
                0x30,
                0x00,
                0x30,
                0x00,
                0x30,
                0x00,
                0x30,
                0x00,
                0x30,
                0x00,
                0x3C,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:3,字符:"１",ASCII编码:A3B1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x0C,
                0x00,
                0x1C,
                0x00,
                0x3C,
                0x00,
                0x0C,
                0x00,
                0x0C,
                0x00,
                0x0C,
                0x00,
                0x0C,
                0x00,
                0x0C,
                0x00,
                0x3F,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {/*-- ID:4,字符:"］",ASCII编码:A3DD,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
             0x00, 0x00, 0x1E, 0x00, 0x06, 0x00, 0x06, 0x00, 0x06, 0x00, 0x06, 0x00, 0x06, 0x00, 0x06, 0x00,
             0x06, 0x00, 0x1E, 0x00, 0x00, 0x00, 0x00, 0x00},
            {
                /*-- ID:0,字符:"手",ASCII编码:CAD6,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x01,
                0xC0,
                0x7E,
                0x00,
                0x02,
                0x00,
                0x02,
                0x40,
                0x7F,
                0xE0,
                0x02,
                0x00,
                0x02,
                0x20,
                0xFF,
                0xF0,
                0x02,
                0x00,
                0x02,
                0x00,
                0x0A,
                0x00,
                0x04,
                0x00,
            },
            {
                /*-- ID:1,字符:"动",ASCII编码:B6AF,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x80,
                0x78,
                0x80,
                0x00,
                0x80,
                0x03,
                0xF0,
                0xFC,
                0x90,
                0x10,
                0x90,
                0x20,
                0x90,
                0x49,
                0x10,
                0xFD,
                0x10,
                0x42,
                0x10,
                0x04,
                0x50,
                0x18,
                0x20,
            },
            {
                /*-- ID:2,字符:"［",ASCII编码:A3DB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x3C,
                0x00,
                0x30,
                0x00,
                0x30,
                0x00,
                0x30,
                0x00,
                0x30,
                0x00,
                0x30,
                0x00,
                0x30,
                0x00,
                0x30,
                0x00,
                0x3C,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:3,字符:"２",ASCII编码:A3B2,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x3E,
                0x00,
                0x63,
                0x00,
                0x03,
                0x00,
                0x06,
                0x00,
                0x0C,
                0x00,
                0x18,
                0x00,
                0x30,
                0x00,
                0x63,
                0x00,
                0x7F,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {/*-- ID:4,字符:"］",ASCII编码:A3DD,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
             0x00, 0x00, 0x1E, 0x00, 0x06, 0x00, 0x06, 0x00, 0x06, 0x00, 0x06, 0x00, 0x06, 0x00, 0x06, 0x00,
             0x06, 0x00, 0x1E, 0x00, 0x00, 0x00, 0x00, 0x00}};
    ssd1306_Fill(Black);
    for (size_t i = 0; i < sizeof(fonts) / sizeof(fonts[0]); i++)
    {
        ssd1306_DrawRegion(i * W, 0, W, H, fonts[i], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
    }

    for (size_t j = 0; j < sizeof(fonts2) / sizeof(fonts2[0]); j++)
    {
        ssd1306_DrawRegion(j * W, 30, W, H, fonts2[j], sizeof(fonts2[0]), S); // 0,W,H，W 第二个是高度，
    }

    ssd1306_UpdateScreen();
    int number = enternumbers_2();
    return number;
}

// 选哪个路口
void entercrsroads(void)
{
    const uint32_t W = 12, H = 12, S = 16;
    uint8_t fonts[][24] =
        {
            /* [字库]：[HZK1212宋体] [数据排列]:从左到右从上到下 [取模方式]:横向8点左高位 [正负反色]:否 [去掉重复后]共8个字符
      [总字符库]："请输入：　号路口"*/

            {
                /*-- ID:0,字符:"请",ASCII编码:C7EB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x01,
                0x20,
                0x4F,
                0xF0,
                0x21,
                0x00,
                0x07,
                0xE0,
                0xE1,
                0x00,
                0x2F,
                0xF0,
                0x24,
                0x20,
                0x27,
                0xE0,
                0x2C,
                0x20,
                0x37,
                0xE0,
                0x24,
                0x20,
                0x04,
                0x60,
            },
            {
                /*-- ID:1,字符:"输",ASCII编码:CAE4,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x21,
                0x00,
                0x21,
                0x80,
                0xF2,
                0x40,
                0x45,
                0xB0,
                0xA8,
                0x00,
                0xF7,
                0x10,
                0x25,
                0x50,
                0x37,
                0x50,
                0x65,
                0x50,
                0xA7,
                0x50,
                0x25,
                0x10,
                0x25,
                0x30,
            },
            {
                /*-- ID:2,字符:"入",ASCII编码:C8EB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x04,
                0x00,
                0x04,
                0x00,
                0x02,
                0x00,
                0x02,
                0x00,
                0x02,
                0x00,
                0x05,
                0x00,
                0x05,
                0x00,
                0x08,
                0x80,
                0x10,
                0x80,
                0x20,
                0x40,
                0xC0,
                0x30,
                0x00,
                0x00,
            },
            {
                /*-- ID:3,字符:"：",ASCII编码:A3BA,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x00,
                0x00,
                0x30,
                0x00,
                0x30,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x30,
                0x00,
                0x30,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:4,字符:"　",ASCII编码:A1A1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:5,字符:"号",ASCII编码:BAC5,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x3F,
                0xC0,
                0x20,
                0x40,
                0x20,
                0x40,
                0x3F,
                0xC0,
                0x00,
                0x20,
                0xFF,
                0xF0,
                0x08,
                0x00,
                0x1F,
                0xC0,
                0x00,
                0x40,
                0x00,
                0x80,
                0x04,
                0x80,
                0x03,
                0x00,
            },
            {
                /*-- ID:6,字符:"路",ASCII编码:C2B7,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x01,
                0x00,
                0x79,
                0xE0,
                0x4A,
                0x20,
                0x4D,
                0x40,
                0x78,
                0x80,
                0x11,
                0x40,
                0x5A,
                0x30,
                0x57,
                0xE0,
                0x52,
                0x20,
                0x5A,
                0x20,
                0xE3,
                0xE0,
                0x02,
                0x20,
            },
            {/*-- ID:7,字符:"口",ASCII编码:BFDA,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
             0x00, 0x00, 0x00, 0x40, 0x3F, 0xE0, 0x20, 0x40, 0x20, 0x40, 0x20, 0x40, 0x20, 0x40, 0x20, 0x40,
             0x20, 0x40, 0x3F, 0xC0, 0x20, 0x40, 0x00, 0x00}};
    ssd1306_Fill(Black);
    for (size_t i = 0; i < sizeof(fonts) / sizeof(fonts[0]); i++)
    {
        ssd1306_DrawRegion(i * W, 30, W, H, fonts[i], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
    }
    ssd1306_UpdateScreen();
}

void crsrdwnum(void)
{

    crsrdirnum = enternumbers_2();
    printf("已选择调控%d号路口红绿灯\n", crsrdirnum);
    const uint32_t W = 12, H = 12, S = 16;
    uint8_t fonts[][24] =
        {
            /* [字库]：[HZK1212宋体] [数据排列]:从左到右从上到下 [取模方式]:横向8点左高位 [正负反色]:否 [去掉重复后]共8个字符
      [总字符库]："请输入：　号路口"*/

            {
                /*-- ID:0,字符:"请",ASCII编码:C7EB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x01,
                0x20,
                0x4F,
                0xF0,
                0x21,
                0x00,
                0x07,
                0xE0,
                0xE1,
                0x00,
                0x2F,
                0xF0,
                0x24,
                0x20,
                0x27,
                0xE0,
                0x2C,
                0x20,
                0x37,
                0xE0,
                0x24,
                0x20,
                0x04,
                0x60,
            },
            {
                /*-- ID:1,字符:"输",ASCII编码:CAE4,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x0C,
                0x00,
                0x1C,
                0x00,
                0x3C,
                0x00,
                0x0C,
                0x00,
                0x0C,
                0x00,
                0x0C,
                0x00,
                0x0C,
                0x00,
                0x0C,
                0x00,
                0x3F,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:2,字符:"入",ASCII编码:C8EB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x04,
                0x00,
                0x04,
                0x00,
                0x02,
                0x00,
                0x02,
                0x00,
                0x02,
                0x00,
                0x05,
                0x00,
                0x05,
                0x00,
                0x08,
                0x80,
                0x10,
                0x80,
                0x20,
                0x40,
                0xC0,
                0x30,
                0x00,
                0x00,
            },
            {
                /*-- ID:3,字符:"：",ASCII编码:A3BA,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x00,
                0x00,
                0x30,
                0x00,
                0x30,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x30,
                0x00,
                0x30,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:4,字符:"　",ASCII编码:A1A1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:5,字符:"号",ASCII编码:BAC5,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x3F,
                0xC0,
                0x20,
                0x40,
                0x20,
                0x40,
                0x3F,
                0xC0,
                0x00,
                0x20,
                0xFF,
                0xF0,
                0x08,
                0x00,
                0x1F,
                0xC0,
                0x00,
                0x40,
                0x00,
                0x80,
                0x04,
                0x80,
                0x03,
                0x00,
            },
            {
                /*-- ID:6,字符:"路",ASCII编码:C2B7,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x01,
                0x00,
                0x79,
                0xE0,
                0x4A,
                0x20,
                0x4D,
                0x40,
                0x78,
                0x80,
                0x11,
                0x40,
                0x5A,
                0x30,
                0x57,
                0xE0,
                0x52,
                0x20,
                0x5A,
                0x20,
                0xE3,
                0xE0,
                0x02,
                0x20,
            },
            {/*-- ID:7,字符:"口",ASCII编码:BFDA,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
             0x00, 0x00, 0x00, 0x40, 0x3F, 0xE0, 0x20, 0x40, 0x20, 0x40, 0x20, 0x40, 0x20, 0x40, 0x20, 0x40,
             0x20, 0x40, 0x3F, 0xC0, 0x20, 0x40, 0x00, 0x00},
            {
                /*-- ID:8,字符:"１",ASCII编码:A3B1,对应字:宽x高=12x12,画布:宽W=12 高H=16,共24字节*/
                0x00,
                0x00,
                0x0C,
                0x00,
                0x1C,
                0x00,
                0x3C,
                0x00,
                0x0C,
                0x00,
                0x0C,
                0x00,
                0x0C,
                0x00,
                0x0C,
                0x00,
                0x0C,
                0x00,
                0x3F,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:9,字符:"２",ASCII编码:A3B2,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x3E,
                0x00,
                0x63,
                0x00,
                0x03,
                0x00,
                0x06,
                0x00,
                0x0C,
                0x00,
                0x18,
                0x00,
                0x30,
                0x00,
                0x63,
                0x00,
                0x7F,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:10,字符:"３",ASCII编码:A3B3,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x3E,
                0x00,
                0x63,
                0x00,
                0x03,
                0x00,
                0x03,
                0x00,
                0x1E,
                0x00,
                0x03,
                0x00,
                0x03,
                0x00,
                0x63,
                0x00,
                0x3E,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {/*-- ID:11,字符:"４",ASCII编码:A3B4,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
             0x00, 0x00, 0x06, 0x00, 0x0E, 0x00, 0x1E, 0x00, 0x36, 0x00, 0x66, 0x00, 0x7F, 0x00, 0x06, 0x00,
             0x06, 0x00, 0x0F, 0x00, 0x00, 0x00, 0x00, 0x00}};
    // ssd1306_Fill(Black);
    ssd1306_DrawRegion(4 * W, 30, W, H, fonts[crsrdirnum + 7], sizeof(fonts[0]), S);
    /*
    for (size_t i = 0; i < 4; i++)
    {
        ssd1306_DrawRegion(i * W, 30, W, H, fonts[i], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
    }
    ssd1306_DrawRegion(4 * W, 30, W, H, fonts[crsrdirnum + 7], sizeof(fonts[0]), S);
    for (size_t i = 5; i < 8; i++)
    {
        ssd1306_DrawRegion(i * W, 30, W, H, fonts[i], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
    }
    */
    ssd1306_UpdateScreen();
    sleep(DELAY_1S);

    // sprintf(chcrsrdirnum, "%d", crsrdirnum);
    // IoTUartWrite(HI_UART_IDX_1, chcrsrdirnum, sizeof(chcrsrdirnum)); // 发送秒数
    // printf("send response{%s} to client done!\r\n", chcrsrdirnum);
    // crsrdirnum = 0; // init
}

// 选信号灯方向
void trfdirection(void)
{
    const uint32_t W = 12, H = 12, S = 16;
    uint8_t fonts[][24] = {
        {
            /*-- ID:0,字符:"请",ASCII编码:C7EB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x01,
            0x20,
            0x4F,
            0xF0,
            0x21,
            0x00,
            0x07,
            0xE0,
            0xE1,
            0x00,
            0x2F,
            0xF0,
            0x24,
            0x20,
            0x27,
            0xE0,
            0x2C,
            0x20,
            0x37,
            0xE0,
            0x24,
            0x20,
            0x04,
            0x60,
        },
        {
            /*-- ID:1,字符:"输",ASCII编码:CAE4,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x21,
            0x00,
            0x21,
            0x80,
            0xF2,
            0x40,
            0x45,
            0xB0,
            0xA8,
            0x00,
            0xF7,
            0x10,
            0x25,
            0x50,
            0x37,
            0x50,
            0x65,
            0x50,
            0xA7,
            0x50,
            0x25,
            0x10,
            0x25,
            0x30,
        },
        {
            /*-- ID:2,字符:"入",ASCII编码:C8EB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x04,
            0x00,
            0x04,
            0x00,
            0x02,
            0x00,
            0x02,
            0x00,
            0x02,
            0x00,
            0x05,
            0x00,
            0x05,
            0x00,
            0x08,
            0x80,
            0x10,
            0x80,
            0x20,
            0x40,
            0xC0,
            0x30,
            0x00,
            0x00,
        },
        {
            /*-- ID:3,字符:"：",ASCII编码:A3BA,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x00,
            0x00,
            0x00,
            0x00,
            0x30,
            0x00,
            0x30,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x30,
            0x00,
            0x30,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
        },
        {
            /*-- ID:4,字符:"　",ASCII编码:A1A1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
        },
        {
            /*-- ID:5,字符:"向",ASCII编码:CFF2,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x04,
            0x00,
            0x08,
            0x20,
            0x7F,
            0xF0,
            0x40,
            0x20,
            0x41,
            0x20,
            0x4F,
            0xA0,
            0x49,
            0x20,
            0x49,
            0x20,
            0x4F,
            0x20,
            0x49,
            0x20,
            0x40,
            0xA0,
            0x40,
            0x60,
        },
        {
            /*-- ID:6,字符:"信",ASCII编码:D0C5,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x12,
            0x00,
            0x11,
            0x20,
            0x2F,
            0xF0,
            0x20,
            0x00,
            0x67,
            0xE0,
            0xA0,
            0x00,
            0x27,
            0xE0,
            0x20,
            0x00,
            0x27,
            0xE0,
            0x24,
            0x20,
            0x27,
            0xE0,
            0x24,
            0x20,
        },
        {
            /*-- ID:7,字符:"号",ASCII编码:BAC5,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x3F,
            0xC0,
            0x20,
            0x40,
            0x20,
            0x40,
            0x3F,
            0xC0,
            0x00,
            0x20,
            0xFF,
            0xF0,
            0x08,
            0x00,
            0x1F,
            0xC0,
            0x00,
            0x40,
            0x00,
            0x80,
            0x04,
            0x80,
            0x03,
            0x00,
        },
        {
            /*-- ID:8,字符:"灯",ASCII编码:B5C6,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x20,
            0x20,
            0x27,
            0xF0,
            0x20,
            0x40,
            0xA8,
            0x40,
            0xB0,
            0x40,
            0xA0,
            0x40,
            0x20,
            0x40,
            0x20,
            0x40,
            0x30,
            0x40,
            0x48,
            0x40,
            0x45,
            0x40,
            0x80,
            0x80,
        },
        {
            /*-- ID:9,字符:"南",ASCII编码:C4CF,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x04,
            0x00,
            0x04,
            0x20,
            0xFF,
            0xF0,
            0x04,
            0x00,
            0x7F,
            0xE0,
            0x49,
            0x20,
            0x5F,
            0xA0,
            0x44,
            0x20,
            0x5F,
            0xA0,
            0x44,
            0x20,
            0x44,
            0xA0,
            0x44,
            0x40,
        },
        {
            /*-- ID:10,字符:"北",ASCII编码:B1B1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x09,
            0x00,
            0x09,
            0x00,
            0x09,
            0x20,
            0x79,
            0x40,
            0x09,
            0x80,
            0x09,
            0x00,
            0x09,
            0x00,
            0x09,
            0x00,
            0x39,
            0x10,
            0xC9,
            0x10,
            0x09,
            0x10,
            0x08,
            0xF0,
        },
        {
            /*-- ID:11,字符:"【",ASCII编码:A1BE,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x00,
            0x00,
            0x03,
            0xE0,
            0x03,
            0xC0,
            0x03,
            0x80,
            0x03,
            0x80,
            0x03,
            0x00,
            0x03,
            0x00,
            0x03,
            0x80,
            0x03,
            0x80,
            0x03,
            0xC0,
            0x03,
            0xE0,
            0x00,
            0x00,
        },
        {
            /*-- ID:12,字符:"】",ASCII编码:A1BF,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x00,
            0x00,
            0x7C,
            0x00,
            0x3C,
            0x00,
            0x1C,
            0x00,
            0x1C,
            0x00,
            0x0C,
            0x00,
            0x0C,
            0x00,
            0x1C,
            0x00,
            0x1C,
            0x00,
            0x3C,
            0x00,
            0x7C,
            0x00,
            0x00,
            0x00,
        },
        {
            /*-- ID:13,字符:"东",ASCII编码:B6AB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x04,
            0x00,
            0x04,
            0x20,
            0xFF,
            0xF0,
            0x0A,
            0x00,
            0x12,
            0x00,
            0x22,
            0x40,
            0x7F,
            0xE0,
            0x12,
            0x80,
            0x12,
            0x40,
            0x22,
            0x20,
            0x4A,
            0x20,
            0x04,
            0x00,
        },
        {/*-- ID:14,字符:"西",ASCII编码:CEF7,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
         0x00, 0x20, 0xFF, 0xF0, 0x09, 0x00, 0x7F, 0xE0, 0x49, 0x20, 0x49, 0x20, 0x49, 0x20, 0x51, 0xE0,
         0x60, 0x20, 0x40, 0x20, 0x7F, 0xE0, 0x40, 0x20},
        {
            /*-- ID:15,字符:"１",ASCII编码:A3B1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x00,
            0x00,
            0x0C,
            0x00,
            0x1C,
            0x00,
            0x3C,
            0x00,
            0x0C,
            0x00,
            0x0C,
            0x00,
            0x0C,
            0x00,
            0x0C,
            0x00,
            0x0C,
            0x00,
            0x3F,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
        },
        {/*-- ID:1,字符:"16",ASCII编码:A3B2,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
         0x00, 0x00, 0x3E, 0x00, 0x63, 0x00, 0x03, 0x00, 0x06, 0x00, 0x0C, 0x00, 0x18, 0x00, 0x30, 0x00,
         0x63, 0x00, 0x7F, 0x00, 0x00, 0x00, 0x00, 0x00}};
    ssd1306_Fill(Black);
    ssd1306_Fill(Black);
    ssd1306_DrawRegion(2 * W, 0, W, H, fonts[9], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(3 * W, 0, W, H, fonts[10], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(4 * W, 0, W, H, fonts[11], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(5 * W, 0, W, H, fonts[15], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(6 * W, 0, W, H, fonts[12], sizeof(fonts[0]), S);

    ssd1306_DrawRegion(2 * W, 45, W, H, fonts[13], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(3 * W, 45, W, H, fonts[14], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(4 * W, 45, W, H, fonts[11], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(5 * W, 45, W, H, fonts[16], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(6 * W, 45, W, H, fonts[12], sizeof(fonts[0]), S);
    for (size_t i = 0; i < 9; i++)
    {
        ssd1306_DrawRegion(i * W, 25, W, H, fonts[i], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
    }
    ssd1306_UpdateScreen();
    sleep(DELAY_1S);
}

void trfdirwnum() // int fangxiang
{
    // enternumbers(&trfdirnum);
    trfdirnum = enternumbers_2();
    const uint32_t W = 12, H = 12, S = 16;
    uint8_t fonts[][24] = {
        {
            /*-- ID:0,字符:"请",ASCII编码:C7EB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x01,
            0x20,
            0x4F,
            0xF0,
            0x21,
            0x00,
            0x07,
            0xE0,
            0xE1,
            0x00,
            0x2F,
            0xF0,
            0x24,
            0x20,
            0x27,
            0xE0,
            0x2C,
            0x20,
            0x37,
            0xE0,
            0x24,
            0x20,
            0x04,
            0x60,
        },
        {
            /*-- ID:1,字符:"输",ASCII编码:CAE4,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x21,
            0x00,
            0x21,
            0x80,
            0xF2,
            0x40,
            0x45,
            0xB0,
            0xA8,
            0x00,
            0xF7,
            0x10,
            0x25,
            0x50,
            0x37,
            0x50,
            0x65,
            0x50,
            0xA7,
            0x50,
            0x25,
            0x10,
            0x25,
            0x30,
        },
        {
            /*-- ID:2,字符:"入",ASCII编码:C8EB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x04,
            0x00,
            0x04,
            0x00,
            0x02,
            0x00,
            0x02,
            0x00,
            0x02,
            0x00,
            0x05,
            0x00,
            0x05,
            0x00,
            0x08,
            0x80,
            0x10,
            0x80,
            0x20,
            0x40,
            0xC0,
            0x30,
            0x00,
            0x00,
        },
        {/*-- ID:3,字符:"：",ASCII编码:A3BA,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
         0x00, 0x00, 0x00, 0x00, 0x30, 0x00, 0x30, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x00,
         0x30, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
        {
            /*-- ID:4,字符:"　",ASCII编码:A1A1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
        },
        {
            /*-- ID:5,字符:"向",ASCII编码:CFF2,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x04,
            0x00,
            0x08,
            0x20,
            0x7F,
            0xF0,
            0x40,
            0x20,
            0x41,
            0x20,
            0x4F,
            0xA0,
            0x49,
            0x20,
            0x49,
            0x20,
            0x4F,
            0x20,
            0x49,
            0x20,
            0x40,
            0xA0,
            0x40,
            0x60,
        },
        {
            /*-- ID:6,字符:"信",ASCII编码:D0C5,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x12,
            0x00,
            0x11,
            0x20,
            0x2F,
            0xF0,
            0x20,
            0x00,
            0x67,
            0xE0,
            0xA0,
            0x00,
            0x27,
            0xE0,
            0x20,
            0x00,
            0x27,
            0xE0,
            0x24,
            0x20,
            0x27,
            0xE0,
            0x24,
            0x20,
        },
        {
            /*-- ID:7,字符:"号",ASCII编码:BAC5,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x3F,
            0xC0,
            0x20,
            0x40,
            0x20,
            0x40,
            0x3F,
            0xC0,
            0x00,
            0x20,
            0xFF,
            0xF0,
            0x08,
            0x00,
            0x1F,
            0xC0,
            0x00,
            0x40,
            0x00,
            0x80,
            0x04,
            0x80,
            0x03,
            0x00,
        },
        {
            /*-- ID:8,字符:"灯",ASCII编码:B5C6,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x20,
            0x20,
            0x27,
            0xF0,
            0x20,
            0x40,
            0xA8,
            0x40,
            0xB0,
            0x40,
            0xA0,
            0x40,
            0x20,
            0x40,
            0x20,
            0x40,
            0x30,
            0x40,
            0x48,
            0x40,
            0x45,
            0x40,
            0x80,
            0x80,
        },
        {
            /*-- ID:9,字符:"１",ASCII编码:A3B1,对应字:宽x高=12x12,画布:宽W=12 高H=16,共24字节*/
            0x00,
            0x00,
            0x0C,
            0x00,
            0x1C,
            0x00,
            0x3C,
            0x00,
            0x0C,
            0x00,
            0x0C,
            0x00,
            0x0C,
            0x00,
            0x0C,
            0x00,
            0x0C,
            0x00,
            0x3F,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
        },
        {
            /*-- ID:10,字符:"２",ASCII编码:A3B2,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x00,
            0x00,
            0x3E,
            0x00,
            0x63,
            0x00,
            0x03,
            0x00,
            0x06,
            0x00,
            0x0C,
            0x00,
            0x18,
            0x00,
            0x30,
            0x00,
            0x63,
            0x00,
            0x7F,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
        },
        {
            /*-- ID:11,字符:"３",ASCII编码:A3B3,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x00,
            0x00,
            0x3E,
            0x00,
            0x63,
            0x00,
            0x03,
            0x00,
            0x03,
            0x00,
            0x1E,
            0x00,
            0x03,
            0x00,
            0x03,
            0x00,
            0x63,
            0x00,
            0x3E,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
        },
        {
            /*-- ID:12,字符:"４",ASCII编码:A3B4,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x00,
            0x00,
            0x06,
            0x00,
            0x0E,
            0x00,
            0x1E,
            0x00,
            0x36,
            0x00,
            0x66,
            0x00,
            0x7F,
            0x00,
            0x06,
            0x00,
            0x06,
            0x00,
            0x0F,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
        },
        {
            /*-- ID:13,字符:"南",ASCII编码:C4CF,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x04,
            0x00,
            0x04,
            0x20,
            0xFF,
            0xF0,
            0x04,
            0x00,
            0x7F,
            0xE0,
            0x49,
            0x20,
            0x5F,
            0xA0,
            0x44,
            0x20,
            0x5F,
            0xA0,
            0x44,
            0x20,
            0x44,
            0xA0,
            0x44,
            0x40,
        },
        {
            /*-- ID:14,字符:"北",ASCII编码:B1B1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x09,
            0x00,
            0x09,
            0x00,
            0x09,
            0x20,
            0x79,
            0x40,
            0x09,
            0x80,
            0x09,
            0x00,
            0x09,
            0x00,
            0x09,
            0x00,
            0x39,
            0x10,
            0xC9,
            0x10,
            0x09,
            0x10,
            0x08,
            0xF0,
        },
        {
            /*-- ID:15,字符:"【",ASCII编码:A1BE,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x00,
            0x00,
            0x03,
            0xE0,
            0x03,
            0xC0,
            0x03,
            0x80,
            0x03,
            0x80,
            0x03,
            0x00,
            0x03,
            0x00,
            0x03,
            0x80,
            0x03,
            0x80,
            0x03,
            0xC0,
            0x03,
            0xE0,
            0x00,
            0x00,
        },
        {
            /*-- ID:16,字符:"】",ASCII编码:A1BF,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x00,
            0x00,
            0x7C,
            0x00,
            0x3C,
            0x00,
            0x1C,
            0x00,
            0x1C,
            0x00,
            0x0C,
            0x00,
            0x0C,
            0x00,
            0x1C,
            0x00,
            0x1C,
            0x00,
            0x3C,
            0x00,
            0x7C,
            0x00,
            0x00,
            0x00,
        },
        {
            /*-- ID:17,字符:"东",ASCII编码:B6AB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x04,
            0x00,
            0x04,
            0x20,
            0xFF,
            0xF0,
            0x0A,
            0x00,
            0x12,
            0x00,
            0x22,
            0x40,
            0x7F,
            0xE0,
            0x12,
            0x80,
            0x12,
            0x40,
            0x22,
            0x20,
            0x4A,
            0x20,
            0x04,
            0x00,
        },
        {/*-- ID:18,字符:"西",ASCII编码:CEF7,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
         0x00, 0x20, 0xFF, 0xF0, 0x09, 0x00, 0x7F, 0xE0, 0x49, 0x20, 0x49, 0x20, 0x49, 0x20, 0x51, 0xE0,
         0x60, 0x20, 0x40, 0x20, 0x7F, 0xE0, 0x40, 0x20}};

    ssd1306_Fill(Black);
    ssd1306_DrawRegion(2 * W, 0, W, H, fonts[13], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(3 * W, 0, W, H, fonts[14], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(4 * W, 0, W, H, fonts[15], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(5 * W, 0, W, H, fonts[9], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(6 * W, 0, W, H, fonts[16], sizeof(fonts[0]), S);

    ssd1306_DrawRegion(2 * W, 45, W, H, fonts[17], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(3 * W, 45, W, H, fonts[18], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(4 * W, 45, W, H, fonts[15], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(5 * W, 45, W, H, fonts[10], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(6 * W, 45, W, H, fonts[16], sizeof(fonts[0]), S);
    for (size_t i = 0; i < 4; i++)
    {
        ssd1306_DrawRegion(i * W, 25, W, H, fonts[i], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
    }
    ssd1306_DrawRegion(4 * W, 25, W, H, fonts[trfdirnum + 8], sizeof(fonts[0]), S);
    ssd1306_SetCursor(4 * W, 27);

    // ssd1306_DrawString("1", Font_7x10, White);
    for (size_t i = 5; i < 9; i++)
    {
        ssd1306_DrawRegion(i * W, 25, W, H, fonts[i], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
    }
    ssd1306_UpdateScreen();
    sleep(DELAY_1S);
}

// 调整周期
void lightsecwnum()
{
    const uint32_t W = 12, H = 12, S = 16;
    uint8_t fonts[][24] =
        {
            /* [字库]：[HZK1212宋体] [数据排列]:从左到右从上到下 [取模方式]:横向8点左高位 [正负反色]:否 [去掉重复后]共9个字符
[总字符库]："请输入周期：红灯绿"*/
            {
                /*-- ID:0,字符:"请",ASCII编码:C7EB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x01,
                0x20,
                0x4F,
                0xF0,
                0x21,
                0x00,
                0x07,
                0xE0,
                0xE1,
                0x00,
                0x2F,
                0xF0,
                0x24,
                0x20,
                0x27,
                0xE0,
                0x2C,
                0x20,
                0x37,
                0xE0,
                0x24,
                0x20,
                0x04,
                0x60,
            },
            {
                /*-- ID:1,字符:"输",ASCII编码:CAE4,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x21,
                0x00,
                0x21,
                0x80,
                0xF2,
                0x40,
                0x45,
                0xB0,
                0xA8,
                0x00,
                0xF7,
                0x10,
                0x25,
                0x50,
                0x37,
                0x50,
                0x65,
                0x50,
                0xA7,
                0x50,
                0x25,
                0x10,
                0x25,
                0x30,
            },
            {
                /*-- ID:2,字符:"入",ASCII编码:C8EB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x04,
                0x00,
                0x04,
                0x00,
                0x02,
                0x00,
                0x02,
                0x00,
                0x02,
                0x00,
                0x05,
                0x00,
                0x05,
                0x00,
                0x08,
                0x80,
                0x10,
                0x80,
                0x20,
                0x40,
                0xC0,
                0x30,
                0x00,
                0x00,
            },
            {
                /*-- ID:3,字符:"周",ASCII编码:D6DC,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x3F,
                0xE0,
                0x22,
                0x20,
                0x2F,
                0xA0,
                0x22,
                0x20,
                0x3F,
                0xE0,
                0x20,
                0x20,
                0x2F,
                0xA0,
                0x28,
                0xA0,
                0x4F,
                0xA0,
                0x48,
                0xA0,
                0x40,
                0x20,
                0x80,
                0xE0,
            },
            {
                /*-- ID:4,字符:"期",ASCII编码:C6DA,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x48,
                0x10,
                0x49,
                0xF0,
                0xFD,
                0x10,
                0x49,
                0x10,
                0x79,
                0xF0,
                0x49,
                0x10,
                0x79,
                0x10,
                0x49,
                0xF0,
                0xFD,
                0x10,
                0x29,
                0x10,
                0x42,
                0x50,
                0x84,
                0x20,
            },
            {
                /*-- ID:5,字符:"：",ASCII编码:A3BA,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x00,
                0x00,
                0x30,
                0x00,
                0x30,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x30,
                0x00,
                0x30,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:6,字符:"红",ASCII编码:BAEC,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x10,
                0x00,
                0x10,
                0x20,
                0x27,
                0xF0,
                0x48,
                0x80,
                0xF8,
                0x80,
                0x10,
                0x80,
                0x20,
                0x80,
                0x78,
                0x80,
                0xC0,
                0x80,
                0x18,
                0xA0,
                0xE7,
                0xF0,
                0x00,
                0x00,
            },
            {
                /*-- ID:7,字符:"灯",ASCII编码:B5C6,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x20,
                0x20,
                0x27,
                0xF0,
                0x20,
                0x40,
                0xA8,
                0x40,
                0xB0,
                0x40,
                0xA0,
                0x40,
                0x20,
                0x40,
                0x20,
                0x40,
                0x30,
                0x40,
                0x48,
                0x40,
                0x45,
                0x40,
                0x80,
                0x80,
            },
            {/*-- ID:8,字符:"绿",ASCII编码:C2CC,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
             0x27, 0xC0, 0x20, 0x40, 0x47, 0xC0, 0x90, 0x40, 0xFF, 0xF0, 0x21, 0x00, 0x49, 0x60, 0xE5, 0x80,
             0x13, 0x40, 0xED, 0x30, 0x01, 0x00, 0x03, 0x00},
            {
                /*-- ID:9,字符:"０",ASCII编码:A3B0,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x3E,
                0x00,
                0x63,
                0x00,
                0x67,
                0x00,
                0x6F,
                0x00,
                0x7B,
                0x00,
                0x73,
                0x00,
                0x63,
                0x00,
                0x63,
                0x00,
                0x3E,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:10,字符:"１",ASCII编码:A3B1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x0C,
                0x00,
                0x1C,
                0x00,
                0x3C,
                0x00,
                0x0C,
                0x00,
                0x0C,
                0x00,
                0x0C,
                0x00,
                0x0C,
                0x00,
                0x0C,
                0x00,
                0x3F,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:11,字符:"２",ASCII编码:A3B2,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x3E,
                0x00,
                0x63,
                0x00,
                0x03,
                0x00,
                0x06,
                0x00,
                0x0C,
                0x00,
                0x18,
                0x00,
                0x30,
                0x00,
                0x63,
                0x00,
                0x7F,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:12,字符:"３",ASCII编码:A3B3,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x3E,
                0x00,
                0x63,
                0x00,
                0x03,
                0x00,
                0x03,
                0x00,
                0x1E,
                0x00,
                0x03,
                0x00,
                0x03,
                0x00,
                0x63,
                0x00,
                0x3E,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:13,字符:"４",ASCII编码:A3B4,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x06,
                0x00,
                0x0E,
                0x00,
                0x1E,
                0x00,
                0x36,
                0x00,
                0x66,
                0x00,
                0x7F,
                0x00,
                0x06,
                0x00,
                0x06,
                0x00,
                0x0F,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:14,字符:"５",ASCII编码:A3B5,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x7F,
                0x00,
                0x60,
                0x00,
                0x60,
                0x00,
                0x60,
                0x00,
                0x7E,
                0x00,
                0x03,
                0x00,
                0x03,
                0x00,
                0x63,
                0x00,
                0x3E,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:15,字符:"６",ASCII编码:A3B6,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x1C,
                0x00,
                0x30,
                0x00,
                0x60,
                0x00,
                0x60,
                0x00,
                0x7E,
                0x00,
                0x63,
                0x00,
                0x63,
                0x00,
                0x63,
                0x00,
                0x3E,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:16,字符:"７",ASCII编码:A3B7,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x7F,
                0x00,
                0x63,
                0x00,
                0x03,
                0x00,
                0x06,
                0x00,
                0x0C,
                0x00,
                0x18,
                0x00,
                0x18,
                0x00,
                0x18,
                0x00,
                0x18,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:17,字符:"８",ASCII编码:A3B8,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x3E,
                0x00,
                0x63,
                0x00,
                0x63,
                0x00,
                0x63,
                0x00,
                0x3E,
                0x00,
                0x63,
                0x00,
                0x63,
                0x00,
                0x63,
                0x00,
                0x3E,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {/*-- ID:18,字符:"９",ASCII编码:A3B9,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
             0x00, 0x00, 0x3E, 0x00, 0x63, 0x00, 0x63, 0x00, 0x63, 0x00, 0x3F, 0x00, 0x03, 0x00, 0x03, 0x00,
             0x06, 0x00, 0x3C, 0x00, 0x00, 0x00, 0x00, 0x00}};
    ssd1306_Fill(Black);
    for (size_t i = 0; i < 6; i++)
    {
        ssd1306_DrawRegion(i * W, 0, W, H, fonts[i], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
    }
    ssd1306_DrawRegion(0 * W, 30, W, H, fonts[6], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
    ssd1306_DrawRegion(1 * W, 30, W, H, fonts[5], sizeof(fonts[0]), S);

    ssd1306_DrawRegion(6 * W, 30, W, H, fonts[8], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(7 * W, 30, W, H, fonts[5], sizeof(fonts[0]), S);

    // 调控南北方向
    if (trfdirnum == 1)
    {
        int fir_num = 0;
        int sec_num = 0;
        // red
        printf("请输入调整红灯周期\n");

        // redperiod = enternumbers_period();
        // redperiod=enternumbers_3();
        while (1)
        {
            int label = 0;
            fir_num = enternumbers_3();
            ssd1306_DrawRegion(2 * W, 30, W, H, fonts[fir_num % 10 + 9], sizeof(fonts[0]), S);
            ssd1306_UpdateScreen();
            while (1)
            {
                keyboardtask();
                if (button == '#')
                {
                    label = 1;
                    button = '@';
                    break;
                }
                else if (button == '*')
                {
                    label = 0;
                    ssd1306_DrawRegion(2 * W, 30, W, H, font_black, sizeof(font_black), S);
                    ssd1306_UpdateScreen();
                    button = '@';
                    break;
                }
            }
            if (label == 1)
                break;
        }
        while (1)
        {
            int label = 0;
            sec_num = enternumbers_3();
            ssd1306_DrawRegion(3 * W, 30, W, H, fonts[sec_num % 10 + 9], sizeof(fonts[0]), S);
            ssd1306_UpdateScreen();
            while (1)
            {
                keyboardtask();
                if (button == '#')
                {
                    label = 1;
                    button = '@';
                    break;
                }
                else if (button == '*')
                {
                    label = 0;
                    ssd1306_DrawRegion(3 * W, 30, W, H, font_black, sizeof(font_black), S);
                    ssd1306_UpdateScreen();
                    button = '@';
                    break;
                }
            }
            if (label == 1)
                break;
        }

        redperiod = fir_num * 10 + sec_num;
        sprintf(chredperiod, "%d", redperiod);
        printf("原来的changelights%s\n", changelights);
        if (redperiod < 10)
        {
            changelights[0] = '0';
            changelights[6] = '0';
        }
        else
        {
            changelights[0] = chredperiod[0];
            changelights[6] = chredperiod[0];
        }
        // ssd1306_DrawRegion(2 * W, 30, W, H, fonts[redperiod / 10 % 10 + 9], sizeof(fonts[0]), S);
        if (redperiod < 10)
        {
            changelights[1] = chredperiod[0];
            changelights[7] = chredperiod[0];
        }
        else
        {
            changelights[1] = chredperiod[1];
            changelights[7] = chredperiod[1];
        }
        ssd1306_DrawRegion(3 * W, 30, W, H, fonts[redperiod % 10 + 9], sizeof(fonts[0]), S);
        printf("改了红的changelights%s\n", changelights);
        // green

        printf("请输入调整绿灯周期\n");
        fir_num = 0;
        sec_num = 0;
        while (1)
        {
            int label = 0;
            fir_num = enternumbers_3();
            ssd1306_DrawRegion(8 * W, 30, W, H, fonts[fir_num % 10 + 9], sizeof(fonts[0]), S);
            ssd1306_UpdateScreen();
            while (1)
            {
                keyboardtask();
                if (button == '#')
                {
                    label = 1;
                    button = '@';
                    break;
                }
                else if (button == '*')
                {
                    label = 0;
                    ssd1306_DrawRegion(8 * W, 30, W, H, font_black, sizeof(font_black), S);
                    ssd1306_UpdateScreen();
                    button = '@';
                    break;
                }
            }
            if (label == 1)
                break;
        }
        while (1)
        {
            int label = 0;
            sec_num = enternumbers_3();
            ssd1306_DrawRegion(9 * W, 30, W, H, fonts[sec_num % 10 + 9], sizeof(fonts[0]), S);
            ssd1306_UpdateScreen();
            while (1)
            {
                keyboardtask();
                if (button == '#')
                {
                    label = 1;
                    button = '@';
                    break;
                }
                else if (button == '*')
                {
                    label = 0;
                    ssd1306_DrawRegion(9 * W, 30, W, H, font_black, sizeof(font_black), S);
                    ssd1306_UpdateScreen();
                    button = '@';
                    break;
                }
            }
            if (label == 1)
                break;
        }

        greenperiod = fir_num * 10 + sec_num;
        // greenperiod = enternumbers_period();
        sprintf(chgreenperiod, "%d", greenperiod);
        if (greenperiod < 10)
        {
            changelights[3] = '0';
            changelights[9] = '0';
        }
        else
        {
            changelights[3] = chgreenperiod[0];
            changelights[9] = chgreenperiod[0];
        }
        // ssd1306_DrawRegion(8 * W, 30, W, H, fonts[greenperiod / 10 % 10 + 9], sizeof(fonts[0]), S);
        //  keyboardtask();
        if (greenperiod < 10)
        {
            changelights[4] = chgreenperiod[0];
            changelights[10] = chgreenperiod[0];
        }
        else
        {
            changelights[4] = chgreenperiod[1];
            changelights[10] = chgreenperiod[1];
        }
        // ssd1306_DrawRegion(9 * W, 30, W, H, fonts[greenperiod % 10 + 9], sizeof(fonts[0]), S);
        printf("改了绿的changelights%s\n", changelights);
        // printf("发送的changelights%s\n", changelights);
    }
    else if (trfdirnum == 2) // 调整东西方向
    {
        int fir_num = 0;
        int sec_num = 0;
        // red
        printf("请输入调整红灯周期\n");
        while (1)
        {
            int label = 0;
            fir_num = enternumbers_3();
            ssd1306_DrawRegion(2 * W, 30, W, H, fonts[fir_num % 10 + 9], sizeof(fonts[0]), S);
            ssd1306_UpdateScreen();
            while (1)
            {
                keyboardtask();
                if (button == '#')
                {
                    label = 1;
                    button = '@';
                    break;
                }
                else if (button == '*')
                {
                    label = 0;
                    ssd1306_DrawRegion(2 * W, 30, W, H, font_black, sizeof(font_black), S);
                    ssd1306_UpdateScreen();
                    button = '@';
                    break;
                }
            }
            if (label == 1)
                break;
        }
        while (1)
        {
            int label = 0;
            sec_num = enternumbers_3();
            ssd1306_DrawRegion(3 * W, 30, W, H, fonts[sec_num % 10 + 9], sizeof(fonts[0]), S);
            ssd1306_UpdateScreen();
            while (1)
            {
                keyboardtask();
                if (button == '#')
                {
                    label = 1;
                    button = '@';
                    break;
                }
                else if (button == '*')
                {
                    label = 0;
                    ssd1306_DrawRegion(3 * W, 30, W, H, font_black, sizeof(font_black), S);
                    ssd1306_UpdateScreen();
                    button = '@';
                    break;
                }
            }
            if (label == 1)
                break;
        }

        redperiod = fir_num * 10 + sec_num;
        sprintf(chredperiod, "%d", redperiod);
        printf("原来的changelights%s\n", changelights);
        if (redperiod < 10)
        {
            changelights[12] = '0';
            changelights[18] = '0';
        }
        else
        {
            changelights[12] = chredperiod[0];
            changelights[18] = chredperiod[0];
        }
        // ssd1306_DrawRegion(2 * W, 30, W, H, fonts[redperiod / 10 % 10 + 9], sizeof(fonts[0]), S);
        if (redperiod < 10)
        {
            changelights[13] = chredperiod[0];
            changelights[19] = chredperiod[0];
        }
        else
        {
            changelights[13] = chredperiod[1];
            changelights[19] = chredperiod[1];
        }
        // ssd1306_DrawRegion(3 * W, 30, W, H, fonts[redperiod % 10 + 9], sizeof(fonts[0]), S);
        printf("改了红的changelights%s\n", changelights);
        // green
        fir_num = 0;
        sec_num = 0;
        printf("请输入调整绿灯周期\n");
        while (1)
        {
            int label = 0;
            fir_num = enternumbers_3();
            ssd1306_DrawRegion(8 * W, 30, W, H, fonts[fir_num % 10 + 9], sizeof(fonts[0]), S);
            ssd1306_UpdateScreen();
            while (1)
            {
                keyboardtask();
                if (button == '#')
                {
                    label = 1;
                    button = '@';
                    break;
                }
                else if (button == '*')
                {
                    label = 0;
                    ssd1306_DrawRegion(8 * W, 30, W, H, font_black, sizeof(font_black), S);
                    ssd1306_UpdateScreen();
                    button = '@';
                    break;
                }
            }
            if (label == 1)
                break;
        }
        while (1)
        {
            int label = 0;
            sec_num = enternumbers_3();
            ssd1306_DrawRegion(9 * W, 30, W, H, fonts[sec_num % 10 + 9], sizeof(fonts[0]), S);
            ssd1306_UpdateScreen();
            while (1)
            {
                keyboardtask();
                if (button == '#')
                {
                    label = 1;
                    button = '@';
                    break;
                }
                else if (button == '*')
                {
                    label = 0;
                    ssd1306_DrawRegion(9 * W, 30, W, H, font_black, sizeof(font_black), S);
                    ssd1306_UpdateScreen();
                    button = '@';
                    break;
                }
            }
            if (label == 1)
                break;
        }

        greenperiod = fir_num * 10 + sec_num;
        // greenperiod = enternumbers_period();
        sprintf(chgreenperiod, "%d", greenperiod);
        if (greenperiod < 10)
        {
            changelights[15] = '0';
            changelights[21] = '0';
        }
        else
        {
            changelights[15] = chgreenperiod[0];
            changelights[21] = chgreenperiod[0];
        }
        // ssd1306_DrawRegion(8 * W, 30, W, H, fonts[greenperiod / 10 % 10 + 9], sizeof(fonts[0]), S);
        //  keyboardtask();
        if (greenperiod < 10)
        {
            changelights[16] = chgreenperiod[0];
            changelights[22] = chgreenperiod[0];
        }
        else
        {
            changelights[16] = chgreenperiod[1];
            changelights[22] = chgreenperiod[1];
        }
        // ssd1306_DrawRegion(9 * W, 30, W, H, fonts[greenperiod % 10 + 9], sizeof(fonts[0]), S);
        printf("改了绿的changelights%s\n", changelights);
        // printf("发送的changelights%s\n", changelights);
    }

    if (crsrdirnum == 1)
    {
        send(traffic_1, changelights, strlen(changelights), 0);
        crsrdirnum = 0;
    }
    else if (crsrdirnum == 2)
    {
        send(traffic_2, changelights, strlen(changelights), 0);
        crsrdirnum = 0;
    }
    else if (crsrdirnum == 3)
    {
        send(traffic_3, changelights, strlen(changelights), 0);
        crsrdirnum = 0;
    }
    else if (crsrdirnum == 4)
    {
        send(traffic_4, changelights, strlen(changelights), 0);
        crsrdirnum = 0;
    }
    ssd1306_UpdateScreen();
    sleep(DELAY_1S);
    sleep(1);
    trfdirnum = 0;
    //strcpy(changelights, initlights);
    adjustingnow();
}

void lightsec()
{
    const uint32_t W = 12, H = 12, S = 16;
    uint8_t fonts[][24] =
        {
            /* [字库]：[HZK1212宋体] [数据排列]:从左到右从上到下 [取模方式]:横向8点左高位 [正负反色]:否 [去掉重复后]共9个字符
[总字符库]："请输入周期：红灯绿"*/
            {
                /*-- ID:0,字符:"请",ASCII编码:C7EB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x01,
                0x20,
                0x4F,
                0xF0,
                0x21,
                0x00,
                0x07,
                0xE0,
                0xE1,
                0x00,
                0x2F,
                0xF0,
                0x24,
                0x20,
                0x27,
                0xE0,
                0x2C,
                0x20,
                0x37,
                0xE0,
                0x24,
                0x20,
                0x04,
                0x60,
            },
            {
                /*-- ID:1,字符:"输",ASCII编码:CAE4,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x21,
                0x00,
                0x21,
                0x80,
                0xF2,
                0x40,
                0x45,
                0xB0,
                0xA8,
                0x00,
                0xF7,
                0x10,
                0x25,
                0x50,
                0x37,
                0x50,
                0x65,
                0x50,
                0xA7,
                0x50,
                0x25,
                0x10,
                0x25,
                0x30,
            },
            {
                /*-- ID:2,字符:"入",ASCII编码:C8EB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x04,
                0x00,
                0x04,
                0x00,
                0x02,
                0x00,
                0x02,
                0x00,
                0x02,
                0x00,
                0x05,
                0x00,
                0x05,
                0x00,
                0x08,
                0x80,
                0x10,
                0x80,
                0x20,
                0x40,
                0xC0,
                0x30,
                0x00,
                0x00,
            },
            {
                /*-- ID:3,字符:"周",ASCII编码:D6DC,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x3F,
                0xE0,
                0x22,
                0x20,
                0x2F,
                0xA0,
                0x22,
                0x20,
                0x3F,
                0xE0,
                0x20,
                0x20,
                0x2F,
                0xA0,
                0x28,
                0xA0,
                0x4F,
                0xA0,
                0x48,
                0xA0,
                0x40,
                0x20,
                0x80,
                0xE0,
            },
            {
                /*-- ID:4,字符:"期",ASCII编码:C6DA,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x48,
                0x10,
                0x49,
                0xF0,
                0xFD,
                0x10,
                0x49,
                0x10,
                0x79,
                0xF0,
                0x49,
                0x10,
                0x79,
                0x10,
                0x49,
                0xF0,
                0xFD,
                0x10,
                0x29,
                0x10,
                0x42,
                0x50,
                0x84,
                0x20,
            },
            {
                /*-- ID:5,字符:"：",ASCII编码:A3BA,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x00,
                0x00,
                0x30,
                0x00,
                0x30,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x30,
                0x00,
                0x30,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:6,字符:"红",ASCII编码:BAEC,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x10,
                0x00,
                0x10,
                0x20,
                0x27,
                0xF0,
                0x48,
                0x80,
                0xF8,
                0x80,
                0x10,
                0x80,
                0x20,
                0x80,
                0x78,
                0x80,
                0xC0,
                0x80,
                0x18,
                0xA0,
                0xE7,
                0xF0,
                0x00,
                0x00,
            },
            {
                /*-- ID:7,字符:"灯",ASCII编码:B5C6,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x20,
                0x20,
                0x27,
                0xF0,
                0x20,
                0x40,
                0xA8,
                0x40,
                0xB0,
                0x40,
                0xA0,
                0x40,
                0x20,
                0x40,
                0x20,
                0x40,
                0x30,
                0x40,
                0x48,
                0x40,
                0x45,
                0x40,
                0x80,
                0x80,
            },
            {/*-- ID:8,字符:"绿",ASCII编码:C2CC,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
             0x27, 0xC0, 0x20, 0x40, 0x47, 0xC0, 0x90, 0x40, 0xFF, 0xF0, 0x21, 0x00, 0x49, 0x60, 0xE5, 0x80,
             0x13, 0x40, 0xED, 0x30, 0x01, 0x00, 0x03, 0x00}};
    ssd1306_Fill(Black);
    for (size_t i = 0; i < 6; i++)
    {
        ssd1306_DrawRegion(i * W, 0, W, H, fonts[i], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
    }
    ssd1306_DrawRegion(0 * W, 30, W, H, fonts[6], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
    ssd1306_DrawRegion(1 * W, 30, W, H, fonts[5], sizeof(fonts[0]), S);

    ssd1306_DrawRegion(6 * W, 30, W, H, fonts[8], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(7 * W, 30, W, H, fonts[5], sizeof(fonts[0]), S);

    ssd1306_UpdateScreen();
}

void humanadjust()
{
    // TestDrawChinese1();
    //  sleep(5);
    int choose = 0;
    choose = autoorhumman(); // 选择页面(自动或者手动？)
    if (choose == 1)
    {
        autoadjust();
    }
    else if (choose == 2)
    {
        entercrsroads(); // 选择路口页面（显示）
        crsrdwnum();     // 卡住循环等待输入路口号
        sleep(1);
        trfdirection(); // 选择路口方向页面（显示）
        trfdirwnum();   // 卡住选择等待输入方向号
        sleep(1);
        choose=0;
        choose=spcorhuman();
        if(choose==1){
        spcadjust();
        }else if(choose==2){
        lightsec();     // 输入周期页面（显示）
        lightsecwnum(); // 修改周期时间
        sleep(2); 
        }
    }
}
/******************************************人工手动调整秒数*********************************************************/

void functionpage()
{
    const uint32_t W = 12, H = 12, S = 16;
    uint8_t fonts[][24] =
        {
            /* [字库]：[HZK1212宋体] [数据排列]:从左到右从上到下 [取模方式]:横向8点左高位 [正负反色]:否 [去掉重复后]共19个字符
    [总字符库]："请选择功能：应急导航【Ａ】调整信号灯Ｂ"*/

            /*-- ID:0,字符:"请",ASCII编码:C7EB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            {
                0x01,
                0x20,
                0x4F,
                0xF0,
                0x21,
                0x00,
                0x07,
                0xE0,
                0xE1,
                0x00,
                0x2F,
                0xF0,
                0x24,
                0x20,
                0x27,
                0xE0,
                0x2C,
                0x20,
                0x37,
                0xE0,
                0x24,
                0x20,
                0x04,
                0x60,
            },
            {
                /*-- ID:1,字符:"选",ASCII编码:D1A1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x01,
                0x00,
                0x45,
                0x40,
                0x27,
                0xE0,
                0x09,
                0x00,
                0x01,
                0x20,
                0xEF,
                0xF0,
                0x22,
                0x80,
                0x22,
                0x90,
                0x24,
                0x90,
                0x28,
                0x70,
                0x50,
                0x00,
                0x8F,
                0xF0,
            },
            {
                /*-- ID:2,字符:"择",ASCII编码:D4F1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x27,
                0xE0,
                0x22,
                0x40,
                0xFA,
                0x80,
                0x21,
                0x00,
                0x26,
                0xC0,
                0x39,
                0x30,
                0xE7,
                0xC0,
                0x21,
                0x00,
                0x2F,
                0xF0,
                0x21,
                0x00,
                0xA1,
                0x00,
                0x41,
                0x00,
            },
            {
                /*-- ID:3,字符:"功",ASCII编码:B9A6,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x01,
                0x00,
                0x11,
                0x00,
                0xF9,
                0x20,
                0x27,
                0xF0,
                0x21,
                0x20,
                0x21,
                0x20,
                0x21,
                0x20,
                0x39,
                0x20,
                0xC2,
                0x20,
                0x04,
                0x20,
                0x08,
                0xA0,
                0x30,
                0x40,
            },
            {
                /*-- ID:4,字符:"能",ASCII编码:C4DC,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x11,
                0x00,
                0x21,
                0x60,
                0x49,
                0x80,
                0xFD,
                0x10,
                0x05,
                0xF0,
                0x78,
                0x00,
                0x49,
                0x00,
                0x79,
                0x60,
                0x49,
                0x80,
                0x79,
                0x10,
                0x49,
                0x10,
                0x58,
                0xF0,
            },
            {
                /*-- ID:5,字符:"：",ASCII编码:A3BA,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x00,
                0x00,
                0x30,
                0x00,
                0x30,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x30,
                0x00,
                0x30,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:6,字符:"应",ASCII编码:D3A6,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x04,
                0x00,
                0x02,
                0x20,
                0x7F,
                0xF0,
                0x40,
                0x00,
                0x44,
                0x40,
                0x54,
                0x40,
                0x52,
                0x40,
                0x4A,
                0x80,
                0x48,
                0x80,
                0x41,
                0x00,
                0x40,
                0x20,
                0xBF,
                0xF0,
            },
            {
                /*-- ID:7,字符:"急",ASCII编码:BCB1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x08,
                0x00,
                0x1F,
                0x00,
                0x22,
                0x40,
                0x7F,
                0xE0,
                0x80,
                0x40,
                0x3F,
                0xC0,
                0x00,
                0x40,
                0x3F,
                0xC0,
                0x04,
                0x00,
                0x52,
                0x20,
                0x90,
                0x90,
                0x0F,
                0x80,
            },
            {
                /*-- ID:8,字符:"导",ASCII编码:B5BC,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x20,
                0x40,
                0x3F,
                0xC0,
                0x20,
                0x40,
                0x3F,
                0xC0,
                0x20,
                0x20,
                0x1F,
                0xE0,
                0x00,
                0x80,
                0xFF,
                0xF0,
                0x10,
                0x80,
                0x08,
                0x80,
                0x02,
                0x80,
                0x01,
                0x00,
            },
            {
                /*-- ID:9,字符:"航",ASCII编码:BABD,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x11,
                0x00,
                0x20,
                0x80,
                0x7F,
                0xF0,
                0x48,
                0x00,
                0x69,
                0xC0,
                0x49,
                0x40,
                0xF9,
                0x40,
                0x49,
                0x40,
                0x69,
                0x40,
                0x49,
                0x50,
                0x4A,
                0x50,
                0x9A,
                0x30,
            },
            {
                /*-- ID:10,字符:"【",ASCII编码:A1BE,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x03,
                0xE0,
                0x03,
                0xC0,
                0x03,
                0x80,
                0x03,
                0x80,
                0x03,
                0x00,
                0x03,
                0x00,
                0x03,
                0x80,
                0x03,
                0x80,
                0x03,
                0xC0,
                0x03,
                0xE0,
                0x00,
                0x00,
            },
            {
                /*-- ID:11,字符:"Ａ",ASCII编码:A3C1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x08,
                0x00,
                0x1C,
                0x00,
                0x36,
                0x00,
                0x63,
                0x00,
                0x63,
                0x00,
                0x7F,
                0x00,
                0x63,
                0x00,
                0x63,
                0x00,
                0x63,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:12,字符:"】",ASCII编码:A1BF,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x7C,
                0x00,
                0x3C,
                0x00,
                0x1C,
                0x00,
                0x1C,
                0x00,
                0x0C,
                0x00,
                0x0C,
                0x00,
                0x1C,
                0x00,
                0x1C,
                0x00,
                0x3C,
                0x00,
                0x7C,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:13,字符:"调",ASCII编码:B5F7,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x40,
                0x20,
                0x2F,
                0xF0,
                0x29,
                0x20,
                0x0B,
                0xA0,
                0xC9,
                0x20,
                0x4F,
                0xE0,
                0x48,
                0x20,
                0x5B,
                0xA0,
                0x6A,
                0xA0,
                0x4B,
                0xA0,
                0x10,
                0x20,
                0x20,
                0x60,
            },
            {
                /*-- ID:14,字符:"整",ASCII编码:D5FB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x10,
                0x80,
                0xFE,
                0x80,
                0x55,
                0xF0,
                0x7D,
                0x20,
                0x30,
                0xC0,
                0x59,
                0x20,
                0x92,
                0x10,
                0x7F,
                0xE0,
                0x04,
                0x00,
                0x17,
                0xC0,
                0x14,
                0x00,
                0xFF,
                0xF0,
            },
            {
                /*-- ID:15,字符:"信",ASCII编码:D0C5,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x12,
                0x00,
                0x11,
                0x20,
                0x2F,
                0xF0,
                0x20,
                0x00,
                0x67,
                0xE0,
                0xA0,
                0x00,
                0x27,
                0xE0,
                0x20,
                0x00,
                0x27,
                0xE0,
                0x24,
                0x20,
                0x27,
                0xE0,
                0x24,
                0x20,
            },
            {
                /*-- ID:16,字符:"号",ASCII编码:BAC5,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x3F,
                0xC0,
                0x20,
                0x40,
                0x20,
                0x40,
                0x3F,
                0xC0,
                0x00,
                0x20,
                0xFF,
                0xF0,
                0x08,
                0x00,
                0x1F,
                0xC0,
                0x00,
                0x40,
                0x00,
                0x80,
                0x04,
                0x80,
                0x03,
                0x00,
            },
            {
                /*-- ID:17,字符:"灯",ASCII编码:B5C6,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x20,
                0x20,
                0x27,
                0xF0,
                0x20,
                0x40,
                0xA8,
                0x40,
                0xB0,
                0x40,
                0xA0,
                0x40,
                0x20,
                0x40,
                0x20,
                0x40,
                0x30,
                0x40,
                0x48,
                0x40,
                0x45,
                0x40,
                0x80,
                0x80,
            },
            {/*-- ID:18,字符:"Ｂ",ASCII编码:A3C2,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
             0x00, 0x00, 0x7E, 0x00, 0x33, 0x00, 0x33, 0x00, 0x33, 0x00, 0x3E, 0x00, 0x33, 0x00, 0x33, 0x00,
             0x33, 0x00, 0x7E, 0x00, 0x00, 0x00, 0x00, 0x00}};
    ssd1306_Fill(Black);
    for (size_t i = 0; i < 6; i++)
    {
        ssd1306_DrawRegion(i * W, 0, W, H, fonts[i], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
    }
    for (size_t i = 0; i < 7; i++)
    {
        ssd1306_DrawRegion(i * W, 20, W, H, fonts[i + 6], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
    }
    for (size_t i = 0; i < 5; i++)
    {
        ssd1306_DrawRegion(i * W, 40, W, H, fonts[i + 13], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
    }
    ssd1306_DrawRegion(5 * W, 40, W, H, fonts[10], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(6 * W, 40, W, H, fonts[18], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(7 * W, 40, W, H, fonts[12], sizeof(fonts[0]), S);
    ssd1306_UpdateScreen();
}

int get_final_des(int start_place, int end_place)
{
    if (start_place == 1 && (end_place == 8 || end_place == 7 || end_place == 6 || end_place == 5))
        return 1;
    if (start_place == 1 && (end_place == 3 || end_place == 4))
        return 2;
    if (start_place == 2 && (end_place == 3 || end_place == 4 || end_place == 5 || end_place == 6))
        return 2;
    if (start_place == 2 && (end_place == 8 || end_place == 7))
        return 1;
}

void control_light(int startplace, int endplace)
{
    char *s_control = "startcontrol";
    char *e_control = "endcontrol";
    char *over_nav = "over_navigate";
    // 学校--》写字楼/游乐园
    if (startplace == 1 && (endplace == 8 || endplace == 7))
    {
        send(traffic_1, s_control, strlen(s_control), 0);
        osDelay(10);
        send(traffic_4, s_control, strlen(s_control), 0);
        osDelay(10);
        // 等待路况反馈 变量nav_label
        int state = 0;
        while (1)
        {
            
            //强行退出导航
            keyboardtask();
            if(button == '#'){
                button='@';
                send(traffic_1, e_control, strlen(e_control), 0);
                osDelay(1);
                send(traffic_4, e_control, strlen(e_control), 0);
                osDelay(1);
                sendto(sockfd_udp, over_nav, strlen(over_nav), 0, (struct sockaddr *)&clientAddr_udp, sizeof(clientAddr_udp));
                break;
            }
            

            if (nav_label == 1 && state == 0)
            {
                send(traffic_1, e_control, strlen(e_control), 0);
                osDelay(1);
                state = 1;
            }
            else if (nav_label == 2 && state == 1)
            {
                send(traffic_4, e_control, strlen(e_control), 0);
                osDelay(1);
                break;
            }
            osDelay(20);
        }
        sendto(sockfd_udp, over_nav, strlen(over_nav), 0, (struct sockaddr *)&clientAddr_udp, sizeof(clientAddr_udp));
    }
    // 学校-》医院/银行
    else if (startplace == 1 && (endplace == 6 || endplace == 5))
    {
        send(traffic_1, s_control, strlen(s_control), 0);
        osDelay(10);
        send(traffic_3, s_control, strlen(s_control), 0);
        osDelay(10);
        send(traffic_4, s_control, strlen(s_control), 0);
        osDelay(10);
        int state = 0;

        while (1)
        {
            
            //强行退出导航
            keyboardtask();
            //enterword(&get_key);
            if(button == '#')
            {
                button='@';
                send(traffic_1, e_control, strlen(e_control), 0);
                osDelay(1);
                send(traffic_3, e_control, strlen(e_control), 0);
                osDelay(1);
                send(traffic_4, e_control, strlen(e_control), 0);
                osDelay(1);
                sendto(sockfd_udp, over_nav, strlen(over_nav), 0, (struct sockaddr *)&clientAddr_udp, sizeof(clientAddr_udp));
                break;
            }

            printf("nav_label=%d    state=%d\n",nav_label,state);
            
            if (nav_label == 1 && state==0)
            {
                printf("已发送终止1路口命令\n");
                send(traffic_1, e_control, strlen(e_control), 0);
                state=1;
                osDelay(10);
            }
            else if (nav_label == 3 && state==1)
            {
                printf("已发送终止4路口命令\n");
                send(traffic_4, e_control, strlen(e_control), 0);
                state=2;
                osDelay(10);
            }
            else if (nav_label == 4 && state == 2)
            {
                printf("已发送终止3路口命令\n");
                send(traffic_3, e_control, strlen(e_control), 0);
                osDelay(10);
                break;
            }
            osDelay(20);
        }
        sendto(sockfd_udp, over_nav, strlen(over_nav), 0, (struct sockaddr *)&clientAddr_udp, sizeof(clientAddr_udp));
    }
    // 学校-》酒店/科技馆
    else if (startplace == 1 && (endplace == 3 || endplace == 4))
    {
        send(traffic_1, s_control, strlen(s_control), 0);
        osDelay(1);
        send(traffic_2, s_control, strlen(s_control), 0);
        osDelay(1);

        int state = 0;
        while (1)
        {

            //强行退出导航
            keyboardtask();
            if(button == '#'){
                button='@';
                send(traffic_1, e_control, strlen(e_control), 0);
                osDelay(1);
                send(traffic_2, e_control, strlen(e_control), 0);
                osDelay(1);
                sendto(sockfd_udp, over_nav, strlen(over_nav), 0, (struct sockaddr *)&clientAddr_udp, sizeof(clientAddr_udp));
                break;
            }

            if (nav_label == 1 && state == 0)
            {
                send(traffic_1, e_control, strlen(e_control), 0);
                osDelay(1);
                state = 1;
            }
            else if (nav_label == 2 && state == 1)
            {
                send(traffic_2, e_control, strlen(e_control), 0);
                osDelay(1);
                break;
            }
            osDelay(20);
        }
        sendto(sockfd_udp, over_nav, strlen(over_nav), 0, (struct sockaddr *)&clientAddr_udp, sizeof(clientAddr_udp));
    }
    // 植物园-》写字楼/游乐园
    else if (startplace == 2 && (endplace == 8 || endplace == 7))
    {
        send(traffic_1, s_control, strlen(s_control), 0);
        osDelay(1);
        send(traffic_4, s_control, strlen(s_control), 0);
        osDelay(1);
        int state = 0;
        while (1)
        {
            //强行退出导航
            keyboardtask();
            if(button == '#'){
                button='@';
                send(traffic_1, e_control, strlen(e_control), 0);
                osDelay(1);
                send(traffic_4, e_control, strlen(e_control), 0);
                osDelay(1);
                sendto(sockfd_udp, over_nav, strlen(over_nav), 0, (struct sockaddr *)&clientAddr_udp, sizeof(clientAddr_udp));
                break;
            }

            if (nav_label == 1 && state == 0)
            {
                send(traffic_1, e_control, strlen(e_control), 0);
                osDelay(1);
                state = 1;
            }
            else if (nav_label == 2 && state == 1)
            {
                send(traffic_4, e_control, strlen(e_control), 0);
                osDelay(1);
                break;
            }
            osDelay(20);
        }
        sendto(sockfd_udp, over_nav, strlen(over_nav), 0, (struct sockaddr *)&clientAddr_udp, sizeof(clientAddr_udp));
    }
    // 植物园-》医院/银行
    else if (startplace == 2 && (endplace == 6 || endplace == 5))
    {
        send(traffic_1, s_control, strlen(s_control), 0);
        osDelay(1);
        send(traffic_2, s_control, strlen(s_control), 0);
        osDelay(1);
        send(traffic_3, s_control, strlen(s_control), 0);
        osDelay(1);

        int state = 0;
        while (1)
        {
            //强行退出导航
            keyboardtask();
            //enterword(&get_key);
            if(button == '#')
            {
                button='@';
                send(traffic_1, e_control, strlen(e_control), 0);
                osDelay(1);
                send(traffic_3, e_control, strlen(e_control), 0);
                osDelay(1);
                send(traffic_2, e_control, strlen(e_control), 0);
                osDelay(1);
                sendto(sockfd_udp, over_nav, strlen(over_nav), 0, (struct sockaddr *)&clientAddr_udp, sizeof(clientAddr_udp));
                break;
            }

            if (nav_label == 1 && state == 0)
            {
                send(traffic_1, e_control, strlen(e_control), 0);
                osDelay(1);
                state = 1;
            }
            else if (nav_label == 3 && state == 1)
            {
                send(traffic_2, e_control, strlen(e_control), 0);
                osDelay(1);
                state = 2;
            }
            else if (nav_label == 4 && state == 2)
            {
                send(traffic_3, e_control, strlen(e_control), 0);
                osDelay(1);
                break;
            }
            osDelay(20);
        }
        sendto(sockfd_udp, over_nav, strlen(over_nav), 0, (struct sockaddr *)&clientAddr_udp, sizeof(clientAddr_udp));
    }
    // 植物园-》酒店/科技馆
    else if (startplace == 2 && (endplace == 3 || endplace == 4))
    {
        send(traffic_1, s_control, strlen(s_control), 0);
        osDelay(1);
        send(traffic_2, s_control, strlen(s_control), 0);
        osDelay(1);
        int state = 0;
        while (1)
        {
            //强行退出导航
            //强行退出导航
            keyboardtask();
            //enterword(&get_key);
            if(button == '#')
            {
                button='@';
                send(traffic_1, e_control, strlen(e_control), 0);
                osDelay(1);
                send(traffic_2, e_control, strlen(e_control), 0);
                osDelay(1);
                sendto(sockfd_udp, over_nav, strlen(over_nav), 0, (struct sockaddr *)&clientAddr_udp, sizeof(clientAddr_udp));
                break;
            }

            if (nav_label == 1 && state == 0)
            {
                send(traffic_1, e_control, strlen(e_control), 0);
                osDelay(1);
                state = 1;
            }
            else if (nav_label == 2 && state == 1)
            {
                send(traffic_2, e_control, strlen(e_control), 0);
                osDelay(1);
                break;
            }
            osDelay(20);
        }
        sendto(sockfd_udp, over_nav, strlen(over_nav), 0, (struct sockaddr *)&clientAddr_udp, sizeof(clientAddr_udp));
    }
}

int navistart()
{
    int start_place = 0;
    int end_place = 0;
    const uint32_t W = 12, H = 12, S = 16;
    uint8_t fonts[][24] =
        {
            /* [字库]：[HZK1212宋体] [数据排列]:从左到右从上到下 [取模方式]:横向8点左高位 [正负反色]:否 [去掉重复后]共7个字符
[总字符库]："请选择起始地："*/

            {
                /*-- ID:0,字符:"请",ASCII编码:C7EB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x01,
                0x20,
                0x4F,
                0xF0,
                0x21,
                0x00,
                0x07,
                0xE0,
                0xE1,
                0x00,
                0x2F,
                0xF0,
                0x24,
                0x20,
                0x27,
                0xE0,
                0x2C,
                0x20,
                0x37,
                0xE0,
                0x24,
                0x20,
                0x04,
                0x60,
            },
            {
                /*-- ID:1,字符:"选",ASCII编码:D1A1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x01,
                0x00,
                0x45,
                0x40,
                0x27,
                0xE0,
                0x09,
                0x00,
                0x01,
                0x20,
                0xEF,
                0xF0,
                0x22,
                0x80,
                0x22,
                0x90,
                0x24,
                0x90,
                0x28,
                0x70,
                0x50,
                0x00,
                0x8F,
                0xF0,
            },
            {
                /*-- ID:2,字符:"择",ASCII编码:D4F1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x27,
                0xE0,
                0x22,
                0x40,
                0xFA,
                0x80,
                0x21,
                0x00,
                0x26,
                0xC0,
                0x39,
                0x30,
                0xE7,
                0xC0,
                0x21,
                0x00,
                0x2F,
                0xF0,
                0x21,
                0x00,
                0xA1,
                0x00,
                0x41,
                0x00,
            },
            {
                /*-- ID:3,字符:"起",ASCII编码:C6F0,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x10,
                0x00,
                0x11,
                0xE0,
                0xFC,
                0x20,
                0x10,
                0x20,
                0xFD,
                0xE0,
                0x11,
                0x00,
                0x51,
                0x00,
                0x5D,
                0x10,
                0x51,
                0x10,
                0xB0,
                0xF0,
                0x98,
                0x00,
                0x07,
                0xF0,
            },
            {
                /*-- ID:4,字符:"始",ASCII编码:CABC,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x21,
                0x00,
                0x21,
                0x00,
                0x22,
                0x40,
                0xFA,
                0x20,
                0x2F,
                0xF0,
                0x28,
                0x10,
                0x4B,
                0xE0,
                0x52,
                0x20,
                0x52,
                0x20,
                0x32,
                0x20,
                0x4B,
                0xE0,
                0x82,
                0x20,
            },
            {
                /*-- ID:5,字符:"地",ASCII编码:B5D8,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x01,
                0x00,
                0x21,
                0x00,
                0x25,
                0x20,
                0x25,
                0x70,
                0xF5,
                0xA0,
                0x2F,
                0x20,
                0x25,
                0x20,
                0x25,
                0x60,
                0x35,
                0x00,
                0x64,
                0x10,
                0x84,
                0x10,
                0x03,
                0xF0,
            },
            {/*-- ID:6,字符:"：",ASCII编码:A3BA,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
             0x00, 0x00, 0x00, 0x00, 0x30, 0x00, 0x30, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x00,
             0x30, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}};
    uint8_t fonts2[][24] = {
        /* [字库]：[HZK1212宋体] [数据排列]:从左到右从上到下 [取模方式]:横向8点左高位 [正负反色]:否 [去掉重复后]共9个字符
[总字符库]："切换【Ａ】　确认＃"*/

        /*-- ID:0,字符:"切",ASCII编码:C7D0,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
        {
            0x20,
            0x00,
            0x27,
            0xE0,
            0x21,
            0x20,
            0x39,
            0x20,
            0xE1,
            0x20,
            0x21,
            0x20,
            0x21,
            0x20,
            0x2D,
            0x20,
            0x32,
            0x20,
            0x22,
            0x20,
            0x04,
            0xA0,
            0x18,
            0x40,
        },
        {
            /*-- ID:1,字符:"换",ASCII编码:BBBB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x22,
            0x00,
            0x23,
            0xC0,
            0x24,
            0x80,
            0xF9,
            0x00,
            0x2F,
            0xE0,
            0x35,
            0x20,
            0xE5,
            0x20,
            0x3F,
            0xF0,
            0x21,
            0x00,
            0x22,
            0x80,
            0xA4,
            0x40,
            0x58,
            0x30,
        },
        {
            /*-- ID:2,字符:"【",ASCII编码:A1BE,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x00,
            0x00,
            0x03,
            0xE0,
            0x03,
            0xC0,
            0x03,
            0x80,
            0x03,
            0x80,
            0x03,
            0x00,
            0x03,
            0x00,
            0x03,
            0x80,
            0x03,
            0x80,
            0x03,
            0xC0,
            0x03,
            0xE0,
            0x00,
            0x00,
        },
        {
            /*-- ID:3,字符:"Ａ",ASCII编码:A3C1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x00,
            0x00,
            0x08,
            0x00,
            0x1C,
            0x00,
            0x36,
            0x00,
            0x63,
            0x00,
            0x63,
            0x00,
            0x7F,
            0x00,
            0x63,
            0x00,
            0x63,
            0x00,
            0x63,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
        },
        {
            /*-- ID:4,字符:"】",ASCII编码:A1BF,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x00,
            0x00,
            0x7C,
            0x00,
            0x3C,
            0x00,
            0x1C,
            0x00,
            0x1C,
            0x00,
            0x0C,
            0x00,
            0x0C,
            0x00,
            0x1C,
            0x00,
            0x1C,
            0x00,
            0x3C,
            0x00,
            0x7C,
            0x00,
            0x00,
            0x00,
        },
        {
            /*-- ID:5,字符:"　",ASCII编码:A1A1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
        },
        {
            /*-- ID:6,字符:"确",ASCII编码:C8B7,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x01,
            0x00,
            0xF9,
            0xE0,
            0x22,
            0x40,
            0x27,
            0xF0,
            0x4C,
            0x90,
            0x77,
            0xF0,
            0xD4,
            0x90,
            0x57,
            0xF0,
            0x54,
            0x90,
            0x74,
            0x90,
            0x54,
            0xD0,
            0x08,
            0xA0,
        },
        {
            /*-- ID:7,字符:"认",ASCII编码:C8CF,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x41,
            0x00,
            0x21,
            0x00,
            0x11,
            0x00,
            0x01,
            0x00,
            0xE1,
            0x00,
            0x21,
            0x00,
            0x22,
            0x80,
            0x2A,
            0x80,
            0x32,
            0x80,
            0x24,
            0x40,
            0x08,
            0x20,
            0x30,
            0x10,
        },
        {/*-- ID:8,字符:"＃",ASCII编码:A3A3,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
         0x00, 0x00, 0x36, 0x00, 0x36, 0x00, 0x7F, 0x00, 0x36, 0x00, 0x36, 0x00, 0x36, 0x00, 0x7F, 0x00,
         0x36, 0x00, 0x36, 0x00, 0x00, 0x00, 0x00, 0x00},
        {
            /*-- ID:9,字符:"学",ASCII编码:D1A7,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x24,
            0x40,
            0x12,
            0x40,
            0x12,
            0x80,
            0x7F,
            0xF0,
            0x40,
            0x20,
            0xBF,
            0x80,
            0x01,
            0x00,
            0x06,
            0x20,
            0xFF,
            0xF0,
            0x02,
            0x00,
            0x0A,
            0x00,
            0x06,
            0x00,
        },
        {
            /*-- ID:10,字符:"校",ASCII编码:D0A3,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x21,
            0x00,
            0x20,
            0x80,
            0x27,
            0xF0,
            0xF8,
            0x00,
            0x22,
            0x40,
            0x74,
            0x20,
            0xA8,
            0x40,
            0xA2,
            0x80,
            0x22,
            0x80,
            0x21,
            0x00,
            0x22,
            0xC0,
            0x2C,
            0x30,
        },
        {
            /*-- ID:11,字符:"植",ASCII编码:D6B2,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x20,
            0xA0,
            0x2F,
            0xF0,
            0x20,
            0x80,
            0xFF,
            0xE0,
            0x24,
            0x20,
            0x77,
            0xE0,
            0xAC,
            0x20,
            0xA7,
            0xE0,
            0x24,
            0x20,
            0x27,
            0xE0,
            0x24,
            0x20,
            0x2F,
            0xF0,
        },
        {
            /*-- ID:12,字符:"物",ASCII编码:CEEF,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x22,
            0x00,
            0x22,
            0x00,
            0xA3,
            0xF0,
            0xF5,
            0x50,
            0xA9,
            0x50,
            0xA1,
            0x50,
            0x3A,
            0x90,
            0xE4,
            0xA0,
            0x29,
            0x20,
            0x22,
            0x20,
            0x2D,
            0x20,
            0x20,
            0xC0,
        },
        {
            /*-- ID:13,字符:"园",ASCII编码:D4B0,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x7F,
            0xE0,
            0x40,
            0x20,
            0x5F,
            0x20,
            0x40,
            0x20,
            0x7F,
            0xA0,
            0x4A,
            0x20,
            0x4A,
            0x20,
            0x4A,
            0xA0,
            0x53,
            0xA0,
            0x60,
            0x20,
            0x7F,
            0xE0,
            0x40,
            0x20,
        },
        {
            /*-- ID:14,字符:"酒",ASCII编码:BEC6,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x00,
            0x20,
            0x5F,
            0xF0,
            0x22,
            0x80,
            0x8F,
            0xE0,
            0x4A,
            0xA0,
            0x2A,
            0xA0,
            0x4C,
            0xE0,
            0xC8,
            0x20,
            0x4F,
            0xE0,
            0x48,
            0x20,
            0x4F,
            0xE0,
            0x48,
            0x20,
        },
        {
            /*-- ID:15,字符:"店",ASCII编码:B5EA,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x02,
            0x20,
            0x3F,
            0xF0,
            0x20,
            0x00,
            0x22,
            0x40,
            0x23,
            0xE0,
            0x22,
            0x00,
            0x22,
            0x00,
            0x2F,
            0xE0,
            0x48,
            0x20,
            0x48,
            0x20,
            0x8F,
            0xE0,
            0x08,
            0x20,
        },
        {
            /*-- ID:16,字符:"科",ASCII编码:BFC6,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x38,
            0x40,
            0xE2,
            0x40,
            0x21,
            0x40,
            0xFD,
            0x40,
            0x20,
            0x40,
            0x32,
            0x40,
            0x69,
            0x70,
            0xA1,
            0xC0,
            0xA6,
            0x40,
            0x20,
            0x40,
            0x20,
            0x40,
            0x20,
            0x40,
        },
        {
            /*-- ID:17,字符:"技",ASCII编码:BCBC,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x21,
            0x00,
            0x21,
            0x20,
            0x27,
            0xF0,
            0xF9,
            0x00,
            0x21,
            0x00,
            0x3F,
            0xE0,
            0xE4,
            0x40,
            0x22,
            0x80,
            0x21,
            0x00,
            0x22,
            0x80,
            0xA4,
            0x40,
            0x58,
            0x30,
        },
        {
            /*-- ID:18,字符:"馆",ASCII编码:B9DD,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x21,
            0x00,
            0x20,
            0x80,
            0x7F,
            0xF0,
            0x48,
            0x10,
            0xA3,
            0xE0,
            0x22,
            0x20,
            0x23,
            0xE0,
            0x22,
            0x00,
            0x2B,
            0xE0,
            0x32,
            0x20,
            0x23,
            0xE0,
            0x02,
            0x20,
        },
        {
            /*-- ID:19,字符:"银",ASCII编码:D2F8,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x20,
            0x00,
            0x27,
            0xE0,
            0x7C,
            0x20,
            0x47,
            0xE0,
            0xFC,
            0x20,
            0x27,
            0xE0,
            0x25,
            0x00,
            0xFD,
            0x60,
            0x24,
            0x80,
            0x2C,
            0x80,
            0x35,
            0x40,
            0x26,
            0x30,
        },
        {
            /*-- ID:20,字符:"行",ASCII编码:D0D0,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x10,
            0x40,
            0x27,
            0xE0,
            0xD0,
            0x00,
            0x10,
            0x00,
            0x2F,
            0xF0,
            0x60,
            0x40,
            0xA0,
            0x40,
            0x20,
            0x40,
            0x20,
            0x40,
            0x20,
            0x40,
            0x22,
            0x40,
            0x21,
            0x80,
        },
        {
            /*-- ID:21,字符:"医",ASCII编码:D2BD,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x00,
            0x20,
            0x7F,
            0xF0,
            0x48,
            0x00,
            0x4F,
            0xC0,
            0x52,
            0x00,
            0x42,
            0x00,
            0x7F,
            0xF0,
            0x45,
            0x00,
            0x48,
            0x80,
            0x50,
            0x40,
            0x40,
            0x00,
            0x7F,
            0xF0,
        },
        {
            /*-- ID:22,字符:"院",ASCII编码:D4BA,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x01,
            0x00,
            0xF0,
            0x80,
            0x97,
            0xF0,
            0xA8,
            0x10,
            0xA7,
            0xE0,
            0x90,
            0x00,
            0x9F,
            0xF0,
            0x92,
            0x80,
            0xD2,
            0x80,
            0xA2,
            0x90,
            0x84,
            0x90,
            0x98,
            0x70,
        },
        {
            /*-- ID:23,字符:"游",ASCII编码:D3CE,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x48,
            0x80,
            0x24,
            0x80,
            0x01,
            0xF0,
            0x9E,
            0x00,
            0x49,
            0xF0,
            0x2E,
            0x20,
            0x4A,
            0x40,
            0xCB,
            0xF0,
            0x52,
            0x40,
            0x52,
            0x40,
            0x6D,
            0x40,
            0x40,
            0xC0,
        },
        {
            /*-- ID:24,字符:"乐",ASCII编码:C0D6,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x03,
            0xC0,
            0x3E,
            0x00,
            0x20,
            0x00,
            0x22,
            0x00,
            0x42,
            0x20,
            0x7F,
            0xF0,
            0x02,
            0x00,
            0x12,
            0x80,
            0x22,
            0x40,
            0x42,
            0x20,
            0x8A,
            0x20,
            0x04,
            0x00,
        },
        {
            /*-- ID:25,字符:"写",ASCII编码:D0B4,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x00,
            0x00,
            0x7F,
            0xF0,
            0x40,
            0x10,
            0x90,
            0x40,
            0x1F,
            0xE0,
            0x10,
            0x00,
            0x3F,
            0xE0,
            0x00,
            0x20,
            0xFF,
            0xA0,
            0x00,
            0x20,
            0x02,
            0x40,
            0x01,
            0x80,
        },
        {
            /*-- ID:26,字符:"字",ASCII编码:D7D6,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x04,
            0x00,
            0x7F,
            0xF0,
            0x40,
            0x10,
            0x9F,
            0xA0,
            0x00,
            0x80,
            0x01,
            0x00,
            0x02,
            0x20,
            0x7F,
            0xF0,
            0x02,
            0x00,
            0x02,
            0x00,
            0x0A,
            0x00,
            0x06,
            0x00,
        },
        {/*-- ID:27,字符:"楼",ASCII编码:C2A5,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
         0x21, 0x00, 0x29, 0x20, 0x25, 0x40, 0xFF, 0xE0, 0x23, 0x40, 0x75, 0x30, 0xA2, 0x00, 0xAF, 0xE0,
         0x24, 0x80, 0x23, 0x00, 0x26, 0xC0, 0x38, 0x20}};
    while (1)
    {

        ssd1306_Fill(Black);
        for (size_t i = 0; i < sizeof(fonts) / sizeof(fonts[0]); i++)
        {
            ssd1306_DrawRegion(i * W, 0, W, H, fonts[i], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
        }
        for (size_t i = 0; i < 5; i++)
        {
            ssd1306_DrawRegion(i * W, 45, W, H, fonts2[i], sizeof(fonts2[0]), S); // 0,W,H，W 第二个是高度，
        }
        ssd1306_DrawRegion(5 * W, 45, W, H, fonts2[6], sizeof(fonts2[0]), S);
        ssd1306_DrawRegion(6 * W, 45, W, H, fonts2[7], sizeof(fonts2[0]), S);
        ssd1306_DrawRegion(7 * W, 45, W, H, fonts2[2], sizeof(fonts2[0]), S);
        ssd1306_DrawRegion(8 * W, 45, W, H, fonts2[8], sizeof(fonts2[0]), S);
        ssd1306_DrawRegion(9 * W, 45, W, H, fonts2[4], sizeof(fonts2[0]), S);

        if (navicnt == 8)
        {
            navicnt = 0;
        }

        switch (navicnt)
        {
        case 0:
            ssd1306_DrawRegion(3 * W, 22, W, H, fonts2[9], sizeof(fonts2[0]), S);
            ssd1306_DrawRegion(4 * W, 22, W, H, fonts2[10], sizeof(fonts2[0]), S); // 学校
            ssd1306_UpdateScreen();
            enterword(&naviswitch);
            if (naviswitch == 3)
            {
                break;
            }
            else if (naviswitch == 1)
            {
                navicnt = navicnt + 1;
                break;
            }
        case 1:
            ssd1306_DrawRegion(3 * W, 22, W, H, fonts2[11], sizeof(fonts2[0]), S);
            ssd1306_DrawRegion(4 * W, 22, W, H, fonts2[12], sizeof(fonts2[0]), S);
            ssd1306_DrawRegion(5 * W, 22, W, H, fonts2[13], sizeof(fonts2[0]), S); // 植物园
            ssd1306_UpdateScreen();
            enterword(&naviswitch);
            if (naviswitch == 3)
            {
                break;
            }
            else if (naviswitch == 1)
            {
                navicnt = navicnt + 1;
                break;
            }
        case 2:
            ssd1306_DrawRegion(3 * W, 22, W, H, fonts2[14], sizeof(fonts2[0]), S);
            ssd1306_DrawRegion(4 * W, 22, W, H, fonts2[15], sizeof(fonts2[0]), S); // 酒店
            ssd1306_UpdateScreen();
            enterword(&naviswitch);
            if (naviswitch == 3)
            {
                break;
            }
            else if (naviswitch == 1)
            {
                navicnt = navicnt + 1;
                break;
            }
        case 3:
            ssd1306_DrawRegion(3 * W, 22, W, H, fonts2[16], sizeof(fonts2[0]), S);
            ssd1306_DrawRegion(4 * W, 22, W, H, fonts2[17], sizeof(fonts2[0]), S);
            ssd1306_DrawRegion(5 * W, 22, W, H, fonts2[18], sizeof(fonts2[0]), S); // 科技馆
            ssd1306_UpdateScreen();
            enterword(&naviswitch);
            if (naviswitch == 3)
            {
                break;
            }
            else if (naviswitch == 1)
            {
                navicnt = navicnt + 1;
                break;
            }
        case 4:
            ssd1306_DrawRegion(3 * W, 22, W, H, fonts2[19], sizeof(fonts2[0]), S);
            ssd1306_DrawRegion(4 * W, 22, W, H, fonts2[20], sizeof(fonts2[0]), S); // 银行
            ssd1306_UpdateScreen();
            enterword(&naviswitch);
            if (naviswitch == 3)
            {
                break;
            }
            else if (naviswitch == 1)
            {
                navicnt = navicnt + 1;
                break;
            }
        case 5:
            ssd1306_DrawRegion(3 * W, 22, W, H, fonts2[21], sizeof(fonts2[0]), S);
            ssd1306_DrawRegion(4 * W, 22, W, H, fonts2[22], sizeof(fonts2[0]), S); // 医院
            ssd1306_UpdateScreen();
            enterword(&naviswitch);
            if (naviswitch == 3)
            {
                break;
            }
            else if (naviswitch == 1)
            {
                navicnt = navicnt + 1;
                break;
            }
        case 6:
            ssd1306_DrawRegion(3 * W, 22, W, H, fonts2[23], sizeof(fonts2[0]), S);
            ssd1306_DrawRegion(4 * W, 22, W, H, fonts2[24], sizeof(fonts2[0]), S);
            ssd1306_DrawRegion(5 * W, 22, W, H, fonts2[13], sizeof(fonts2[0]), S); // 游乐园
            ssd1306_UpdateScreen();
            enterword(&naviswitch);
            if (naviswitch == 3)
            {
                break;
            }
            else if (naviswitch == 1)
            {
                navicnt = navicnt + 1;
                break;
            }
        case 7:
            ssd1306_DrawRegion(3 * W, 22, W, H, fonts2[25], sizeof(fonts2[0]), S);
            ssd1306_DrawRegion(4 * W, 22, W, H, fonts2[26], sizeof(fonts2[0]), S);
            ssd1306_DrawRegion(5 * W, 22, W, H, fonts2[27], sizeof(fonts2[0]), S); // 写字楼
            ssd1306_UpdateScreen();
            enterword(&naviswitch);
            if (naviswitch == 3)
            {
                break;
            }
            else if (naviswitch == 1)
            {
                navicnt = navicnt + 1;
                break;
            }
        }
        if (naviswitch == 3)
        {
            naviswitch = 0;
            start_place = navicnt + 1;
            navicnt = 0;
            printf("startplace%d\n", start_place);
            break;
        }
    }
    return start_place;
}
int naviend()
{
    int start_place = 0;
    int end_place = 0;
    const uint32_t W = 12, H = 12, S = 16;
    uint8_t fonts[][24] =
        {
            /* [字库]：[HZK1212宋体] [数据排列]:从左到右从上到下 [取模方式]:横向8点左高位 [正负反色]:否 [去掉重复后]共7个字符
[总字符库]："请选择起始地："*/

            {
                /*-- ID:0,字符:"请",ASCII编码:C7EB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x01,
                0x20,
                0x4F,
                0xF0,
                0x21,
                0x00,
                0x07,
                0xE0,
                0xE1,
                0x00,
                0x2F,
                0xF0,
                0x24,
                0x20,
                0x27,
                0xE0,
                0x2C,
                0x20,
                0x37,
                0xE0,
                0x24,
                0x20,
                0x04,
                0x60,
            },
            {
                /*-- ID:1,字符:"选",ASCII编码:D1A1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x01,
                0x00,
                0x45,
                0x40,
                0x27,
                0xE0,
                0x09,
                0x00,
                0x01,
                0x20,
                0xEF,
                0xF0,
                0x22,
                0x80,
                0x22,
                0x90,
                0x24,
                0x90,
                0x28,
                0x70,
                0x50,
                0x00,
                0x8F,
                0xF0,
            },
            {
                /*-- ID:2,字符:"择",ASCII编码:D4F1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x27,
                0xE0,
                0x22,
                0x40,
                0xFA,
                0x80,
                0x21,
                0x00,
                0x26,
                0xC0,
                0x39,
                0x30,
                0xE7,
                0xC0,
                0x21,
                0x00,
                0x2F,
                0xF0,
                0x21,
                0x00,
                0xA1,
                0x00,
                0x41,
                0x00,
            },
            {

                /*-- ID:0,字符:"目",ASCII编码:C4BF,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x40,
                0x3F,
                0xE0,
                0x20,
                0x40,
                0x20,
                0x40,
                0x3F,
                0xC0,
                0x20,
                0x40,
                0x20,
                0x40,
                0x3F,
                0xC0,
                0x20,
                0x40,
                0x20,
                0x40,
                0x3F,
                0xC0,
                0x20,
                0x40,
            },
            {
                /*-- ID:1,字符:"的",ASCII编码:B5C4,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x11,
                0x00,
                0x21,
                0x20,
                0x7B,
                0xF0,
                0x4A,
                0x20,
                0x4C,
                0x20,
                0x48,
                0x20,
                0x79,
                0x20,
                0x48,
                0xA0,
                0x48,
                0xA0,
                0x48,
                0x20,
                0x78,
                0xA0,
                0x00,
                0x40,
            },
            {
                /*-- ID:5,字符:"地",ASCII编码:B5D8,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x01,
                0x00,
                0x21,
                0x00,
                0x25,
                0x20,
                0x25,
                0x70,
                0xF5,
                0xA0,
                0x2F,
                0x20,
                0x25,
                0x20,
                0x25,
                0x60,
                0x35,
                0x00,
                0x64,
                0x10,
                0x84,
                0x10,
                0x03,
                0xF0,
            },
            {/*-- ID:6,字符:"：",ASCII编码:A3BA,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
             0x00, 0x00, 0x00, 0x00, 0x30, 0x00, 0x30, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x00,
             0x30, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}};

    uint8_t fonts2[][24] = {
        /* [字库]：[HZK1212宋体] [数据排列]:从左到右从上到下 [取模方式]:横向8点左高位 [正负反色]:否 [去掉重复后]共9个字符
[总字符库]："切换【Ａ】　确认＃"*/

        /*-- ID:0,字符:"切",ASCII编码:C7D0,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
        {
            0x20,
            0x00,
            0x27,
            0xE0,
            0x21,
            0x20,
            0x39,
            0x20,
            0xE1,
            0x20,
            0x21,
            0x20,
            0x21,
            0x20,
            0x2D,
            0x20,
            0x32,
            0x20,
            0x22,
            0x20,
            0x04,
            0xA0,
            0x18,
            0x40,
        },
        {
            /*-- ID:1,字符:"换",ASCII编码:BBBB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x22,
            0x00,
            0x23,
            0xC0,
            0x24,
            0x80,
            0xF9,
            0x00,
            0x2F,
            0xE0,
            0x35,
            0x20,
            0xE5,
            0x20,
            0x3F,
            0xF0,
            0x21,
            0x00,
            0x22,
            0x80,
            0xA4,
            0x40,
            0x58,
            0x30,
        },
        {
            /*-- ID:2,字符:"【",ASCII编码:A1BE,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x00,
            0x00,
            0x03,
            0xE0,
            0x03,
            0xC0,
            0x03,
            0x80,
            0x03,
            0x80,
            0x03,
            0x00,
            0x03,
            0x00,
            0x03,
            0x80,
            0x03,
            0x80,
            0x03,
            0xC0,
            0x03,
            0xE0,
            0x00,
            0x00,
        },
        {
            /*-- ID:3,字符:"Ａ",ASCII编码:A3C1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x00,
            0x00,
            0x08,
            0x00,
            0x1C,
            0x00,
            0x36,
            0x00,
            0x63,
            0x00,
            0x63,
            0x00,
            0x7F,
            0x00,
            0x63,
            0x00,
            0x63,
            0x00,
            0x63,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
        },
        {
            /*-- ID:4,字符:"】",ASCII编码:A1BF,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x00,
            0x00,
            0x7C,
            0x00,
            0x3C,
            0x00,
            0x1C,
            0x00,
            0x1C,
            0x00,
            0x0C,
            0x00,
            0x0C,
            0x00,
            0x1C,
            0x00,
            0x1C,
            0x00,
            0x3C,
            0x00,
            0x7C,
            0x00,
            0x00,
            0x00,
        },
        {
            /*-- ID:5,字符:"　",ASCII编码:A1A1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
        },
        {
            /*-- ID:6,字符:"确",ASCII编码:C8B7,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x01,
            0x00,
            0xF9,
            0xE0,
            0x22,
            0x40,
            0x27,
            0xF0,
            0x4C,
            0x90,
            0x77,
            0xF0,
            0xD4,
            0x90,
            0x57,
            0xF0,
            0x54,
            0x90,
            0x74,
            0x90,
            0x54,
            0xD0,
            0x08,
            0xA0,
        },
        {
            /*-- ID:7,字符:"认",ASCII编码:C8CF,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x41,
            0x00,
            0x21,
            0x00,
            0x11,
            0x00,
            0x01,
            0x00,
            0xE1,
            0x00,
            0x21,
            0x00,
            0x22,
            0x80,
            0x2A,
            0x80,
            0x32,
            0x80,
            0x24,
            0x40,
            0x08,
            0x20,
            0x30,
            0x10,
        },
        {/*-- ID:8,字符:"＃",ASCII编码:A3A3,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
         0x00, 0x00, 0x36, 0x00, 0x36, 0x00, 0x7F, 0x00, 0x36, 0x00, 0x36, 0x00, 0x36, 0x00, 0x7F, 0x00,
         0x36, 0x00, 0x36, 0x00, 0x00, 0x00, 0x00, 0x00},
        {
            /*-- ID:9,字符:"学",ASCII编码:D1A7,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x24,
            0x40,
            0x12,
            0x40,
            0x12,
            0x80,
            0x7F,
            0xF0,
            0x40,
            0x20,
            0xBF,
            0x80,
            0x01,
            0x00,
            0x06,
            0x20,
            0xFF,
            0xF0,
            0x02,
            0x00,
            0x0A,
            0x00,
            0x06,
            0x00,
        },
        {
            /*-- ID:10,字符:"校",ASCII编码:D0A3,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x21,
            0x00,
            0x20,
            0x80,
            0x27,
            0xF0,
            0xF8,
            0x00,
            0x22,
            0x40,
            0x74,
            0x20,
            0xA8,
            0x40,
            0xA2,
            0x80,
            0x22,
            0x80,
            0x21,
            0x00,
            0x22,
            0xC0,
            0x2C,
            0x30,
        },
        {
            /*-- ID:11,字符:"植",ASCII编码:D6B2,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x20,
            0xA0,
            0x2F,
            0xF0,
            0x20,
            0x80,
            0xFF,
            0xE0,
            0x24,
            0x20,
            0x77,
            0xE0,
            0xAC,
            0x20,
            0xA7,
            0xE0,
            0x24,
            0x20,
            0x27,
            0xE0,
            0x24,
            0x20,
            0x2F,
            0xF0,
        },
        {
            /*-- ID:12,字符:"物",ASCII编码:CEEF,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x22,
            0x00,
            0x22,
            0x00,
            0xA3,
            0xF0,
            0xF5,
            0x50,
            0xA9,
            0x50,
            0xA1,
            0x50,
            0x3A,
            0x90,
            0xE4,
            0xA0,
            0x29,
            0x20,
            0x22,
            0x20,
            0x2D,
            0x20,
            0x20,
            0xC0,
        },
        {
            /*-- ID:13,字符:"园",ASCII编码:D4B0,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x7F,
            0xE0,
            0x40,
            0x20,
            0x5F,
            0x20,
            0x40,
            0x20,
            0x7F,
            0xA0,
            0x4A,
            0x20,
            0x4A,
            0x20,
            0x4A,
            0xA0,
            0x53,
            0xA0,
            0x60,
            0x20,
            0x7F,
            0xE0,
            0x40,
            0x20,
        },
        {
            /*-- ID:14,字符:"酒",ASCII编码:BEC6,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x00,
            0x20,
            0x5F,
            0xF0,
            0x22,
            0x80,
            0x8F,
            0xE0,
            0x4A,
            0xA0,
            0x2A,
            0xA0,
            0x4C,
            0xE0,
            0xC8,
            0x20,
            0x4F,
            0xE0,
            0x48,
            0x20,
            0x4F,
            0xE0,
            0x48,
            0x20,
        },
        {
            /*-- ID:15,字符:"店",ASCII编码:B5EA,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x02,
            0x20,
            0x3F,
            0xF0,
            0x20,
            0x00,
            0x22,
            0x40,
            0x23,
            0xE0,
            0x22,
            0x00,
            0x22,
            0x00,
            0x2F,
            0xE0,
            0x48,
            0x20,
            0x48,
            0x20,
            0x8F,
            0xE0,
            0x08,
            0x20,
        },
        {
            /*-- ID:16,字符:"科",ASCII编码:BFC6,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x38,
            0x40,
            0xE2,
            0x40,
            0x21,
            0x40,
            0xFD,
            0x40,
            0x20,
            0x40,
            0x32,
            0x40,
            0x69,
            0x70,
            0xA1,
            0xC0,
            0xA6,
            0x40,
            0x20,
            0x40,
            0x20,
            0x40,
            0x20,
            0x40,
        },
        {
            /*-- ID:17,字符:"技",ASCII编码:BCBC,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x21,
            0x00,
            0x21,
            0x20,
            0x27,
            0xF0,
            0xF9,
            0x00,
            0x21,
            0x00,
            0x3F,
            0xE0,
            0xE4,
            0x40,
            0x22,
            0x80,
            0x21,
            0x00,
            0x22,
            0x80,
            0xA4,
            0x40,
            0x58,
            0x30,
        },
        {
            /*-- ID:18,字符:"馆",ASCII编码:B9DD,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x21,
            0x00,
            0x20,
            0x80,
            0x7F,
            0xF0,
            0x48,
            0x10,
            0xA3,
            0xE0,
            0x22,
            0x20,
            0x23,
            0xE0,
            0x22,
            0x00,
            0x2B,
            0xE0,
            0x32,
            0x20,
            0x23,
            0xE0,
            0x02,
            0x20,
        },
        {
            /*-- ID:19,字符:"银",ASCII编码:D2F8,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x20,
            0x00,
            0x27,
            0xE0,
            0x7C,
            0x20,
            0x47,
            0xE0,
            0xFC,
            0x20,
            0x27,
            0xE0,
            0x25,
            0x00,
            0xFD,
            0x60,
            0x24,
            0x80,
            0x2C,
            0x80,
            0x35,
            0x40,
            0x26,
            0x30,
        },
        {
            /*-- ID:20,字符:"行",ASCII编码:D0D0,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x10,
            0x40,
            0x27,
            0xE0,
            0xD0,
            0x00,
            0x10,
            0x00,
            0x2F,
            0xF0,
            0x60,
            0x40,
            0xA0,
            0x40,
            0x20,
            0x40,
            0x20,
            0x40,
            0x20,
            0x40,
            0x22,
            0x40,
            0x21,
            0x80,
        },
        {
            /*-- ID:21,字符:"医",ASCII编码:D2BD,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x00,
            0x20,
            0x7F,
            0xF0,
            0x48,
            0x00,
            0x4F,
            0xC0,
            0x52,
            0x00,
            0x42,
            0x00,
            0x7F,
            0xF0,
            0x45,
            0x00,
            0x48,
            0x80,
            0x50,
            0x40,
            0x40,
            0x00,
            0x7F,
            0xF0,
        },
        {
            /*-- ID:22,字符:"院",ASCII编码:D4BA,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x01,
            0x00,
            0xF0,
            0x80,
            0x97,
            0xF0,
            0xA8,
            0x10,
            0xA7,
            0xE0,
            0x90,
            0x00,
            0x9F,
            0xF0,
            0x92,
            0x80,
            0xD2,
            0x80,
            0xA2,
            0x90,
            0x84,
            0x90,
            0x98,
            0x70,
        },
        {
            /*-- ID:23,字符:"游",ASCII编码:D3CE,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x48,
            0x80,
            0x24,
            0x80,
            0x01,
            0xF0,
            0x9E,
            0x00,
            0x49,
            0xF0,
            0x2E,
            0x20,
            0x4A,
            0x40,
            0xCB,
            0xF0,
            0x52,
            0x40,
            0x52,
            0x40,
            0x6D,
            0x40,
            0x40,
            0xC0,
        },
        {
            /*-- ID:24,字符:"乐",ASCII编码:C0D6,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x03,
            0xC0,
            0x3E,
            0x00,
            0x20,
            0x00,
            0x22,
            0x00,
            0x42,
            0x20,
            0x7F,
            0xF0,
            0x02,
            0x00,
            0x12,
            0x80,
            0x22,
            0x40,
            0x42,
            0x20,
            0x8A,
            0x20,
            0x04,
            0x00,
        },
        {
            /*-- ID:25,字符:"写",ASCII编码:D0B4,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x00,
            0x00,
            0x7F,
            0xF0,
            0x40,
            0x10,
            0x90,
            0x40,
            0x1F,
            0xE0,
            0x10,
            0x00,
            0x3F,
            0xE0,
            0x00,
            0x20,
            0xFF,
            0xA0,
            0x00,
            0x20,
            0x02,
            0x40,
            0x01,
            0x80,
        },
        {
            /*-- ID:26,字符:"字",ASCII编码:D7D6,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            0x04,
            0x00,
            0x7F,
            0xF0,
            0x40,
            0x10,
            0x9F,
            0xA0,
            0x00,
            0x80,
            0x01,
            0x00,
            0x02,
            0x20,
            0x7F,
            0xF0,
            0x02,
            0x00,
            0x02,
            0x00,
            0x0A,
            0x00,
            0x06,
            0x00,
        },
        {/*-- ID:27,字符:"楼",ASCII编码:C2A5,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
         0x21, 0x00, 0x29, 0x20, 0x25, 0x40, 0xFF, 0xE0, 0x23, 0x40, 0x75, 0x30, 0xA2, 0x00, 0xAF, 0xE0,
         0x24, 0x80, 0x23, 0x00, 0x26, 0xC0, 0x38, 0x20}};
    while (1)
    {

        ssd1306_Fill(Black);
        for (size_t i = 0; i < sizeof(fonts) / sizeof(fonts[0]); i++)
        {
            ssd1306_DrawRegion(i * W, 0, W, H, fonts[i], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
        }
        for (size_t i = 0; i < 5; i++)
        {
            ssd1306_DrawRegion(i * W, 45, W, H, fonts2[i], sizeof(fonts2[0]), S); // 0,W,H，W 第二个是高度，
        }
        ssd1306_DrawRegion(5 * W, 45, W, H, fonts2[6], sizeof(fonts2[0]), S);
        ssd1306_DrawRegion(6 * W, 45, W, H, fonts2[7], sizeof(fonts2[0]), S);
        ssd1306_DrawRegion(7 * W, 45, W, H, fonts2[2], sizeof(fonts2[0]), S);
        ssd1306_DrawRegion(8 * W, 45, W, H, fonts2[8], sizeof(fonts2[0]), S);
        ssd1306_DrawRegion(9 * W, 45, W, H, fonts2[4], sizeof(fonts2[0]), S);

        // enterword(&naviswitch);
        // if (naviswitch == 1)
        // {
        //     navicnt = navicnt + 1;
        // }
        if (navicnt == 8)
        {
            navicnt = 0;
        }

        switch (navicnt)
        {
        case 0:
            ssd1306_DrawRegion(3 * W, 22, W, H, fonts2[9], sizeof(fonts2[0]), S);
            ssd1306_DrawRegion(4 * W, 22, W, H, fonts2[10], sizeof(fonts2[0]), S); // 学校
            ssd1306_UpdateScreen();
            enterword(&naviswitch);
            if (naviswitch == 3)
            {
                break;
            }
            else if (naviswitch == 1)
            {
                navicnt = navicnt + 1;
                break;
            }
        case 1:
            ssd1306_DrawRegion(3 * W, 22, W, H, fonts2[11], sizeof(fonts2[0]), S);
            ssd1306_DrawRegion(4 * W, 22, W, H, fonts2[12], sizeof(fonts2[0]), S);
            ssd1306_DrawRegion(5 * W, 22, W, H, fonts2[13], sizeof(fonts2[0]), S); // 植物园
            ssd1306_UpdateScreen();
            enterword(&naviswitch);
            if (naviswitch == 3)
            {
                break;
            }
            else if (naviswitch == 1)
            {
                navicnt = navicnt + 1;
                break;
            }
        case 2:
            ssd1306_DrawRegion(3 * W, 22, W, H, fonts2[14], sizeof(fonts2[0]), S);
            ssd1306_DrawRegion(4 * W, 22, W, H, fonts2[15], sizeof(fonts2[0]), S); // 酒店
            ssd1306_UpdateScreen();
            enterword(&naviswitch);
            if (naviswitch == 3)
            {
                break;
            }
            else if (naviswitch == 1)
            {
                navicnt = navicnt + 1;
                break;
            }
        case 3:
            ssd1306_DrawRegion(3 * W, 22, W, H, fonts2[16], sizeof(fonts2[0]), S);
            ssd1306_DrawRegion(4 * W, 22, W, H, fonts2[17], sizeof(fonts2[0]), S);
            ssd1306_DrawRegion(5 * W, 22, W, H, fonts2[18], sizeof(fonts2[0]), S); // 科技馆
            ssd1306_UpdateScreen();
            enterword(&naviswitch);
            if (naviswitch == 3)
            {
                break;
            }
            else if (naviswitch == 1)
            {
                navicnt = navicnt + 1;
                break;
            }
        case 4:
            ssd1306_DrawRegion(3 * W, 22, W, H, fonts2[19], sizeof(fonts2[0]), S);
            ssd1306_DrawRegion(4 * W, 22, W, H, fonts2[20], sizeof(fonts2[0]), S); // 银行
            ssd1306_UpdateScreen();
            enterword(&naviswitch);
            if (naviswitch == 3)
            {
                break;
            }
            else if (naviswitch == 1)
            {
                navicnt = navicnt + 1;
                break;
            }
        case 5:
            ssd1306_DrawRegion(3 * W, 22, W, H, fonts2[21], sizeof(fonts2[0]), S);
            ssd1306_DrawRegion(4 * W, 22, W, H, fonts2[22], sizeof(fonts2[0]), S); // 医院
            ssd1306_UpdateScreen();
            enterword(&naviswitch);
            if (naviswitch == 3)
            {
                break;
            }
            else if (naviswitch == 1)
            {
                navicnt = navicnt + 1;
                break;
            }
        case 6:
            ssd1306_DrawRegion(3 * W, 22, W, H, fonts2[23], sizeof(fonts2[0]), S);
            ssd1306_DrawRegion(4 * W, 22, W, H, fonts2[24], sizeof(fonts2[0]), S);
            ssd1306_DrawRegion(5 * W, 22, W, H, fonts2[13], sizeof(fonts2[0]), S); // 游乐园
            ssd1306_UpdateScreen();
            enterword(&naviswitch);
            if (naviswitch == 3)
            {
                break;
            }
            else if (naviswitch == 1)
            {
                navicnt = navicnt + 1;
                break;
            }
        case 7:
            ssd1306_DrawRegion(3 * W, 22, W, H, fonts2[25], sizeof(fonts2[0]), S);
            ssd1306_DrawRegion(4 * W, 22, W, H, fonts2[26], sizeof(fonts2[0]), S);
            ssd1306_DrawRegion(5 * W, 22, W, H, fonts2[27], sizeof(fonts2[0]), S); // 写字楼
            ssd1306_UpdateScreen();
            enterword(&naviswitch);
            if (naviswitch == 3)
            {
                break;
            }
            else if (naviswitch == 1)
            {
                navicnt = navicnt + 1;
                break;
            }
        }
        if (naviswitch == 3)
        {
            naviswitch = 0;
            end_place = navicnt + 1;
            navicnt = 0; // init
            printf("endplace%d\n", end_place);
            break;
        }
    }
    return end_place;
}

void adjustingnow() // 正在调控
{
    const uint32_t W = 12, H = 12, S = 16;
    uint8_t fonts[][24] =
        {
            {
                /*-- ID:0,字符:"正",ASCII编码:D5FD,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x20,
                0x7F,
                0xF0,
                0x02,
                0x00,
                0x02,
                0x00,
                0x22,
                0x40,
                0x23,
                0xE0,
                0x22,
                0x00,
                0x22,
                0x00,
                0x22,
                0x00,
                0x22,
                0x00,
                0x22,
                0x20,
                0xFF,
                0xF0,
            },
            {
                /*-- ID:1,字符:"在",ASCII编码:D4DA,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x04,
                0x00,
                0x04,
                0x20,
                0xFF,
                0xF0,
                0x08,
                0x00,
                0x11,
                0x00,
                0x21,
                0x00,
                0x6F,
                0xE0,
                0xA1,
                0x00,
                0x21,
                0x00,
                0x21,
                0x20,
                0x2F,
                0xF0,
                0x20,
                0x00,
            },
            {
                /*-- ID:2,字符:"调",ASCII编码:B5F7,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x40,
                0x20,
                0x2F,
                0xF0,
                0x29,
                0x20,
                0x0B,
                0xA0,
                0xC9,
                0x20,
                0x4F,
                0xE0,
                0x48,
                0x20,
                0x5B,
                0xA0,
                0x6A,
                0xA0,
                0x4B,
                0xA0,
                0x10,
                0x20,
                0x20,
                0x60,
            },
            {
                /*-- ID:3,字符:"控",ASCII编码:BFD8,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x21,
                0x00,
                0x20,
                0x80,
                0x27,
                0xF0,
                0xFC,
                0x10,
                0x22,
                0x40,
                0x34,
                0x20,
                0x60,
                0x00,
                0xA7,
                0xE0,
                0x21,
                0x00,
                0x21,
                0x00,
                0xA1,
                0x00,
                0x4F,
                0xF0,
            },
            {/*-- ID:4,字符:"．",ASCII编码:A3AE,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
             0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
             0x18, 0x00, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00}};
    ssd1306_Fill(Black);
    for (size_t i = 0; i < 5; i++)
    {
        ssd1306_DrawRegion(i * W, 25, W, H, fonts[i], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
    }
    ssd1306_DrawRegion(5 * W, 25, W, H, fonts[4], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(5 * W, 25, W, H, fonts[4], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(5 * W, 25, W, H, fonts[4], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(5 * W, 25, W, H, fonts[4], sizeof(fonts[0]), S);
    ssd1306_UpdateScreen();
}
void autoadjust()
{
    const uint32_t W = 12, H = 12, S = 16;
    uint8_t fonts[][24] =
        {
            /* [字库]：[HZK1212宋体] [数据排列]:从左到右从上到下 [取模方式]:横向8点左高位 [正负反色]:否 [去掉重复后]共8个字符
[总字符库]："已开启自动模式！"*/

            /*-- ID:0,字符:"已",ASCII编码:D2D1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            {
                0x00,
                0x00,
                0x7F,
                0xC0,
                0x00,
                0x40,
                0x40,
                0x40,
                0x40,
                0x40,
                0x7F,
                0xC0,
                0x40,
                0x00,
                0x40,
                0x00,
                0x40,
                0x20,
                0x40,
                0x20,
                0x40,
                0x20,
                0x3F,
                0xE0,
            },
            {
                /*-- ID:1,字符:"开",ASCII编码:BFAA,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x40,
                0x7F,
                0xE0,
                0x08,
                0x80,
                0x08,
                0x80,
                0x08,
                0xA0,
                0xFF,
                0xF0,
                0x08,
                0x80,
                0x08,
                0x80,
                0x10,
                0x80,
                0x10,
                0x80,
                0x20,
                0x80,
                0xC0,
                0x80,
            },
            {
                /*-- ID:2,字符:"启",ASCII编码:C6F4,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x04,
                0x00,
                0x02,
                0x00,
                0x3F,
                0xE0,
                0x20,
                0x20,
                0x3F,
                0xE0,
                0x20,
                0x00,
                0x20,
                0x00,
                0x2F,
                0xE0,
                0x48,
                0x20,
                0x48,
                0x20,
                0x8F,
                0xE0,
                0x08,
                0x20,
            },
            {
                /*-- ID:3,字符:"自",ASCII编码:D7D4,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x02,
                0x00,
                0x04,
                0x40,
                0x3F,
                0xE0,
                0x20,
                0x40,
                0x20,
                0x40,
                0x3F,
                0xC0,
                0x20,
                0x40,
                0x20,
                0x40,
                0x3F,
                0xC0,
                0x20,
                0x40,
                0x3F,
                0xC0,
                0x20,
                0x40,
            },
            {
                /*-- ID:4,字符:"动",ASCII编码:B6AF,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x80,
                0x78,
                0x80,
                0x00,
                0x80,
                0x03,
                0xF0,
                0xFC,
                0x90,
                0x10,
                0x90,
                0x20,
                0x90,
                0x49,
                0x10,
                0xFD,
                0x10,
                0x42,
                0x10,
                0x04,
                0x50,
                0x18,
                0x20,
            },
            {
                /*-- ID:5,字符:"模",ASCII编码:C4A3,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x22,
                0x40,
                0x2F,
                0xF0,
                0x22,
                0x40,
                0xF7,
                0xE0,
                0x24,
                0x20,
                0x77,
                0xE0,
                0xAC,
                0x20,
                0xA7,
                0xE0,
                0x21,
                0x00,
                0x2F,
                0xF0,
                0x22,
                0x40,
                0x2C,
                0x30,
            },
            {
                /*-- ID:6,字符:"式",ASCII编码:CABD,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x01,
                0x40,
                0x01,
                0x20,
                0xFF,
                0xF0,
                0x01,
                0x00,
                0x01,
                0x00,
                0x7D,
                0x00,
                0x11,
                0x00,
                0x11,
                0x00,
                0x10,
                0x80,
                0x1E,
                0x90,
                0xE0,
                0x50,
                0x00,
                0x30,
            },
            {/*-- ID:7,字符:"！",ASCII编码:A3A1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
             0x00, 0x00, 0x18, 0x00, 0x3C, 0x00, 0x3C, 0x00, 0x3C, 0x00, 0x18, 0x00, 0x18, 0x00, 0x00, 0x00,
             0x18, 0x00, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00}};
    ssd1306_Fill(Black);
    for (size_t i = 0; i < sizeof(fonts) / sizeof(fonts[0]); i++)
    {
        ssd1306_DrawRegion((i + 1) * W, 30, W, H, fonts[i], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
    }
    ssd1306_UpdateScreen();
    auto_label=1;
    while(1)
    {
        keyboardtask();
        if(button=='#')
        {
            button='@';
            send(traffic_1,initlights,strlen(initlights),0);
            send(traffic_2,initlights,strlen(initlights),0);
            send(traffic_3,initlights,strlen(initlights),0);
            send(traffic_4,initlights,strlen(initlights),0);
            strcpy(changelights, initlights);
            road1_label=0;
            road2_label=0;
            road3_label=0;
            road4_label=0;
            road5_label=0;
            road6_label=0;
            road7_label=0;
            road8_label=0;
            auto_label=0;
            break;
        }
    }
}
void spcadjust()
{
    int spcswitch = 0;
    int spccnt = 0;
    int order_num=0;
    const uint32_t W = 12, H = 12, S = 16;
    uint8_t fonts[][24] =
        {
            /* [字库]：[HZK1212宋体] [数据排列]:从左到右从上到下 [取模方式]:横向8点左高位 [正负反色]:否 [去掉重复后]共21个字符
        [总字符库]："请选择特定调整周期：【Ａ】Ｂ红绿１　０８５"*/

            /*-- ID:0,字符:"请",ASCII编码:C7EB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
            {
                0x01,
                0x20,
                0x4F,
                0xF0,
                0x21,
                0x00,
                0x07,
                0xE0,
                0xE1,
                0x00,
                0x2F,
                0xF0,
                0x24,
                0x20,
                0x27,
                0xE0,
                0x2C,
                0x20,
                0x37,
                0xE0,
                0x24,
                0x20,
                0x04,
                0x60,
            },
            {
                /*-- ID:1,字符:"选",ASCII编码:D1A1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x01,
                0x00,
                0x45,
                0x40,
                0x27,
                0xE0,
                0x09,
                0x00,
                0x01,
                0x20,
                0xEF,
                0xF0,
                0x22,
                0x80,
                0x22,
                0x90,
                0x24,
                0x90,
                0x28,
                0x70,
                0x50,
                0x00,
                0x8F,
                0xF0,
            },
            {
                /*-- ID:2,字符:"择",ASCII编码:D4F1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x27,
                0xE0,
                0x22,
                0x40,
                0xFA,
                0x80,
                0x21,
                0x00,
                0x26,
                0xC0,
                0x39,
                0x30,
                0xE7,
                0xC0,
                0x21,
                0x00,
                0x2F,
                0xF0,
                0x21,
                0x00,
                0xA1,
                0x00,
                0x41,
                0x00,
            },
            {
                /*-- ID:3,字符:"特",ASCII编码:CCD8,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x21,
                0x00,
                0x21,
                0x40,
                0xA7,
                0xE0,
                0xF1,
                0x00,
                0xA1,
                0x20,
                0x2F,
                0xF0,
                0x30,
                0x40,
                0xEF,
                0xF0,
                0x22,
                0x40,
                0x22,
                0x40,
                0x20,
                0x40,
                0x20,
                0xC0,
            },
            {
                /*-- ID:4,字符:"定",ASCII编码:B6A8,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x04,
                0x00,
                0x02,
                0x00,
                0x7F,
                0xF0,
                0x40,
                0x10,
                0xBF,
                0xC0,
                0x04,
                0x00,
                0x24,
                0x80,
                0x27,
                0xC0,
                0x24,
                0x00,
                0x34,
                0x00,
                0x4C,
                0x00,
                0x83,
                0xF0,
            },
            {
                /*-- ID:5,字符:"调",ASCII编码:B5F7,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x40,
                0x20,
                0x2F,
                0xF0,
                0x29,
                0x20,
                0x0B,
                0xA0,
                0xC9,
                0x20,
                0x4F,
                0xE0,
                0x48,
                0x20,
                0x5B,
                0xA0,
                0x6A,
                0xA0,
                0x4B,
                0xA0,
                0x10,
                0x20,
                0x20,
                0x60,
            },
            {
                /*-- ID:6,字符:"整",ASCII编码:D5FB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x10,
                0x80,
                0xFE,
                0x80,
                0x55,
                0xF0,
                0x7D,
                0x20,
                0x30,
                0xC0,
                0x59,
                0x20,
                0x92,
                0x10,
                0x7F,
                0xE0,
                0x04,
                0x00,
                0x17,
                0xC0,
                0x14,
                0x00,
                0xFF,
                0xF0,
            },
            {
                /*-- ID:7,字符:"周",ASCII编码:D6DC,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x3F,
                0xE0,
                0x22,
                0x20,
                0x2F,
                0xA0,
                0x22,
                0x20,
                0x3F,
                0xE0,
                0x20,
                0x20,
                0x2F,
                0xA0,
                0x28,
                0xA0,
                0x4F,
                0xA0,
                0x48,
                0xA0,
                0x40,
                0x20,
                0x80,
                0xE0,
            },
            {
                /*-- ID:8,字符:"期",ASCII编码:C6DA,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x48,
                0x10,
                0x49,
                0xF0,
                0xFD,
                0x10,
                0x49,
                0x10,
                0x79,
                0xF0,
                0x49,
                0x10,
                0x79,
                0x10,
                0x49,
                0xF0,
                0xFD,
                0x10,
                0x29,
                0x10,
                0x42,
                0x50,
                0x84,
                0x20,
            },
            {
                /*-- ID:9,字符:"：",ASCII编码:A3BA,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x00,
                0x00,
                0x30,
                0x00,
                0x30,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x30,
                0x00,
                0x30,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:10,字符:"【",ASCII编码:A1BE,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x03,
                0xE0,
                0x03,
                0xC0,
                0x03,
                0x80,
                0x03,
                0x80,
                0x03,
                0x00,
                0x03,
                0x00,
                0x03,
                0x80,
                0x03,
                0x80,
                0x03,
                0xC0,
                0x03,
                0xE0,
                0x00,
                0x00,
            },
            {
                /*-- ID:11,字符:"Ａ",ASCII编码:A3C1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x08,
                0x00,
                0x1C,
                0x00,
                0x36,
                0x00,
                0x63,
                0x00,
                0x63,
                0x00,
                0x7F,
                0x00,
                0x63,
                0x00,
                0x63,
                0x00,
                0x63,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:12,字符:"】",ASCII编码:A1BF,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x7C,
                0x00,
                0x3C,
                0x00,
                0x1C,
                0x00,
                0x1C,
                0x00,
                0x0C,
                0x00,
                0x0C,
                0x00,
                0x1C,
                0x00,
                0x1C,
                0x00,
                0x3C,
                0x00,
                0x7C,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:13,字符:"Ｂ",ASCII编码:A3C2,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x7E,
                0x00,
                0x33,
                0x00,
                0x33,
                0x00,
                0x33,
                0x00,
                0x3E,
                0x00,
                0x33,
                0x00,
                0x33,
                0x00,
                0x33,
                0x00,
                0x7E,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:14,字符:"红",ASCII编码:BAEC,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x10,
                0x00,
                0x10,
                0x20,
                0x27,
                0xF0,
                0x48,
                0x80,
                0xF8,
                0x80,
                0x10,
                0x80,
                0x20,
                0x80,
                0x78,
                0x80,
                0xC0,
                0x80,
                0x18,
                0xA0,
                0xE7,
                0xF0,
                0x00,
                0x00,
            },
            {
                /*-- ID:15,字符:"绿",ASCII编码:C2CC,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x27,
                0xC0,
                0x20,
                0x40,
                0x47,
                0xC0,
                0x90,
                0x40,
                0xFF,
                0xF0,
                0x21,
                0x00,
                0x49,
                0x60,
                0xE5,
                0x80,
                0x13,
                0x40,
                0xED,
                0x30,
                0x01,
                0x00,
                0x03,
                0x00,
            },
            {
                /*-- ID:16,字符:"１",ASCII编码:A3B1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
             /*-- ID:16,字符:"２",ASCII编码:A3B2,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
0x00,0x00,0x3E,0x00,0x63,0x00,0x03,0x00,0x06,0x00,0x0C,0x00,0x18,0x00,0x30,0x00,
0x63,0x00,0x7F,0x00,0x00,0x00,0x00,0x00,  },
            {
/*-- ID:17,字符:"０",ASCII编码:A3B0,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
0x00,0x00,0x3E,0x00,0x63,0x00,0x67,0x00,0x6F,0x00,0x7B,0x00,0x73,0x00,0x63,0x00,
0x63,0x00,0x3E,0x00,0x00,0x00,0x00,0x00,  },
            {
/*-- ID:18,字符:"１",ASCII编码:A3B1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
0x00,0x00,0x0C,0x00,0x1C,0x00,0x3C,0x00,0x0C,0x00,0x0C,0x00,0x0C,0x00,0x0C,0x00,
0x0C,0x00,0x3F,0x00,0x00,0x00,0x00,0x00,  },
            {
/*-- ID:19,字符:"７",ASCII编码:A3B7,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
0x00,0x00,0x7F,0x00,0x63,0x00,0x03,0x00,0x06,0x00,0x0C,0x00,0x18,0x00,0x18,0x00,
0x18,0x00,0x18,0x00,0x00,0x00,0x00,0x00,  },
            {
/*-- ID:20,字符:"４",ASCII编码:A3B4,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
0x00,0x00,0x06,0x00,0x0E,0x00,0x1E,0x00,0x36,0x00,0x66,0x00,0x7F,0x00,0x06,0x00,
0x06,0x00,0x0F,0x00,0x00,0x00,0x00,0x00
            },
            {
                /*-- ID:17,字符:"０",ASCII编码:A3B0,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x3E,
                0x00,
                0x63,
                0x00,
                0x67,
                0x00,
                0x6F,
                0x00,
                0x7B,
                0x00,
                0x73,
                0x00,
                0x63,
                0x00,
                0x63,
                0x00,
                0x3E,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:18,字符:"８",ASCII编码:A3B8,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x3E,
                0x00,
                0x63,
                0x00,
                0x63,
                0x00,
                0x63,
                0x00,
                0x3E,
                0x00,
                0x63,
                0x00,
                0x63,
                0x00,
                0x63,
                0x00,
                0x3E,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {/*-- ID:19,字符:"５",ASCII编码:A3B5,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
             0x00, 0x00, 0x7F, 0x00, 0x60, 0x00, 0x60, 0x00, 0x60, 0x00, 0x7E, 0x00, 0x03, 0x00, 0x03, 0x00,
             0x63, 0x00, 0x3E, 0x00, 0x00, 0x00, 0x00, 0x00}};

    while (1)
    {
        ssd1306_Fill(Black);
        for (size_t i = 0; i < 10; i++)
        {
            ssd1306_DrawRegion(i * W, 0, W, H, fonts[i], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
        }

        if (spccnt == 2)
        {
            spccnt = 0;
        }

        switch (spccnt)
        {
        case 0:

            ssd1306_DrawRegion(3 * W, 20, W, H, fonts[14], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
            ssd1306_DrawRegion(4 * W, 20, W, H, fonts[9], sizeof(fonts[0]), S);  // 0,W,H，W 第二个是高度，
            ssd1306_DrawRegion(5 * W, 20, W, H, fonts[17], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
            ssd1306_DrawRegion(6 * W, 20, W, H, fonts[19], sizeof(fonts[0]), S); // 11//20
            ssd1306_DrawRegion(3 * W, 40, W, H, fonts[15], sizeof(fonts[0]), S);
            ssd1306_DrawRegion(4 * W, 40, W, H, fonts[9], sizeof(fonts[0]), S); //:
            ssd1306_DrawRegion(5 * W, 40, W, H, fonts[17], sizeof(fonts[0]), S);
            ssd1306_DrawRegion(6 * W, 40, W, H, fonts[20], sizeof(fonts[0]), S); // 08
            ssd1306_UpdateScreen();
            // sleep(DELAY_1S);
            enterword(&spcswitch);
            if (spcswitch == 3)
            {
                order_num=0;
                break;
            }
            else if (spcswitch == 1)
            {
                spccnt = spccnt + 1;
                break;
            }

        case 1:
            ssd1306_DrawRegion(3 * W, 20, W, H, fonts[14], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
            ssd1306_DrawRegion(4 * W, 20, W, H, fonts[9], sizeof(fonts[0]), S);  // 0,W,H，W 第二个是高度，
            ssd1306_DrawRegion(5 * W, 20, W, H, fonts[16], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
            ssd1306_DrawRegion(6 * W, 20, W, H, fonts[17], sizeof(fonts[0]), S); // 11//20
            ssd1306_DrawRegion(3 * W, 40, W, H, fonts[15], sizeof(fonts[0]), S);
            ssd1306_DrawRegion(4 * W, 40, W, H, fonts[9], sizeof(fonts[0]), S); //:
            ssd1306_DrawRegion(5 * W, 40, W, H, fonts[18], sizeof(fonts[0]), S);
            ssd1306_DrawRegion(6 * W, 40, W, H, fonts[19], sizeof(fonts[0]), S); // 08
            ssd1306_UpdateScreen();
            // sleep(DELAY_1S);
            enterword(&spcswitch);
            if (spcswitch == 3)
            {
                order_num=1;
                break;
            }
            else if (spcswitch == 1)
            {
                spccnt = spccnt + 1;
                break;
            }
        }
        if (spcswitch == 3)
        {
            spcswitch = 0;
            spccnt = 0; // init
            break;
        }
    }
    char changelight_spce[100]="10,7,10,7,10,7,10,7,";
    if(order_num==0)
    {
        strcpy(changelight_spce,speclight2);
    }
    else if(order_num==1)
    {
        strcpy(changelight_spce,speclight1);
    }

    if (crsrdirnum == 1)
    {
        send(traffic_1, changelight_spce, strlen(changelight_spce), 0);
        crsrdirnum = 0;
    }
    else if (crsrdirnum == 2)
    {
        send(traffic_2, changelight_spce, strlen(changelight_spce), 0);
        crsrdirnum = 0;
    }
    else if (crsrdirnum == 3)
    {
        send(traffic_3, changelight_spce, strlen(changelight_spce), 0);
        crsrdirnum = 0;
    }
    else if (crsrdirnum == 4)
    {
        send(traffic_4, changelight_spce, strlen(changelight_spce), 0);
        crsrdirnum = 0;
    }
    adjustingnow();
}
void coverpage(){
    unsigned char kekekeke[512] = { /* 0X00,0X01,0X3F,0X00,0X40,0X00, */
0X00,0X00,0X00,0X00,0X00,0X00,0X00,0X01,0X00,0X00,0X00,0XFF,0XFF,0X00,0X00,0X01,
0X00,0X00,0X00,0XFF,0XFF,0XE0,0X00,0X01,0X00,0X00,0X01,0XFF,0XFF,0XF8,0X00,0X01,
0X00,0X00,0X01,0XFF,0XFF,0XFE,0X00,0X01,0X00,0X00,0X03,0XFF,0XFF,0XFF,0X80,0X01,
0X00,0X00,0X03,0XFF,0XFF,0XFF,0XC0,0X01,0X00,0X00,0X03,0XFF,0XFF,0XFF,0XE0,0X01,
0X00,0X00,0X03,0XFF,0XFF,0XFF,0XF8,0X01,0X00,0X00,0X07,0XC0,0X03,0XC0,0X00,0X01,
0X00,0X00,0X07,0XC0,0X03,0XC0,0X06,0X01,0X00,0X80,0X07,0XC0,0X07,0XC0,0X07,0X01,
0X01,0X00,0X07,0X80,0X07,0XC0,0X07,0X01,0X01,0X00,0X0F,0X80,0X07,0X80,0X07,0X81,
0X03,0X00,0X0F,0X80,0X0F,0X80,0X0F,0XC1,0X06,0X00,0X1F,0X00,0X0F,0XFF,0XFF,0XE1,
0X06,0X00,0X1F,0X00,0X0F,0XFF,0XFF,0XE1,0X0E,0X00,0X1F,0X00,0X1F,0XFF,0XFF,0XE1,
0X0C,0X00,0X1E,0X00,0X1F,0XFF,0XFF,0XF1,0X1C,0X00,0X00,0X00,0X1E,0X00,0X1F,0XF9,
0X1C,0X00,0X00,0X00,0X3E,0X00,0X3F,0XF9,0X18,0X00,0X00,0X00,0X3C,0X00,0X3F,0XF9,
0X38,0X00,0X00,0X00,0X3C,0X00,0X3F,0XF9,0X38,0X00,0X00,0X00,0X3C,0X00,0X7F,0XFD,
0X30,0X00,0X7C,0X00,0X7C,0X00,0X7F,0XFD,0X70,0X00,0XF8,0X00,0X78,0X00,0X7F,0XFF,
0X70,0X00,0XF8,0X00,0XF8,0X00,0X7F,0XFF,0X60,0X01,0XF8,0X00,0XF8,0X00,0XFF,0XFF,
0X60,0X01,0XF0,0X00,0XF0,0X00,0XFF,0XFF,0X60,0X01,0XF0,0X00,0XF0,0X01,0XFF,0XFF,
0X60,0X01,0XE0,0X01,0XF0,0X01,0XFF,0XFF,0X40,0X03,0XE0,0X01,0XE0,0X01,0XFF,0XFF,
0X40,0X03,0XE0,0X03,0XE0,0X01,0XFF,0XFF,0X00,0X07,0XC0,0X03,0XE0,0X03,0XFF,0XFF,
0X00,0X07,0XC0,0X03,0XC0,0X03,0XFF,0XFF,0X00,0X07,0XC0,0X03,0XC0,0X07,0XFF,0XFF,
0X00,0X07,0X80,0X07,0XC0,0X07,0XFF,0XFF,0X7F,0XFF,0X80,0X07,0X80,0X07,0XFF,0XFF,
0X7F,0XFF,0X80,0X07,0XFF,0XFF,0XFF,0XFF,0X3F,0XFF,0X00,0X07,0XFF,0XFF,0XFF,0XFD,
0X3F,0XFF,0X00,0X07,0XFF,0XFF,0XFF,0XFD,0X3F,0XFF,0X00,0X03,0XFF,0XFF,0XFF,0XFD,
0X3F,0XFE,0X00,0X00,0X00,0X00,0X00,0X01,0X1F,0XFE,0X00,0X00,0X00,0X00,0X00,0X01,
0X1F,0XFE,0X00,0X00,0X00,0X00,0X00,0X01,0X0F,0XFE,0X00,0X00,0X00,0X00,0X00,0X01,
0X0F,0XFC,0X00,0X00,0X00,0X00,0X00,0X01,0X07,0XFC,0X00,0X00,0X00,0X00,0X00,0X01,
0X07,0XFC,0X00,0X00,0X00,0X00,0X00,0X01,0X03,0XF8,0X00,0X00,0X00,0X00,0X00,0X01,
0X01,0XF8,0X00,0X00,0X00,0X00,0X00,0X01,0X01,0XF8,0X00,0X00,0X00,0X00,0X00,0X01,
0X00,0XF8,0X00,0X00,0X00,0X00,0X00,0X01,0X00,0X78,0X00,0X00,0X00,0X00,0X00,0X01,
0X00,0X3C,0X00,0X00,0X00,0X00,0X00,0X01,0X00,0X1F,0XFF,0XFF,0XFF,0XFF,0XF8,0X01,
0X00,0X0F,0XFF,0XFF,0XFF,0XFF,0XF0,0X01,0X00,0X03,0XFF,0XFF,0XFF,0XFF,0XC0,0X01,
0X00,0X01,0XFF,0XFF,0XFF,0XFF,0X80,0X01,0X00,0X00,0X7F,0XFF,0XFF,0XFE,0X00,0X01,
0X00,0X00,0X3F,0XFF,0XFF,0XF8,0X00,0X01,0X00,0X00,0X07,0XFF,0XFF,0XE0,0X00,0X01,
0X00,0X00,0X01,0XFF,0XFF,0X00,0X00,0X01,0X00,0X00,0X00,0X07,0XE0,0X00,0X00,0X01,
};
    // ssd1306_Fill(Black);
    // ssd1306_SetCursor(0, 40);
    // ssd1306_DrawString("Hello UESTC!", Font_7x10, White);
    ssd1306_Fill(Black);
    //ssd1306_DrawRegion(3*12, 0, 19, 20, kekekeke, sizeof(kekekeke), 20);
    ssd1306_DrawRegion(3*12, 0, 63, 64, kekekeke, sizeof(kekekeke), 64);
    // ssd1306_DrawBitmap(kekekeke, sizeof(kekekeke));
    ssd1306_UpdateScreen();
    sleep(2);
 const uint32_t W = 24, H = 24, S = 24;
    uint8_t fonts[][72] =
        {
            /* [字库]：[HZK2424宋体] [数据排列]:从左到右从上到下 [取模方式]:横向8点左高位 [正负反色]:否 [去掉重复后]共3个字符
[总字符库]："畅行通"*/

/*-- ID:0,字符:"畅",ASCII编码:B3A9,对应字:宽x高=24x24,画布:宽W=24 高H=24,共72字节*/
{0x04,0x00,0x00,0x07,0x00,0x00,0x06,0x00,0x30,0x06,0x1F,0xF8,0x46,0x60,0x30,0x7F,
0xF0,0x60,0x66,0x60,0xC0,0x66,0x61,0x80,0x66,0x63,0x00,0x7F,0xE6,0x00,0x66,0x6C,
0x0C,0x66,0x7F,0xFE,0x66,0x6B,0x6C,0x7F,0xE6,0x6C,0x66,0x66,0xCC,0x46,0x4C,0xCC,
0x06,0x19,0x8C,0x06,0x31,0x8C,0x06,0x43,0x0C,0x06,0x86,0x0C,0x06,0x18,0x0C,0x06,
0x31,0xF8,0x06,0x40,0x70,0x04,0x00,0x20,},{
/*-- ID:1,字符:"行",ASCII编码:D0D0,对应字:宽x高=24x24,画布:宽W=24 高H=24,共72字节*/
0x00,0x40,0x00,0x00,0x70,0x00,0x00,0xE0,0x18,0x01,0x87,0xFC,0x03,0x00,0x00,0x06,
0x00,0x00,0x0C,0x00,0x00,0x18,0x80,0x00,0x21,0xC0,0x00,0x03,0x80,0x0C,0x03,0x3F,
0xFE,0x07,0x00,0x60,0x0F,0x00,0x60,0x1B,0x00,0x60,0x33,0x00,0x60,0x43,0x00,0x60,
0x03,0x00,0x60,0x03,0x00,0x60,0x03,0x00,0x60,0x03,0x00,0x60,0x03,0x00,0x60,0x03,
0x07,0xE0,0x03,0x01,0xC0,0x02,0x00,0x80,},{
/*-- ID:2,字符:"通",ASCII编码:CDA8,对应字:宽x高=24x24,画布:宽W=24 高H=24,共72字节*/
0x00,0x00,0x00,0x30,0x00,0x08,0x18,0xFF,0xFC,0x1C,0x00,0x30,0x0E,0x0C,0x60,0x04,
0x07,0x80,0x00,0x42,0x18,0x00,0x7F,0xFC,0x00,0x63,0x18,0x0C,0x63,0x18,0x7E,0x63,
0x18,0x0C,0x7F,0xF8,0x0C,0x63,0x18,0x0C,0x63,0x18,0x0C,0x63,0x18,0x0C,0x7F,0xF8,
0x0C,0x63,0x18,0x0C,0x63,0x18,0x0C,0x63,0x78,0x0C,0x42,0x10,0x1A,0x00,0x00,0x71,
0xFF,0xFE,0x20,0x7F,0xF8,0x00,0x00,0x00},{
        }
        };


        const uint32_t W1 = 12, H1 = 12, S1 = 16;
    uint8_t fonts2[][24] =
        {
            /* [字库]：[HZK1212宋体] [数据排列]:从左到右从上到下 [取模方式]:横向8点左高位 [正负反色]:否 [去掉重复后]共10个字符
[总字符库]："按任意键进入调控【】"*/

/* [字库]：[HZK1212宋体] [数据排列]:从左到右从上到下 [取模方式]:横向8点左高位 [正负反色]:否 [去掉重复后]共10个字符
[总字符库]："【按任意键进入调控】"*/

{/*-- ID:0,字符:"【",ASCII编码:A1BE,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
0x00,0x00,0x03,0xE0,0x03,0xC0,0x03,0x80,0x03,0x80,0x03,0x00,0x03,0x00,0x03,0x80,
0x03,0x80,0x03,0xC0,0x03,0xE0,0x00,0x00,},{
/*-- ID:1,字符:"按",ASCII编码:B0B4,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
0x21,0x00,0x21,0x00,0xF7,0xF0,0x28,0x20,0x21,0x00,0x3F,0xF0,0xE2,0x40,0x24,0x40,
0x22,0x80,0x21,0x80,0xA2,0x60,0x4C,0x20,},{
/*-- ID:2,字符:"任",ASCII编码:C8CE,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
0x10,0x00,0x10,0xE0,0x2F,0x00,0x21,0x00,0x61,0x00,0x61,0x20,0xAF,0xF0,0x21,0x00,
0x21,0x00,0x21,0x00,0x21,0x20,0x2F,0xF0,},{
/*-- ID:3,字符:"意",ASCII编码:D2E2,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
0x04,0x00,0x7F,0xE0,0x09,0x00,0xFF,0xF0,0x20,0x40,0x3F,0xC0,0x20,0x40,0x3F,0xC0,
0x04,0x00,0x52,0x40,0x50,0xA0,0x8F,0x90,},{
/*-- ID:4,字符:"键",ASCII编码:BCFC,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
0x20,0x80,0x2F,0xE0,0x72,0xA0,0x47,0xF0,0xF4,0xA0,0x2F,0xE0,0xF2,0x80,0x2B,0xE0,
0x24,0x80,0x37,0xE0,0x6A,0x80,0x11,0xF0,},{
/*-- ID:5,字符:"进",ASCII编码:BDF8,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
0x02,0x40,0x42,0x40,0x2F,0xF0,0x02,0x40,0x02,0x40,0xE2,0x40,0x2F,0xF0,0x22,0x40,
0x24,0x40,0x28,0x40,0x50,0x00,0x8F,0xF0,},{
/*-- ID:6,字符:"入",ASCII编码:C8EB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
0x04,0x00,0x04,0x00,0x02,0x00,0x02,0x00,0x02,0x00,0x05,0x00,0x05,0x00,0x08,0x80,
0x10,0x80,0x20,0x40,0xC0,0x30,0x00,0x00,},{
/*-- ID:7,字符:"调",ASCII编码:B5F7,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
0x40,0x20,0x2F,0xF0,0x29,0x20,0x0B,0xA0,0xC9,0x20,0x4F,0xE0,0x48,0x20,0x5B,0xA0,
0x6A,0xA0,0x4B,0xA0,0x10,0x20,0x20,0x60,},{
/*-- ID:8,字符:"控",ASCII编码:BFD8,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
0x21,0x00,0x20,0x80,0x27,0xF0,0xFC,0x10,0x22,0x40,0x34,0x20,0x60,0x00,0xA7,0xE0,
0x21,0x00,0x21,0x00,0xA1,0x00,0x4F,0xF0,},{
/*-- ID:9,字符:"】",ASCII编码:A1BF,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
0x00,0x00,0x7C,0x00,0x3C,0x00,0x1C,0x00,0x1C,0x00,0x0C,0x00,0x0C,0x00,0x1C,0x00,
0x1C,0x00,0x3C,0x00,0x7C,0x00,0x00,0x00}
        };
    ssd1306_Fill(Black);
    ssd1306_DrawRegion(0* W, 15, W, H, fonts[0], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
    ssd1306_DrawRegion(2 * W, 15, W, H, fonts[1], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
    ssd1306_DrawRegion(4 * W, 15, W, H, fonts[2], sizeof(fonts[0]), S); // 0,W,H，W 
    ssd1306_UpdateScreen();
}

int spcorhuman()
{
    const uint32_t W = 12, H = 12, S = 16;
    uint8_t fonts[][24] =
        {
            {
                /* [字库]：[HZK1212宋体] [数据排列]:从左到右从上到下 [取模方式]:横向8点左高位 [正负反色]:否 [去掉重复后]共17个字符
    [总字符库]："请选择：特定周期调控手动整【１２】"*/

                /*-- ID:0,字符:"请",ASCII编码:C7EB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x01,
                0x20,
                0x4F,
                0xF0,
                0x21,
                0x00,
                0x07,
                0xE0,
                0xE1,
                0x00,
                0x2F,
                0xF0,
                0x24,
                0x20,
                0x27,
                0xE0,
                0x2C,
                0x20,
                0x37,
                0xE0,
                0x24,
                0x20,
                0x04,
                0x60,
            },
            {
                /*-- ID:1,字符:"选",ASCII编码:D1A1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x01,
                0x00,
                0x45,
                0x40,
                0x27,
                0xE0,
                0x09,
                0x00,
                0x01,
                0x20,
                0xEF,
                0xF0,
                0x22,
                0x80,
                0x22,
                0x90,
                0x24,
                0x90,
                0x28,
                0x70,
                0x50,
                0x00,
                0x8F,
                0xF0,
            },
            {
                /*-- ID:2,字符:"择",ASCII编码:D4F1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x27,
                0xE0,
                0x22,
                0x40,
                0xFA,
                0x80,
                0x21,
                0x00,
                0x26,
                0xC0,
                0x39,
                0x30,
                0xE7,
                0xC0,
                0x21,
                0x00,
                0x2F,
                0xF0,
                0x21,
                0x00,
                0xA1,
                0x00,
                0x41,
                0x00,
            },
            {
                /*-- ID:3,字符:"：",ASCII编码:A3BA,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x00,
                0x00,
                0x30,
                0x00,
                0x30,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x30,
                0x00,
                0x30,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:4,字符:"特",ASCII编码:CCD8,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x21,
                0x00,
                0x21,
                0x40,
                0xA7,
                0xE0,
                0xF1,
                0x00,
                0xA1,
                0x20,
                0x2F,
                0xF0,
                0x30,
                0x40,
                0xEF,
                0xF0,
                0x22,
                0x40,
                0x22,
                0x40,
                0x20,
                0x40,
                0x20,
                0xC0,
            },
            {
                /*-- ID:5,字符:"定",ASCII编码:B6A8,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x04,
                0x00,
                0x02,
                0x00,
                0x7F,
                0xF0,
                0x40,
                0x10,
                0xBF,
                0xC0,
                0x04,
                0x00,
                0x24,
                0x80,
                0x27,
                0xC0,
                0x24,
                0x00,
                0x34,
                0x00,
                0x4C,
                0x00,
                0x83,
                0xF0,
            },
            {
                /*-- ID:6,字符:"周",ASCII编码:D6DC,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x3F,
                0xE0,
                0x22,
                0x20,
                0x2F,
                0xA0,
                0x22,
                0x20,
                0x3F,
                0xE0,
                0x20,
                0x20,
                0x2F,
                0xA0,
                0x28,
                0xA0,
                0x4F,
                0xA0,
                0x48,
                0xA0,
                0x40,
                0x20,
                0x80,
                0xE0,
            },
            {
                /*-- ID:7,字符:"期",ASCII编码:C6DA,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x48,
                0x10,
                0x49,
                0xF0,
                0xFD,
                0x10,
                0x49,
                0x10,
                0x79,
                0xF0,
                0x49,
                0x10,
                0x79,
                0x10,
                0x49,
                0xF0,
                0xFD,
                0x10,
                0x29,
                0x10,
                0x42,
                0x50,
                0x84,
                0x20,
            },
            {
                /*-- ID:8,字符:"调",ASCII编码:B5F7,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x40,
                0x20,
                0x2F,
                0xF0,
                0x29,
                0x20,
                0x0B,
                0xA0,
                0xC9,
                0x20,
                0x4F,
                0xE0,
                0x48,
                0x20,
                0x5B,
                0xA0,
                0x6A,
                0xA0,
                0x4B,
                0xA0,
                0x10,
                0x20,
                0x20,
                0x60,
            },
            {
                /*-- ID:9,字符:"控",ASCII编码:BFD8,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x21,
                0x00,
                0x20,
                0x80,
                0x27,
                0xF0,
                0xFC,
                0x10,
                0x22,
                0x40,
                0x34,
                0x20,
                0x60,
                0x00,
                0xA7,
                0xE0,
                0x21,
                0x00,
                0x21,
                0x00,
                0xA1,
                0x00,
                0x4F,
                0xF0,
            },
            {
                /*-- ID:10,字符:"手",ASCII编码:CAD6,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x01,
                0xC0,
                0x7E,
                0x00,
                0x02,
                0x00,
                0x02,
                0x40,
                0x7F,
                0xE0,
                0x02,
                0x00,
                0x02,
                0x20,
                0xFF,
                0xF0,
                0x02,
                0x00,
                0x02,
                0x00,
                0x0A,
                0x00,
                0x04,
                0x00,
            },
            {
                /*-- ID:11,字符:"动",ASCII编码:B6AF,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x80,
                0x78,
                0x80,
                0x00,
                0x80,
                0x03,
                0xF0,
                0xFC,
                0x90,
                0x10,
                0x90,
                0x20,
                0x90,
                0x49,
                0x10,
                0xFD,
                0x10,
                0x42,
                0x10,
                0x04,
                0x50,
                0x18,
                0x20,
            },
            {
                /*-- ID:12,字符:"整",ASCII编码:D5FB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x10,
                0x80,
                0xFE,
                0x80,
                0x55,
                0xF0,
                0x7D,
                0x20,
                0x30,
                0xC0,
                0x59,
                0x20,
                0x92,
                0x10,
                0x7F,
                0xE0,
                0x04,
                0x00,
                0x17,
                0xC0,
                0x14,
                0x00,
                0xFF,
                0xF0,
            },
            {
                /*-- ID:13,字符:"【",ASCII编码:A1BE,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x03,
                0xE0,
                0x03,
                0xC0,
                0x03,
                0x80,
                0x03,
                0x80,
                0x03,
                0x00,
                0x03,
                0x00,
                0x03,
                0x80,
                0x03,
                0x80,
                0x03,
                0xC0,
                0x03,
                0xE0,
                0x00,
                0x00,
            },
            {
                /*-- ID:14,字符:"１",ASCII编码:A3B1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x0C,
                0x00,
                0x1C,
                0x00,
                0x3C,
                0x00,
                0x0C,
                0x00,
                0x0C,
                0x00,
                0x0C,
                0x00,
                0x0C,
                0x00,
                0x0C,
                0x00,
                0x3F,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {
                /*-- ID:15,字符:"２",ASCII编码:A3B2,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x3E,
                0x00,
                0x63,
                0x00,
                0x03,
                0x00,
                0x06,
                0x00,
                0x0C,
                0x00,
                0x18,
                0x00,
                0x30,
                0x00,
                0x63,
                0x00,
                0x7F,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
            },
            {/*-- ID:16,字符:"】",ASCII编码:A1BF,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
             0x00, 0x00, 0x7C, 0x00, 0x3C, 0x00, 0x1C, 0x00, 0x1C, 0x00, 0x0C, 0x00, 0x0C, 0x00, 0x1C, 0x00,
             0x1C, 0x00, 0x3C, 0x00, 0x7C, 0x00, 0x00, 0x00}};
    ssd1306_Fill(Black);
    for (size_t i = 0; i < 4; i++)
    {
        ssd1306_DrawRegion(i * W, 0, W, H, fonts[i], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
    }                                                                      // 第一行

    for (size_t i = 0; i < 6; i++)
    {
        ssd1306_DrawRegion(i * W, 25, W, H, fonts[i + 4], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
    }
    ssd1306_DrawRegion(6 * W, 25, W, H, fonts[13], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(7 * W, 25, W, H, fonts[14], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(8 * W, 25, W, H, fonts[16], sizeof(fonts[0]), S); // 第二行

    ssd1306_DrawRegion(0 * W, 45, W, H, fonts[10], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(1 * W, 45, W, H, fonts[11], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(2 * W, 45, W, H, fonts[8], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(3 * W, 45, W, H, fonts[12], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(4 * W, 45, W, H, fonts[6], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(5 * W, 45, W, H, fonts[7], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(6 * W, 45, W, H, fonts[13], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(7 * W, 45, W, H, fonts[15], sizeof(fonts[0]), S);
    ssd1306_DrawRegion(8 * W, 45, W, H, fonts[16], sizeof(fonts[0]), S); // 第三行

    ssd1306_UpdateScreen();
    sleep(DELAY_1S);
    int number=enternumbers_2();
    return number;

}
void navigationpage()
{
    int start_place = 0;
    int end_place = 0;
    int final_des = 0;
    start_place = navistart();
    sleep(1);
    end_place = naviend();
    sleep(1);
    printf("start_place=%d  end_place=%d\n",start_place,end_place);
    
    const uint32_t W = 12, H = 12, S = 16;
    uint8_t fonts[][24] =
        {
            /* [字库]：[HZK1212宋体] [数据排列]:从左到右从上到下 [取模方式]:横向8点左高位 [正负反色]:否 [去掉重复后]共10个字符
    [总字符库]："已接受应急导航请求！"*/

            {
                /*-- ID:0,字符:"已",ASCII编码:D2D1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x00,
                0x00,
                0x7F,
                0xC0,
                0x00,
                0x40,
                0x40,
                0x40,
                0x40,
                0x40,
                0x7F,
                0xC0,
                0x40,
                0x00,
                0x40,
                0x00,
                0x40,
                0x20,
                0x40,
                0x20,
                0x40,
                0x20,
                0x3F,
                0xE0,
            },
            {
                /*-- ID:1,字符:"接",ASCII编码:BDD3,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x21,
                0x00,
                0x20,
                0x80,
                0x27,
                0xE0,
                0xF2,
                0x40,
                0x2F,
                0xF0,
                0x31,
                0x00,
                0xE2,
                0x20,
                0x2F,
                0xF0,
                0x24,
                0x40,
                0x23,
                0x80,
                0xA6,
                0x60,
                0x58,
                0x10,
            },
            {
                /*-- ID:2,字符:"受",ASCII编码:CADC,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x03,
                0xC0,
                0x7C,
                0x00,
                0x12,
                0x40,
                0x12,
                0x80,
                0x7F,
                0xF0,
                0x40,
                0x10,
                0xBF,
                0xA0,
                0x10,
                0x80,
                0x09,
                0x00,
                0x06,
                0x00,
                0x19,
                0x80,
                0xE0,
                0x70,
            },
            {
                /*-- ID:3,字符:"应",ASCII编码:D3A6,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x04,
                0x00,
                0x02,
                0x20,
                0x7F,
                0xF0,
                0x40,
                0x00,
                0x44,
                0x40,
                0x54,
                0x40,
                0x52,
                0x40,
                0x4A,
                0x80,
                0x48,
                0x80,
                0x41,
                0x00,
                0x40,
                0x20,
                0xBF,
                0xF0,
            },
            {
                /*-- ID:4,字符:"急",ASCII编码:BCB1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x08,
                0x00,
                0x1F,
                0x00,
                0x22,
                0x40,
                0x7F,
                0xE0,
                0x80,
                0x40,
                0x3F,
                0xC0,
                0x00,
                0x40,
                0x3F,
                0xC0,
                0x04,
                0x00,
                0x52,
                0x20,
                0x90,
                0x90,
                0x0F,
                0x80,
            },
            {
                /*-- ID:7,字符:"请",ASCII编码:C7EB,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x01,
                0x20,
                0x4F,
                0xF0,
                0x21,
                0x00,
                0x07,
                0xE0,
                0xE1,
                0x00,
                0x2F,
                0xF0,
                0x24,
                0x20,
                0x27,
                0xE0,
                0x2C,
                0x20,
                0x37,
                0xE0,
                0x24,
                0x20,
                0x04,
                0x60,
            },
            {
                /*-- ID:8,字符:"求",ASCII编码:C7F3,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
                0x05,
                0x00,
                0x04,
                0x80,
                0xFF,
                0xF0,
                0x04,
                0x00,
                0x44,
                0x40,
                0x26,
                0x80,
                0x0D,
                0x00,
                0x15,
                0x00,
                0x24,
                0x80,
                0xC4,
                0x70,
                0x14,
                0x20,
                0x0C,
                0x00,
            },
            {/*-- ID:9,字符:"！",ASCII编码:A3A1,对应字:宽x高=12x12,画布:宽W=16 高H=12,共24字节*/
             0x00, 0x00, 0x18, 0x00, 0x3C, 0x00, 0x3C, 0x00, 0x3C, 0x00, 0x18, 0x00, 0x18, 0x00, 0x00, 0x00,
             0x18, 0x00, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00}};
    ssd1306_Fill(Black);
    for (size_t i = 0; i < sizeof(fonts) / sizeof(fonts[0]); i++)
    {
        ssd1306_DrawRegion((i + 1) * W, 30, W, H, fonts[i], sizeof(fonts[0]), S); // 0,W,H，W 第二个是高度，
    }
    ssd1306_UpdateScreen();
    sleep(DELAY_1S);

    
    final_des = get_final_des(start_place, end_place);
    char nav[100] = "navigate,";
    char change_str[2];
    sprintf(change_str, "%d", final_des);
    strcat(nav, change_str);
    printf("nav_message=%s\n",nav);
    sendto(sockfd_udp, nav, strlen(nav), 0, (struct sockaddr *)&clientAddr_udp, sizeof(clientAddr_udp));
    nav_label = 0;
    control_light(start_place, end_place);
}

void wholefunc()
{
    while (1)
    {
        functionpage();
        enterword(&funcword);
        if (funcword == 1)
        {
            navigationpage();
            funcword = 0;
        }
        else if (funcword == 2)
        {
            humanadjust();
        }
        sleep(3);
    }
}

void TestGetTick(void)
{
    uint32_t tick = NUMBER_100 * NUMBER_100; // 10 * 1000;0.1s?
    for (int i = 0; i < MAX_COUNT; i++)
    {
        usleep(tick);
        printf("HAL_GetTick(): %d\r\n", HAL_GetTick());
    }

    for (int i = 0; i < MAX_COUNT; i++)
    {
        HAL_Delay(DELAY_25MS);
        printf(" HAL_GetTick(): %d\r\n", HAL_GetTick());
    }
}