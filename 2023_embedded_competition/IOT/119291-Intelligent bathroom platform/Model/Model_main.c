#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <math.h>

#include "cmsis_os2.h"
#include "wifiiot_errno.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "wifiiot_i2c.h"
#include "wifiiot_i2c_ex.h"
#include "measure.h"
#include "wifiiot_adc.h"
#include "wifiiot_uart.h"
#include "ohos_init.h"
#include "model_base.h"

#define UART_BUFF_SIZE 1000

int judge_LED;
int Model_judge;
int zhong;
int i,j;
int duan;
int judge_bash;
int toggle_judge;
int function_judge;
void UART_Task(void);
/***************************************************************
* 函数名称: F1_Pressed
* 说    明: 人来灯亮 
* 参    数: 无
* 返 回 值: 无
***************************************************************/
static void F1_Pressed(char *arg)
{
    (void)arg;
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_2, 1);//GPIO2同时用于当浴霸暂停使用时亮灯控制
    if(judge_LED==0){
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_2, 0);
    judge_LED=1;
    }
    
}
/***************************************************************
* 函数名称: F2_Pressed
* 说    明: 切换模式。 
* 参    数: 无
* 返 回 值: 无
***************************************************************/
static void F2_Pressed(char *arg)
{
    
    (void)arg;
    if(duan==0)
    duan=1;
    printf("UART WILL RUN!!!duan:%d\n",duan);

}
/***************************************************************
* 函数名称: IO_Init
* 说    明: IO口初始化 
* 参    数: GPIO2：灯；GPIO0、1：IIC；GPIO7、8：浴霸；GPIO5、6：uart GPIO9：风扇；GPIO10：舵机；GPIO13：电磁阀
* 返 回 值: 无
***************************************************************/
static void IO_Init(void)
{
    GpioInit();
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_2, WIFI_IOT_IO_FUNC_GPIO_2_GPIO);
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_2, WIFI_IOT_GPIO_DIR_OUT);


    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_7, WIFI_IOT_IO_FUNC_GPIO_7_GPIO);
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_7, WIFI_IOT_GPIO_DIR_OUT);
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_8, WIFI_IOT_IO_FUNC_GPIO_8_GPIO);
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_8, WIFI_IOT_GPIO_DIR_OUT);
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_9, WIFI_IOT_IO_FUNC_GPIO_9_GPIO);
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_9, WIFI_IOT_GPIO_DIR_OUT);
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_10, WIFI_IOT_IO_FUNC_GPIO_10_GPIO);
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_10, WIFI_IOT_GPIO_DIR_OUT);

    //初始化F1按键，设置为下降沿触发中断
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_11, WIFI_IOT_IO_FUNC_GPIO_11_GPIO);
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_11, WIFI_IOT_GPIO_DIR_IN);
    IoSetPull(WIFI_IOT_IO_NAME_GPIO_11, WIFI_IOT_IO_PULL_UP);
    GpioRegisterIsrFunc(WIFI_IOT_IO_NAME_GPIO_11, WIFI_IOT_INT_TYPE_EDGE, WIFI_IOT_GPIO_EDGE_FALL_LEVEL_LOW, F1_Pressed, NULL);
    //初始化F2按键，设置为下降沿触发中断
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_14, WIFI_IOT_IO_FUNC_GPIO_14_GPIO);

    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_14, WIFI_IOT_GPIO_DIR_IN);
    IoSetPull(WIFI_IOT_IO_NAME_GPIO_14, WIFI_IOT_IO_PULL_UP);
    GpioRegisterIsrFunc(WIFI_IOT_IO_NAME_GPIO_14, WIFI_IOT_INT_TYPE_LEVEL, WIFI_IOT_GPIO_EDGE_FALL_LEVEL_LOW, F2_Pressed, NULL);

    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_13, WIFI_IOT_IO_FUNC_GPIO_13_GPIO);
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_13, WIFI_IOT_GPIO_DIR_OUT);


}
void yuba(int YB){
    if(YB==0){
        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8, 0);
        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_7, 0);    
    }else if(YB==1){
        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8, 0);
        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_7, 1);
    }else if(YB==2){
        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8, 1);
        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_7, 1);
    }
}
void UART_Task(void){
    uint8_t uart_buff[UART_BUFF_SIZE] = {0};
    uint8_t *uart_buff_ptr = uart_buff;
    uint32_t ret;

    WifiIotUartAttribute uart_attr = {

        //baud_rate: 9600
        .baudRate = 9600,

        //data_bits: 8bits
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };

    //Initialize uart driver
    ret = UartInit(WIFI_IOT_UART_IDX_1, &uart_attr, NULL);
    if (ret != WIFI_IOT_SUCCESS)
    {
        printf("Failed to init uart! Err code = %d\n", ret);
        return;
    }
    printf("UART Test Start\n");
    //UartRead(WIFI_IOT_UART_IDX_1, uart_buff_ptr, UART_BUFF_SIZE);
    switch (uart_buff_ptr[5])
    {
        case '0':Model_judge=0;break;
        case '1':Model_judge=1;break;
        case '2':Model_judge=2;break;
        case '3':Model_judge=3;break;
        case '4':Model_judge=4;break;
        case '5':function_judge=5;break;
        case '6':function_judge=6;break;
        case '7':function_judge=7;break;
        case '8':function_judge=8;break;
        case '9':function_judge=9;break;
        case 'a':function_judge=10;break;
        case 'b':function_judge=11;break;
        case 'c':function_judge=12;break;
        case 'd':function_judge=13;break;
        default:break;
    }
    switch (uart_buff_ptr[5])
    {
        case '0':UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)data0, strlen(data0));;break;
        case '1':UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)data1, strlen(data1));;break;
        case '2':UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)data2, strlen(data2));;break;
        case '3':UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)data3, strlen(data3));;break;
        case '4':UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)data4, strlen(data4));;break;
        case '5':UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)data5, strlen(data5));;break;
        case '6':UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)data6, strlen(data6));;break;
        case '7':UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)data7, strlen(data7));;break;
        case '8':UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)data8, strlen(data8));;break;
        case '9':UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)data9, strlen(data9));;break;
        case 'a':UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)dataa, strlen(dataa));;break;
        case 'b':UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)datab, strlen(datab));;break;
        case 'c':UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)datac, strlen(datac));;break;
        case 'd':UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)datad, strlen(datad));;break;
    default:break;
    }
    i=59;
}
/***************************************************************
* 函数名称: Model_Bath
* 说    明: 洗浴程序 
* 参    数: judge_temp,judge_hum
* 返 回 值: 
* 使用GPIO：GPIO2灯，GPIO7，8：浴霸;GPIO9 风扇;
***************************************************************/
void Model_Bath(int judge_temp,int judge_hum){
    printf("Model_Bath RUN!!\n");
        if(judge_temp==0){
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8, 1);
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_7, 1);
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_2, 0);
        }else if(judge_temp==1){
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8, 0);
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_7, 1);
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_2, 0);
        }else{
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_7, 0);
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8, 0); 
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_2, 1);
        }                                                  
        if(judge_hum==0){
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_9, 0);
        }else if(judge_hum==1){
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_9, 1);    
        }
         printf("Model_Bath END!!\n");

}
/***************************************************************
* 函数名称: Model_Wash
* 说    明: 洗浴程序 
* 参    数: judge_temp
* 返 回 值: 
* 使用GPIO：GPIO13电磁阀;
***************************************************************/
void Model_Wash(int judge_TEM){
    printf("Model_Wash RUN!!\n");
    if(judge_TEM<20){
        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_13, 1);   
    }else if(judge_TEM>45){
        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_13, 0);  
    }
    sleep(1);
}
/***************************************************************
* 函数名称: Model_WC
* 说    明: 洗浴程序 
* 参    数: READ
* 返 回 值: 
* 使用GPIO： GPIO9：风扇；GPIO10：舵机；
***************************************************************/
void Model_WC(int read){
    printf("Model_WC RUN!!\n");
    if(read==0){
        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_9, 1); 
    }else{

        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_9, 0); 
        UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)dataf, strlen(dataf)); 
        sleep(5);
        UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)datae, strlen(datae));  
    }
}
/***************************************************************
* 函数名称: Task_main
* 说    明: 主函数及初始默认程序 
* 参    数: 无
* 返 回 值: 无
***************************************************************/
static void Task_main(void){
    Measure data;  //数据读取结构体
    IO_Init();
    Measure_Init(); 
    duan=0;
    i=59;
    while(1){
               
        printf("Model_Free RUN!!!\n");                                                              //
        Measure_Read_Data(&data);                                                                   //  常态读取
        printf("SENSOR:lum:%.2f temp:%.2f hum:%.2f\r\n", data.Lux, data.Temperature, data.Humidity);// 
        if(Model_judge==1){
            printf("Model_Bath RUN!!\n");
            Model_Bath(data.Temperature,data.Humidity);
            printf("Model_Bath RUN!!\n");    
        }
            else if(Model_judge==2){
                printf("Model_Wash RUN!!!\n");
                Measure_Read_Data(&data); 
                i=1;
                Model_Wash(data.Temperature);
           
            }else if(Model_judge==3){
          
            Model_WC(read);
            }else if(Model_judge==4){
                sleep(1000);
            }
        if(duan>0){
            UART_Task();
            sleep(1);
            duan=0;
        }
        switch (function_judge)
        {
        case 5:GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_2, 1); break;
        case 6:GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_2, 0); break;
        case 7:yuba(0); break;
        case 8:yuba(1); break;
        case 9:yuba(2); break;
        case 10:UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)datae, strlen(datae));;  break;
        case 11:UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)dataf, strlen(dataf));;  break;
        case 12:GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_9, 1);  break;
        case 13:GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_9, 0);  break;
        default:
            break;
        }

    }  
}



static void Model_Entry(void)
{

    osThreadAttr_t attr;

    attr.name = "Task_main";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024*8;
    attr.priority = 25;

    if (osThreadNew((osThreadFunc_t)Task_main, NULL, &attr) == NULL)
    {
        printf("[ADCExample] Falied to create UART_Task!\n");
    }
}
APP_FEATURE_INIT(Model_Entry);


