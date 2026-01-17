/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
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

#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include "iot_pwm.h"
#include "hi_time.h"
#include "iot_gpio_ex.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_uart.h"
#include "hi_uart.h"
#include "iot_watchdog.h"
#include "iot_errno.h"
#include "iot_adc.h"
#include "uart_control.h"
#include "mqtt_iot.h"

#define UART_BUFF_SIZE 100  // 串口缓冲区大小
#define LED_INTERVAL_TIME_US 300000  // LED闪烁间隔时间，单位微秒(暂未使用)
#define LED_TASK_PRIO 25  // LED任务优先级(暂未使用)
#define IOT_PWM_PORT_PWM1 1  // PWM端口号
#define IOT_PWM_BEEP 10  // PWM引脚号
#define IOT_GPIO_KEY 5  // GPIO按键引脚号
#define HISTORY_SIZE 10 // 记录最近10次的状态

#define out 6  // GPIO输出引脚号
#define out1 7 // GPIO输出引脚号
int pulse = 2400;  // PWM脉冲宽度，单位微秒
int pulse1 = 2400;  // PWM脉冲宽度，单位微秒
static int current_pwm_duty = 0; // 当前PWM占空比，范围0-100

LearningStatus current_status = STUDYING;  // 当前状态(通过MQTT发送,mqtt_iot.c中使用)
LearningStatus pending_status = STUDYING;  // 历史状态
//const char *status_data = "";  // 串口发送的状态数据(由串口1发送至ASRPro)
char status_data[30] = "studying";  // 分配可写缓冲区
void Uart2GpioInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_11);
    // 设置GPIO0的管脚复用关系为UART1_TX Set the pin reuse relationship of GPIO0 to UART1_ TX
    IoSetFunc(IOT_IO_NAME_GPIO_11, IOT_IO_FUNC_GPIO_11_UART2_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_12);
    // 设置GPIO1的管脚复用关系为UART1_RX Set the pin reuse relationship of GPIO1 to UART1_ RX
    IoSetFunc(IOT_IO_NAME_GPIO_12, IOT_IO_FUNC_GPIO_12_UART2_RXD);
}

void Uart1GpioInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_0);
    // 设置GPIO0的管脚复用关系为UART1_TX Set the pin reuse relationship of GPIO0 to UART1_ TX
    IoSetFunc(IOT_IO_NAME_GPIO_0, IOT_IO_FUNC_GPIO_0_UART1_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_1);
    // 设置GPIO1的管脚复用关系为UART1_RX Set the pin reuse relationship of GPIO1 to UART1_ RX
    IoSetFunc(IOT_IO_NAME_GPIO_1, IOT_IO_FUNC_GPIO_1_UART1_RXD);
}

void Uart1Config(void)
{
    uint32_t ret;
    /* 初始化UART配置，波特率 115200，数据bit为8,停止位1，奇偶校验为NONE */
    /* Initialize UART configuration, baud rate is 9600, data bit is 8, stop bit is 1, parity is NONE */
    IotUartAttribute uart_attr1 = {
        .baudRate = 115200,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };
    ret = IoTUartInit(HI_UART_IDX_1, &uart_attr1);
    if (ret != IOT_SUCCESS)
    {
        printf("Init Uart1 Falied Error No : %d\n", ret);
        return;
    }
}

void Uart2Config(void)
{
    uint32_t ret;
    /* 初始化UART配置，波特率 9600，数据bit为8,停止位1，奇偶校验为NONE */
    /* Initialize UART configuration, baud rate is 9600, data bit is 8, stop bit is 1, parity is NONE */
    IotUartAttribute uart_attr = {
        .baudRate = 9600,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };
    ret = IoTUartInit(HI_UART_IDX_2, &uart_attr);
    if (ret != IOT_SUCCESS)
    {
        printf("Init Uart2 Failed Error No : %d\n", ret);
        return;
    }
}

static void set_angle(int utime)
{
    IoTGpioSetOutputVal(out, 1);
    hi_udelay(utime);
    IoTGpioSetOutputVal(out, 0);
    hi_udelay(20000 - utime);
}

static void set_angle1(int utime)
{
    IoTGpioSetOutputVal(out1, 1);
    hi_udelay(utime);
    IoTGpioSetOutputVal(out1, 0);
    hi_udelay(20000 - utime);
}

