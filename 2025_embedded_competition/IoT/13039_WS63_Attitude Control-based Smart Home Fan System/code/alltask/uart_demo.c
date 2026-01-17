/**
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 *
 * Description: UART Sample Source. \n
 *
 * History: \n
 * 2023-06-29, Create file. \n
 */

#if defined(CONFIG_PWM_SUPPORT_LPM)
#include "pm_veto.h"
#endif
#include "common_def.h"
#include "pwm.h"
#include "tcxo.h"
#include "math.h"


#include "pinctrl.h"
#include "soc_osal.h"
#include "uart.h"
#include "watchdog.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "atk_ms901m.h"
#include "atk901.h"
#include "i2c.h"
#include "PCA9685.h"


#define DELAY_1000MS 1000
#define BREATHING_LIGHT_TASK_PRIO 20//17
#define WS2812B_TASK_STACK_SIZE 0x1000
#define WS2812B_CNT 57
#define PI 3.1415926535f
#define T1H 67  // 1码高电平时间=67*0.0125=0.8375us (符合0.58-1.0us)
#define T1L 33  // 1码低电平时间=33*0.0125=0.4125us (符合≥0.2us)
#define T0H 32  // 0码高电平时间=32*0.0125=0.4us (符合0.2-0.4us)
#define T0L 68  // 0码低电平时间=68*0.0125=0.85us (符合≥0.8us)
#define OFFSET_INCREMENT 1                        // 每次滚动的增量
#define MAX_LED_OFFSET (65535 - OFFSET_INCREMENT) // 防止溢出的阈值

// PWM周期 = g_PwmCycle*0.0125   eg. 100*0.0125=1.25us 即频率800K
uint32_t led_colors[57] = {0};

void generate_rainbow_colors(uint32_t *colors, uint16_t time_counter)
{
    const uint8_t max_brightness = 100; // 适当减小亮度，提高柔和度
    const float hue_step = 360.0f / WS2812B_CNT;

    //  防止计数器溢出
    uint16_t safe_counter = time_counter % 60000;
    // 计算波状偏移（让 LED 像波浪流动）  多个波叠加;
    float wave_offset = sin(safe_counter * 0.08f) * 50.0f + cos(safe_counter * 0.08f) * 30.0f;

    for (int i = 0; i < WS2812B_CNT; i++) {
        uint16_t hue = (uint16_t)(i * hue_step + safe_counter + wave_offset) % 360;
        float h = fmod(hue / 60.0f, 6.0f); // 标准化h范围

        // HSV→RGB转换
        uint8_t r;
        uint8_t g;
        uint8_t b;
        int sector = (int)h; // 用于表示 色相（Hue）所处的六分之一区间
        float f = h - sector;
        float p = max_brightness * (1 - 1.0f); // 固定饱和度
        float q = max_brightness * (1 - 1.0f * f);
        float t = max_brightness * (1 - 1.0f * (1 - f));

        switch (sector) {
            case 0: // 0:色相第一个扇区 红色 → 黄色（红满，绿递增）
                r = max_brightness;
                g = t;
                b = p;
                break;
            case 1: // 1:色相第二个扇区 黄色 → 绿色（绿满，红递减）
                r = q;
                g = max_brightness;
                b = p;
                break;
            case 2: // 2:色相第三个扇区 绿色 → 青色（绿满，蓝递增）
                r = p;
                g = max_brightness;
                b = t;
                break;
            case 3: // 3:色相第四个扇区 青色 → 蓝色（蓝满，绿递减）
                r = p;
                g = q;
                b = max_brightness;
                break;
            case 4: // 4:色相第五个扇区 蓝色 → 品红（蓝满，红递增）
                r = t;
                g = p;
                b = max_brightness;
                break;
            default: // 5:色相第六个扇区 品红 → 红色（红满，蓝递减）
                r = max_brightness;
                g = p;
                b = q;
                break;
        }

        // 限制动态亮度范围  动态亮度调整（让灯光更像呼吸/霓虹效果）
        uint8_t brightness = fmaxf(0, fminf(255, max_brightness + sin(safe_counter * 0.15f + i * 0.5f) * 30));

        // 颜色计算（Gamma校正） 255:满量程值;16:左移16位;8:左移8位;
        colors[i] = (((r * brightness) / 255) << 16) | (((g * brightness) / 255) << 8) | ((b * brightness) / 255);
    }
}
void ws2812b_send_color_8(uint32_t *colors)
{
    // 定义PWM配置
    pwm_config_t pwm_cfg;
    pwm_cfg.offset_time = 0;
    pwm_cfg.cycles = 1; // 只输出一个波形
    pwm_cfg.repeat = false;

    // 将8个LED的RGB颜色转换为GRB格式并合并为一个192位的数据流
    uint32_t grb_data[57]; // 存储转换后的GRB数据

    // 首先转换所有颜色到GRB格式
    for (int i = 0; i < WS2812B_CNT; i++) {
        uint8_t r = (colors[i] >> 16) & 0xFF; // 红色
        uint8_t g = (colors[i] >> 8) & 0xFF;  // 绿色
        uint8_t b = colors[i] & 0xFF;         // 蓝色
        // 16:左移16位;8:左移8位;
        grb_data[i] = (g << 16) | (r << 8) | b; // GRB格式
    }
    // 发送所有LED的数据 (数据顺序是第一个LED到最后一个LED)
    for (int led = 0; led < WS2812B_CNT; led++) {
        for (int bit = 23; bit >= 0; bit--) { // 每个LED 24位数据
            if (grb_data[led] & (1 << bit)) {
                // 发送1码
                pwm_cfg.high_time = T1H;
                pwm_cfg.low_time = T1L;
            } else {
                // 发送0码
                pwm_cfg.high_time = T0H;
                pwm_cfg.low_time = T0L;
            }
            uapi_pwm_open(5, &pwm_cfg);
            uapi_pwm_start_group(0);
        }
    }
    // WS2812B需要RESET信号 (至少50μs的低电平)
    pwm_cfg.high_time = 1;
    pwm_cfg.low_time = 65; // 50μs / (1.25μs) = 40，但为了保险取更大值
    uapi_pwm_open(5, &pwm_cfg);
    uapi_pwm_start_group(0);
}
// WS2812B颜色控制函数
void ws2812b_send_color(uint32_t color)
{
    // WS2812B要求数据格式是GRB，不是RGB
    uint8_t r = (color >> 16) & 0xFF; // 绿色
    uint8_t g = (color >> 8) & 0xFF;  // 红色
    uint8_t b = color & 0xFF;         // 蓝色

    uint32_t grb = (g << 16) | (r << 8) | b; // 组合成GRB格式
    pwm_config_t pwm_cfg;
    pwm_cfg.offset_time = 0;
    pwm_cfg.cycles = 1; // 只输出一个波形
    pwm_cfg.repeat = false;

    // 发送24位数据 (GRB各8位)
    for (int i = 23; i >= 0; i--) {
        if (grb & (1 << i)) {
            // 发送1码
            pwm_cfg.high_time = T1H;
            pwm_cfg.low_time = T1L;
        } else {
            // 发送0码
            pwm_cfg.high_time = T0H;
            pwm_cfg.low_time = T0L;
        }

        uapi_pwm_open(5, &pwm_cfg);
        uapi_pwm_start_group(0);
    }
    // WS2812B需要RESET信号 (至少50μs的低电平)
    // 可以通过设置PWM为低电平来实现
    pwm_cfg.high_time = 1;
    pwm_cfg.low_time = 60; // 50μs / (1.25μs) = 40, 但为了保险取更大值
    uapi_pwm_open(5, &pwm_cfg);
    uapi_pwm_start_group(0);
}

