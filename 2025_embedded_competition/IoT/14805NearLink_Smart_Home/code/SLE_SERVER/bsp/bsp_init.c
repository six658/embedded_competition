#include "bsp_init.h"
#include "stdio.h"
#include "pinctrl_porting.h"

char g_send_buffer[1024] = {0}; // 发布数据缓冲区

uint8_t emergency_ventilation=0;

uint8_t come_home=0;

/* 消息队列结构体 */
unsigned long fingerprint_g_msg_queue = 0;
unsigned int fingerprint_msg_rev_size = sizeof(fingerprint_uart_msg_data_t);
/*串口接收缓冲区大小*/
#define UART_RX_MAX 512
uint8_t uart_rx_buffer[UART_RX_MAX];
/* 串口接收io*/
#define CONFIG_UART_TXD_PIN 8
#define CONFIG_UART_RXD_PIN 7
#define CONFIG_UART_PIN_MODE 2

msg_data_t sys_msg_data = {0}; // 传感器的数据
peripheral_statues_t my_peripheral_statues={0};//外设状态

pwm_config_t PWM1_Level0 = {200, 0, 0, 0xFF,false};
pwm_config_t PWM1_Level1 = {120, 80, 0, 0xFF, false};
pwm_config_t PWM1_Level2 = {100,  100,  0, 0xFF, false};
pwm_config_t PWM1_Level3 = {0,200, 0, 0xFF, false};

pwm_config_t PWM_ANGLE1 = {4000,49333, 0, 0, true};//角度1
pwm_config_t PWM_ANGLE2 = {16000,37333, 0, 0, true};//角度2
uint8_t channel_id4 = PWM4_CHANNEL;
uint8_t channel_id5 = PWM5_CHANNEL;

uint8_t channel_id = PWM2_CHANNEL;
uint8_t channel_id1 = PWM1_CHANNEL;
system_value_t systemdata; // 指纹用系统全局变量



void the_curtain_init(void)
{
    uapi_pin_set_mode(USER_Curtain, 1);
    uapi_pwm_init();
    uapi_pwm_open(USER_Curtain, &PWM_ANGLE1);
    uapi_pwm_set_group(4, &channel_id5, 1);
    uapi_pwm_start(PWM5_CHANNEL);
}

void open_the_curtain(void)
{
    uapi_pwm_open(PWM5_CHANNEL, &PWM_ANGLE2);
    uapi_pwm_start(PWM5_CHANNEL);
}

void close_the_curtain(void)
{
    uapi_pwm_open(PWM5_CHANNEL, &PWM_ANGLE1);
    uapi_pwm_start(PWM5_CHANNEL);
}

void the_door_init(void)
{
    uapi_pin_set_mode(BSP_SG92R, 1);
    uapi_pwm_init();
    uapi_pwm_open(BSP_SG92R, &PWM_ANGLE1);
    uapi_pwm_set_group(3, &channel_id4, 1);
    uapi_pwm_start(PWM4_CHANNEL);
}

void open_the_door(void)
{
    uapi_pwm_open(PWM4_CHANNEL, &PWM_ANGLE2);
    uapi_pwm_start(PWM4_CHANNEL);
}

void close_the_door(void)
{
    uapi_pwm_open(PWM4_CHANNEL, &PWM_ANGLE1);
    uapi_pwm_start(PWM4_CHANNEL);
}

