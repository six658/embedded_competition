#include "encoder.h"
#include "pinctrl.h"
#include "timer.h"
#include "tcxo.h"
#include "chip_core_irq.h"
#include "common_def.h"
#include "soc_osal.h"
#include "app_init.h"
#include "i2c.h"
#include "gpio.h"

// 全局编码器实例
static Encoder g_left_encoder = {0};
static Encoder g_right_encoder = {0};

// 重置编码器（改用uapi获取时间）
void Encoder_Reset(void) {
    g_left_encoder.pulses = 0;
    g_left_encoder.speed = 0;
    g_left_encoder.distance = 0;
    g_left_encoder.last_update_time = uapi_tcxo_get_ms();
    
    g_right_encoder.pulses = 0;
    g_right_encoder.speed = 0;
    g_right_encoder.distance = 0;
    g_right_encoder.last_update_time = uapi_tcxo_get_ms();
}

// 编码器中断回调
static void gpio_callback_func_left(pin_t pin,uintptr_t arg) {
    unused(arg);
    unused(pin);
    int b_state_l = uapi_gpio_get_val(ENCODER_LEFT_A_PIN);
    
    if (b_state_l) {
        g_left_encoder.pulses--;
    } else {
        g_left_encoder.pulses++;
    }
}

static void gpio_callback_func_right(pin_t pin,uintptr_t arg) {
    unused(arg);
    unused(pin);
    int b_state_r = uapi_gpio_get_val(ENCODER_RIGHT_A_PIN);
    
    if (b_state_r) {
        g_right_encoder.pulses--;
    } else {
        g_right_encoder.pulses++;
    }
}

// 初始化编码器（全uapi接口）
void Encoder_Init(void) {
    // 配置左编码器引脚
    uapi_gpio_set_dir(ENCODER_LEFT_A_PIN, GPIO_DIRECTION_INPUT);
    uapi_gpio_set_dir(ENCODER_LEFT_B_PIN, GPIO_DIRECTION_INPUT);
    
    // 配置右编码器引脚
    uapi_gpio_set_dir(ENCODER_RIGHT_A_PIN, GPIO_DIRECTION_INPUT);
    uapi_gpio_set_dir(ENCODER_RIGHT_B_PIN, GPIO_DIRECTION_INPUT);
    
    // 注册中断（双边沿触发+传递encoder实例指针）
    errcode_t ret = uapi_gpio_register_isr_func(ENCODER_LEFT_A_PIN,GPIO_INTERRUPT_DEDGE,gpio_callback_func_left);
    if (ret != 0){printf("Gpio read left failed!");}
    ret = uapi_gpio_register_isr_func(ENCODER_RIGHT_A_PIN,GPIO_INTERRUPT_DEDGE,gpio_callback_func_right);
    if (ret != 0){printf("Gpio read right failed!");}

    Encoder_Reset();
}



// 更新编码器数据
void Encoder_Update(void) {
    uint32_t current_time = uapi_tcxo_get_ms();
    uint32_t dt = current_time - g_left_encoder.last_update_time;
    
    if (dt >= ENCODER_UPDATE_PERIOD) {
        // 计算速度（单位：cm/s）
        float left_revs = g_left_encoder.pulses / (float)PULSES_PER_REVOLUTION;
        g_left_encoder.speed = (left_revs * WHEEL_CIRCUMFERENCE) / (dt / 1000.0f);
        g_left_encoder.distance += left_revs * WHEEL_CIRCUMFERENCE;
        
        float right_revs = g_right_encoder.pulses / (float)PULSES_PER_REVOLUTION;
        g_right_encoder.speed = (right_revs * WHEEL_CIRCUMFERENCE) / (dt / 1000.0f);
        g_right_encoder.distance += right_revs * WHEEL_CIRCUMFERENCE;
        
        // 重置计数
        g_left_encoder.pulses = 0;
        g_right_encoder.pulses = 0;
        g_left_encoder.last_update_time = current_time;
        g_right_encoder.last_update_time = current_time;
    }
}

// 保持原有速度获取函数不变
float Encoder_GetLeftSpeed(void) { return g_left_encoder.speed; }
float Encoder_GetRightSpeed(void) { return g_right_encoder.speed; }