static void set_angle2(int utime)
{
    IoTGpioSetOutputVal(out, 1);
    IoTGpioSetOutputVal(out1, 1);
    hi_udelay(utime);
    IoTGpioSetOutputVal(out, 0);
    IoTGpioSetOutputVal(out1, 0);
    hi_udelay(20000 - utime);
}

void set_angles_simultaneously(int utime1, int utime2)
{
    int time_passed = 0;
    int out1_active = 1; // 初始状态：out1 高电平
    int out2_active = 1; // 初始状态：out2 高电平

    IoTGpioSetOutputVal(out, 1);  // 启动 out
    IoTGpioSetOutputVal(out1, 1); // 启动 out1

    while (time_passed < 20000)
    {
        // 每次循环执行一小段延时（如 100us）
        hi_udelay(100);
        time_passed += 100;

        // 检查是否该关闭 out
        if (out1_active && time_passed >= utime1)
        {
            IoTGpioSetOutputVal(out, 0);
            out1_active = 0;
        }

        // 检查是否该关闭 out1
        if (out2_active && time_passed >= utime2)
        {
            IoTGpioSetOutputVal(out1, 0);
            out2_active = 0;
        }
    }

    // 确保最终都回到低电平（防止误差）
    IoTGpioSetOutputVal(out, 0);
    IoTGpioSetOutputVal(out1, 0);
}

static void shake_head_1(void)
{
    // 阶段1: 脉宽从1000μs增加到2000μs (舵机从起始位置转向终点)
    for (pulse = 2300; pulse <= 2500; pulse += 80)
    {
        set_angle(pulse);
        hi_udelay(1); // 控制转动速度
    }

    // 阶段2: 短暂停留
    hi_udelay(20000); // 500ms

    // 阶段3: 脉宽从2000μs减少到1000μs (舵机从终点转回起始位置)
    for (pulse = 2500; pulse >= 2100; pulse -= 80)
    {
        set_angle(pulse);
        hi_udelay(1); // 控制转动速度
    }

    // 阶段4: 短暂停留
    hi_udelay(20000); // 500ms
    for (pulse = 2100; pulse <= 2500; pulse += 80)
    {
        set_angle(pulse);
        hi_udelay(1); // 控制转动速度
    }

    // 阶段2: 短暂停留
    hi_udelay(20000); // 500ms

    // 阶段3: 脉宽从2000μs减少到1000μs (舵机从终点转回起始位置)
    for (pulse = 2500; pulse >= 2400; pulse -= 80)
    {
        set_angle(pulse);
        hi_udelay(1); // 控制转动速度
    }

    // 阶段4: 短暂停留
    hi_udelay(40000); // 500ms
}

static void shake_head_2(void)
{
    // 阶段1: 脉宽从1000μs增加到2000μs (舵机从起始位置转向终点)
    for (pulse1 = 2400; pulse1 <= 2500; pulse1 += 80)
    {
        set_angle1(pulse1);
        hi_udelay(5); // 控制转动速度
    }

    // 阶段3: 脉宽从2000μs减少到1000μs (舵机从终点转回起始位置)
    for (pulse1 = 2500; pulse1 >= 2200; pulse1 -= 80)
    {
        set_angle1(pulse1);
        hi_udelay(5); // 控制转动速度
    }

    // 阶段4: 短暂停留
    hi_udelay(40000); // 500ms
    for (pulse1 = 2200; pulse1 <= 2500; pulse1 += 80)
    {
        set_angle1(pulse1);
        hi_udelay(5); // 控制转动速度
    }

    // 阶段2: 短暂停留
    hi_udelay(40000); // 500ms

    // 阶段3: 脉宽从2000μs减少到1000μs (舵机从终点转回起始位置)
    for (pulse1 = 2500; pulse1 >= 2400; pulse1 -= 80)
    {
        set_angle1(pulse1);
        hi_udelay(5); // 控制转动速度
    }

    // 阶段4: 短暂停留
    hi_udelay(40000); // 500ms
}

static void shake_head_3(void)
{
    // 阶段1: 脉宽从1000μs增加到2000μs (舵机从起始位置转向终点)
    for (pulse = 2400; pulse >= 1000; pulse -= 80)
    {
        set_angle(pulse);
        hi_udelay(5); // 控制转动速度
    }
    hi_udelay(40000);
}

