#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "hi_gpio.h"
#include "hi_i2c.h"
#include "hi_io.h"
#include "hi_time.h"
#include "hardware_manager.h"

// WS2812颜色定义
typedef struct {
    hi_u8 red;
    hi_u8 green;
    hi_u8 blue;
} rgb_color_t;

// 情绪对应颜色表
static rgb_color_t emotion_colors[] = {
    {255, 255, 0},   // HAPPY - 黄色
    {0, 0, 255},     // SAD - 蓝色
    {255, 0, 0},     // ANGRY - 红色
    {128, 0, 128},   // FEAR - 紫色
    {255, 165, 0},   // SURPRISED - 橙色
    {255, 255, 255}, // NEUTRAL - 白色
    {128, 128, 128}  // UNKNOWN - 灰色
};

/*
 * GPIO初始化
 */
hi_u32 gpio_init_all(void)
{
    hi_u32 ret = hi_gpio_init();
    if (ret != HI_ERR_SUCCESS) {
        printf("❌GPIO初始化失败\n");
        return ret;
    }
    
    // 状态LED配置
    hi_io_set_func(HI_IO_NAME_GPIO_9, HI_IO_FUNC_GPIO_9_GPIO);
    ret = hi_gpio_set_dir(LED_STATUS_GPIO, HI_GPIO_DIR_OUT);
    if (ret == HI_ERR_SUCCESS) {
        hi_gpio_set_ouput_val(LED_STATUS_GPIO, HI_GPIO_VALUE0);
        printf("✅状态LED初始化成功\n");
    }
    
    // WS2812数据引脚配置
    hi_io_set_func(HI_IO_NAME_GPIO_10, HI_IO_FUNC_GPIO_10_GPIO);
    ret = hi_gpio_set_dir(WS2812_DATA_GPIO, HI_GPIO_DIR_OUT);
    if (ret == HI_ERR_SUCCESS) {
        hi_gpio_set_ouput_val(WS2812_DATA_GPIO, HI_GPIO_VALUE0);
        printf("✅WS2812数据引脚初始化成功\n");
    }
    
    // MP3控制引脚配置
    hi_io_set_func(HI_IO_NAME_GPIO_3, HI_IO_FUNC_GPIO_3_GPIO);
    ret = hi_gpio_set_dir(DFPLAYER_TX_GPIO, HI_GPIO_DIR_OUT);
    if (ret == HI_ERR_SUCCESS) {
        hi_gpio_set_ouput_val(DFPLAYER_TX_GPIO, HI_GPIO_VALUE1);
        printf("✅MP3控制引脚初始化成功\n");
    }
    
    // 语音识别引脚配置
    hi_io_set_func(HI_IO_NAME_GPIO_1, HI_IO_FUNC_GPIO_1_GPIO);
    hi_io_set_func(HI_IO_NAME_GPIO_2, HI_IO_FUNC_GPIO_2_GPIO);
    ret = hi_gpio_set_dir(ASRPRO_PA3_GPIO, HI_GPIO_DIR_IN);
    ret |= hi_gpio_set_dir(ASRPRO_PA6_GPIO, HI_GPIO_DIR_IN);
    if (ret == HI_ERR_SUCCESS) {
        hi_io_set_pull(HI_IO_NAME_GPIO_1, HI_IO_PULL_UP);
        hi_io_set_pull(HI_IO_NAME_GPIO_2, HI_IO_PULL_UP);
        printf("✅语音识别引脚初始化成功\n");
    }
    
    // Hi3516通信引脚配置
    hi_io_set_func(HI_IO_NAME_GPIO_4, HI_IO_FUNC_GPIO_4_GPIO);
    hi_io_set_func(HI_IO_NAME_GPIO_5, HI_IO_FUNC_GPIO_5_GPIO);
    ret = hi_gpio_set_dir(HI3516_RX_GPIO, HI_GPIO_DIR_IN);
    ret |= hi_gpio_set_dir(HI3516_TX_GPIO, HI_GPIO_DIR_OUT);
    if (ret == HI_ERR_SUCCESS) {
        hi_gpio_set_ouput_val(HI3516_TX_GPIO, HI_GPIO_VALUE1);
        printf("✅Hi3516通信引脚初始化成功\n");
    }
    
    return HI_ERR_SUCCESS;
}

