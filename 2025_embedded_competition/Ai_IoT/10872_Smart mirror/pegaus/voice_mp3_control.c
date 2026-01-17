#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <hi_gpio.h>
#include <hi_io.h>
#include <hi_time.h>
#include <hi_isr.h>
#include <hi_mux.h>
#include "voice_mp3_control.h"
#include "cmsis_os2.h"

/* 全局变量定义 */
static mp3_player_status_t g_mp3_status = {0};
static system_status_t g_system_status = {0};
static volatile led_state_t g_led_state = LED_STATE_OFF;

/* 语音中断状态 */
static volatile hi_bool g_voice_interrupt_pending = HI_FALSE;
static volatile hi_u32 g_last_interrupt_time = 0;

/* 云端命令缓存 */
static volatile cloud_command_t g_cloud_command = CLOUD_CMD_NONE;

/* 串口互斥锁 */
static hi_u32 g_uart_mutex_id = 0;

/*
 * 串口互斥锁操作
 */
void uart_mutex_lock(void)
{
    if (g_uart_mutex_id != 0) {
        hi_mux_pend(g_uart_mutex_id, HI_SYS_WAIT_FOREVER);
    }
}

void uart_mutex_unlock(void)
{
    if (g_uart_mutex_id != 0) {
        hi_mux_post(g_uart_mutex_id);
    }
}

/*
 * 语音GPIO中断服务程序
 */
void voice_gpio_interrupt_handler(char *arg)
{
    (void)arg;
    
    hi_u32 current_time = hi_get_milli_seconds();
    
    // 防抖检查
    if (current_time - g_last_interrupt_time < VOICE_DEBOUNCE_TIME) {
        return;
    }
    
    g_last_interrupt_time = current_time;
    g_voice_interrupt_pending = HI_TRUE;
}

/*
 * 语音状态解码
 */
voice_command_t voice_decode_state(hi_u8 gpio_state)
{
    switch (gpio_state) {
        case 0x00: return VOICE_CMD_PREV;
        case 0x01: return VOICE_CMD_NEXT;
        case 0x02: return VOICE_CMD_PLAY;
        case 0x03: return VOICE_CMD_PAUSE;
        default:   return VOICE_CMD_NONE;
    }
}

/*
 * 读取语音GPIO状态
 */
static voice_command_t read_voice_command(void)
{
    hi_gpio_value pa3_val = HI_GPIO_VALUE1;
    hi_gpio_value pa6_val = HI_GPIO_VALUE1;
    
    if (hi_gpio_get_input_val(ASRPRO_PA3_GPIO, &pa3_val) != HI_ERR_SUCCESS ||
        hi_gpio_get_input_val(ASRPRO_PA6_GPIO, &pa6_val) != HI_ERR_SUCCESS) {
        return VOICE_CMD_NONE;
    }
    
    hi_u8 state = (pa6_val << 1) | pa3_val;
    return voice_decode_state(state);
}

/*
 * 软件UART发送字节
 */
static void soft_uart_send_byte_fixed(hi_gpio_idx gpio_idx, hi_u8 data)
{
    hi_u32 int_save;
    
    // 关中断保证时序准确性
    int_save = hi_int_lock();
    
    // 确保起始状态为高电平
    hi_gpio_set_ouput_val(gpio_idx, HI_GPIO_VALUE1);
    hi_udelay(UART_BIT_TIME_US);
    
    // 起始位 - 低电平
    hi_gpio_set_ouput_val(gpio_idx, HI_GPIO_VALUE0);
    hi_udelay(UART_BIT_TIME_US);
    
    // 数据位 - LSB先发送
    for (hi_u8 i = 0; i < 8; i++) {
        hi_gpio_value bit_val = (data & (1 << i)) ? HI_GPIO_VALUE1 : HI_GPIO_VALUE0;
        hi_gpio_set_ouput_val(gpio_idx, bit_val);
        hi_udelay(UART_BIT_TIME_US);
    }
    
    // 停止位 - 高电平
    hi_gpio_set_ouput_val(gpio_idx, HI_GPIO_VALUE1);
    hi_udelay(UART_BIT_TIME_US * UART_STOP_BITS);
    
    // 恢复中断
    hi_int_restore(int_save);
}

