#ifndef UART_CONTROL_H
#define UART_CONTROL_H

// #define UART_BUFF_SIZE 100  // 串口缓冲区大小
// #define LED_INTERVAL_TIME_US 300000  // LED闪烁间隔时间，单位微秒(暂未使用)
// #define LED_TASK_PRIO 25  // LED任务优先级(暂未使用)
// #define IOT_PWM_PORT_PWM1 1  // PWM端口号
// #define IOT_PWM_BEEP 10  // PWM引脚号
// #define IOT_GPIO_KEY 5  // GPIO按键引脚号
// #define HISTORY_SIZE 10 // 记录最近10次的状态

// #define out 6  // GPIO输出引脚号
// #define out1 7 // GPIO输出引脚号

// 定义学习状态枚举
typedef enum {
    STUDYING = 0,   // 学习中
    TIRED,          // 疲劳
    SLEEPING        // 打瞌睡
} LearningStatus;

extern LearningStatus current_status;  // 当前状态(通过MQTT发送,mqtt_iot.c中使用)

// 串口线程函数
void UartExampleEntry(void);

#endif