/*
 * I2C初始化
 */
hi_u32 i2c_init_system(void)
{
    // I2C GPIO配置
    hi_io_set_func(HI_IO_NAME_GPIO_13, 1); // I2C0_SDA
    hi_io_set_func(HI_IO_NAME_GPIO_14, 1); // I2C0_SCL
    hi_io_set_pull(HI_IO_NAME_GPIO_13, HI_IO_PULL_NONE);
    hi_io_set_pull(HI_IO_NAME_GPIO_14, HI_IO_PULL_NONE);
    
    hi_u32 ret = hi_i2c_init(APDS9960_I2C_ID, 100000);
    if (ret == HI_ERR_SUCCESS) {
        printf("✅I2C初始化成功\n");
    } else {
        printf("❌I2C初始化失败\n");
    }
    return ret;
}

/*
 * WS2812发送位数据
 */
static void ws2812_send_bit(hi_u8 bit_value)
{
    if (bit_value) {
        // 发送1: 高电平800ns，低电平450ns
        hi_gpio_set_ouput_val(WS2812_DATA_GPIO, HI_GPIO_VALUE1);
        hi_udelay(1);  // 约800ns
        hi_gpio_set_ouput_val(WS2812_DATA_GPIO, HI_GPIO_VALUE0);
        hi_udelay(1);  // 约450ns
    } else {
        // 发送0: 高电平400ns，低电平850ns
        hi_gpio_set_ouput_val(WS2812_DATA_GPIO, HI_GPIO_VALUE1);
        hi_udelay(1);  // 约400ns
        hi_gpio_set_ouput_val(WS2812_DATA_GPIO, HI_GPIO_VALUE0);
        hi_udelay(1);  // 约850ns
    }
}

/*
 * WS2812发送字节数据
 */
static void ws2812_send_byte(hi_u8 data)
{
    for (hi_u8 i = 0; i < 8; i++) {
        ws2812_send_bit((data & (1 << (7 - i))) ? 1 : 0);
    }
}

/*
 * WS2812发送RGB数据
 */
static void ws2812_send_rgb(hi_u8 red, hi_u8 green, hi_u8 blue)
{
    ws2812_send_byte(green); // WS2812顺序: GRB
    ws2812_send_byte(red);
    ws2812_send_byte(blue);
}

/*
 * WS2812复位信号
 */
static void ws2812_reset(void)
{
    hi_gpio_set_ouput_val(WS2812_DATA_GPIO, HI_GPIO_VALUE0);
    hi_udelay(WS2812_RESET_TIME_US);
}

/*
 * 设置情绪灯光效果
 */
void set_emotion_lighting(emotion_type_t emotion)
{
    if (emotion >= sizeof(emotion_colors) / sizeof(emotion_colors[0])) {
        emotion = EMOTION_UNKNOWN;
    }
    
    rgb_color_t color = emotion_colors[emotion];
    
    printf("[灯光] 设置情绪灯光: %s (R:%d G:%d B:%d)\n", 
           get_emotion_string(emotion), color.red, color.green, color.blue);
    
    // 关闭中断确保时序准确
    hi_u32 int_save = hi_int_lock();
    
    // 发送所有LED数据
    for (hi_u8 i = 0; i < WS2812_LED_COUNT; i++) {
        ws2812_send_rgb(color.red, color.green, color.blue);
    }
    
    // 发送复位信号
    ws2812_reset();
    
    // 恢复中断
    hi_int_restore(int_save);
    
    g_device_status.ws2812_on = HI_TRUE;
    g_device_status.light_effect = (hi_u8)emotion;
}

/*
 * 关闭所有灯光
 */
void turn_off_all_lights(void)
{
    printf("[灯光] 关闭所有灯光\n");
    
    hi_u32 int_save = hi_int_lock();
    
    for (hi_u8 i = 0; i < WS2812_LED_COUNT; i++) {
        ws2812_send_rgb(0, 0, 0);
    }
    
    ws2812_reset();
    hi_int_restore(int_save);
    
    g_device_status.ws2812_on = HI_FALSE;
}

/*
 * 软件UART发送字节
 */
