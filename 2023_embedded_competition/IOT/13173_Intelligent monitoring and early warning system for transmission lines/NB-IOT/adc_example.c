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


#define ADC_TASK_STACK_SIZE 1024 * 24
#define ADC_TASK_PRIO 24
#define UART_BUFF_SIZE 1000

static const char *data = "AT+CSQ\r\n";
static const char *data1 = "AT+ECMTCFG=\"cloud\",0,3,1\r\n";
static const char *data2 = "AT+ECMTOPEN=0,\"6438a71d6e.st1.iotda-device.cn-north-4.myhuaweicloud.com\",1883\r\n";
static const char *data3 = "AT+ECMTCONN=0,\"zy-nbiot_0_0_2023070712\",\"zy-nbiot\",\"8df125961a8f488979b3d07750da7dae2b87bf252e76a547b6d1ff53e49e2e2e\"\r\n";
static const char *data4 = "AT+ECMTPUB=0,1,1,1,\"$oc/devices/zy-nbiot/sys/properties/report\",\"{\"services\":[{\"service_id\":\"zy-nb-iot\",\"properties\":{\"Voltage\": 0,\"Current\":0,\"Power\":0,\"Temp_01\":0,\"Temp_02\":0,\"Out_Voltage\":0,\"Temp\":0,\"Humi\":0,\"Line_status\":0,\"Alarm\":0}}]}\r\n";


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

//获取红外传感器输出电压函数
static float Get_Out_Voltage(void)
{
    unsigned short out_voltage;
    AdcRead(WIFI_IOT_ADC_CHANNEL_3, &out_voltage, WIFI_IOT_ADC_EQU_MODEL_8, WIFI_IOT_ADC_CUR_BAIS_DEFAULT, 0xff);
    return (float)out_voltage * 1.8 * 4 / 4096.0;
}

//应该延时了1us吧
void delay_us(int num)
{
    while(num--)
    {
        for(int i=0;i<25;i++){}
    }
}

WifiIotGpioValue inputdata={0};
WifiIotGpioValue outputdata={0};
int DHT11RstAndCheck(void)
{
     int timer = 0;
    GpioInit();
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_0,WIFI_IOT_IO_FUNC_GPIO_0_GPIO);
    IoSetPull(WIFI_IOT_IO_NAME_GPIO_0, WIFI_IOT_IO_PULL_UP);
    GpioSetDir(WIFI_IOT_GPIO_IDX_0,WIFI_IOT_GPIO_DIR_OUT);
    GpioSetOutputVal(WIFI_IOT_GPIO_IDX_0, 0);
    osDelay(2U);
    GpioSetOutputVal(WIFI_IOT_GPIO_IDX_0, 1);
     delay_us(30);     	       //拉高20~40us  
    GpioSetDir(WIFI_IOT_GPIO_IDX_0,WIFI_IOT_GPIO_DIR_IN);
    GpioGetInputVal(WIFI_IOT_GPIO_IDX_0,&inputdata);
    int num=0;
    while(inputdata&&num<=100)
    {
        num++;
        GpioGetInputVal(WIFI_IOT_GPIO_IDX_0,&inputdata);
    }
    if(num>100)return 0;
    while(!inputdata&&timer<=100)
    {
        timer++;
        delay_us(1);
        GpioGetInputVal(WIFI_IOT_GPIO_IDX_0,&inputdata);
    }
 
    if (timer>100 || timer<20) //判断响应时间
    {
        return 0;
    }
    timer = 0;
    while(inputdata&&timer<=100)
    {
        timer++;
        GpioGetInputVal(WIFI_IOT_GPIO_IDX_0,&inputdata);
        delay_us(1);
    }
    if (timer>100 || timer<20) //检测响应信号之后的高电平
    {
        return 0;
    }
    return 1;
}
 
 
// /*读取一字节数据，返回值-读到的数据*/
int DHT11ReadByte(void)
{
    uint8_t i;
    int byt = 0;
    for (i=0; i<8; i++)
    {
        GpioGetInputVal(WIFI_IOT_GPIO_IDX_0,&inputdata);
        int num=0;
        while (inputdata&&num<=100)  //等待低电平，数据位前都有50us低电平时隙
        {
            GpioGetInputVal(WIFI_IOT_GPIO_IDX_0,&inputdata);
            num++;
        }
        num=0;
        while (!inputdata&&num<=100) //等待高电平，开始传输数据位
        {
            GpioGetInputVal(WIFI_IOT_GPIO_IDX_0,&inputdata);
            num++;
        }
        num=0;
        while(inputdata&&num<=80)
        {
            GpioGetInputVal(WIFI_IOT_GPIO_IDX_0,&inputdata);
            num++;
        }
        byt <<= 1;         //因高位在前，所以左移byt，最低位补0
        if (num>30)      //将总线电平值读取到byt最低位中
        {
            byt |= 0x01;
        }
    }
 
    return byt;
}
 