/*
 * DFPlayer命令发送
 */
static hi_u32 dfplayer_send_command_internal(hi_u8 cmd, hi_u16 param)
{
    if (!g_system_status.mp3_enabled) {
        return HI_ERR_FAILURE;
    }
    
    hi_u8 buffer[10];
    
    // 构建标准DFPlayer命令包
    buffer[0] = 0x7E;    // 起始字节
    buffer[1] = 0xFF;    // 版本
    buffer[2] = 0x06;    // 命令长度
    buffer[3] = cmd;     // 命令
    buffer[4] = 0x00;    // 反馈标志
    buffer[5] = (param >> 8) & 0xFF;  // 参数高字节
    buffer[6] = param & 0xFF;         // 参数低字节
    
    // 计算校验和
    hi_u16 sum = 0;
    for (hi_u8 i = 1; i < 7; i++) {
        sum += buffer[i];
    }
    hi_u16 checksum = 0xFFFF - sum + 1;
    
    buffer[7] = (checksum >> 8) & 0xFF;  // 校验和高字节
    buffer[8] = checksum & 0xFF;         // 校验和低字节
    buffer[9] = 0xEF;                    // 结束字节
    
    // 确保GPIO处于正确状态
    hi_gpio_set_ouput_val(DFPLAYER_RX_GPIO, HI_GPIO_VALUE1);
    hi_udelay(1000);  // 1ms预备时间
    
    // 逐字节发送
    for (hi_u8 i = 0; i < 10; i++) {
        soft_uart_send_byte_fixed(DFPLAYER_RX_GPIO, buffer[i]);
        hi_udelay(100);  // 字节间延时
    }
    
    // 命令结束后保持高电平
    hi_gpio_set_ouput_val(DFPLAYER_RX_GPIO, HI_GPIO_VALUE1);
    
    return HI_ERR_SUCCESS;
}

/*
 * 安全的DFPlayer命令发送接口
 */
hi_u32 dfplayer_send_command_safe(hi_u8 cmd, hi_u16 param)
{
    hi_u32 ret;
    
    // 使用互斥锁防止并发访问
    uart_mutex_lock();
    g_system_status.uart_busy = HI_TRUE;
    
    ret = dfplayer_send_command_internal(cmd, param);
    
    // 命令间延时
    hi_sleep(DFPLAYER_CMD_DELAY_MS);
    
    g_system_status.uart_busy = HI_FALSE;
    uart_mutex_unlock();
    
    if (ret == HI_ERR_SUCCESS) {
        led_set_state(LED_STATE_BLINK_FAST);
    }
    
    return ret;
}

/*
 * MP3播放控制函数
 */
void mp3_play_track(hi_u8 track_num)
{
    if (track_num > 0 && track_num <= g_mp3_status.total_tracks) {
        if (dfplayer_send_command_safe(DFPLAYER_CMD_PLAY_TRACK, track_num) == HI_ERR_SUCCESS) {
            g_mp3_status.current_track = track_num;
            g_mp3_status.is_playing = HI_TRUE;
            g_mp3_status.is_paused = HI_FALSE;
        }
    }
}

void mp3_pause_resume(void)
{
    if (g_mp3_status.is_playing && !g_mp3_status.is_paused) {
        if (dfplayer_send_command_safe(DFPLAYER_CMD_PAUSE, 0) == HI_ERR_SUCCESS) {
            g_mp3_status.is_paused = HI_TRUE;
        }
    } else {
        if (dfplayer_send_command_safe(DFPLAYER_CMD_PLAY, 0) == HI_ERR_SUCCESS) {
            g_mp3_status.is_paused = HI_FALSE;
            if (!g_mp3_status.is_playing) {
                g_mp3_status.is_playing = HI_TRUE;
            }
        }
    }
}