// 定义移动平均滤波器结构
typedef struct {
    float buffer[3]; // 移动平均窗口（此处使用3点窗口）
    int index;       // 当前写入位置
    float sum;       // 当前窗口内的角度总和
} MAFilter;

// 初始化移动平均滤波器
void ma_filter_init(MAFilter* filter) {
    for(int i = 0; i < 3; i++) {
        filter->buffer[i] = 0.0f;
    }
    filter->index = 0;
    filter->sum = 0.0f;
}

#define MSESSAGE_TASK_STACK_SIZE 0x4000
#define MSESSAGE_TASK_PRIO 17
#define MSG_QUEUE_SIZE 18 // 每数据最大18字节
#define MSG_MAX_LEN 18    // 可存储18条数据

static unsigned long g_msg_queue;
uint8_t abuf[] = "test is message x";

#define UART_BAUDRATE                      115200
#define UART_DATA_BITS                     3
#define UART_STOP_BITS                     1
#define UART_PARITY_BIT                    0
#define UART_TRANSFER_SIZE                 32   //16
#define CONFIG_UART_INT_WAIT_MS            10  //5ms变为10ms
#define UART_TASK_STACK_SIZE               0x3000 // 0x4000
#define UART_TASK_DURATION_MS              1000  //30
#define UART_TASK_PRIO                     20

atk_ms901m_attitude_data_t attitude_dat;           /* 姿态角数据 */
atk_ms901m_attitude_data_t received_attitude;
float speed;

#if defined(CONFIG_I2C_SUPPORT_DMA) && (CONFIG_I2C_SUPPORT_DMA == 1)
#include "dma.h"
#endif

#define I2C_MASTER_ADDR                   0x0
#define I2C_SET_BAUDRATE                  100000
#define I2C_TASK_DURATION_MS              10
#if defined(CONFIG_I2C_SUPPORT_INT) && (CONFIG_I2C_SUPPORT_INT == 1)
#define I2C_INT_TRANSFER_DELAY_MS         800
#endif

#define I2C_TASK_PRIO                     23
#define I2C_TASK_STACK_SIZE               0x1000

