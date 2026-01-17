#include "bsp_init.h"
#include "stdio.h"
#include "mqtt.h"
#define UART_RX_MAX 512

uint8_t uart_rx_buffer[UART_RX_MAX];
/* 串口接收io*/
#define CONFIG_UART_TXD_PIN 8
#define CONFIG_UART_RXD_PIN 7
#define CONFIG_UART_PIN_MODE 2

#define COEFFICIENT_1000 1000.0
uart_recv uart2_recv = {0};

/**
 * 用户LED初始化函数
 * 
 * 本函数旨在初始化用户LED，包括设置引脚模式、方向和初始状态
 * 选择HAL_PIO_FUNC_GPIO模式是为了将引脚配置为通用GPIO功能
 * 设置GPIO_DIRECTION_OUTPUT方向表示该引脚将用作输出
 * 初始状态下，将LED设置为高电平，即关闭状态，确保LED在程序开始时处于已知的安全状态
 */
void user_led_init(void)
{
    // 设置用户LED引脚模式为GPIO
    uapi_pin_set_mode(USER_LED, HAL_PIO_FUNC_GPIO);
    // 配置用户LED的GPIO方向为输出
    uapi_gpio_set_dir(USER_LED, GPIO_DIRECTION_OUTPUT);
    // 设置用户LED的初始状态为高电平
    uapi_gpio_set_val(USER_LED, GPIO_LEVEL_LOW);
}
void LED_ON(void)
{
    uapi_gpio_set_val(USER_LED, 1);
}
void LED_OFF(void)
{
    uapi_gpio_set_val(USER_LED, 0);
}

/**
 * 用户蜂鸣器初始化函数
 * 
 * 本函数旨在初始化用户蜂鸣器，包括设置蜂鸣器引脚模式、方向和初始电平
 * 通过这一初始化过程，确保蜂鸣器能够正常响应后续的控制指令
 */
void user_beep_init(void)
{
    // 设置用户蜂鸣器引脚模式为GPIO模式
    uapi_pin_set_mode(USER_BEEP, HAL_PIO_FUNC_GPIO);
    
    // 设置用户蜂鸣器引脚方向为输出方向
    uapi_gpio_set_dir(USER_BEEP, GPIO_DIRECTION_OUTPUT);
    
    // 设置用户蜂鸣器引脚输出低电平，确保蜂鸣器在初始化时处于关闭状态
    uapi_gpio_set_val(USER_BEEP, GPIO_LEVEL_LOW);
}
void BEEP_ON(void)
{
    uapi_gpio_set_val(USER_BEEP, 1);
}
void BEEP_OFF(void)
{
    uapi_gpio_set_val(USER_BEEP, 0);
}
/**
 * 用户风扇初始化函数
 * 
 * 本函数旨在初始化用户风扇，包括设置引脚模式、方向和初始状态
 * 通过这一初始化过程，确保风扇能够正常响应后续的控制指令
 */
