#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <math.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifiiot_gpio_ex.h"
#include "wifiiot_errno.h"
#include "wifiiot_adc.h"
#include "wifiiot_gpio.h"
#include "hi_time.h"
#include "wifiiot_errno.h"
#include "wifiiot_uart.h"
#include <stdint.h>

#define ADC_TASK_STACK_SIZE 1024 * 24
#define ADC_TASK_PRIO 24
#define UART_BUFF_SIZE 64


//DS18B20_Reset_01函数
static void DS18B20_Reset_01(void)
{
    GpioInit();
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_10, WIFI_IOT_IO_FUNC_GPIO_10_GPIO);
    GpioSetDir(WIFI_IOT_GPIO_IDX_10, WIFI_IOT_GPIO_DIR_OUT);
    GpioSetOutputVal(WIFI_IOT_GPIO_IDX_10, 0); //单片机将DQ拉低
    hi_udelay(750);   //精确延时，大于480us
    GpioSetOutputVal(WIFI_IOT_GPIO_IDX_10, 1);//拉高总线,总线的释放
    hi_udelay(80);//稍作延时
    GpioSetDir(WIFI_IOT_GPIO_IDX_10, WIFI_IOT_GPIO_DIR_IN);
    IoSetPull(WIFI_IOT_GPIO_IDX_10,WIFI_IOT_IO_PULL_NONE);
    WifiIotGpioValue OutputVal = {1};
    GpioGetInputVal(WIFI_IOT_GPIO_IDX_10, &OutputVal);
    //if(OutputVal == 0)
    //{
        //printf("DS18B20初始化成功\r\n");
    //}
    hi_udelay(400);
}

//DS18B20_Reset_02函数
static void DS18B20_Reset_02(void)
{
    GpioInit();
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_2, WIFI_IOT_IO_FUNC_GPIO_2_GPIO);
    GpioSetDir(WIFI_IOT_GPIO_IDX_2, WIFI_IOT_GPIO_DIR_OUT);
    GpioSetOutputVal(WIFI_IOT_GPIO_IDX_2, 0); //单片机将DQ拉低
    hi_udelay(750);   //精确延时，大于480us
    GpioSetOutputVal(WIFI_IOT_GPIO_IDX_2, 1);//拉高总线,总线的释放
    hi_udelay(80);//稍作延时
    GpioSetDir(WIFI_IOT_GPIO_IDX_2, WIFI_IOT_GPIO_DIR_IN);
    IoSetPull(WIFI_IOT_GPIO_IDX_2,WIFI_IOT_IO_PULL_NONE);
    WifiIotGpioValue OutputVal = {1};
    GpioGetInputVal(WIFI_IOT_GPIO_IDX_2, &OutputVal);
    //if(OutputVal == 0)
    //{
        //printf("DS18B20初始化成功\r\n");
    //}
    hi_udelay(400);
}

//DS18B20_WriteData_01写入数据函数
static void DS18B20_WriteData_01(unsigned char data)
{
    GpioInit();
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_10, WIFI_IOT_IO_FUNC_GPIO_10_GPIO);
    GpioSetDir(WIFI_IOT_GPIO_IDX_10, WIFI_IOT_GPIO_DIR_OUT);
    unsigned char j,DQ;
    for(j=0;j<8;j++)
    {
        GpioSetOutputVal(WIFI_IOT_GPIO_IDX_10, 0);
        hi_udelay(4); 
        DQ = data & 0x01;//取出最低位
        GpioSetOutputVal(WIFI_IOT_GPIO_IDX_10, DQ);//写入数据
        hi_udelay(65); 
        GpioSetOutputVal(WIFI_IOT_GPIO_IDX_10, 1);//释放总线
        data = data>>1;
    }
}

//DS18B20_WriteData_02写入数据函数
static void DS18B20_WriteData_02(unsigned char data)
{
    GpioInit();
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_2, WIFI_IOT_IO_FUNC_GPIO_2_GPIO);
    GpioSetDir(WIFI_IOT_GPIO_IDX_2, WIFI_IOT_GPIO_DIR_OUT);
    unsigned char j,DQ;
    for(j=0;j<8;j++)
    {
        GpioSetOutputVal(WIFI_IOT_GPIO_IDX_2, 0);
        hi_udelay(4); 
        DQ = data & 0x01;//取出最低位
        GpioSetOutputVal(WIFI_IOT_GPIO_IDX_2, DQ);//写入数据
        hi_udelay(65); 
        GpioSetOutputVal(WIFI_IOT_GPIO_IDX_2, 1);//释放总线
        data = data>>1;
    }
}

