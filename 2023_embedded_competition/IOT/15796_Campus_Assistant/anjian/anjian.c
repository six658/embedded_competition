#include <stdio.h>
#include <unistd.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio_ex.h"
#include "iot_gpio.h"
#include <string.h>
#include "ohos_types.h"
#include "iot_errno.h"

#define column1 2
#define column2 14
#define column3 7
#define row1 13
#define row2 8

#define butnBACK 1
#define butnUP 2
#define butnOK 3
#define butnLEFT 5
#define butnDOWN 6
#define butnRIGHT 7

int user_key_value = 0;  
extern int send_time;

static bool isButtonPressed = false;  // 状态变量，跟踪按钮是否已按下
static bool isButtonHandled = false;  // 状态变量，跟踪按钮是否已处理

void but_init(){
    IoTGpioInit(column1);
    IoTGpioSetFunc(column1, IOT_GPIO_FUNC_GPIO_2_GPIO);
    IoTGpioInit(column2);
    IoTGpioSetFunc(column2, IOT_GPIO_FUNC_GPIO_14_GPIO);
    IoTGpioInit(column3);
    IoTGpioSetFunc(column3, IOT_GPIO_FUNC_GPIO_7_GPIO);
    IoTGpioInit(row1);
    IoTGpioSetFunc(row1, IOT_GPIO_FUNC_GPIO_13_GPIO);
    IoTGpioInit(row2);
    IoTGpioSetFunc(row2, IOT_GPIO_FUNC_GPIO_8_GPIO);
    
    printf("BUT_init success\n");
}

void keyboard_init(){
    but_init();
}

void but_set1(){
    IoTGpioSetDir(column1, IOT_GPIO_DIR_IN);
    IoTGpioSetDir(column2, IOT_GPIO_DIR_IN);
    IoTGpioSetDir(column3, IOT_GPIO_DIR_IN);
    IoTGpioSetDir(row1, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(row2, IOT_GPIO_DIR_OUT);
    IoTGpioSetPull(column1, IOT_GPIO_PULL_DOWN);
    IoTGpioSetPull(column2, IOT_GPIO_PULL_DOWN);
    IoTGpioSetPull(column3, IOT_GPIO_PULL_DOWN);
    IoTGpioSetOutputVal(row1, IOT_GPIO_VALUE1);
    IoTGpioSetOutputVal(row2, IOT_GPIO_VALUE1);
}
void but_set2(){
    IoTGpioSetDir(column1, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(column2, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(column3, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(row1, IOT_GPIO_DIR_IN);
    IoTGpioSetDir(row2, IOT_GPIO_DIR_IN);
    IoTGpioSetPull(row1, IOT_GPIO_PULL_DOWN);
    IoTGpioSetPull(row2, IOT_GPIO_PULL_DOWN);
    IoTGpioSetOutputVal(column1, IOT_GPIO_VALUE1);
    IoTGpioSetOutputVal(column2, IOT_GPIO_VALUE1);
    IoTGpioSetOutputVal(column3, IOT_GPIO_VALUE1);
}

int get_button1(){
    int val;
    IoTGpioGetInputVal(column1, &val);
    if(val==1){//第一列
        return 1;
    }
    IoTGpioGetInputVal(column2, &val);
    if(val==1){//第二列
        return 2;
    }
    IoTGpioGetInputVal(column3, &val);
    if(val==1){//第三列
        return 3;
    }
    else
        return 0;
}

int get_button2(){
    int val;
    IoTGpioGetInputVal(row1, &val);
    if(val==1){//第一行
        return 1;
    }
    IoTGpioGetInputVal(row2, &val);
    if(val==1){//第二行
        return 2;
    }
    else
        return 0;
}

static void HelloWorld(void) {
    keyboard_init();
    printf("keyboard_init successful\n");
    int column = 0, row = 0;  // 列、行

    while (1) {
        but_set1();
        column = get_button1();
        if (column != 0) {
            but_set2();
            if (!isButtonHandled) {
                isButtonPressed = true;  // 按钮已按下
            }
        } else {
            isButtonPressed = false;  // 按钮未按下
            isButtonHandled = false;  // 重置按钮处理状态
        }

        usleep(10000);

        row = get_button2();

        if (row == 1 && isButtonPressed && !isButtonHandled) {  // 只在按钮按下后且未处理时读取数值
            if (column == 1) {  // 按钮1
                send_time = 100;
                usleep(200000);  //强制更新主页面参数
                user_key_value = butnBACK;
                printf("but1\r\n");
            } else if (column == 2) {  // 按钮2
                user_key_value = butnUP;
                printf("but2\r\n");
            } else if (column == 3) {  // 按钮3
                user_key_value = butnOK;
                printf("but3\r\n");
            }
            isButtonHandled = true;  // 按钮已处理
        }

        if (row == 2 && isButtonPressed && !isButtonHandled) {  // 只在按钮按下后且未处理时读取数值
            if (column == 1) {  // 按钮5
                user_key_value = butnLEFT;
                printf("but5\r\n");
            } else if (column == 2) {  // 按钮6
                user_key_value = butnDOWN;
                printf("but6\r\n");
            } else if (column == 3) {  // 按钮7
                user_key_value = butnRIGHT;
                printf("but7\r\n");
            }

            isButtonHandled = true;  // 按钮已处理
        }

        usleep(150000);
        row = 0;
        column = 0;
    }
}

static void BUTTONTASK(void) {
    osThreadAttr_t attr;
    attr.name = "HelloWorld";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024*8; // 堆栈大小为 1024, 如果发生栈溢出则需增大
    attr.priority = osPriorityNormal;
    if (osThreadNew((osThreadFunc_t) HelloWorld, NULL, &attr) == NULL) {
        printf("[HelloWorld] FaiRGB0 to create BUTTONTask!\n");
    }
}
APP_FEATURE_INIT(BUTTONTASK);