void user_fan_init(void)
{
    uapi_pin_set_mode(USER_FAN1, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(USER_FAN1, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(USER_FAN1, GPIO_LEVEL_LOW);

    uapi_pin_set_mode(USER_FAN2, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(USER_FAN2, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(USER_FAN2, GPIO_LEVEL_LOW);
}

void FAN1_ON(void)
{
    uapi_gpio_set_val(USER_FAN1, 1);
}
void FAN1_OFF(void)
{
    uapi_gpio_set_val(USER_FAN1, 0);
}
void FAN2_ON(void)
{
    uapi_gpio_set_val(USER_FAN2, 1);
}
void FAN2_OFF(void)
{
    uapi_gpio_set_val(USER_FAN2, 0);
}
/**
 * 用户按键回调函数
 * 本函数旨在处理用户按键事件，通过切换系统控制标志来响应按键操作
 * 
 * @param pin 按键对应的GPIO引脚编号，未使用
 * @param param 附加参数，可用于传递额外信息，未使用
 */
void user_key_callback_func(pin_t pin, uintptr_t param)
{
    // 避免编译器警告，显式声明未使用的参数
    unused(pin);
    unused(param);

    // 切换智能控制标志，用于在按键按下时改变系统控制状态
    sys_msg_data.smartControl_flag = !sys_msg_data.smartControl_flag;
}

/**
 * @brief  按键初始化函数
 * @note   并且有中断回调函数
 * @retval None
 */
/**
 * 初始化按键
 * 本函数对按键进行初始化设置，包括设置引脚模式、下拉电阻、中断等
 */
void KEY_Init(void)
{
    // 设置按键引脚为模式0
    uapi_pin_set_mode(KEY, PIN_MODE_0);

    // 设置按键引脚下拉
    uapi_pin_set_pull(KEY, PIN_PULL_TYPE_DOWN);
    // 设置按键引脚为输入方向
    uapi_gpio_set_dir(KEY, GPIO_DIRECTION_INPUT);
    /* 注册指定GPIO下降沿中断，回调函数为gpio_callback_func */
    if (uapi_gpio_register_isr_func(KEY, GPIO_INTERRUPT_RISING_EDGE, user_key_callback_func) != 0) {
        printf("register_isr_func fail!\r\n");
        uapi_gpio_unregister_isr_func(KEY);
    }
    // 使能按键引脚的中断功能
    uapi_gpio_enable_interrupt(KEY);
}
void voice_control_data(uint8_t *pstr)
{

    // uint8_t cmd[6] = {0xAA, 0X55, 0X01, 0X00, 0x55, 0xAA};
    switch (pstr[0]) {
        // case 0x02: // 获取温湿度
        //     cmd[3] = (uint8_t)temperature;
        //     uart_send_buff(cmd, sizeof(cmd));
        //     break;
        case '0': // 接收字符串"1"：打开灯光
            LED_ON();
            sys_msg_data.lamp_state = 1;
            break;
        case '1': // 接收字符串"2"：关闭灯光
            LED_OFF();
            sys_msg_data.lamp_state = 0;
            break;
        case '2': 
            FAN1_ON();
            break;
        case '3': 
            FAN1_OFF();
            break;
        case '4':
            sys_msg_data.smartControl_flag = 1;
            break;
        case '5':
            sys_msg_data.smartControl_flag = 0;
            BEEP_OFF();
            LED_OFF();
            FAN1_OFF();
            FAN2_OFF();
            break;
        default:
            break;
    }
}
// 发送数据包
/**
 * @brief 通过UART发送数据缓冲区
 * 
 * 本函数尝试通过指定的UART接口发送一个数据缓冲区。它使用了底层的UART驱动接口
 * 来执行实际的数据发送操作，并在发送完成后打印发送的数据长度，或者在发送失败时
 * 提供错误代码。
 * 
 * @param str 指向要发送的数据缓冲区的指针
 * @param len 要发送的数据长度
 * @return uint32_t 返回发送的字节数，非零表示成功，零表示失败
 */
uint32_t uart_send_buff(uint8_t *str, uint16_t len)
{
    uint32_t ret = 0;
    
    // 尝试通过UART_ID指定的UART接口发送数据
    ret = uapi_uart_write(UART_ID, str, len, 0xffffffff);
    
    // 检查发送操作是否成功
    if (ret != 0) {
        // 发送成功，打印发送的数据长度
        printf("send lenth:%d\n", ret);
    }
    
    // 返回发送结果
    return ret;
}
// 读取队列中接收到的回复 并打印
/**
 * 接收并解析UART数据
 * 该函数接收UART数据，并以十六进制格式打印接收到的数据
 * 然后调用voice_control_data函数解析数据包
 * 最后重置接收标志
 */
void recv_uart_hex(void)
{
    // 打印接收到数据的前缀
    printf("recv:");
    // 遍历接收到的数据包
    for (uint16_t k = 0; k < uart2_recv.recv_len; k++) {
        // 以十六进制格式打印接收到的数据
        printf("%X ", uart2_recv.recv[k]);
    }
    // 打印换行符，结束数据打印
    printf("\r\n");
    // 解析数据包
    voice_control_data(uart2_recv.recv);
    // 重置接收标志
    uart2_recv.recv_flag = 0;
}

/* 串口接收回调 */
/**
 * UART读取中断处理函数
 * 
 * 本函数用于处理UART设备的数据接收中断。它将接收到的数据从缓冲区复制到接收结构体中，
 * 以便后续处理。同时，它还会处理接收错误标志。
 * 
 * @param buffer 接收到的数据缓冲区指针
 * @param length 接收到的数据长度
 * @param error 接收过程中是否发生错误的标志
 */
void uart_read_handler(const void *buffer, uint16_t length, bool error)
{
    // 忽略未使用的参数，以避免编译器警告
    unused(error);

    // 重置接收缓冲区长度
    uart2_recv.recv_len = 0;

    // 清空接收缓冲区
    memset(uart2_recv.recv, 0, sizeof(uart2_recv.recv));

    // 安全地复制接收到的数据到接收缓冲区
    memcpy_s(uart2_recv.recv, length, buffer, length);

    // 更新接收缓冲区长度
    uart2_recv.recv_len = length;

    // 设置接收完成标志
    uart2_recv.recv_flag = 1;
}

/* 串口初始化配置*/
/**
 * @brief 初始化UART配置
 * 
 * 本函数负责初始化UART的属性和缓冲区配置，设置引脚模式，并尝试初始化UART设备。
 * 如果初始化成功，将注册接收回调函数以处理接收到的数据。
 */
void app_uart_init_config(void)
{
    // 定义UART缓冲区配置结构体
    uart_buffer_config_t uart_buffer_config;

    // 设置UART TX和RX引脚模式
    uapi_pin_set_mode(CONFIG_UART_TXD_PIN, CONFIG_UART_PIN_MODE);
    uapi_pin_set_mode(CONFIG_UART_RXD_PIN, CONFIG_UART_PIN_MODE);

    // 定义UART属性，包括波特率、数据位、停止位和校验位
    uart_attr_t attr = {
        .baud_rate = 115200, 
        .data_bits = UART_DATA_BIT_8, 
        .stop_bits = UART_STOP_BIT_1, 
        .parity = UART_PARITY_NONE
    };

    // 设置接收缓冲区大小和缓冲区指针
    uart_buffer_config.rx_buffer_size = 512;
    uart_buffer_config.rx_buffer = uart_rx_buffer;

    // 匹配GPIO7和8的引脚定义（假设S_MGPIO7对应GPIO7，S_MGPIO8对应GPIO8）
    uart_pin_config_t pin_config = {
        .tx_pin = S_MGPIO8, 
        .rx_pin = S_MGPIO7, 
        .cts_pin = PIN_NONE, 
        .rts_pin = PIN_NONE
    };

    // 在重新初始化UART设备之前，先调用去初始化函数
    uapi_uart_deinit(UART_ID);

    // 尝试初始化UART设备，如果失败，打印错误代码
    int res = uapi_uart_init(UART_ID, &pin_config, &attr, NULL, &uart_buffer_config);
    if (res != 0) {
        printf("uart init failed res = %02x\r\n", res);
    }

    // 如果成功注册接收回调函数，打印成功信息
    if (uapi_uart_register_rx_callback(UART_ID, UART_RX_CONDITION_MASK_IDLE, 1, uart_read_handler) == ERRCODE_SUCC) {
        osal_printk("uart%d int mode register receive callback succ!\r\n", UART_BUS_0);
    }
}