static void app_i2c_init_pin(void)
{
    /* I2C pinmux. */
    uapi_pin_set_mode(CONFIG_I2C_SCL_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    uapi_pin_set_mode(CONFIG_I2C_SDA_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
}

void uart_putchar(unsigned int id, unsigned char dat)  //uart发送单个字节CONFIG_UART_BUS_ID=1
{
    unsigned char cmd_w[1] = {0};
    cmd_w[0]=dat;
    int ret = uapi_uart_write(id, (unsigned char *)cmd_w, sizeof(dat),10);//超时时间单位？
    unused(ret);
}

void SCI_Send_Datas(unsigned int id)   //祖传上位机发送函数魔改版本
{
  static short int send_data[3][4] = { { 0 }, { 0 }, { 0 } };
  short int checksum=0;
  char xorsum=0,high,low;

  send_data[0][0] = (short int)(attitude_dat.roll);
  send_data[0][1] = (short int)(attitude_dat.yaw);
  send_data[0][2] = (short int)(attitude_dat.pitch); 
  send_data[0][3] = (short int)(10);

  send_data[1][0] = (short int)(0);
  send_data[1][1] = (short int)(0);
  send_data[1][2] = (short int)(0);
  send_data[1][3] = (short int)(0);

  send_data[2][0] = (short int)(0);
  send_data[2][1] = (short int)(0);
  send_data[2][2] = (short int)(0);
  send_data[2][3] = (short int)(0);

  uart_putchar(id, 'S');
  uart_putchar(id, 'T');
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 4; j++)
    {
      low=(char)(send_data[i][j] & 0x00ff);
      high=(char)(send_data[i][j] >> 8u);
      uart_putchar(id, low ); 
      uart_putchar(id, high);
      checksum+=low; checksum+=high;
      xorsum^=low; xorsum^= high;
    }
  uart_putchar(id, (char)(checksum & 0x00ff));
  uart_putchar(id,xorsum);
}

#if defined(CONFIG_UART_POLL_TRANSFER_MODE)
static uint8_t g_app_uart_tx_buff[1]= "a";
#endif
static uint8_t g_app_uart_rx_buff[UART_TRANSFER_SIZE] = { 0 };
#if defined(CONFIG_UART_INT_TRANSFER_MODE)
static uint8_t g_app_uart_int_rx_flag = 0;
#endif
static uart_buffer_config_t g_app_uart_buffer_config = {
    .rx_buffer = g_app_uart_rx_buff,
    .rx_buffer_size = UART_TRANSFER_SIZE
};


static void app_uart_init_pin(void)
{
    uapi_pin_set_mode(CONFIG_UART_TXD_PIN, PIN_MODE_1);
    uapi_pin_set_mode(CONFIG_UART_RXD_PIN, PIN_MODE_1);
}

static void app_uart_init_config(void)
{
    uart_attr_t attr = {
        .baud_rate = UART_BAUDRATE,
        .data_bits = UART_DATA_BITS,
        .stop_bits = UART_STOP_BITS,
        .parity = UART_PARITY_BIT
    };

    uart_pin_config_t pin_config = {
        .tx_pin = CONFIG_UART_TXD_PIN,
        .rx_pin = CONFIG_UART_RXD_PIN,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE
    };
    uapi_uart_deinit(CONFIG_UART_BUS_ID); 
    uapi_uart_init(CONFIG_UART_BUS_ID, &pin_config, &attr, NULL, &g_app_uart_buffer_config);

}

#if defined(CONFIG_UART_INT_TRANSFER_MODE) //uart  串口回调函数
static void app_uart_read_int_handler(const void *buffer, uint16_t length, bool error)
{
    
    // 使用unused宏避免未使用参数警告
    unused(error);
    
    // 检查缓冲区和长度是否有效
    if (buffer == NULL || length == 0) {
        osal_printk("uart%d int mode transfer illegal data!\r\n", CONFIG_UART_BUS_ID);
        return;
    }
    
    // 检查是否接收到足够的数据（4个float，16字节）
    if (length < sizeof(float) * 4) {
        osal_printk("uart%d insufficient data: expected %d bytes, got %d!\r\n", 
                    CONFIG_UART_BUS_ID, sizeof(float) * 4, length);
        g_app_uart_int_rx_flag = 1;
        return;
    }

    // 将void指针转换为float指针以便进行算术运算
    const float *data = (const float *)buffer;
    
    // 直接复制float数据
    received_attitude.yaw = data[0];
    received_attitude.roll = data[1];
    received_attitude.pitch = data[2];
    speed = data[3];
    g_app_uart_int_rx_flag = 1;
    //unused(error);
   // if (buffer == NULL || length == 0) {
   //    osal_printk("uart%d int mode transfer illegal data!\r\n", CONFIG_UART_BUS_ID);
   //     return;
   // }

    //uint8_t *buff = (uint8_t *)buffer;
    //if (memcpy_s(g_app_uart_rx_buff, length, buff, length) != EOK) {
        //osal_printk("uart%d int mode data copy fail!\r\n", CONFIG_UART_BUS_ID);
        //return;
    //}
    //atk_ms901m_uart_rx_fifo_write((uint8_t *)buff, length);
    
    g_app_uart_int_rx_flag = 1;
}
/*
static void app_uart_write_int_handler(const void *buffer, uint32_t length, const void *params)
{
    unused(params);
    unused(length);
    unused(buffer);
    
    //uint8_t *buff = (void *)buffer;
    //for (uint8_t i = 0; i < length; i++) {
        //osal_printk("uart%d write data[%d] = %d\r\n", CONFIG_UART_BUS_ID, i, buff[i]);
    //}//回写函数
}
*/
#endif

// 更新滤波器并获取平滑值
float update_filter(MAFilter* filter, float new_yaw) {
    // 计算当前窗口的平均值
    float current_avg = filter->sum / (sizeof(filter->buffer)/sizeof(filter->buffer[0]));
    
    // 处理角度跳变（例如从179°到-179°的情况）
    // 这种变化实际只有2°的差异，但数值上显示为358°的变化
    float diff = new_yaw - current_avg;
    if(diff > 180.0f) new_yaw -= 360.0f;
    if(diff < -180.0f) new_yaw += 360.0f;
    
    // 减去最旧的值
    filter->sum -= filter->buffer[filter->index];
    
    // 添加新值并更新总和
    filter->buffer[filter->index] = new_yaw;
    filter->sum += new_yaw;
    
    // 更新索引
    filter->index = (filter->index + 1) % (sizeof(filter->buffer)/sizeof(filter->buffer[0]));
    
    // 返回窗口的平均值（确保在-180°到180°范围）
    float smooth_value = filter->sum / (sizeof(filter->buffer)/sizeof(filter->buffer[0]));
    if(smooth_value > 180.0f) return smooth_value - 360.0f;
    if(smooth_value < -180.0f) return smooth_value + 360.0f;
    return smooth_value;
}


static void *i2c_master_task(const char *arg)
{
    unused(arg);
    //i2c_data_t data = { 0 };

    uint32_t baudrate = I2C_SET_BAUDRATE;
    uint8_t hscode = I2C_MASTER_ADDR;
    //uint16_t dev_addr = CONFIG_I2C_SLAVE_ADDR;
#if defined(CONFIG_I2C_SUPPORT_DMA) && (CONFIG_I2C_SUPPORT_DMA == 1)
    uapi_dma_init();
    uapi_dma_open();
#endif  /* CONFIG_I2C_SUPPORT_DMA */

    /* I2C master init config. */
    app_i2c_init_pin();
    uapi_i2c_master_init(CONFIG_I2C_MASTER_BUS_ID, baudrate, hscode);

    //InitPCA9685();
    MAFilter filter;
    ma_filter_init(&filter);

    InitLDD32();//语音助手初始化
    unsigned char result = 0xff; 


    
#if defined(CONFIG_I2C_SUPPORT_INT) && (CONFIG_I2C_SUPPORT_INT == 1)
    uapi_i2c_set_irq_mode(CONFIG_I2C_MASTER_BUS_ID, 1);
#endif  /* CONFIG_I2C_SUPPORT_INT */

    /* I2C data config. */
    //uint8_t tx_buff[CONFIG_I2C_TRANSFER_LEN] = { 0 };
    //for (uint32_t loop = 0; loop < CONFIG_I2C_TRANSFER_LEN; loop++) {
       // tx_buff[loop] = (loop & 0xFF);
    //}

    //uint8_t rx_buff[8] = { 0 };
    //data.send_buf = tx_buff;
    //data.send_len = CONFIG_I2C_TRANSFER_LEN;
    //data.receive_buf = rx_buff;
    //data.receive_len = 8;
    


    while (1) {
        
        result = LDD32_Read(ASR_RESULT);
        if(result == 5)//左转
        {   static uint8_t g_app_uart_tx_b[1]= "b";
            uapi_uart_write(CONFIG_UART_BUS_ID, g_app_uart_tx_b, 1, 0);
        }
        if(result == 6)//右转
        {   static uint8_t g_app_uart_tx_b[1]= "c";
            uapi_uart_write(CONFIG_UART_BUS_ID, g_app_uart_tx_b, 1, 0);
        }
        if(result == 7)//抬头
        {   static uint8_t g_app_uart_tx_b[1]= "d";
            uapi_uart_write(CONFIG_UART_BUS_ID, g_app_uart_tx_b, 1, 0);
        }
        if(result == 8)//低头
        {   static uint8_t g_app_uart_tx_b[1]= "e";
            uapi_uart_write(CONFIG_UART_BUS_ID, g_app_uart_tx_b, 1, 0);
        }
        if(result == 9)//开灯
        {   uint16_t offsett = 0;
            for(int j=0;j<2;j++){
                generate_rainbow_colors(led_colors, offsett); // 生成带有当前偏移的彩虹色
                ws2812b_send_color_8(led_colors);            // 发送颜色到LED
                if (offsett >= MAX_LED_OFFSET) { // 增加偏移，实现滚动效果
                    offsett = 0;
                }
                offsett += OFFSET_INCREMENT;
                //osal_msleep(40); // 15:延时30ms;
             }
        }
        if(result == 4)//关灯
        {   uint32_t led_colorss[57] = {0};
            ws2812b_send_color_8(led_colorss); // 全部关闭
        }
        if(result == 1)//加速
        {   static uint8_t g_app_uart_tx_b[1]= "f";
            uapi_uart_write(CONFIG_UART_BUS_ID, g_app_uart_tx_b, 1, 0);
        }
         if(result == 2)//简速
        {   static uint8_t g_app_uart_tx_b[1]= "g";
            uapi_uart_write(CONFIG_UART_BUS_ID, g_app_uart_tx_b, 1, 0);
        }


        osal_msleep(I2C_TASK_DURATION_MS);//>?????这里的问题么？？
        //float smooth_yaw = update_filter(&filter, attitude_dat.yaw);
        //PCA9685_setPWM(0,0,315+(int)(smooth_yaw/2));// X为这里给的占空比,中点约为315    265--365
        //PCA9685_setPWM(1,0,280);// X为这里给的占空比,中点约为315    265--365
        //PCA9685_setPWM(2,0,290);// X为这里给的占空比,中点约为315    265--365

    
#if defined(CONFIG_I2C_SUPPORT_INT) && (CONFIG_I2C_SUPPORT_INT == 1)
        osal_msleep(I2C_INT_TRANSFER_DELAY_MS);
#endif
       // osal_printk("i2c%d master receive start!\r\n", CONFIG_I2C_MASTER_BUS_ID);
        //if (uapi_i2c_master_read(CONFIG_I2C_MASTER_BUS_ID, 0x41, &data) == ERRCODE_SUCC) {
            //for (uint32_t i = 0; i < data.receive_len; i++) {
                //osal_printk("i2c%d master receive data is %x\r\n", CONFIG_I2C_MASTER_BUS_ID, data.receive_buf[i]);
           // }
           // osal_printk("i2c%d master receive succ!\r\n", CONFIG_I2C_MASTER_BUS_ID);
        //}
    }

    return NULL;
}

int yaw, roll, pitch, speed_pwm;

static void *uart_task(const char *arg)
{
    unused(arg);
    
    uint8_t ret;
    //uint8_t datac='a';
    /* 初始化 ATK-MS901M */
    ret = atk_ms901m_init(115200);
    if (ret != 0)
    {   printf("ATK-MS901M init failed!\r\n");
	    //osal_msleep(1000);
    }
    printf("ATK-MS901M init success!\r\n\n"); 
    
    /* UART pinmux. */
    app_uart_init_pin();
    /* UART init config. */
    app_uart_init_config();

#if defined(CONFIG_UART_INT_TRANSFER_MODE)
   // osal_printk("uart%d int mode register receive callback start!\r\n", CONFIG_UART_BUS_ID);//回调函数处理
    if (uapi_uart_register_rx_callback(CONFIG_UART_BUS_ID, UART_RX_CONDITION_FULL_OR_SUFFICIENT_DATA_OR_IDLE,
                                       16, app_uart_read_int_handler) == ERRCODE_SUCC) {
        //osal_printk("uart%d int mode register receive callback succ!\r\n", CONFIG_UART_BUS_ID);

    }
#endif
    while (1) {
        osal_msleep(UART_TASK_DURATION_MS);//500ms发送一次数据，效果类似于单片机
        //uart_putchar(2,datac);
        //osal_printk("running\n");




        //SCI_Send_Datas(CONFIG_UART_BUS_ID);//如果正常看上位机数据就用普通模式，atk串口传输数据需要用串口中断
        //atk_ms901m_get_attitude(&attitude_dat, 10);                            /* 获取姿态角数据 */

        
    
#if defined(CONFIG_UART_POLL_TRANSFER_MODE)
        //osal_printk("uart%d poll mode send start!, len = %d\r\n", CONFIG_UART_BUS_ID, sizeof(g_app_uart_rx_buff));
        (void)uapi_watchdog_kick();
        if (uapi_uart_write(CONFIG_UART_BUS_ID, g_app_uart_tx_buff, 1, 0) == 1) {   //发送字母a
            //osal_printk("uart%d poll mode send  succ!\r\n", CONFIG_UART_BUS_ID);
        }
        
const int expected_size = sizeof(int) * 4; // 计算期望的16字节
int received = uapi_uart_read(CONFIG_UART_BUS_ID, g_app_uart_rx_buff, expected_size, 0);

if (received == expected_size) {
    //osal_printk("uart%d received %d bytes\r\n", CONFIG_UART_BUS_ID, received);

    /* 3. 正确解析为int数组 */
    const int *data = (const int *)g_app_uart_rx_buff;
    
    /* 4. 转换为float（保持与发送端一致的类型转换） */

    // 直接内存复制（双方字节序一致时安全）
    memcpy(&yaw, &data[0], 4);
    memcpy(&roll, &data[1], 4);
    memcpy(&pitch, &data[2], 4);
    memcpy(&speed_pwm, &data[3], 4);


    //memcpy(&speed_pwm, &data[12], 4);
    /* 5. 调试输出 */
    //osal_printk("yaw:%d,roll:%d",yaw,roll);
} else {
   // osal_printk("Error: Expected %d bytes, got %d\r\n", expected_size, received);
}
        
#endif
#if defined(CONFIG_UART_INT_TRANSFER_MODE)
        while (g_app_uart_int_rx_flag != 1) {
            osal_msleep(CONFIG_UART_INT_WAIT_MS);
        }
        g_app_uart_int_rx_flag = 0;
        //osal_printk("uart%d int mode send back!\r\n", CONFIG_UART_BUS_ID);
        //if (uapi_uart_write_int(CONFIG_UART_BUS_ID, g_app_uart_rx_buff, UART_TRANSFER_SIZE, 0,
                                //app_uart_write_int_handler) == ERRCODE_SUCC) {//回传函数
            //SCI_Send_Datas(CONFIG_UART_BUS_ID);//如果正常看数据就用普通模式，用到了atk'串口用串口中断
           // osal_printk("uart%d int mode send back succ!\r\n", CONFIG_UART_BUS_ID);
        //}

#endif
    }

    return NULL;
}


#include "lwip/netifapi.h"
#include "wifi_hotspot.h"
#include "wifi_hotspot_config.h"
#include "td_base.h"
#include "td_type.h"
#include "stdlib.h"
#include "uart.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "soc_osal.h"

#define WIFI_IFNAME_MAX_SIZE             16
#define WIFI_MAX_SSID_LEN                33
#define WIFI_SCAN_AP_LIMIT               64
#define WIFI_MAC_LEN                     6
#define WIFI_STA_SAMPLE_LOG              "[WIFI_STA_SAMPLE]"
#define WIFI_NOT_AVALLIABLE              0
#define WIFI_AVALIABE                    1
#define WIFI_GET_IP_MAX_COUNT            300

#define WIFI_TASK_PRIO                  (osPriority_t)(17)//13
#define WIFI_TASK_DURATION_MS           2000
#define WIFI_TASK_STACK_SIZE            0x3000

static td_void wifi_scan_state_changed(td_s32 state, td_s32 size);
static td_void wifi_connection_changed(td_s32 state, const wifi_linked_info_stru *info, td_s32 reason_code);

wifi_event_stru wifi_event_cb = {
    .wifi_event_connection_changed      = wifi_connection_changed,
    .wifi_event_scan_state_changed      = wifi_scan_state_changed,
};

enum {
    WIFI_STA_SAMPLE_INIT = 0,       /* 0:初始态 */
    WIFI_STA_SAMPLE_SCANING,        /* 1:扫描中 */
    WIFI_STA_SAMPLE_SCAN_DONE,      /* 2:扫描完成 */
    WIFI_STA_SAMPLE_FOUND_TARGET,   /* 3:匹配到目标AP */
    WIFI_STA_SAMPLE_CONNECTING,     /* 4:连接中 */
    WIFI_STA_SAMPLE_CONNECT_DONE,   /* 5:关联成功 */
    WIFI_STA_SAMPLE_GET_IP,         /* 6:获取IP */
} wifi_state_enum;

static td_u8 g_wifi_state = WIFI_STA_SAMPLE_INIT;

/*****************************************************************************
  STA 扫描事件回调函数
*****************************************************************************/
static td_void wifi_scan_state_changed(td_s32 state, td_s32 size)
{
    UNUSED(state);
    UNUSED(size);
    PRINT("%s::Scan done!.\r\n", WIFI_STA_SAMPLE_LOG);
    g_wifi_state = WIFI_STA_SAMPLE_SCAN_DONE;
    return;
}

/*****************************************************************************
  STA 关联事件回调函数
*****************************************************************************/
static td_void wifi_connection_changed(td_s32 state, const wifi_linked_info_stru *info, td_s32 reason_code)
{
    UNUSED(info);
    UNUSED(reason_code);

    if (state == WIFI_NOT_AVALLIABLE) {
        PRINT("%s::Connect fail!. try agin !\r\n", WIFI_STA_SAMPLE_LOG);
        g_wifi_state = WIFI_STA_SAMPLE_INIT;
    } else {
        PRINT("%s::Connect succ!.\r\n", WIFI_STA_SAMPLE_LOG);
        g_wifi_state = WIFI_STA_SAMPLE_CONNECT_DONE;
    }
}

/*****************************************************************************
  STA 匹配目标AP
*****************************************************************************/
td_s32 example_get_match_network(wifi_sta_config_stru *expected_bss)
{
    td_s32  ret;
    td_u32  num = 64; /* 64:扫描到的Wi-Fi网络数量 */
    td_char expected_ssid[] = "test";
    td_char key[] = "123456789"; /* 待连接的网络接入密码 */
    td_bool find_ap = TD_FALSE;
    td_u8   bss_index;
    /* 获取扫描结果 */
    td_u32 scan_len = sizeof(wifi_scan_info_stru) * WIFI_SCAN_AP_LIMIT;
    wifi_scan_info_stru *result = osal_kmalloc(scan_len, OSAL_GFP_ATOMIC);
    if (result == TD_NULL) {
        return -1;
    }
    memset_s(result, scan_len, 0, scan_len);
    ret = wifi_sta_get_scan_info(result, &num);
    if (ret != 0) {
        osal_kfree(result);
        return -1;
    }
    /* 筛选扫描到的Wi-Fi网络，选择待连接的网络 */
    for (bss_index = 0; bss_index < num; bss_index ++) {
        if (strlen(expected_ssid) == strlen(result[bss_index].ssid)) {
            if (memcmp(expected_ssid, result[bss_index].ssid, strlen(expected_ssid)) == 0) {
                find_ap = TD_TRUE;
                break;
            }
        }
    }
    /* 未找到待连接AP,可以继续尝试扫描或者退出 */
    if (find_ap == TD_FALSE) {
        osal_kfree(result);
        return -1;
    }
    /* 找到网络后复制网络信息和接入密码 */
    if (memcpy_s(expected_bss->ssid, WIFI_MAX_SSID_LEN, expected_ssid, strlen(expected_ssid)) != 0) {
        osal_kfree(result);
        return -1;
    }
    if (memcpy_s(expected_bss->bssid, WIFI_MAC_LEN, result[bss_index].bssid, WIFI_MAC_LEN) != 0) {
        osal_kfree(result);
        return -1;
    }
    expected_bss->security_type = result[bss_index].security_type;
    if (memcpy_s(expected_bss->pre_shared_key, WIFI_MAX_SSID_LEN, key, strlen(key)) != 0) {
        osal_kfree(result);
        return -1;
    }
    expected_bss->ip_type = 1; /* 1：IP类型为动态DHCP获取 */
    osal_kfree(result);
    return 0;
}

/*****************************************************************************
  STA 关联状态查询
*****************************************************************************/
td_bool example_check_connect_status(td_void)
{
    td_u8 index;
    wifi_linked_info_stru wifi_status;
    /* 获取网络连接状态，共查询5次，每次间隔500ms */
    for (index = 0; index < 5; index ++) {
        (void)osDelay(50); /* 50: 延时500ms */
        memset_s(&wifi_status, sizeof(wifi_linked_info_stru), 0, sizeof(wifi_linked_info_stru));
        if (wifi_sta_get_ap_info(&wifi_status) != 0) {
            continue;
        }
        if (wifi_status.conn_state == 1) {
            return 0; /* 连接成功退出循环 */
        }
    }
    return -1;
}

/*****************************************************************************
  STA DHCP状态查询
*****************************************************************************/
td_bool example_check_dhcp_status(struct netif *netif_p, td_u32 *wait_count)
{
    if ((ip_addr_isany(&(netif_p->ip_addr)) == 0) && (*wait_count <= WIFI_GET_IP_MAX_COUNT)) {
        /* DHCP成功 */
        PRINT("%s::STA DHCP success.\r\n", WIFI_STA_SAMPLE_LOG);
        return 0;
    }

    if (*wait_count > WIFI_GET_IP_MAX_COUNT) {
        PRINT("%s::STA DHCP timeout, try again !.\r\n", WIFI_STA_SAMPLE_LOG);
        *wait_count = 0;
        g_wifi_state = WIFI_STA_SAMPLE_INIT;
    }
    return -1;
}

#include "MQTTClient.h" 
#include "MQTTClientPersistence.h" 
#include "osal_debug.h" 
#include "MQTTClient.h" 
#include "los_memory.h" 
#include "los_task.h" 

#define QOS 0 
#define TIMEOUT 10000L 
#define KEEPALIVEINTERVAL 20 
#define CLEANSESSION 1 
 
#define USE_SSL 0
 //配置MQTT连接参数，华为云设备MQTT连接参数可直接查看
#define ADDRESS "tcp://ae6b0548f9.st1.iotda-device.cn-north-4.myhuaweicloud.com:1883"           //注意加tcp后面的//       
#define USERNAME    "6852ab2732771f177b435d67_2659220572"                               
#define PASSWORD    "766b4d91ef702c05d4587d5b72f7b00af9e4e104253d063cfc5a80ffb0026bae"
#define CLIENTID    "6852ab2732771f177b435d67_2659220572_0_0_2025070211"
 
 
static MQTTClient client;
void publish(MQTTClient client, char *topic, char *payload) ;

// Define the on_message callback function to print the content of the messages received by the subscribed topic
static int on_message(void *context, char *topicName, int topicLen, MQTTClient_message *message) 
{
    UNUSED(context);
    UNUSED(topicLen);
    char *payload = message->payload;
    printf("Received `%s` from `%s` topic \n", payload, topicName);
    MQTTClient_freeMessage(&message);
    MQTTClient_free(topicName);
    return 1;
}

int mqtt_init(void) 
{
    int rc;
    MQTTResponse ret;
    MQTTClient_init_options ops;
    ops.do_openssl_init = 0;
    MQTTClient_global_init(&ops);
    MQTTClient_createOptions create_opts = { {'M', 'Q', 'C', 'O'}, 0, MQTTVERSION_5 };
 
    rc = MQTTClient_createWithOptions(&client, ADDRESS, CLIENTID, MQTTCLIENT_PERSISTENCE_DEFAULT, NULL, &create_opts);
    if (rc != MQTTCLIENT_SUCCESS) {
        printf("Failed to create mqtt client, return code %d\n", rc);
        return -1;
    }
    // 设置MQTT消息接受回调函数
    MQTTClient_setCallbacks(client, NULL, NULL, on_message, NULL);
    MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer5;
    conn_opts.username = USERNAME;
    conn_opts.password = PASSWORD;
    MQTTProperties props = MQTTProperties_initializer;
    MQTTProperties willProps = MQTTProperties_initializer;
 
    
    ret = MQTTClient_connect5(client, &conn_opts, &props, &willProps);
    if (ret.reasonCode == MQTTREASONCODE_SUCCESS) {
        printf("Connected to MQTT Broker!\n");
    } else {
        printf("failed to connect to MQTT Broker, return code %d\n", (int8_t)ret.reasonCode);
        MQTTResponse_free(ret);
        return -1;
    }
    MQTTResponse_free(ret);
 
    char msg[500];
    //向云端发送信息需按下面格式，数据类型与云端产品服务参数相对应，即下面的%d可能要修改，参数‘12’和‘76’改为相应的变量名
    while(1){
    sprintf_s(msg, 499, "{ \
                \"services\": [  \
                    {  \
                        \"service_id\": \"environment\",  \
                        \"properties\": {  \
                            \"speed\": %d,  \
                            \"yaw\": %d,  \
                            \"roll\": %d,  \
                            \"pitch\": %d  \
                        }  \
                    }  \
                ]  \
            }", speed_pwm,yaw,roll,pitch);
    
    // 修改$oc/devices/***/sys/properties/report   中 ***为华为云中设备id
    //这里默认是发送5次，需在主函数里面写循环上传
    for (int i = 0; i < 5; i++) {
        publish(client, "$oc/devices/6852ab2732771f177b435d67_2659220572/sys/properties/report", 
            msg);
        //(void)osDelay(1000);
        osal_msleep(1500);
    }
    }
    MQTTResponse_free(ret);    
 
    return 0;
}

void publish(MQTTClient client, char *topic, char *payload) 
{
    MQTTClient_message message = MQTTClient_message_initializer;
    message.payload = payload;
    message.payloadlen = strlen(payload);
    message.qos = QOS;
    message.retained = 0;
    MQTTClient_deliveryToken token;
    MQTTClient_publishMessage5(client, topic, &message, &token);
    MQTTClient_waitForCompletion(client, token, TIMEOUT);
    printf("Send `%s` to topic `%s` \n", payload, topic);
}

td_s32 example_sta_function(td_void)
{
    td_char ifname[WIFI_IFNAME_MAX_SIZE + 1] = "wlan0"; /* 创建的STA接口名 */
    wifi_sta_config_stru expected_bss = {0}; /* 连接请求信息 */
    struct netif *netif_p = TD_NULL;
    td_u32 wait_count = 0;

    /* 创建STA接口 */
    if (wifi_sta_enable() != 0) {
        return -1;
    }
    PRINT("%s::STA enable succ.\r\n", WIFI_STA_SAMPLE_LOG);

    do {
        (void)osDelay(10); /* 1: 等待10ms后判断状态 */
        if (g_wifi_state == WIFI_STA_SAMPLE_INIT) {
            PRINT("%s::Scan start!\r\n", WIFI_STA_SAMPLE_LOG);
            g_wifi_state = WIFI_STA_SAMPLE_SCANING;
            /* 启动STA扫描 */
            if (wifi_sta_scan() != 0) {
                g_wifi_state = WIFI_STA_SAMPLE_INIT;
                continue;
            }
        } else if (g_wifi_state == WIFI_STA_SAMPLE_SCAN_DONE) {
            /* 获取待连接的网络 */
            if (example_get_match_network(&expected_bss) != 0) {
                PRINT("%s::Do not find AP, try again !\r\n", WIFI_STA_SAMPLE_LOG);
                g_wifi_state = WIFI_STA_SAMPLE_INIT;
                continue;
            }
            g_wifi_state = WIFI_STA_SAMPLE_FOUND_TARGET;
        } else if (g_wifi_state == WIFI_STA_SAMPLE_FOUND_TARGET) {
            PRINT("%s::Connect start.\r\n", WIFI_STA_SAMPLE_LOG);
            g_wifi_state = WIFI_STA_SAMPLE_CONNECTING;
            /* 启动连接 */
            if (wifi_sta_connect(&expected_bss) != 0) {
                g_wifi_state = WIFI_STA_SAMPLE_INIT;
                continue;
            }
        } else if (g_wifi_state == WIFI_STA_SAMPLE_CONNECT_DONE) {
            PRINT("%s::DHCP start.\r\n", WIFI_STA_SAMPLE_LOG);
            g_wifi_state = WIFI_STA_SAMPLE_GET_IP;
            netif_p = netifapi_netif_find(ifname);
            if (netif_p == TD_NULL || netifapi_dhcp_start(netif_p) != 0) {
                PRINT("%s::find netif or start DHCP fail, try again !\r\n", WIFI_STA_SAMPLE_LOG);
                g_wifi_state = WIFI_STA_SAMPLE_INIT;
                continue;
            }
        } else if (g_wifi_state == WIFI_STA_SAMPLE_GET_IP) {
            if (example_check_dhcp_status(netif_p, &wait_count) == 0) {
                mqtt_init();
                break;
            }
            wait_count++;
        }


       

    } while (1);

    return 0;
}


int sta_sample_init(void *param)
{
    param = param;

    /* 注册事件回调 */
    if (wifi_register_event_cb(&wifi_event_cb) != 0) {
        PRINT("%s::wifi_event_cb register fail.\r\n", WIFI_STA_SAMPLE_LOG);
        return -1;
    }
    PRINT("%s::wifi_event_cb register succ.\r\n", WIFI_STA_SAMPLE_LOG);

    /* 等待wifi初始化完成 */
    while (wifi_is_wifi_inited() == 0) {
        (void)osDelay(10); /* 1: 等待100ms后判断状态 */
    }
    PRINT("%s::wifi init succ.\r\n", WIFI_STA_SAMPLE_LOG);

    if (example_sta_function() != 0) {
        PRINT("%s::example_sta_function fail.\r\n", WIFI_STA_SAMPLE_LOG);
        return -1;
    }
    return 0;
}




static void *ws2812b_task(const char *arg)
{
    UNUSED(arg);
    uint16_t offset = 0;
    uint8_t channelId = 5;

    // 指定管脚 若修改则需查询（GPIO复用管脚）修改复用模式和PWM通道

    uapi_pin_set_mode(5, 1);//5脚PWM功能
    uapi_pwm_deinit();
    uapi_pwm_init();

    uapi_pwm_set_group(0, &channelId, 1);

    // 单色
    //ws2812b_send_color(0xffffff); // 白色
    //osal_msleep(DELAY_1000MS);
    //ws2812b_send_color(0xff0000); // 红色
    //osal_msleep(DELAY_1000MS);
    //ws2812b_send_color(0x00ff00); // 绿色
    //osal_msleep(DELAY_1000MS);
    //ws2812b_send_color(0x0000ff); // 蓝色
    //osal_msleep(DELAY_1000MS);
    //ws2812b_send_color_8(led_colors); // 全部关闭
    osal_printk("Color RGB start.\r\n");
    // while (1) {
    //     generate_rainbow_colors(led_colors, offset); // 生成带有当前偏移的彩虹色
    //     ws2812b_send_color_8(led_colors);            // 发送颜色到LED
    

    //     if (offset >= MAX_LED_OFFSET) { // 增加偏移，实现滚动效果
    //         offset = 0;
    //     }
    //     offset += OFFSET_INCREMENT;
    //     osal_msleep(40); // 15:延时30ms;
        
    // }
 for(int j=0;j<1;j++){
        generate_rainbow_colors(led_colors, offset); // 生成带有当前偏移的彩虹色
        ws2812b_send_color_8(led_colors);            // 发送颜色到LED
    

        if (offset >= MAX_LED_OFFSET) { // 增加偏移，实现滚动效果
            offset = 0;
        }
        offset += OFFSET_INCREMENT;
        osal_msleep(40); // 15:延时30ms;
        
    }

    //uapi_pwm_close(5);
    //uapi_tcxo_delay_ms(DELAY_1000MS);
    //uapi_pwm_deinit();
    return NULL;
}




void example_task_msg(void)
{
    uint32_t ret;
    osal_task *taskid1, *taskid2;
    ret = osal_msg_queue_create("name", MSG_QUEUE_SIZE, &g_msg_queue, 0, MSG_MAX_LEN);
    if (ret != OSAL_SUCCESS) {
        printf("create queue failure!,error:%x\n", ret);
    }
    printf("create the queue success! queue_id = %d\n", g_msg_queue);


    // 创建任务1
    taskid1 = osal_kthread_create((osal_kthread_handler)uart_task, 0, "UartTask", UART_TASK_STACK_SIZE);
    ret = osal_kthread_set_priority(taskid1, UART_TASK_PRIO);
    if (ret != OSAL_SUCCESS) {
        printf("create task1 failed .\n");
    }

    // 创建任务2
    taskid2 = osal_kthread_create((osal_kthread_handler)i2c_master_task, 0, "I2cMasterTask", I2C_TASK_STACK_SIZE);
    ret = osal_kthread_set_priority(taskid2, I2C_TASK_PRIO);
    if (ret != OSAL_SUCCESS) {
        printf("create task2 failed .\n");
    }

    //创建任务3
    osThreadAttr_t attr;
    attr.name       = "sta_sample_task";
    attr.attr_bits  = 0U;
    attr.cb_mem     = NULL;
    attr.cb_size    = 0U;
    attr.stack_mem  = NULL;
    attr.stack_size = WIFI_TASK_STACK_SIZE;
    attr.priority   = WIFI_TASK_PRIO;
    if (osThreadNew((osThreadFunc_t)sta_sample_init, NULL, &attr) == NULL) {
        PRINT("%s::Create sta_sample_task fail.\r\n", WIFI_STA_SAMPLE_LOG);
    }
    PRINT("%s::Create sta_sample_task succ.\r\n", WIFI_STA_SAMPLE_LOG);

    //创建任务4
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)ws2812b_task, 0, "Ws2812btTask", WS2812B_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, BREATHING_LIGHT_TASK_PRIO);
    }
    osal_kthread_unlock();
   
 
}



static void example_task_entry_message(void)
{
    uint32_t ret;
    osal_task *taskid;
    osal_kthread_lock();
    taskid = osal_kthread_create((osal_kthread_handler)example_task_msg, NULL, "message", MSESSAGE_TASK_STACK_SIZE);
    ret = osal_kthread_set_priority(taskid, MSESSAGE_TASK_PRIO);
    if (ret != OSAL_SUCCESS) {
        printf("create taskall failed .\n");
    }
    osal_kthread_unlock();
}

/* Run the muxTask_entry. */
app_run(example_task_entry_message);