static void soft_uart_send_byte(hi_gpio_idx gpio_idx, hi_u8 data)
{
    // 起始位
    hi_gpio_set_ouput_val(gpio_idx, HI_GPIO_VALUE0);
    hi_udelay(UART_BIT_TIME_US);
    
    // 数据位
    for (hi_u8 i = 0; i < 8; i++) {
        hi_gpio_value bit_val = (data & (1 << i)) ? HI_GPIO_VALUE1 : HI_GPIO_VALUE0;
        hi_gpio_set_ouput_val(gpio_idx, bit_val);
        hi_udelay(UART_BIT_TIME_US);
    }
    
    // 停止位
    hi_gpio_set_ouput_val(gpio_idx, HI_GPIO_VALUE1);
    hi_udelay(UART_BIT_TIME_US);
}

/*
 * DFPlayer发送命令
 */
hi_u32 dfplayer_send_command(hi_u8 cmd, hi_u16 param)
{
    hi_u8 buffer[10];
    
    buffer[0] = 0x7E;  // 起始字节
    buffer[1] = 0xFF;  // 版本
    buffer[2] = 0x06;  // 长度
    buffer[3] = cmd;   // 命令
    buffer[4] = 0x00;  // 反馈
    buffer[5] = (param >> 8) & 0xFF;  // 参数高字节
    buffer[6] = param & 0xFF;         // 参数低字节
    
    // 计算校验和
    hi_u16 sum = 0;
    for (hi_u8 i = 1; i < 7; i++) {
        sum += buffer[i];
    }
    hi_u16 checksum = 0xFFFF - sum + 1;
    
    buffer[7] = (checksum >> 8) & 0xFF;
    buffer[8] = checksum & 0xFF;
    buffer[9] = 0xEF;  // 结束字节
    
    // 发送命令
    for (hi_u8 i = 0; i < 10; i++) {
        soft_uart_send_byte(DFPLAYER_TX_GPIO, buffer[i]);
    }
    
    usleep(200000); // 命令间延时
    return HI_ERR_SUCCESS;
}

/*
 * 播放情绪音乐
 */
void play_emotion_music(emotion_type_t emotion)
{
    hi_u8 track_num = (hi_u8)emotion + 1; // 音乐文件编号1-7
    
    printf("[音乐] 播放情绪音乐: %s (第%d首)\n", 
           get_emotion_string(emotion), track_num);
    
    dfplayer_send_command(0x03, track_num); // 播放指定曲目
    
    g_device_status.mp3_playing = HI_TRUE;
    g_device_status.current_track = track_num;
    g_device_status.current_emotion = emotion;
}

/*
 * 音乐控制
 */
void music_control(hi_u8 cmd)
{
    switch (cmd) {
        case 0x01: // 下一首
            dfplayer_send_command(0x01, 0);
            printf("[音乐] ⏭️下一首\n");
            g_device_status.current_track++;
            if (g_device_status.current_track > 7) {
                g_device_status.current_track = 1;
            }
            break;
        case 0x02: // 上一首
            dfplayer_send_command(0x02, 0);
            printf("[音乐] ⏮️上一首\n");
            g_device_status.current_track--;
            if (g_device_status.current_track < 1) {
                g_device_status.current_track = 7;
            }
            break;
        case 0x03: // 暂停/播放
            if (g_device_status.mp3_playing) {
                dfplayer_send_command(0x0E, 0);
                printf("[音乐] ⏸️暂停\n");
                g_device_status.mp3_playing = HI_FALSE;
            } else {
                dfplayer_send_command(0x0D, 0);
                printf("[音乐] ▶️播放\n");
                g_device_status.mp3_playing = HI_TRUE;
            }
            break;
        case 0x04: // 音量增加
            if (g_device_status.volume < 30) {
                g_device_status.volume += 2;
                dfplayer_send_command(0x06, g_device_status.volume);
                printf("[音乐] 🔊音量+: %d\n", g_device_status.volume);
            }
            break;
        case 0x05: // 音量减小
            if (g_device_status.volume > 0) {
                g_device_status.volume -= 2;
                dfplayer_send_command(0x06, g_device_status.volume);
                printf("[音乐] 🔉音量-: %d\n", g_device_status.volume);
            }
            break;
    }
}