static void shake_head_4(void)
{
    // 阶段1: 脉宽从1000μs增加到2000μs (舵机从起始位置转向终点)
    for (pulse = 1000; pulse <= 2400; pulse += 80)
    {
        set_angle(pulse);
        hi_udelay(5); // 控制转动速度
    }
    hi_udelay(40000);
}

static void shake_head_5(void) // 转过头看天气
{
    for (pulse = 2400; pulse >= 1900; pulse -= 20)
    {
        set_angle(pulse);
        hi_udelay(2); // 控制转动速度
    }
    hi_udelay(400000);
    for (pulse = 1900; pulse <= 2400; pulse += 20)
    {
        set_angle(pulse);
        hi_udelay(5); // 控制转动速度
    }
    hi_udelay(40000);
}

static void shake_head_6(void)
{
    // 定义四个动作姿态的脉冲值组合

    
    const int MIDDLE = 2400;        // 中位
    
    // 循环100次
    for (int cycle = 0; cycle < 20; cycle++) {
        int m,n = 0;
        // 姿态1
         for (m = 2300; m <= 2450; m += 20) {
            set_angle(m);
            hi_udelay(3); // 控制转动速度
        }
          hi_udelay(4000); 
          for (n = 2400; n <= 2500; n += 20) {
            set_angle1(n);
            hi_udelay(3); // 控制转动速度
        }
         hi_udelay(4000); 
         for (n = 2500; n >= 2350; n -= 20) {
            set_angle1(n);
            hi_udelay(3); // 控制转动速度
        }
         hi_udelay(4000); 
        for (m = 2450; m >= 2400; m -= 10) {
            set_angle(m);
            hi_udelay(3); // 控制转动速度
        }
         for (n = 2350; n <= 2500; n += 20) {
            set_angle1(n);
            hi_udelay(3); // 控制转动速度
        }
         hi_udelay(4000); 
         for (n = 2500; n >= 2400; n -= 20) {
            set_angle1(n);
            hi_udelay(3); // 控制转动速度
        }
    }
    
    // 回到中位
    set_angle(MIDDLE);
    set_angle1(MIDDLE);
    hi_udelay(200);
}
// 向下一点
static void shake_head_7(void)
{
    int p = 0;
    p = pulse1;
    for (pulse1 = p; pulse1 >= p - 100; pulse1 -= 10)
    {
        set_angle1(pulse1);
        hi_udelay(5); // 控制转动速度
    }
    hi_udelay(400000);
}

static void shake_head_8(void)
{
    int q = 0;
    q = pulse1;
    for (pulse1 = q; pulse1 <= q + 100; pulse1 += 10)
    {
        set_angle1(pulse1);
        hi_udelay(5); // 控制转动速度
    }
    hi_udelay(400000);
}

 int k = 0; // 初始状态为0（灯灭）
 
void OnButtonPressed(void)
{
    IoSetFunc(IOT_PWM_BEEP, IOT_IO_FUNC_GPIO_10_PWM1_OUT);
    // hi_udelay(10000); // 延时消抖
    // 状态循环：0(灭)→1(10%)→2(20%)→3(30%)→4(灭)→1...
    k = (k + 1) % 5; // 循环0-4

    if (k == 0)
    {
        // 状态0和4：灯灭
        IoSetFunc(IOT_PWM_BEEP, IOT_IO_FUNC_GPIO_10_GPIO); /* 设置IO5的功能 */
        IoTPwmStop(IOT_PWM_PORT_PWM1);
        //  hi_udelay(10000);
        //    IoSetFunc(IOT_PWM_BEEP, IOT_IO_FUNC_GPIO_10_PWM1_OUT);

        current_pwm_duty = 0;
        // IoTPwmStart(IOT_PWM_PORT_PWM1, current_pwm_duty, 4000);
    }
    else
    {
        // 状态1/2/3：灯亮（10%/20%/30%）
        current_pwm_duty = k * 20;
        IoTPwmStart(IOT_PWM_PORT_PWM1, current_pwm_duty, 4000);
    }
}

