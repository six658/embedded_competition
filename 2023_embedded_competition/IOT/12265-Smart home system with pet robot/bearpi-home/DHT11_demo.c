#include <unistd.h>
#include "stdio.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
//#include "oled_demo.h"
#include "wifiiot_i2c.h"
#include "hi_time.h"
#include "blue.h"
/****************************************
复位总线
*****************************************/
#define u8 unsigned char
#define DHT11_GPIO WIFI_IOT_IO_NAME_GPIO_11
// IO操作函数
#define DHT11_DQ_OUT_High GpioSetOutputVal(DHT11_GPIO, 1); // 设置GPIO输出高电平
#define DHT11_DQ_OUT_Low GpioSetOutputVal(DHT11_GPIO, 0);  // 设置GPIO输出低电平

WifiIotGpioValue DHT11_DQ_IN;
u8 t = 0;
u8 temperature;
u8 humidity;

void DHT11_IO_OUT(void)
{
    // 设置GPIO_11为输出模式
    GpioSetDir(DHT11_GPIO, WIFI_IOT_GPIO_DIR_OUT);
}

// 复位DHT11
void DHT11_Rst(void)
{
    DHT11_IO_OUT();    // SET OUTPUT
    DHT11_DQ_OUT_Low;  // 拉低DQ
    hi_udelay(20000);  // 拉低至少18ms
    DHT11_DQ_OUT_High; // DQ=1
    hi_udelay(35);     // 主机拉高20~40us
}

// 获取GPIO输入状态
u8 GPIOGETINPUT(WifiIotIoName id, WifiIotGpioValue *val)
{
    GpioGetInputVal(id, val);
    return *val;
}

/****************************************
设置端口为输入
*****************************************/
void DHT11_IO_IN(void)
{
    GpioSetDir(DHT11_GPIO, WIFI_IOT_GPIO_DIR_IN); // 配置为输入模式
    IoSetPull(DHT11_GPIO, WIFI_IOT_IO_PULL_NONE); // 配置为浮空输入
}

// 等待DHT11的回应
// 返回1:未检测到DHT11的存在
// 返回0:存在
u8 DHT11_Check(void)
{
    u8 retry = 0;
    DHT11_IO_IN();                                                // SET INPUT
    while (GPIOGETINPUT(DHT11_GPIO, &DHT11_DQ_IN) && retry < 100) // DHT11会拉低40~80us
    {
        retry++;
        hi_udelay(1);
    };
    if (retry >= 100)
        return 1;
    else
        retry = 0;

    while ((!GPIOGETINPUT(DHT11_GPIO, &DHT11_DQ_IN)) && retry < 100) // DHT11拉低后会再次拉高40~80us
    {
        retry++;
        hi_udelay(1);
    };
    if (retry >= 100)
        return 1;
    return 0;
}

// 从DHT11读取一个位
// 返回值：1/0
u8 DHT11_Read_Bit(void)
{
    u8 retry = 0;
    while (GPIOGETINPUT(DHT11_GPIO, &DHT11_DQ_IN) && retry < 100)
    { // 等待变为低电平
        retry++;
        hi_udelay(1);
    }
    retry = 0;
    while ((!GPIOGETINPUT(DHT11_GPIO, &DHT11_DQ_IN)) && retry < 100)
    { // 等待变高电平
        retry++;
        hi_udelay(1);
    }
    hi_udelay(40); // 等待40us	//用于判断高低电平，即数据1或0
    if (GPIOGETINPUT(DHT11_GPIO, &DHT11_DQ_IN))
        return 1;
    else
        return 0;
}
// 从DHT11读取一个字节
// 返回值：读到的数据
u8 DHT11_Read_Byte(void)
{
    u8 i, dat;
    dat = 0;
    for (i = 0; i < 8; i++)
    {
        dat <<= 1;
        dat |= DHT11_Read_Bit();
    }
    return dat;
}
// 从DHT11读取一次数据
// temp:温度值(范围:0~50°)
// humi:湿度值(范围:20%~90%)
// 返回值：0,正常;1,读取失败
u8 DHT11_Read_Data(u8 *temp, u8 *humi)
{
    u8 buf[5] = {0};
    u8 i;
    DHT11_Rst();
    if (DHT11_Check() == 0)
    {
        for (i = 0; i < 5; i++) // 读取40位数据
        {
            buf[i] = DHT11_Read_Byte();
        }
        if ((buf[0] + buf[1] + buf[2] + buf[3]) == buf[4]) // 数据校验
        {
            *humi = buf[0];
            *temp = buf[2];
        }
    }
    else
        return 1;
    return 0;
}

