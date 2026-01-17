#ifndef HARDWARE_MANAGER_H
#define HARDWARE_MANAGER_H

#include "system_config.h"

// 硬件初始化函数
hi_u32 hardware_system_init(void);
hi_u32 gpio_init_all(void);
hi_u32 i2c_init_system(void);
hi_u32 apds9960_init(void);

// WS2812灯带控制函数
void set_emotion_lighting(emotion_type_t emotion);
void turn_off_all_lights(void);

// MP3播放控制函数
hi_u32 dfplayer_send_command(hi_u8 cmd, hi_u16 param);
void play_emotion_music(emotion_type_t emotion);
void music_control(hi_u8 cmd);

// 传感器读取函数
gesture_type_t read_gesture(void);
voice_command_t read_voice_command(void);

// 硬件状态检查函数
hi_bool check_voice_module(void);
hi_bool check_gesture_sensor(void);

// 硬件管理任务
void hardware_management_task(void *arg);

#endif