#include "bsp_init.h"
#include "hal_bsp_aw2013.h"
#include "stdio.h"
#include "uart.h"
#include "osal_addr.h"
#include "mqtt.h"
#define RGB_ON 255
#define RGB_OFF 0

// 循环闪烁的节拍值
#define BEAT_0 0
#define BEAT_1 1
#define BEAT_2 2
#define BEAT_3 3

#define KEY_DELAY_TIME (100 * 1000) // us
#define LIGHT_SCALE_VAL 4           // 比例值
typedef struct {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
} ts_rgb_val_t;

// 睡眠模式 RGB灯的PWM值
ts_rgb_val_t sleep_mode_rgb_val = {
    .red = 20,
    .green = 20,
    .blue = 20,
};

// 看书模式 RGB灯的PWM值
ts_rgb_val_t readBook_mode_rgb_val = {
    .red = 226,
    .green = 203,
    .blue = 173,
};
// 按键按下时，改变灯光的模式，三种模式进行切换（白光模式、睡眠模式、看书模式）
static Lamp_Status_t lamp_mode = OFF_LAMP;
static uint8_t t_led_blink_status = 0;

void user_led_init(void)
{
    uapi_pin_set_mode(USER_LED, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(USER_LED, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(USER_LED, GPIO_LEVEL_HIGH);
}

extern char oled_display_buff[30];
// 处理RGB灯模式控制
void switch_rgb_mode(Lamp_Status_t mode)
{
    uint8_t r, g, b;
    switch (mode) {
        case SUN_LIGHT_MODE: // 白光模式
            sys_msg_data.RGB_Value.red = sys_msg_data.RGB_Value.green = sys_msg_data.RGB_Value.blue = RGB_ON;
            break;

        case SLEEP_MODE: // 睡眠模式
            sys_msg_data.RGB_Value.red = sleep_mode_rgb_val.red;
            sys_msg_data.RGB_Value.green = sleep_mode_rgb_val.green;
            sys_msg_data.RGB_Value.blue = sleep_mode_rgb_val.blue;
            break;

        case READ_BOOK_MODE: // 看书模式
            sys_msg_data.RGB_Value.red = readBook_mode_rgb_val.red;
            sys_msg_data.RGB_Value.green = readBook_mode_rgb_val.green;
            sys_msg_data.RGB_Value.blue = readBook_mode_rgb_val.blue;
            break;

        case LED_BLINK_MODE:
            // 闪烁模式
            t_led_blink_status++;

            if (t_led_blink_status == BEAT_1) {
                sys_msg_data.RGB_Value.red = RGB_ON;
                sys_msg_data.RGB_Value.green = sys_msg_data.RGB_Value.blue = RGB_OFF;
            } else if (t_led_blink_status == BEAT_2) {
                sys_msg_data.RGB_Value.green = RGB_ON;
                sys_msg_data.RGB_Value.red = sys_msg_data.RGB_Value.blue = RGB_OFF;
            } else if (t_led_blink_status == BEAT_3) {
                sys_msg_data.RGB_Value.blue = RGB_ON;
                sys_msg_data.RGB_Value.red = sys_msg_data.RGB_Value.green = RGB_OFF;
            } else {
                t_led_blink_status = BEAT_0;
            }
            break;

        case SET_RGB_MODE: // 调色模式

            break;
        case AUTO_MODE: // 自动模式
            sys_msg_data.is_auto_light_mode = LIGHT_AUTO_MODE;
            break;
        default: // 关闭灯光
            lamp_mode = OFF_LAMP;
            sys_msg_data.is_auto_light_mode = 0;
            sys_msg_data.Lamp_Status = OFF_LAMP;
            sys_msg_data.RGB_Value.red = RGB_OFF;
            sys_msg_data.RGB_Value.green = RGB_OFF;
            sys_msg_data.RGB_Value.blue = RGB_OFF;
            break;
    }

    // 根据环境光强度进行自动调节
    if (sys_msg_data.is_auto_light_mode == LIGHT_AUTO_MODE) {
        // 新逻辑：外界亮度高时灯光亮度低，外界亮度低时灯光亮度高
        const uint8_t MAX_BRIGHTNESS = 255;  // 最大亮度
        const uint8_t MIN_BRIGHTNESS = 10;   // 最小亮度
        const uint16_t MAX_LIGHT_VALUE = 1000; // 假设最大环境光强度值
        const uint16_t MIN_LIGHT_VALUE = 0;   // 最小环境光强度值
        
        uint16_t light_intensity = sys_msg_data.AP3216C_Value.light;
        uint8_t brightness = MIN_BRIGHTNESS;
        
        // 确保光强度在有效范围内
        if (light_intensity < MIN_LIGHT_VALUE) {
            light_intensity = MIN_LIGHT_VALUE;
        }
        
        // 计算亮度：环境光强度越高，灯光亮度越低
        if (light_intensity > MAX_LIGHT_VALUE) {
            brightness = MIN_BRIGHTNESS;
        } else {
            // 反比例计算：环境光强度越低，灯光亮度越高
            uint16_t effective_light = MAX_LIGHT_VALUE - light_intensity;
            uint32_t brightness_ratio = (effective_light * 100) / MAX_LIGHT_VALUE;
            brightness = MIN_BRIGHTNESS + (uint8_t)((brightness_ratio * (MAX_BRIGHTNESS - MIN_BRIGHTNESS)) / 100);
            if (brightness > MAX_BRIGHTNESS) brightness = MAX_BRIGHTNESS;
            if (brightness < MIN_BRIGHTNESS) brightness = MIN_BRIGHTNESS;
        }

        // 在OLED上显示环境光强度和计算后的亮度
        sprintf(oled_display_buff, "light:%04d", light_intensity);
        SSD1306_ShowStr(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_1, oled_display_buff, TEXT_SIZE_16);

        memset(oled_display_buff, 0, sizeof(oled_display_buff));
        sprintf(oled_display_buff, "Brt:%03d Auto", brightness);
        SSD1306_ShowStr(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_2, oled_display_buff, TEXT_SIZE_16);

        // 使用计算出的亮度值控制灯光
        AW2013_Control_RGB(brightness, brightness, brightness);
    } else {
        // 手动调节
        r = sys_msg_data.RGB_Value.red;
        g = sys_msg_data.RGB_Value.green;
        b = sys_msg_data.RGB_Value.blue;
        AW2013_Control_RGB(r, g, b);
    }
}

void user_key_callback_func(pin_t pin, uintptr_t param)
{
    unused(pin);
    unused(param);
    lamp_mode++;
    printf("lamp_mode=%d!\r\n", lamp_mode);
    // 记录灯的状态
    sys_msg_data.Lamp_Status = lamp_mode;
}

/**
 * @brief  按键初始化函数
 * @note   并且有中断回调函数
 * @retval None
 */
void KEY_Init(void)
{
    uapi_pin_set_mode(KEY, PIN_MODE_0);

    // uapi_pin_set_mode(USER_KEY, 0);
    uapi_pin_set_pull(KEY, PIN_PULL_TYPE_DOWN);
    uapi_gpio_set_dir(KEY, GPIO_DIRECTION_INPUT);
    /* 注册指定GPIO下降沿中断，回调函数为gpio_callback_func */
    if (uapi_gpio_register_isr_func(KEY, GPIO_INTERRUPT_RISING_EDGE, user_key_callback_func) != 0) {
        printf("register_isr_func fail!\r\n");
        uapi_gpio_unregister_isr_func(KEY);
    }
    uapi_gpio_enable_interrupt(KEY);
}

// 串口相关全局变量
static uint8_t uart_rx_buffer[512];
uart_recv uart2_recv = {0};

// 串口数据发送函数
void uart_send_buff(uint8_t *buff, uint16_t len)
{
    uapi_uart_write(UART_ID, buff, len, 0);
}

// 灯光控制数据处理函数
void lamp_control_data(uint8_t *pstr)
{
    uint8_t cmd = pstr[0]; // 直接使用字符
    
    printf("Received command: %c\r\n", cmd);
    
    switch (cmd) {
        case '6': // '2' - 打开灯
            lamp_mode = SUN_LIGHT_MODE;
            sys_msg_data.Lamp_Status = SUN_LIGHT_MODE;
            sys_msg_data.is_auto_light_mode = LIGHT_MANUAL_MODE;
            switch_rgb_mode(SUN_LIGHT_MODE);
            printf("Lamp ON\r\n");
            break;
            
        // case '11': // '3' - 白光模式
        //     lamp_mode = SUN_LIGHT_MODE;
        //     sys_msg_data.Lamp_Status = SUN_LIGHT_MODE;
        //     sys_msg_data.is_auto_light_mode = LIGHT_MANUAL_MODE;
        //     switch_rgb_mode(SUN_LIGHT_MODE);
        //     printf("White light mode\r\n");
        //     break;
            
        // case '12': // '4' - 阅读模式
        //     lamp_mode = READ_BOOK_MODE;
        //     sys_msg_data.Lamp_Status = READ_BOOK_MODE;
        //     sys_msg_data.is_auto_light_mode = LIGHT_MANUAL_MODE;
        //     switch_rgb_mode(READ_BOOK_MODE);
        //     printf("Reading mode\r\n");
        //     break;
            
        case '8': // '5' - 氛围模式
            lamp_mode = LED_BLINK_MODE;
            sys_msg_data.Lamp_Status = LED_BLINK_MODE;
            sys_msg_data.is_auto_light_mode = LIGHT_MANUAL_MODE;
            switch_rgb_mode(LED_BLINK_MODE);
            printf("Blink mode\r\n");
            break;
            
        case '9': // '6' - 自动调光
            lamp_mode = SUN_LIGHT_MODE;
            sys_msg_data.Lamp_Status = SUN_LIGHT_MODE;
            sys_msg_data.is_auto_light_mode = LIGHT_AUTO_MODE;
            switch_rgb_mode(SET_RGB_MODE);
            printf("RGB color mode\r\n");
            break;
            
        case '7': // '7' - 关闭灯光
            lamp_mode = OFF_LAMP;
            sys_msg_data.Lamp_Status = OFF_LAMP;
            sys_msg_data.is_auto_light_mode = LIGHT_MANUAL_MODE;
            switch_rgb_mode(OFF_LAMP);
            printf("Lamp OFF\r\n");
            break;
            
        default:
            printf("Unknown command: %c\r\n", cmd);
            break;
    }
}

// 串口接收回调函数
void uart_read_handler(const void *buffer, uint16_t length, bool error)
{
    unused(error);
    if (length > 0) {
        memcpy_s(uart2_recv.recv, sizeof(uart2_recv.recv), buffer, length);
        uart2_recv.recv_len = length;
        uart2_recv.recv_flag = 1;
        
        // 处理接收到的数据
        lamp_control_data(uart2_recv.recv);
        
        // 清空接收缓冲区
        memset(uart2_recv.recv, 0, sizeof(uart2_recv.recv));
        uart2_recv.recv_len = 0;
        uart2_recv.recv_flag = 0;
    }
}

// 串口初始化配置
void app_uart_init_config(void)
{
    uart_buffer_config_t uart_buffer_config;
    uapi_pin_set_mode(CONFIG_UART_TXD_PIN, CONFIG_UART_PIN_MODE);
    uapi_pin_set_mode(CONFIG_UART_RXD_PIN, CONFIG_UART_PIN_MODE);
    
    uart_attr_t attr = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_BIT_8,
        .stop_bits = UART_STOP_BIT_1,
        .parity = UART_PARITY_NONE
    };
    
    uart_buffer_config.rx_buffer_size = 512;
    uart_buffer_config.rx_buffer = uart_rx_buffer;
    
    uart_pin_config_t pin_config = {
        .tx_pin = S_MGPIO0,
        .rx_pin = S_MGPIO1,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE
    };
    
    uapi_uart_deinit(UART_ID);
    int res = uapi_uart_init(UART_ID, &pin_config, &attr, NULL, &uart_buffer_config);
    if (res != 0) {
        printf("uart init failed res = %02x\r\n", res);
    }
    
    if (uapi_uart_register_rx_callback(UART_ID, UART_RX_CONDITION_MASK_IDLE, 1, uart_read_handler) == ERRCODE_SUCC) {
        printf("uart%d register receive callback success!\r\n", UART_ID);
    }
}