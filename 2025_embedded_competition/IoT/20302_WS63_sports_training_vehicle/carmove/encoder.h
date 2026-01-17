#include "pinctrl.h"
#include "timer.h"
#include "tcxo.h"
#include "chip_core_irq.h"
#include "common_def.h"
#include "soc_osal.h"
#include "app_init.h"
#include "i2c.h"
#include "gpio.h"

// 保持原有引脚和参数定义不变
#define ENCODER_LEFT_A_PIN    0x90  
#define ENCODER_LEFT_B_PIN    0xa0  
#define ENCODER_RIGHT_A_PIN   0x80
#define ENCODER_RIGHT_B_PIN   0x70

#define PULSES_PER_REVOLUTION  20    
#define WHEEL_CIRCUMFERENCE    20.0f 
#define ENCODER_UPDATE_PERIOD  50    

// 保持原有结构体和函数声明
typedef struct {
    volatile int32_t pulses;     
    float speed;                
    float distance;             
    uint32_t last_update_time;  
} Encoder;

void Encoder_Init(void);
void Encoder_Reset(void);
void Encoder_Update(void);
float Encoder_GetLeftSpeed(void);
float Encoder_GetRightSpeed(void);