/**
 * @brief UART任务函数
 * @details 该函数用于处理UART1通信，包括读取数据、控制舵机等
 */
static void UartTask(void)
{
    printf("UART Task Started\n");
    uint32_t len = 0;
    unsigned char uartReadBuff[UART_BUFF_SIZE] = {0};
    uint32_t count = 0;
    float value = 0.0;
    unsigned short data = 0;
    unsigned int ret = 0;

    int adc_control_mode = 0; // 新增：标记是否由ADC控制亮度
    // 新增变量用于ADC数据发送
    char adc_msg[64]; // 存储ADC值的消息缓冲区
    Uart2GpioInit();
    Uart2Config();
    // Uart1GpioInit();
    // Uart1Config();
    set_angle2(2400);
    // 原有的初始化保持不变

    // IoSetFunc(IOT_PWM_BEEP, IOT_IO_FUNC_GPIO_10_GPIO);
    while (1)
    {  // set_angle2(2300);
        // 原有的ADC读取保持不变
        ret = AdcRead(IOT_ADC_CHANNEL_4, &data, IOT_ADC_EQU_MODEL_4, IOT_ADC_CUR_BAIS_DEFAULT, 0xff);
        value = (float)data * (3.3) / 4095;

        if (adc_control_mode == 1)
        {
            // 将ADC值映射到PWM占空比（反相关）
            // 假设value范围0.0-1.8V，转换为100-0%占空比
            current_pwm_duty = 100 - (int)((value / 0.6) * 100);
            // 限制占空比在0-100范围内
            if (current_pwm_duty < 0)
                current_pwm_duty = 0;
            if (current_pwm_duty > 100)
                current_pwm_duty = 100;
            IoTPwmStart(IOT_PWM_PORT_PWM1, current_pwm_duty, 4000);
        }

        // 原有的UART读取保持不
        len = IoTUartRead(HI_UART_IDX_2, uartReadBuff, UART_BUFF_SIZE - 1);
       
       // hi_udelay(4000000);
        if (len < 0)
        {
            printf("UART Read Error: %d\n", len);
            continue; // 如果读取失败，跳过本次循环
        }
        if (len > 0)
        {
            uartReadBuff[len] = '\0';
            //    IoSetFunc(IOT_PWM_BEEP, IOT_IO_FUNC_GPIO_10_GPIO);
            // 只修改0xA6分支的代码

            if (uartReadBuff[0] == 0xA1)
            {
                // 原有的0xA1处理代码保持不变
                while (IoTUartRead(HI_UART_IDX_2, uartReadBuff, UART_BUFF_SIZE) > 0)
                {
                }
                shake_head_1();
                IoTPwmStart(IOT_PWM_PORT_PWM1, current_pwm_duty, 4000);
            }

            else if (uartReadBuff[0] == 0xA2)
            {
                // 原有的0xA2处理代码保持不变
                while (IoTUartRead(HI_UART_IDX_2, uartReadBuff, UART_BUFF_SIZE) > 0)
                {
                }
                shake_head_2();
                IoTPwmStart(IOT_PWM_PORT_PWM1, current_pwm_duty, 4000);
            }

            else if (uartReadBuff[0] == 0xA7)
            {
                // 原有的0xA2处理代码保持不变
                while (IoTUartRead(HI_UART_IDX_2, uartReadBuff, UART_BUFF_SIZE) > 0)
                {
                }
                shake_head_3();
                IoTPwmStart(IOT_PWM_PORT_PWM1, current_pwm_duty, 4000);
            }

            else if (uartReadBuff[0] == 0xA8)
            {
                // 原有的0xA2处理代码保持不变
                while (IoTUartRead(HI_UART_IDX_2, uartReadBuff, UART_BUFF_SIZE) > 0)
                {
                }
                shake_head_4();
                IoTPwmStart(IOT_PWM_PORT_PWM1, current_pwm_duty, 4000);
            }

            else if (uartReadBuff[0] == 0xA9)
            {
                // 原有的0xA1处理代码保持不变
                while (IoTUartRead(HI_UART_IDX_2, uartReadBuff, UART_BUFF_SIZE) > 0)
                {
                }
                shake_head_5();
                IoTPwmStart(IOT_PWM_PORT_PWM1, current_pwm_duty, 4000);
            }

            else if (uartReadBuff[0] == 0xAA)
            {
                // 原有的0xA1处理代码保持不变
                while (IoTUartRead(HI_UART_IDX_2, uartReadBuff, UART_BUFF_SIZE) > 0)
                {
                }
                shake_head_6();
                IoTPwmStart(IOT_PWM_PORT_PWM1, current_pwm_duty, 4000);
            }
            else if (uartReadBuff[0] == 0xAB)
            {
                // 原有的0xA1处理代码保持不变
                while (IoTUartRead(HI_UART_IDX_2, uartReadBuff, UART_BUFF_SIZE) > 0)
                {
                }
                shake_head_8();
                IoTPwmStart(IOT_PWM_PORT_PWM1, current_pwm_duty, 4000);
            }
            else if (uartReadBuff[0] == 0xAC)
            {
                // 原有的0xA1处理代码保持不变
                while (IoTUartRead(HI_UART_IDX_2, uartReadBuff, UART_BUFF_SIZE) > 0)
                {
                }
                shake_head_7();
                IoTPwmStart(IOT_PWM_PORT_PWM1, current_pwm_duty, 4000);
            }
            // 对灯的控制
            else if (uartReadBuff[0] == 0xA3)
            {
                // 原有的0xA3处理代码保持不变
                while (IoTUartRead(HI_UART_IDX_2, uartReadBuff, UART_BUFF_SIZE) > 0)
                {
                }
                adc_control_mode = 0;
                current_pwm_duty += 20;
                if (current_pwm_duty > 100)
                    current_pwm_duty = 100;
                
                IoTPwmStart(IOT_PWM_PORT_PWM1, current_pwm_duty, 4000);
                
            }

            else if (uartReadBuff[0] == 0xA4)
            {
                // 原有的0xA4处理代码保持不变
                while (IoTUartRead(HI_UART_IDX_2, uartReadBuff, UART_BUFF_SIZE) > 0)
                {
                }
                adc_control_mode = 0;
                current_pwm_duty -= 20;
                if (current_pwm_duty < 0)
                    current_pwm_duty = 0;
                IoTPwmStart(IOT_PWM_PORT_PWM1, current_pwm_duty, 4000);
            }

            else if (uartReadBuff[0] == 0xA5)
            {
                // 原有的0xA5处理代码保持不变
                while (IoTUartRead(HI_UART_IDX_2, uartReadBuff, UART_BUFF_SIZE) > 0)
                {
                }
                IoSetFunc(IOT_PWM_BEEP, IOT_IO_FUNC_GPIO_10_PWM1_OUT);
                adc_control_mode = 1; // 进入ADC控制模式
                // current_pwm_duty += 20;
                current_pwm_duty = 100 - (int)((value / 0.2) * 100);
                IoTPwmStart(IOT_PWM_PORT_PWM1, current_pwm_duty, 4000);
            }
            else if (uartReadBuff[0] == 0xA6)
            {
                // 只修改这个分支 - 添加ADC值发送功能
                while (IoTUartRead(HI_UART_IDX_2, uartReadBuff, UART_BUFF_SIZE) > 0)
                {
                }
                IoTPwmStop(IOT_PWM_PORT_PWM1);
                adc_control_mode = 0;
                current_pwm_duty = 0;
                IoTPwmStart(IOT_PWM_PORT_PWM1, current_pwm_duty, 4000);

                // // 新增代码：格式化并发送ADC值
                // int msg_len = snprintf(adc_msg, sizeof(adc_msg),
                //                       "ADC Value: %.3fV (Raw: 0x%04X)\r\n",
                //                       value, data);

                // if (msg_len > 0) {
                //     IoTUartWrite(HI_UART_IDX_2, (unsigned char*)adc_msg, msg_len);
                // }
            }
            else
            {
                // 原有的未知命令处理保持不变
                printf("未知命令: %s (长度: %d)\n", uartReadBuff, len);
            }
        }
        else
        {
            IoTPwmStart(IOT_PWM_PORT_PWM1, current_pwm_duty, 4000);
        }
    }
}

