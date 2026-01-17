#ifndef EMOTION_PROCESSOR_H
#define EMOTION_PROCESSOR_H

#include "system_config.h"

// 情绪数据处理函数
hi_u32 receive_emotion_from_hi3516(emotion_data_t *emotion_data);
void process_emotion_data(emotion_data_t *emotion_data);
const char* get_emotion_string(emotion_type_t emotion);
void process_voice_command(void);
void process_gesture_command(void);
void process_cloud_command(void);
void update_system_status(void);
void print_system_status(void);

#endif 