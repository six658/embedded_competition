#ifndef VOICE_MP3_CONTROL_H
#define VOICE_MP3_CONTROL_H

#include <hi_types_base.h>
#include <hi_gpio.h>

/* 硬件引脚定义 */
#define ASRPRO_PA3_GPIO         HI_GPIO_IDX_1
#define ASRPRO_PA6_GPIO         HI_GPIO_IDX_2
#define DFPLAYER_RX_GPIO        HI_GPIO_IDX_3
#define LED_GPIO                HI_GPIO_IDX_9

/* 软件UART配置 */
#define UART_BAUDRATE           9600
#define UART_BIT_TIME_US        (1000000 / UART_BAUDRATE)
#define UART_STOP_BITS          2

/* 语音识别配置 */
#define VOICE_DEBOUNCE_TIME     200
#define VOICE_PROCESS_INTERVAL  100

/* DFPlayer命令发送配置 */
#define DFPLAYER_CMD_DELAY_MS   200
#define DFPLAYER_INIT_DELAY_MS  3000

/* DFPlayer命令定义 */
#define DFPLAYER_CMD_NEXT       0x01
#define DFPLAYER_CMD_PREV       0x02
#define DFPLAYER_CMD_PLAY_TRACK 0x03
#define DFPLAYER_CMD_VOL_UP     0x04
#define DFPLAYER_CMD_VOL_DOWN   0x05
#define DFPLAYER_CMD_VOL_SET    0x06
#define DFPLAYER_CMD_PLAY       0x0D
#define DFPLAYER_CMD_PAUSE      0x0E
#define DFPLAYER_CMD_STOP       0x16
#define DFPLAYER_CMD_RESET      0x0C

/* 语音识别命令枚举 */
typedef enum {
    VOICE_CMD_NONE = 0xFF,
    VOICE_CMD_PREV = 0x00,
    VOICE_CMD_NEXT = 0x01,
    VOICE_CMD_PLAY = 0x02,
    VOICE_CMD_PAUSE = 0x03,
} voice_command_t;

/* 云端命令枚举 */
typedef enum {
    CLOUD_CMD_NONE = 0,
    CLOUD_CMD_PLAY,
    CLOUD_CMD_PAUSE,
    CLOUD_CMD_STOP,
    CLOUD_CMD_NEXT,
    CLOUD_CMD_PREV,
    CLOUD_CMD_VOLUME_UP,
    CLOUD_CMD_VOLUME_DOWN,
} cloud_command_t;

/* LED状态枚举 */
typedef enum {
    LED_STATE_OFF = 0,
    LED_STATE_ON,
    LED_STATE_BLINK_FAST,
    LED_STATE_BLINK_SLOW,
} led_state_t;

/* MP3播放器状态结构体 */
typedef struct {
    hi_bool is_playing;
    hi_bool is_paused;
    hi_u8 current_track;
    hi_u8 total_tracks;
    hi_s8 volume;
} mp3_player_status_t;

/* 系统状态结构体 */
typedef struct {
    hi_bool system_ready;
    hi_bool voice_enabled;
    hi_bool mp3_enabled;
    hi_bool uart_busy;
} system_status_t;

/* 主要函数声明 */
hi_u32 voice_mp3_init(void);
void voice_mp3_process(void);
void voice_mp3_cloud_command(cloud_command_t cmd);
mp3_player_status_t* voice_mp3_get_status(void);

/* 硬件控制函数 */
hi_u32 hardware_gpio_init(void);
hi_u32 voice_interrupt_init(void);
void voice_interrupt_deinit(void);

/* MP3控制函数 */
void mp3_play_track(hi_u8 track_num);
void mp3_pause_resume(void);
void mp3_next_track(void);
void mp3_prev_track(void);
void mp3_volume_up(void);
void mp3_volume_down(void);
void mp3_stop(void);

/* LED控制函数 */
void led_set_state(led_state_t state);
void led_update(void);

/* 语音处理函数 */
voice_command_t voice_decode_state(hi_u8 gpio_state);
void voice_handle_command(voice_command_t cmd);

/* 串口相关函数 */
void uart_mutex_lock(void);
void uart_mutex_unlock(void);
hi_u32 dfplayer_send_command_safe(hi_u8 cmd, hi_u16 param);

#endif /* VOICE_MP3_CONTROL_H */