// 更新学习状态
static void update_learning_status(LearningStatus new_status) 
{
    // 如果新状态与当前状态不同，则更新
    if (new_status != pending_status) {
        pending_status = new_status;
    }
    current_status = pending_status;
    // 更新发送至串口1的数据
    switch (current_status) {
        case STUDYING:
            strncpy(status_data, "studying",sizeof(status_data));
            break;
        case TIRED:
            strncpy(status_data, "tired",sizeof(status_data));//
            break;
        case SLEEPING:
            strncpy(status_data, "sleeping",sizeof(status_data));
            break;
        default:
            strncpy(status_data, "unknown",sizeof(status_data));
            break;
    }
}

/**
 * @brief UART任务2函数
 * @details 该函数用于处理UART2通信，解析数据并进行疲劳状态判断
 */
static void UartTask2(void)
{
    const char *data = "Hello OpenHarmony !!!\n";
    uint32_t len = 0;
    unsigned char uartReadBuff[UART_BUFF_SIZE] = {0};
    uint8_t singleByte = 0x01;
    // 对UART1的一些初始化
    Uart1GpioInit();
    Uart1Config();
    uint32_t frameCounter = 0;
    uint8_t yawnCount = 0;
    uint8_t eyeClosedCount = 0;
    uint8_t headDownCount = 0;

    while (1)
    {
        len = IoTUartRead(HI_UART_IDX_1, uartReadBuff, UART_BUFF_SIZE - 1);
        if (len > 0)
        {
            printf("Received data length: %d\n", len);

            // 遍历缓冲区查找帧头
            for (uint32_t i = 0; i < len - 6; i++) // 预留足够长度 (AA 55 00 02 00 XX FF)
            {
                // 匹配帧头 AA 55
                if (uartReadBuff[i] == 0xAA && uartReadBuff[i + 1] == 0x55)
                {
                    // 检查帧尾是否存在
                    if (i + 6 < len && uartReadBuff[i + 6] == 0xFF)
                    {
                        // 提取状态值 (假设格式为 00 02 00 XX)
                        if (uartReadBuff[i + 2] == 0x00 && uartReadBuff[i + 3] == 0x02 &&
                            uartReadBuff[i + 4] == 0x00)
                        {
                            uint8_t statusValue = uartReadBuff[i + 5];

                            printf("检测到有效帧，状态值: 0x%02X\n", statusValue);

                            // 根据状态值执行相应操作
                            switch (statusValue)
                            {
                            case 0x01:
                                printf("状态: EYES_CLOSED\n");
                                eyeClosedCount++; // 闭眼计数
                                break;
                            case 0x02:
                                printf("状态: EYES_CLOSED_HEAD_LEFT\n");
                                eyeClosedCount++; // 闭眼计数
                                break;
                            case 0x03:
                                printf("状态: EYES_CLOSED_HEAD_RIGHT\n");
                                eyeClosedCount++; // 闭眼计数
                                break;
                            case 0x04:
                                printf("状态: FOCUSED\n");
                                break;
                            case 0x05:
                                printf("状态: HEAD_DOWN\n");
                                headDownCount++; // 低头计数
                                break;
                            case 0x06:
                                printf("状态: HEAD_UP\n");
                                break;
                            case 0x07:
                                printf("状态: SEEING_LEFT\n");
                                break;
                            case 0x08:
                                printf("状态: SEEING_RIGHT\n");
                                break;
                            case 0x09:
                                printf("状态: YARNING\n");
                                yawnCount++; // 打哈欠计数
                                break;
                            default:
                                printf("未知状态值: 0x%02X\n", statusValue);
                                break;
                            }

                            // 更新帧计数器
                            frameCounter++;

                            // 每10帧进行疲劳判断
                            if (frameCounter >= HISTORY_SIZE)
                            {
                                // 判断条件：
                                // 1. 如果有打哈欠 -> 疲劳
                                // 2. 如果同时有低头和闭眼 -> 打瞌睡
                                // 3. 否则 -> 专注

                                if (yawnCount > 1)
                                {
                                    update_learning_status(TIRED);
                                    IoTUartWrite(HI_UART_IDX_2, (unsigned char *)status_data, strlen(status_data));
                                    //IoTUartWrite(HI_UART_IDX_1, (unsigned char *)status_data, strlen(status_data));
                                    printf("===== 疲劳状态检测结果: 疲劳（检测到%d次打哈欠）=====\n", yawnCount);
                                }
                                else if (eyeClosedCount > 1)
                                {
                                    // 闭眼超过3次且低头1次
                                    update_learning_status(SLEEPING);
                                    IoTUartWrite(HI_UART_IDX_2, (unsigned char *)status_data, strlen(status_data));
                                    printf("===== 疲劳状态检测结果: 打瞌睡（检测到%d次闭眼和%d次低头）=====\n", eyeClosedCount, headDownCount);
                                }
                                else
                                {
                                    update_learning_status(STUDYING);
                                    IoTUartWrite(HI_UART_IDX_2, (unsigned char *)status_data, strlen(status_data));
                                    printf("===== 疲劳状态检测结果: 专注 =====\n");
                                }

                                // 重置计数器
                                frameCounter = 0;
                                yawnCount = 0;
                                eyeClosedCount = 0;
                                headDownCount = 0;
                            }

                            // 处理完一个帧，跳过已处理数据
                            i += 6; // 跳过当前帧，继续查找下一个帧
                            continue;
                        }
                    }
                }
            }
            // 输出未解析的原始数据（用于调试）
            printf("原始数据(十六进制): ");
            for (uint32_t i = 0; i < len; i++)
            {
                printf("%02X ", uartReadBuff[i]);
            }
            printf("\n");
        }
        else
        {
            // 没有数据接收，发送心跳
            // printf("No data received, sending heartbeat...\n");
            // len = IoTUartWrite(HI_UART_IDX_1, (unsigned char *)data, strlen(data));
            // if (len < 0)
            // {
            //     printf("Failed to send data, error code: %d\n", len);
            // }
            // else
            // {
            //     printf("Sent data: %s, length: %d\n", data, len);
            // }
        }
    }
}