void mp3_next_track(void)
{
    hi_u8 next_track = g_mp3_status.current_track + 1;
    if (next_track > g_mp3_status.total_tracks) {
        next_track = 1;
    }
    mp3_play_track(next_track);
}

void mp3_prev_track(void)
{
    hi_u8 prev_track = g_mp3_status.current_track - 1;
    if (prev_track < 1) {
        prev_track = g_mp3_status.total_tracks;
    }
    mp3_play_track(prev_track);
}

void mp3_volume_up(void)
{
    if (g_mp3_status.volume < 30) {
        g_mp3_status.volume += 2;
        dfplayer_send_command_safe(DFPLAYER_CMD_VOL_SET, g_mp3_status.volume);
    }
}

void mp3_volume_down(void)
{
    if (g_mp3_status.volume > 0) {
        g_mp3_status.volume -= 2;
        if (g_mp3_status.volume < 0) g_mp3_status.volume = 0;
        dfplayer_send_command_safe(DFPLAYER_CMD_VOL_SET, g_mp3_status.volume);
    }
}

void mp3_stop(void)
{
    if (dfplayer_send_command_safe(DFPLAYER_CMD_STOP, 0) == HI_ERR_SUCCESS) {
        g_mp3_status.is_playing = HI_FALSE;
        g_mp3_status.is_paused = HI_FALSE;
    }
}

/*
 * LED控制函数
 */
void led_set_state(led_state_t state)
{
    g_led_state = state;
}

void led_update(void)
{
    static hi_u32 blink_counter = 0;
    static hi_bool led_on = HI_FALSE;
    
    blink_counter++;
    
    switch (g_led_state) {
        case LED_STATE_OFF:
            hi_gpio_set_ouput_val(LED_GPIO, HI_GPIO_VALUE0);
            break;
            
        case LED_STATE_ON:
            hi_gpio_set_ouput_val(LED_GPIO, HI_GPIO_VALUE1);
            break;
            
        case LED_STATE_BLINK_FAST:
            if (blink_counter % 5 == 0) {
                led_on = !led_on;
                hi_gpio_set_ouput_val(LED_GPIO, led_on ? HI_GPIO_VALUE1 : HI_GPIO_VALUE0);
            }
            if (blink_counter > 50) {
                g_led_state = LED_STATE_ON;
                blink_counter = 0;
            }
            break;
            
        case LED_STATE_BLINK_SLOW:
            if (blink_counter % 30 == 0) {
                led_on = !led_on;
                hi_gpio_set_ouput_val(LED_GPIO, led_on ? HI_GPIO_VALUE1 : HI_GPIO_VALUE0);
            }
            break;
    }
}

/*
 * 语音命令处理函数
 */
void voice_handle_command(voice_command_t cmd)
{
    if (g_system_status.uart_busy) {
        return;
    }
    
    switch (cmd) {
        case VOICE_CMD_PLAY:
            mp3_pause_resume();
            break;
        case VOICE_CMD_PAUSE:
            if (g_mp3_status.is_playing && !g_mp3_status.is_paused) {
                mp3_pause_resume();
            }
            break;
        case VOICE_CMD_NEXT:
            mp3_next_track();
            break;
        case VOICE_CMD_PREV:
            mp3_prev_track();
            break;
        default:
            break;
    }
}

/*
 * 云端命令处理函数
 */
static void handle_cloud_command(cloud_command_t cmd)
{
    if (g_system_status.uart_busy) {
        return;
    }
    
    switch (cmd) {
        case CLOUD_CMD_PLAY:
            mp3_pause_resume();
            break;
        case CLOUD_CMD_PAUSE:
            if (g_mp3_status.is_playing && !g_mp3_status.is_paused) {
                mp3_pause_resume();
            }
            break;
        case CLOUD_CMD_STOP:
            mp3_stop();
            break;
        case CLOUD_CMD_NEXT:
            mp3_next_track();
            break;
        case CLOUD_CMD_PREV:
            mp3_prev_track();
            break;
        case CLOUD_CMD_VOLUME_UP:
            mp3_volume_up();
            break;
        case CLOUD_CMD_VOLUME_DOWN:
            mp3_volume_down();
            break;
        default:
            break;
    }
}

