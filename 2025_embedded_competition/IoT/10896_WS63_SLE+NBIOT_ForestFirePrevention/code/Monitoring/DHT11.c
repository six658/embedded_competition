#include "DHT11.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "pinctrl.h"
#include "gpio.h"
#include "osal_debug.h"
#include "tcxo.h"

#define OUT 0 // 输出模式
#define IN 1  // 输入模式
#define DHT11_PIN 12

/**
 * @brief  OneWire总线初始化函数
 * @param  state: 指定初始化状态，输入或输出
 *         - 1: 输入模式
 *         - 0: 输出模式
 */
void OneWire_Init(unsigned char state)
{
    uapi_tcxo_init();
    uapi_pin_set_mode(DHT11_PIN, PIN_MODE_0);

    if (state)
    {
        uapi_pin_set_pull(DHT11_PIN, PIN_PULL_TYPE_DISABLE);
        uapi_gpio_set_dir(DHT11_PIN, GPIO_DIRECTION_INPUT);
    }
    else
    {
        uapi_pin_set_pull(DHT11_PIN, PIN_PULL_TYPE_UP);
        uapi_gpio_set_dir(DHT11_PIN, GPIO_DIRECTION_OUTPUT);
    }
}

/**
 * @brief  设置OneWire总线为高电平
 */
void OneWire_Set()
{
    uapi_gpio_set_val(DHT11_PIN, 1);
}

/**
 * @brief  设置OneWire总线为低电平
 */
void OneWire_Clr()
{
    uapi_gpio_set_val(DHT11_PIN, 0);
}

/**
 * @brief  读取OneWire总线状态
 * @return 当前总线状态，高电平或低电平
 */
unsigned char OneWire_Read()
{
    return uapi_gpio_get_val(DHT11_PIN);
}

/**
 * @brief  初始化并启动OneWire总线的通信
 */
void OneWire_Start()
{
    OneWire_Set();          // 设置OneWire总线为高电平
    uapi_tcxo_delay_ms(30); // 延时30毫秒
    OneWire_Init(OUT);      // 初始化OneWire总线为输出模式
    OneWire_Clr();          // 设置OneWire总线为低电平
    uapi_tcxo_delay_ms(20); // 延时20毫秒
    OneWire_Set();          // 设置OneWire总线为高电平
    uapi_tcxo_delay_ms(30); // 延时30毫秒
    OneWire_Init(IN);       // 初始化OneWire总线为输入模式
}

/**
 * @brief  从OneWire总线上读取一个比特
 * @return 读取到的数据比特
 */
unsigned char OneWire_ReadBit()
{
    unsigned char i, Data = 0; // 初始化数据变量
    for (i = 0; i < 8; i++)    // 读取8个比特
    {
        Data <<= 1;            // 左移一位
        while (OneWire_Read()) // 等待总线被拉低
            ;
        while (!OneWire_Read()) // 等待总线被释放
            ;
        uapi_tcxo_delay_us(40); // 延时40微秒
        if (OneWire_Read())     // 读取当前总线状态
        {
            Data |= 1; // 如果为高电平，设置当前位为1
        }
        else
        {
            Data |= 0; // 如果为低电平，设置当前位为0
        }
    }
    return Data; // 返回读取到的数据
}

/**
 * DHT11复位函数
 * 初始化OneWire总线为输出模式，然后发送复位信号
 */
void DHT11_Reset(void)
{
    OneWire_Init(OUT);      // 初始化OneWire总线为输出模式
    OneWire_Clr();          // 清除OneWire总线
    uapi_tcxo_delay_ms(20); // 延时20毫秒
    OneWire_Set();          // 设置OneWire总线
    uapi_tcxo_delay_us(30); // 延时30微秒
}

/**
 * DHT11连接检查函数
 * 检查DHT11传感器是否正常连接和响应
 * 返回值: 1表示未检测到DHT11，0表示检测到DHT11
 */
unsigned char DHT11_ConnectCheck(void)
{
    unsigned char i = 0;                      // 初始化计数器
    OneWire_Init(IN);                         // 初始化OneWire总线为输入模式
    while ((OneWire_Read() == 1) && i <= 100) // 等待DHT11拉低总线
    {
        i++; // 计数器递增
        uapi_tcxo_delay_us(1);
    }
    if (i >= 100) // 如果计数器超过100，表示未检测到DHT11
    {
        return 1; // 返回1表示未检测到DHT11
    }
    else
    {
        i = 0; // 重置计数器
    }
    while ((OneWire_Read() == 0) && i <= 100) // 等待DHT11释放总线
    {
        i++; // 计数器递增
        uapi_tcxo_delay_us(1);
    }
    if (i >= 100) // 如果计数器超过100，表示未检测到DHT11
    {
        return 1; // 返回1表示未检测到DHT11
    }
    return 0; // 返回0表示检测到DHT11
}

/**
 * DHT11初始化函数
 * 初始化OneWire总线，复位DHT11，并检查DHT11是否正常连接
 */
void DHT11_Init(void)
{
a:
    OneWire_Init(OUT);           // 初始化OneWire总线
    DHT11_Reset();               // 复位DHT11
    while (DHT11_ConnectCheck()) // 检查DHT11是否正常连接
    {
        printf("DHT11 Error!\r\n");
        uapi_tcxo_delay_ms(2000);
        goto a;
    }
}

/**
 * 读取DHT11数据函数
 * 从DHT11读取温度和湿度数据
 * 参数data: 用于存储读取到的温度和湿度数据的数组
 */
void DHT11_Read_Byte(unsigned char data[4])
{
    unsigned char buf[5];          // 用于存储读取到的数据
    unsigned char i;               // 循环变量
    DHT11_Reset();                 // 复位DHT11
    if (DHT11_ConnectCheck() == 0) // 检查DHT11是否正常连接
    {
        for (i = 0; i < 5; i++) // 读取5个字节的数据
        {
            buf[i] = OneWire_ReadBit(); // 读取一个字节的数据
        }
        if ((buf[0] + buf[1] + buf[2] + buf[3]) == buf[4]) // 校验数据
        {
            data[0] = buf[0]; // 存储湿度整数部分
            data[1] = buf[2]; // 存储温度整数部分
            data[2] = buf[1]; // 存储湿度小数部分
            data[3] = buf[3]; // 存储湿度小数部分
        }
    }
}