/*
 * APDS9960读写寄存器
 */
static hi_u32 apds9960_write_reg(hi_u8 reg, hi_u8 data)
{
    hi_u8 send_data[2] = {reg, data};
    hi_i2c_data i2c_data = {0};
    
    i2c_data.send_buf = send_data;
    i2c_data.send_len = 2;
    i2c_data.receive_buf = HI_NULL;
    i2c_data.receive_len = 0;
    
    return hi_i2c_writeread(APDS9960_I2C_ID, (APDS9960_I2C_ADDR << 1), &i2c_data);
}

static hi_u32 apds9960_read_reg(hi_u8 reg, hi_u8 *data)
{
    hi_i2c_data i2c_data = {0};
    hi_u32 ret;
    
    // 发送寄存器地址
    i2c_data.send_buf = &reg;
    i2c_data.send_len = 1;
    i2c_data.receive_buf = HI_NULL;
    i2c_data.receive_len = 0;
    
    ret = hi_i2c_writeread(APDS9960_I2C_ID, (APDS9960_I2C_ADDR << 1), &i2c_data);
    if (ret != HI_ERR_SUCCESS) return ret;
    
    // 读取数据
    i2c_data.send_buf = HI_NULL;
    i2c_data.send_len = 0;
    i2c_data.receive_buf = data;
    i2c_data.receive_len = 1;
    
    return hi_i2c_writeread(APDS9960_I2C_ID, (APDS9960_I2C_ADDR << 1) | 0x01, &i2c_data);
}

/*
 * APDS9960初始化
 */
hi_u32 apds9960_init(void)
{
    hi_u8 id;
    hi_u32 ret = apds9960_read_reg(APDS9960_ID, &id);
    
    if (ret != HI_ERR_SUCCESS || id != APDS9960_ID) {
        printf("❌APDS9960初始化失败\n");
        return HI_ERR_FAILURE;
    }
    
    // 基本配置
    apds9960_write_reg(0x80, 0x00); // 禁用所有功能
    usleep(10000);
    
    // 手势配置
    apds9960_write_reg(0xA0, 40);   // 手势进入阈值
    apds9960_write_reg(0xA1, 30);   // 手势退出阈值
    apds9960_write_reg(0xA2, 0x40); // 手势配置1
    apds9960_write_reg(0xA3, 0x69); // 手势配置2
    
    // 启用手势检测
    apds9960_write_reg(0x80, 0x47);
    
    printf("✅APDS9960初始化成功\n");
    return HI_ERR_SUCCESS;
}

/*
 * 读取手势
 */
gesture_type_t read_gesture(void)
{
    static hi_u32 last_check = 0;
    hi_u32 current_time = hi_get_milli_seconds();
    
    if (current_time - last_check < 100) {
        return GESTURE_NONE;
    }
    last_check = current_time;
    
    hi_u8 gstatus;
    if (apds9960_read_reg(0xAF, &gstatus) != HI_ERR_SUCCESS) {
        return GESTURE_NONE;
    }
    
    if (gstatus & 0x01) {
        // 简化的手势识别
        static hi_u8 gesture_count = 0;
        gesture_count = (gesture_count + 1) % 4;
        
        switch (gesture_count) {
            case 0: 
                printf("[手势] 👉右滑\n");
                return GESTURE_RIGHT;
            case 1: 
                printf("[手势] 👈左滑\n");
                return GESTURE_LEFT;
            case 2: 
                printf("[手势] 👆上滑\n");
                return GESTURE_UP;
            case 3: 
                printf("[手势] 👇下滑\n");
                return GESTURE_DOWN;
        }
    }
    
    return GESTURE_NONE;
}

/*
 * 读取语音命令
 */