// /*读取一次数据，返回值：Humi-湿度整数部分数据,Temp-温度整数部分数据；返回值: -1-失败，1-成功*/
int DHT11ReadData(int *Humi, int *Temp)
{
    //printf("access\n");
    int sta = 0;
    uint8_t i;
    int buf[5];
 
    if (DHT11RstAndCheck())         //检测响应信号
    {
        for(i=0;i<5;i++)            //读取40位数据
        {
            buf[i]=DHT11ReadByte(); //读取1字节数据
        }
        if(buf[0]+buf[1]+buf[2]+buf[3] == buf[4]) //校验成功
        {
            *Humi = buf[0];         //保存湿度整数部分数据
            *Temp = buf[2];         //保存温度整数部分数据
        }
        sta = 1;
    }
    else //响应失败返回-1
    {
        *Humi = 0xFF; //响应失败返回255
        *Temp = 0xFF; //响应失败返回255
        sta = -1;
    }
    return sta;    
}

//报警系统初始化函数
static void Beep_Init(void)
{
    GpioInit();
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_8, WIFI_IOT_IO_FUNC_GPIO_8_GPIO);
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_8, WIFI_IOT_GPIO_DIR_OUT);
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_14, WIFI_IOT_IO_FUNC_GPIO_14_GPIO);
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_14, WIFI_IOT_GPIO_DIR_OUT);
}

//NB模块通信函数
static void Send_Message(const char *data)
{
    uint8_t uart_buff[UART_BUFF_SIZE] = {0};
    uint8_t *uart_buff_ptr = uart_buff;
    uint32_t ret;

    WifiIotUartAttribute uart_attr = 
    {
            .baudRate = 9600,
            .dataBits = 8,
            .stopBits = 1,
            .parity = 0,
    };
    ret = UartInit(WIFI_IOT_UART_IDX_1, &uart_attr, NULL);
    if (ret != WIFI_IOT_SUCCESS)
    {
        printf("Failed to init uart! Err code = %d\n", ret);
        return;
    }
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

    unsigned char cloud = 1;
    unsigned char flag_send  = 0;
    unsigned char flag_beep  = 0;
    int Detect = 0;

    Beep_Init();
    while (1)
    {
        printf("***************Detect_example*************\r\n");
        //获取电压
        float Voltage = GetVoltage();
        //获取电流
        float Current = Getcurrent();
        //获取红外传感器输出电压
        float Out_Voltage = Get_Out_Voltage();
        printf("Voltage:%.3fV\n", Voltage);
        printf("Current:%.3fA\n", Current);
        printf("Out_Voltage:%.3fV\n", Out_Voltage);
        //获取温度值
        float Temp_01 = GetTemp_01();
        float Temp_02 = GetTemp_02();
        printf("Temp_03:%.3f°\n", Temp_01);
        printf("Temp_04:%.3f°\n", Temp_02);

        //获取环境温湿度
        int Temp = 0;
        int Humi = 0;
        DHT11ReadData(&Humi,&Temp);
        printf("temp:%d hum:%d\r\n",  Temp, Humi);
        
        int Alarm = 0;
        int Line_status = 1;
        //判断是否进入正常运行模式
        if(Voltage > 20 )
        {
            Detect++;
            if(Detect > 4)//判断进入了正常运行模式
            {
                Detect = 0;
                flag_beep = 1;
            }
        }
    //进入正常运行模式之后开始异常量检测
    if(flag_beep==1)
    {
        //在线路正常运行的时候出现的电压过低
        if(Voltage < 5 )
        {
            if(Line_status == 1 )
            {
            Alarm = 1;
            //本地报警系统开启
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8, 0);//Beep
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_14, 1);//Led
            }
        }
        //在线路正常运行的时候出现的电流过大
        if(Current > 0.8)
        {
            Alarm = 1;
            //本地报警系统开启
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8, 0);//Beep
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_14, 1);//Led
        }
        //导线温度异常报警
        if(Temp_01 > 40 )
        {
            //本地报警系统开启
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8, 0);//Beep
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_14, 1);//Led
        }
        //红外传感器报警
        if(Out_Voltage < 3)
        {
            //本地报警系统开启
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8, 0);//Beep
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_14, 1);//Led
        }
        else
        {
            Alarm = 0;
            //报警系统关闭
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8, 1);//Beep
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_14, 0);//Led
        }
    }
        printf("Alarm:%d\r\n", Alarm);
        printf("Line_status:%d\r\n", Line_status);
        float Power = Voltage * Current;
        //开机初始化上云
        if (cloud==1)
        {
            cloud = 0;
            flag_send= 1;
            usleep(60000000);//延时60S等待nb模块连接网络
            Send_Message(data);
            usleep(5000000);
            //NB设备通过MQTT协议上华为云
            Send_Message(data1);
            usleep(10000000);
            Send_Message(data2);
            usleep(10000000);
            Send_Message(data3);
            usleep(10000000);
            Send_Message(data4);//发送测试消息上云
            usleep(10000000);
        }
        //数据编码上传
        char str[300];
        sprintf(str,"AT+ECMTPUB=0,1,1,1,\"$oc/devices/zy-nbiot/sys/properties/report\",\"{\"services\":[{\"service_id\":\"zy-nb-iot\",\"properties\":{\"Voltage\": %.2f,\"Current\":%.3f,\"Power\":%.2f,\"Temp_01\":%.2f,\"Temp_02\":%.2f,\"Out_Voltage\":%.2f,\"Temp\":%d,\"Humi\":%d,\"Line_status\":%d,\"Alarm\":%d}}]}\r\n", Voltage, Current, Power, Temp_01, Temp_02, Out_Voltage , Temp, Humi, Line_status, Alarm);
        if(flag_send==1)
        {
            Send_Message(str);
            usleep(10000000);
        }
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