/*
 * 硬件GPIO初始化
 */
hi_u32 hardware_gpio_init(void)
{
    hi_u32 ret;
    
    // GPIO初始化
    ret = hi_gpio_init();
    if (ret != HI_ERR_SUCCESS) {
        return ret;
    }
    
    // LED GPIO配置
    hi_io_set_func(HI_IO_NAME_GPIO_9, HI_IO_FUNC_GPIO_9_GPIO);
    ret = hi_gpio_set_dir(LED_GPIO, HI_GPIO_DIR_OUT);
    if (ret == HI_ERR_SUCCESS) {
        hi_gpio_set_ouput_val(LED_GPIO, HI_GPIO_VALUE0);
    }
    
    // DFPlayer RX GPIO配置
    hi_io_set_func(HI_IO_NAME_GPIO_3, HI_IO_FUNC_GPIO_3_GPIO);
    ret = hi_gpio_set_dir(DFPLAYER_RX_GPIO, HI_GPIO_DIR_OUT);
    if (ret == HI_ERR_SUCCESS) {
        hi_gpio_set_ouput_val(DFPLAYER_RX_GPIO, HI_GPIO_VALUE1);
        hi_io_set_driver_strength(HI_IO_NAME_GPIO_3, HI_IO_DRIVER_STRENGTH_2);
        hi_io_set_pull(HI_IO_NAME_GPIO_3, HI_IO_PULL_UP);
    }
    
    // ASRPro语音识别GPIO配置
    hi_io_set_func(HI_IO_NAME_GPIO_1, HI_IO_FUNC_GPIO_1_GPIO);
    hi_io_set_func(HI_IO_NAME_GPIO_2, HI_IO_FUNC_GPIO_2_GPIO);
    
    ret = hi_gpio_set_dir(ASRPRO_PA3_GPIO, HI_GPIO_DIR_IN);
    if (ret != HI_ERR_SUCCESS) return ret;
    
    ret = hi_gpio_set_dir(ASRPRO_PA6_GPIO, HI_GPIO_DIR_IN);
    if (ret != HI_ERR_SUCCESS) return ret;
    
    // 设置输入上拉电阻
    hi_io_set_pull(HI_IO_NAME_GPIO_1, HI_IO_PULL_UP);
    hi_io_set_pull(HI_IO_NAME_GPIO_2, HI_IO_PULL_UP);
    
    // 等待GPIO稳定
    usleep(200000);
    
    return HI_ERR_SUCCESS;
}

/*
 * 语音中断初始化
 */
hi_u32 voice_interrupt_init(void)
{
    hi_u32 ret;
    
    // 清空中断状态
    g_voice_interrupt_pending = HI_FALSE;
    g_last_interrupt_time = hi_get_milli_seconds();
    
    // 注册PA3 GPIO中断
    ret = hi_gpio_register_isr_function(ASRPRO_PA3_GPIO, 
                                       HI_INT_TYPE_EDGE, 
                                       HI_GPIO_EDGE_FALL_LEVEL_LOW | HI_GPIO_EDGE_RISE_LEVEL_HIGH,
                                       voice_gpio_interrupt_handler, 
                                       NULL);
    if (ret != HI_ERR_SUCCESS) {
        return ret;
    }
    
    // 注册PA6 GPIO中断
    ret = hi_gpio_register_isr_function(ASRPRO_PA6_GPIO, 
                                       HI_INT_TYPE_EDGE, 
                                       HI_GPIO_EDGE_FALL_LEVEL_LOW | HI_GPIO_EDGE_RISE_LEVEL_HIGH,
                                       voice_gpio_interrupt_handler, 
                                       NULL);
    if (ret != HI_ERR_SUCCESS) {
        hi_gpio_unregister_isr_function(ASRPRO_PA3_GPIO);
        return ret;
    }
    
    return HI_ERR_SUCCESS;
}