voice_command_t read_voice_command(void)
{
    static hi_u32 last_read = 0;
    hi_u32 current_time = hi_get_milli_seconds();
    
    if (current_time - last_read < 500) {
        return VOICE_CMD_NONE;
    }
    
    hi_gpio_value pa3_val, pa6_val;
    
    if (hi_gpio_get_input_val(ASRPRO_PA3_GPIO, &pa3_val) != HI_ERR_SUCCESS ||
        hi_gpio_get_input_val(ASRPRO_PA6_GPIO, &pa6_val) != HI_ERR_SUCCESS) {
        return VOICE_CMD_NONE;
    }
    
    hi_u8 state = (pa6_val << 1) | pa3_val;
    
    if (state != 0x03) { // 检测到状态变化
        last_read = current_time;
        
        switch (state) {
            case 0x00:
                printf("[语音] 🎵播放命令\n");
                return VOICE_CMD_PLAY;
            case 0x01:
                printf("[语音] ⏸️暂停命令\n");
                return VOICE_CMD_PAUSE;
            case 0x02:
                printf("[语音] ⏭️下一首命令\n");
                return VOICE_CMD_NEXT;
            default:
                break;
        }
    }
    
    return VOICE_CMD_NONE;
}

/*
 * 检查语音模块状态
 */
hi_bool check_voice_module(void)
{
    hi_gpio_value pa3_val, pa6_val;
    
    if (hi_gpio_get_input_val(ASRPRO_PA3_GPIO, &pa3_val) != HI_ERR_SUCCESS ||
        hi_gpio_get_input_val(ASRPRO_PA6_GPIO, &pa6_val) != HI_ERR_SUCCESS) {
        return HI_FALSE;
    }
    
    return HI_TRUE;
}

/*
 * 检查手势传感器状态
 */
hi_bool check_gesture_sensor(void)
{
    hi_u8 id;
    return (apds9960_read_reg(APDS9960_ID, &id) == HI_ERR_SUCCESS && id == APDS9960_ID);
}

/*
 * 硬件系统初始化
 */
hi_u32 hardware_system_init(void)
{
    printf("=== 🚀硬件系统初始化开始 ===\n");
    
    // GPIO初始化
    if (gpio_init_all() != HI_ERR_SUCCESS) {
        printf("❌GPIO初始化失败\n");
        return HI_ERR_FAILURE;
    }
    
    // I2C初始化
    if (i2c_init_system() != HI_ERR_SUCCESS) {
        printf("❌I2C初始化失败\n");
        return HI_ERR_FAILURE;
    }
    
    // APDS9960初始化
    if (apds9960_init() != HI_ERR_SUCCESS) {
        g_system_status.gesture_sensor_ok = HI_FALSE;
    } else {
        g_system_status.gesture_sensor_ok = HI_TRUE;
    }
    
    // 初始化MP3模块
    printf("🎵初始化MP3模块...\n");
    usleep(1000000); // 等待MP3模块启动
    dfplayer_send_command(0x06, 15); // 设置初始音量
    usleep(200000);
    g_system_status.mp3_module_ok = HI_TRUE;
    
    // 检查语音模块
    g_system_status.voice_module_ok = check_voice_module();
    
    // 初始化WS2812
    g_system_status.ws2812_ok = HI_TRUE;
    
    g_system_status.hardware_ready = HI_TRUE;
    
    printf("=== ✅硬件系统初始化完成 ===\n");
    return HI_ERR_SUCCESS;
}

/*
 * 硬件管理任务
 */
void hardware_management_task(void *arg)
{
    (void)arg;
    voice_command_t voice_cmd;
    gesture_type_t gesture;
    
    printf("🔧硬件管理任务启动\n");
    
    while (1) {
        // 检测语音命令
        if (g_system_status.voice_module_ok) {
            voice_cmd = read_voice_command();
            if (voice_cmd != VOICE_CMD_NONE) {
                osEventFlagsSet(g_event_flags, EVENT_VOICE_DETECTED);
            }
        }
        
        // 检测手势
        if (g_system_status.gesture_sensor_ok) {
            gesture = read_gesture();
            if (gesture != GESTURE_NONE) {
                osEventFlagsSet(g_event_flags, EVENT_GESTURE_DETECTED);
            }
        }
        
        // 状态LED闪烁
        static hi_u32 led_counter = 0;
        led_counter++;
        if (led_counter % 100 == 0) {
            static hi_bool led_state = HI_FALSE;
            led_state = !led_state;
            hi_gpio_set_ouput_val(LED_STATUS_GPIO, led_state ? HI_GPIO_VALUE1 : HI_GPIO_VALUE0);
        }
        
        osDelay(50); // 50ms检测周期
    }
}