//DS18B20_ReadData_01读数据函数
static unsigned char DS18B20_ReadData_01(void)
{
    GpioInit();
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_10, WIFI_IOT_IO_FUNC_GPIO_10_GPIO);
    GpioSetDir(WIFI_IOT_GPIO_IDX_10, WIFI_IOT_GPIO_DIR_OUT);
    unsigned char j,rdata =0;
    WifiIotGpioValue OutputVal = {1};
    for(j=0;j<8;j++)
    {
        GpioSetOutputVal(WIFI_IOT_GPIO_IDX_10, 0);
        rdata= rdata>>1;
        hi_udelay(5); 
        GpioSetOutputVal(WIFI_IOT_GPIO_IDX_10, 1);//释放总线
        hi_udelay(8); 
        GpioSetDir(WIFI_IOT_GPIO_IDX_10, WIFI_IOT_GPIO_DIR_IN);
        IoSetPull(WIFI_IOT_GPIO_IDX_10,WIFI_IOT_IO_PULL_NONE);
        GpioGetInputVal(WIFI_IOT_GPIO_IDX_10, &OutputVal);
        if(OutputVal == 1)
        {
            rdata = rdata | 0x80;
        }
        hi_udelay(65); 
        GpioSetDir(WIFI_IOT_GPIO_IDX_10, WIFI_IOT_GPIO_DIR_OUT);
        GpioSetOutputVal(WIFI_IOT_GPIO_IDX_10, 1);//释放总线
    }
    return rdata;
}

//DS18B20_ReadData_02读数据函数
static unsigned char DS18B20_ReadData_02(void)
{
    GpioInit();
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_2, WIFI_IOT_IO_FUNC_GPIO_2_GPIO);
    GpioSetDir(WIFI_IOT_GPIO_IDX_2, WIFI_IOT_GPIO_DIR_OUT);
    unsigned char j,rdata =0;
    WifiIotGpioValue OutputVal = {1};
    for(j=0;j<8;j++)
    {
        GpioSetOutputVal(WIFI_IOT_GPIO_IDX_2, 0);
        rdata= rdata>>1;
        hi_udelay(5); 
        GpioSetOutputVal(WIFI_IOT_GPIO_IDX_2, 1);//释放总线
        hi_udelay(8); 
        GpioSetDir(WIFI_IOT_GPIO_IDX_2, WIFI_IOT_GPIO_DIR_IN);
        IoSetPull(WIFI_IOT_GPIO_IDX_2,WIFI_IOT_IO_PULL_NONE);
        GpioGetInputVal(WIFI_IOT_GPIO_IDX_2, &OutputVal);
        if(OutputVal == 1)
        {
            rdata = rdata | 0x80;
        }
        hi_udelay(65); 
        GpioSetDir(WIFI_IOT_GPIO_IDX_2, WIFI_IOT_GPIO_DIR_OUT);
        GpioSetOutputVal(WIFI_IOT_GPIO_IDX_2, 1);//释放总线
    }
    return rdata;
}

//DS18B20_01读取温度函数
static float GetTemp_01(void)
{
        unsigned char tempL;
        unsigned short tempH;
        float temp = 0;
        DS18B20_Reset_01();
        DS18B20_WriteData_01(0xcc);//跳过ROM检测
        DS18B20_WriteData_01(0x44);//开始温度转换
        DS18B20_Reset_01();
        DS18B20_WriteData_01(0xcc);//跳过ROM检测
        DS18B20_WriteData_01(0xBE);//读暂存器
        tempL = DS18B20_ReadData_01();//读温度低位
        tempH = DS18B20_ReadData_01();//读温度高位
        tempH = (tempH<<8) | tempL;
        if((tempH & 0xF800)==0xF800)//如果温度是负值
        {
            tempH = ~tempH + 1;
        }
        temp = tempH*0.0625;
        return temp;
}

//DS18B20_02读取温度函数
static float GetTemp_02(void)
{
        unsigned char tempL;
        unsigned short tempH;
        float temp = 0;
        DS18B20_Reset_02();
        DS18B20_WriteData_02(0xcc);//跳过ROM检测
        DS18B20_WriteData_02(0x44);//开始温度转换
        DS18B20_Reset_02();
        DS18B20_WriteData_02(0xcc);//跳过ROM检测
        DS18B20_WriteData_02(0xBE);//读暂存器
        tempL = DS18B20_ReadData_02();//读温度低位
        tempH = DS18B20_ReadData_02();//读温度高位
        tempH = (tempH<<8) | tempL;
        if((tempH & 0xF800)==0xF800)//如果温度是负值
        {
            tempH = ~tempH + 1;
        }
        temp = tempH*0.0625;
        return temp;
}
//获取电压值函数
static float GetVoltage(void)
{
    unsigned short voltage;
    AdcRead(WIFI_IOT_ADC_CHANNEL_6, &voltage, WIFI_IOT_ADC_EQU_MODEL_8, WIFI_IOT_ADC_CUR_BAIS_DEFAULT, 0xff);
    return (float)voltage * 1.8 * 4 * 11/ 4096.0;
}