/*
 * 语音中断去初始化
 */
void voice_interrupt_deinit(void)
{
    hi_gpio_unregister_isr_function(ASRPRO_PA3_GPIO);
    hi_gpio_unregister_isr_function(ASRPRO_PA6_GPIO);
}

/*
 * DFPlayer初始化
 */
static hi_u32 dfplayer_initialize(void)
{
    // 创建串口互斥锁
    if (hi_mux_create(&g_uart_mutex_id) != HI_ERR_SUCCESS) {
        return HI_ERR_FAILURE;
    }
    
    // 确保DFPlayer完全启动
    hi_sleep(DFPLAYER_INIT_DELAY_MS);
    
    // 发送复位命令
    if (dfplayer_send_command_safe(DFPLAYER_CMD_RESET, 0) != HI_ERR_SUCCESS) {
        return HI_ERR_FAILURE;
    }
    hi_sleep(2000);  // 复位后等待时间
    
    // 设置初始音量
    if (dfplayer_send_command_safe(DFPLAYER_CMD_VOL_SET, g_mp3_status.volume) != HI_ERR_SUCCESS) {
        return HI_ERR_FAILURE;
    }
    hi_sleep(500);
    
    return HI_ERR_SUCCESS;
}

/*
 * 云端命令接口
 */
void voice_mp3_cloud_command(cloud_command_t cmd)
{
    g_cloud_command = cmd;
}

/*
 * 状态获取函数
 */
mp3_player_status_t* voice_mp3_get_status(void)
{
    return &g_mp3_status;
}

/*
 * 语音MP3模块初始化
 */
hi_u32 voice_mp3_init(void)
{
    // 清零状态结构体
    memset(&g_system_status, 0, sizeof(g_system_status));
    memset(&g_mp3_status, 0, sizeof(g_mp3_status));
    
    // 硬件初始化
    if (hardware_gpio_init() != HI_ERR_SUCCESS) {
        return HI_ERR_FAILURE;
    }
    
    // 初始化语音中断系统
    if (voice_interrupt_init() != HI_ERR_SUCCESS) {
        return HI_ERR_FAILURE;
    }
    g_system_status.voice_enabled = HI_TRUE;
    
    // 初始化MP3播放器状态
    g_mp3_status.is_playing = HI_FALSE;
    g_mp3_status.is_paused = HI_FALSE;
    g_mp3_status.current_track = 1;
    g_mp3_status.total_tracks = 5;
    g_mp3_status.volume = 15;
    
    // 设置LED初始状态
    g_led_state = LED_STATE_BLINK_SLOW;
    
    // 初始化DFPlayer
    if (dfplayer_initialize() != HI_ERR_SUCCESS) {
        voice_interrupt_deinit();
        return HI_ERR_FAILURE;
    }
    g_system_status.mp3_enabled = HI_TRUE;
    
    // 标记系统初始化完成
    g_system_status.system_ready = HI_TRUE;
    
    return HI_ERR_SUCCESS;
}

/*
 * 语音MP3主处理函数
 */
void voice_mp3_process(void)
{
    // 检查系统是否已初始化
    if (!g_system_status.system_ready) {
        return;
    }
    
    // 处理语音中断
    if (g_voice_interrupt_pending && !g_system_status.uart_busy) {
        g_voice_interrupt_pending = HI_FALSE;
        
        // 稍作延时确保GPIO状态稳定
        hi_udelay(1000);
        
        // 读取当前语音命令
        voice_command_t cmd = read_voice_command();
        if (cmd != VOICE_CMD_NONE) {
            voice_handle_command(cmd);
        }
    }
    
    // 处理云端命令
    if (g_cloud_command != CLOUD_CMD_NONE && !g_system_status.uart_busy) {
        cloud_command_t cmd = g_cloud_command;
        g_cloud_command = CLOUD_CMD_NONE;
        handle_cloud_command(cmd);
    }
    
    // 更新LED状态
    led_update();
}