void fire_senor_init(void)
{
    uapi_pin_set_mode(USER_FIRE, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(USER_FIRE, GPIO_DIRECTION_INPUT);
}

void user_led_init(void)
{
    uapi_pin_set_mode(Lamp_bedroom, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(Lamp_bedroom, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(Lamp_bedroom, GPIO_LEVEL_LOW);

    uapi_pin_set_mode(Lamp_kitchen, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(Lamp_kitchen, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(Lamp_kitchen, GPIO_LEVEL_LOW);

    uapi_pin_set_mode(Lamp_toilet, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(Lamp_toilet, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(Lamp_toilet, GPIO_LEVEL_LOW);

    uapi_pin_set_mode(Lamp_livingroom, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(Lamp_livingroom, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(Lamp_livingroom, GPIO_LEVEL_LOW);
}
void user_beep_init(void)
{
    uapi_pin_set_mode(USER_BEEP, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(USER_BEEP, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(USER_BEEP, GPIO_LEVEL_HIGH);
}

void user_Humidifier_init(void)
{
    uapi_pin_set_mode(Humidifier, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(Humidifier, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(Humidifier, GPIO_LEVEL_LOW);
}

void open_the_Humidifier(void)
{
    uapi_gpio_set_val(Humidifier, GPIO_LEVEL_HIGH);
}

void close_the_Humidifier(void)
{
    uapi_gpio_set_val(Humidifier, GPIO_LEVEL_LOW);
}

void user_pwm_init(void)
{
    uapi_pin_set_mode(USER_PWM2, 1);
    uapi_pwm_init();
    uapi_pwm_open(USER_PWM2, &PWM1_Level0);
    uapi_pwm_set_group(1, &channel_id, 1);
    uapi_pwm_start(PWM2_CHANNEL);
}

/*模拟空调*/
void user_airc_init(void)
{
    uapi_pin_set_mode(USER_PWM3, 1);
    uapi_pwm_init();
    uapi_pwm_open(USER_PWM3, &PWM1_Level0);
    uapi_pwm_set_group(2, &channel_id1, 1);
    uapi_pwm_start(PWM1_CHANNEL);
}

void open_the_air(void)
{
    uapi_pwm_open(PWM1_CHANNEL, &PWM1_Level2);  // 打开 PWM0 通道并设置为低电平
    uapi_pwm_start(PWM1_CHANNEL);           // 启动 PWM1 通道
}

void close_the_air(void)
{
    uapi_pwm_open(PWM1_CHANNEL, &PWM1_Level0);  // 打开 PWM0 通道并设置为低电平
    uapi_pwm_start(PWM1_CHANNEL);           // 启动 PWM1 通道
}

void KEY_Init(void)
{
    systemdata.key_pattern = 1;
}

void finger_io_init(void)
{
    /* 指纹触摸 */
    uapi_pin_set_mode(FINGER_KEY, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(FINGER_KEY, GPIO_DIRECTION_INPUT);
    /* 蜂鸣器 */
    user_beep_init();
    /* 设置模式 */
    systemdata.key_pattern = 1;
    systemdata.input_flag = 1;
}
// 切换指纹锁的模式
char *get_CurrentKeyPattern(system_value_t sys)
{
    char *data = NULL;
    switch (sys.key_pattern) {
        case KEY_PATTERN_TEST:
             data = "TEST ";
             break;
         case KEY_PATTERN_INPUT:
             data = "TEST";
            break;
        default:
            data = "TEST";
            break;
    }
    return data;
}

// 切换指纹按键的状态
char *get_CurrentKeyStatus(system_value_t sys)
{
    char *data = NULL;
    switch (sys.key_status) {
        case STATUS_ON:
            data = "ON ";
            break;
        case STATUS_OFF:
             data = "OFF";
            break;
        default:
            data = "ERR";
            break;
    }
    return data;
}
// 切换指纹按键的状态
char *get_CurrentlockStatus(system_value_t sys)
{
    char *data = NULL;
    switch (sys.lock_status) {
         case STATUS_ON:
             data = "ON ";
            break;
        case STATUS_OFF:
             data = "OFF";
            break;
    }
    return data;
}

//读取队列中接收到的回复 并打印
void recv_finger_hex(fingerprint_uart_msg_data_t *recv)
{
    int msg_ret = osal_msg_queue_read_copy(fingerprint_g_msg_queue, recv, &fingerprint_msg_rev_size, OSAL_WAIT_FOREVER);
    if (msg_ret != 0) {
        printf("msg queue read copy fail.");
        if (recv->value != NULL) {
            osal_vfree(recv->value);
        }
    }
    printf("recv:");
    for (uint16_t i = 0; i < recv->value_len; i++) {
        /* code */
        printf("%x ", recv->value[i]);
    }
    printf("\r\n");
}
// 发送数据包
uint32_t fingerprint_uart_send_buff(uint8_t *str, uint16_t len)
{
    uint32_t ret = 0;
    ret = uapi_uart_write(UART_BUS_2, str, len, 0xffffffff);
    if (ret != 0) {
        printf("send lenth:%d\n", ret);
    }
    return ret;
}
/* 串口接收回调 */
void finger_uart_read_handler(const void *buffer, uint16_t length, bool error)
{
    unused(error);
    fingerprint_uart_msg_data_t msg_data = {0};
    void *buffer_cpy = osal_vmalloc(length);
    if (memcpy_s(buffer_cpy, length, buffer, length) != EOK) {
        osal_vfree(buffer_cpy);
        return;
    }
    msg_data.value = (uint8_t *)buffer_cpy;
    msg_data.value_len = length;
    osal_msg_queue_write_copy(fingerprint_g_msg_queue, (void *)&msg_data, fingerprint_msg_rev_size, 0);
    osal_vfree(buffer_cpy);
}
// /* 指纹串口初始化配置*/
void fingerprint_app_uart_init_config(void)
{
    uart_buffer_config_t uart_buffer_config;
    uapi_pin_set_mode(CONFIG_UART_TXD_PIN, CONFIG_UART_PIN_MODE);
    uapi_pin_set_mode(CONFIG_UART_RXD_PIN, CONFIG_UART_PIN_MODE);
    uart_attr_t attr = {
        .baud_rate = 57600, .data_bits = UART_DATA_BIT_8, .stop_bits = UART_STOP_BIT_1, .parity = UART_PARITY_NONE};
    uart_buffer_config.rx_buffer_size = UART_RX_MAX;
    uart_buffer_config.rx_buffer = uart_rx_buffer;
    uart_pin_config_t pin_config = {
        .tx_pin = CONFIG_UART_TXD_PIN, .rx_pin = CONFIG_UART_RXD_PIN, .cts_pin = PIN_NONE, .rts_pin = PIN_NONE};
    uapi_uart_deinit(UART_ID);
    int res = uapi_uart_init(UART_ID, &pin_config, &attr, NULL, &uart_buffer_config);
    if (res != 0) {
        printf("uart init failed res = %02x\r\n", res);
    }
    if (uapi_uart_register_rx_callback(UART_ID, UART_RX_CONDITION_MASK_IDLE, 1, finger_uart_read_handler) == ERRCODE_SUCC) {
        printf("uart%d int mode register receive callback succ!\r\n", UART_ID);
    }
}
 