// 初始化DHT11的IO口 DQ 同时检测DHT11的存在
// 返回1:不存在
// 返回0:存在

u8 DHT11_Init(void)
{
    // 初始化GPIO
    GpioInit();
    // 设置GPIO_2的复用功能为普通GPIO
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_2, WIFI_IOT_IO_FUNC_GPIO_2_GPIO);
    // 设置GPIO_2为输出模式
    GpioSetDir(WIFI_IOT_GPIO_IDX_2, WIFI_IOT_GPIO_DIR_OUT);
    // 设置GPIO_2输出高电平点亮LED灯
    GpioSetOutputVal(WIFI_IOT_GPIO_IDX_2, 1);
    // 设置GPIO_11的复用功能为普通GPIO
    IoSetFunc(DHT11_GPIO, WIFI_IOT_IO_FUNC_GPIO_11_GPIO);
    // 设置GPIO_11为输出模式
    GpioSetDir(DHT11_GPIO, WIFI_IOT_GPIO_DIR_OUT);
    // 设置GPIO_11输出高电平
    GpioSetOutputVal(DHT11_GPIO, 1);
    DHT11_Rst();          // 复位DHT11
    return DHT11_Check(); // 等待DHT11的回应
}
  
void DHTTask(void)
{
    GpioInit();
    // DHT11_Init();

    // 鍒濆�嬪�?
  //yu  I2cInit(WIFI_IOT_I2C_IDX_0, 100000); /* baudrate: 100000 */
                                         // IoSetFunc(WIFI_IOT_IO_NAME_GPIO_13,WIFI_IOT_IO_FUNC_GPIO_13_I2C0_SDA);
                                         // IoSetFunc(WIFI_IOT_IO_NAME_GPIO_14,WIFI_IOT_IO_FUNC_GPIO_14_I2C0_SCL);
                                         // gpio_9 ??? I2C_SCL
                                         //   hi_io_set_pull(HI_IO_NAME_GPIO_9, HI_IO_PULL_UP);
                                         //   hi_io_set_func(HI_IO_NAME_GPIO_9, HI_IO_FUNC_GPIO_9_I2C0_SCL);
                                         //   // gpio_10 ??? I2C_SDA
                                         //   hi_io_set_pull(HI_IO_NAME_GPIO_10, HI_IO_PULL_UP);
    //  yu                                    //   hi_io_set_func(HI_IO_NAME_GPIO_10, HI_IO_FUNC_GPIO_10_I2C0_SDA);
    // IoSetPull(WIFI_IOT_IO_NAME_GPIO_10, WIFI_IOT_IO_PULL_UP);
    // IoSetFunc(WIFI_IOT_IO_NAME_GPIO_10, WIFI_IOT_IO_FUNC_GPIO_10_I2C0_SDA);
    // // GPIO_9?????I2C0_SCL
    // IoSetPull(WIFI_IOT_IO_NAME_GPIO_9, WIFI_IOT_IO_PULL_UP);
    // IoSetFunc(WIFI_IOT_IO_NAME_GPIO_9, WIFI_IOT_IO_FUNC_GPIO_9_I2C0_SCL);
    // led_init();
    //yu
    while(1){
        if (t % 10 == 0) // 每100ms读取一次
        {
         DHT11_Read_Data(&Temp, &Humi); // 读取温湿度值
       //yu OLED_ShowNum(1, 6, temperature, 4, 16);
        //yu OLED_ShowNum(5, 16, humidity, 4, 16);
        }
        hi_udelay(10);
        t++;
        if (t == 20)
     {
        t = 0;
     }
         hi_udelay(200);
    }
    //osDelay(1);

   //yu OLED_Refresh();
}                                    





// static void DHTExampleEntry(void)
// {
//     osThreadAttr_t attr;

//     attr.name = "DHTTask";
//     attr.attr_bits = 0U;
//     attr.cb_mem = NULL;
//     attr.cb_size = 0U;
//     attr.stack_mem = NULL;
//     attr.stack_size = 1024 * 8;
//     attr.priority = 25;

//     if (osThreadNew((osThreadFunc_t)DHTTask, NULL, &attr) == NULL)
//     {
//         printf("Falied to create DHTTask!\n");
//     }
// }

// APP_FEATURE_INIT(DHTExampleEntry);
// SYS_RUN(DHTTask);