void UartExampleEntry(void)
{
    osThreadAttr_t attr;
    IoTGpioInit(out);
    IoTGpioSetDir(out, IOT_GPIO_DIR_OUT);
    IoTWatchDogDisable();

    IoTGpioInit(out1);
    IoTGpioSetDir(out1, IOT_GPIO_DIR_OUT);
    IoTWatchDogDisable();

    IoTGpioInit(IOT_PWM_BEEP);
    IoSetFunc(IOT_PWM_BEEP, IOT_IO_FUNC_GPIO_10_PWM1_OUT); /* 设置IO5的功能 */
    IoTGpioSetDir(IOT_PWM_BEEP, IOT_GPIO_DIR_OUT);
    IoTPwmInit(IOT_PWM_PORT_PWM1);

    IoTGpioInit(IOT_GPIO_KEY);
    IoSetFunc(IOT_GPIO_KEY, IOT_IO_FUNC_GPIO_5_GPIO); /* 设置IO5的功能 */
    // hi_io_set_func(IOT_GPIO_KEY, 0);
    IoTGpioSetDir(IOT_GPIO_KEY, IOT_GPIO_DIR_IN);
    IoSetPull(IOT_GPIO_KEY, 1);
    //  hi_io_set_pull(IOT_GPIO_KEY, 1);

    IoTGpioRegisterIsrFunc(IOT_GPIO_KEY, IOT_INT_TYPE_EDGE, IOT_GPIO_EDGE_FALL_LEVEL_LOW, OnButtonPressed, NULL);

    attr.name = "UartTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024 * 5; // 任务栈大小*1024 stack size 5*1024
    attr.priority = osPriorityNormal;

    attr.name = "UartTask2";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024 * 5; // 任务栈大小*1024 stack size 5*1024
    attr.priority = osPriorityNormal;

    // Led和PWM串口控制函数
    if (osThreadNew((osThreadFunc_t)UartTask, NULL, &attr) == NULL)
    {
        printf("[UartTask] Failed to create UartTask!\n");
    }

    // 3516与3861串口通信函数
    if (osThreadNew((osThreadFunc_t)UartTask2, NULL, &attr) == NULL)
    {
        printf("[UartTask2] Failed to create UartTask2!\n");
    }

   // MQTT线程函数
    if (osThreadNew((osThreadFunc_t)MQTTask, NULL, &attr) == NULL)
    {
        printf("[MQTTask] Failed to create MQTTask!\n");
    }
}

// 入口函数
SYS_RUN(UartExampleEntry);