//获取电流值函数
static float Getcurrent(void)
{
    unsigned short current;
    AdcRead(WIFI_IOT_ADC_CHANNEL_4, &current, WIFI_IOT_ADC_EQU_MODEL_8, WIFI_IOT_ADC_CUR_BAIS_DEFAULT, 0xff);
    return ((float)current * 1.8 * 4 / 4096.0-1.675)*2;
}

//报警系统和继电器IO初始化函数
static void Beep_Init(void)
{
    GpioInit();
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_8, WIFI_IOT_IO_FUNC_GPIO_8_GPIO);
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_8, WIFI_IOT_GPIO_DIR_OUT);
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_14, WIFI_IOT_IO_FUNC_GPIO_14_GPIO);
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_14, WIFI_IOT_GPIO_DIR_OUT); 
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_0, WIFI_IOT_IO_FUNC_GPIO_0_GPIO);
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_0, WIFI_IOT_GPIO_DIR_OUT); 
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_11, WIFI_IOT_IO_FUNC_GPIO_11_GPIO);
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_11, WIFI_IOT_GPIO_DIR_OUT); 

}
uint8_t uart_buff[UART_BUFF_SIZE] = {0};
uint8_t *uart_buff_ptr = uart_buff;
//PLC模块通信函数
static void Send_Message(const char *data)
{
    //uint8_t uart_buff[UART_BUFF_SIZE] = {0};
    //uint8_t *uart_buff_ptr = uart_buff;
    WifiIotUartAttribute uart_attr = 
    {
            .baudRate = 9600,
            .dataBits = 8,
            .stopBits = 1,
            .parity = 0,
    };
    UartInit(WIFI_IOT_UART_IDX_1, &uart_attr, NULL);
    UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)data, strlen(data));

    UartRead(WIFI_IOT_UART_IDX_1, uart_buff_ptr, UART_BUFF_SIZE);
    printf("Uart1 read data:%s\r\n", uart_buff_ptr);
}


//主任务函数
static void ADCTask(void)
{

    Beep_Init();
    //报警系统初始关闭
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8, 1);//Beep
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_14, 0);//Led
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_0, 1);//Relay
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_11, 1);//PLC不复位
    
    float Voltage = 0;
    float Current = 0;
    float Temp_01 = 0;
    float Temp_02 = 0;
    float Power = 0;
    unsigned char Alarm = 0;
    unsigned char Line_status  = 0;
    int Relay = 0;
    int ret = 0;
    while (1)
    { 
        Voltage = GetVoltage();
        Current = Getcurrent();
        Temp_01 = GetTemp_01();
        Temp_02 = GetTemp_02();
        Power = Voltage * Current;
        //在线路正常运行的时候出现的电流过大
        if (Current > 0.8)
        {
            Alarm = 1;
            //本地报警系统开启
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8, 0);//Beep
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_14, 1);//Led
        }
        //导线温度异常报警
        if (Temp_01 > 40)
        {
            //本地报警系统开启
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8, 0);//Beep
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_14, 1);//Led
        }
        //正常情况下报警系统关闭
        else
        {
            Alarm = 0;
            //报警系统关闭
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8, 1);//Beep
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_14, 0);//Led
        }
        //数据编码发送到主机
        char str[34];
        sprintf(str,"%.2f,%.2f,%.2f,%.2f,%.2f,%d,%d",Voltage,Current,Temp_01,Temp_02,Power,Alarm,Line_status);
        printf("data is %s\r\n",str);
        Send_Message(str);
        //接受到主机的命令数据，并进行线路通断的相关处理
        char str1[UART_BUFF_SIZE];
        sprintf(str1, "%s", uart_buff_ptr);
        ret = sscanf(str1, "%d", &Relay);
        printf("ret=%d, Relay=%d\r\n", ret, Relay); 
        if(Relay == 1)
        {
            Line_status = 1;
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_0, 0);//Realy
        }
        if(Relay == 0)
        {
            Line_status = 0;
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_0, 1);//Realy
        }
        sleep(2);
    } 

}

//创建任务
static void ADCExampleEntry(void)
{
    osThreadAttr_t attr;

    attr.name = "ADCTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = ADC_TASK_STACK_SIZE;
    attr.priority = ADC_TASK_PRIO;

    if (osThreadNew((osThreadFunc_t)ADCTask, NULL, &attr) == NULL)
    {
        printf("[ADCExample] Falied to create ADCTask!\n");
    }
}

APP_FEATURE_INIT(ADCExampleEntry);