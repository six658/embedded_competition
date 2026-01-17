#include "encoder.h"

#define FILTER_WINDOW_SIZE 5  // 滤波窗口大小，可根据需要调整

timer_handle_t timer_index[4] = { 0 };
int32_t count1=0;
int32_t count2=0;

// 左轮速度滤波
static float Lspeed_filter_buffer[FILTER_WINDOW_SIZE] = {0};
static uint8_t Lspeed_filter_index = 0;

// 右轮速度滤波
static float Rspeed_filter_buffer[FILTER_WINDOW_SIZE] = {0};
static uint8_t Rspeed_filter_index = 0;

// 应用移动平均滤波
static float ApplyMovingAverageFilter(float new_value, float buffer[], uint8_t *index)
{
    buffer[*index] = new_value;
    *index = (*index + 1) % FILTER_WINDOW_SIZE;
    
    float sum = 0;
    for (int i = 0; i < FILTER_WINDOW_SIZE; i++) {
        sum += buffer[i];
    }
    return sum / FILTER_WINDOW_SIZE;
}
//计时器回调函数
static void timer_timeout_callback(uintptr_t data)
{
    static float filtered_Lspeed = 0;
    static float filtered_Rspeed = 0;
    
    // 获取原始速度
    float raw_Lspeed = count1;
    float raw_Rspeed = count2;
    
    // 应用滤波
    filtered_Lspeed = ApplyMovingAverageFilter(raw_Lspeed, Lspeed_filter_buffer, &Lspeed_filter_index);
    filtered_Rspeed = ApplyMovingAverageFilter(raw_Rspeed, Rspeed_filter_buffer, &Rspeed_filter_index);
    
    // 更新全局变量
    Lspeed = filtered_Lspeed * 5;
    Rspeed = filtered_Rspeed * 5;
    
    count1 = 0;
    count2 = 0;
    
    uapi_timer_start(timer_index[0], 10000, timer_timeout_callback, 0);
}
// 左编码器中断服务函数
static void LEncoder_callback_func(pin_t pin, uintptr_t data)
{
    UNUSED(pin);
    UNUSED(data);
    
    uint8_t A2_state = uapi_gpio_get_val(ENCODER_A2_PIN);
    if (A2_state == 1) {
        count1++;  // 正转
    } else {
        count1--;  // 反转
    }

}

// 右编码器中断服务函数
static void REncoder_callback_func(pin_t pin, uintptr_t data)
{
    UNUSED(pin);
    UNUSED(data);
    
    uint8_t B2_state = uapi_gpio_get_val(ENCODER_B2_PIN);
    if (B2_state == 1) {
        count2--;  // 正转
    } else {
        count2++;  // 反转
    }

}

// 初始化编码器
void Encoder_Init(void)
{

    uapi_pin_set_mode(ENCODER_A1_PIN, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_pull(ENCODER_A1_PIN, PIN_PULL_TYPE_DOWN);
    uapi_gpio_set_dir(ENCODER_A1_PIN, GPIO_DIRECTION_INPUT);    
    uapi_gpio_register_isr_func(ENCODER_A1_PIN, GPIO_INTERRUPT_RISING_EDGE, LEncoder_callback_func);

    uapi_pin_set_mode(ENCODER_A2_PIN, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_pull(ENCODER_A2_PIN, PIN_PULL_TYPE_DOWN);
    uapi_gpio_set_dir(ENCODER_A2_PIN, GPIO_DIRECTION_INPUT);

    uapi_pin_set_mode(ENCODER_B1_PIN, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_pull(ENCODER_B1_PIN, PIN_PULL_TYPE_DOWN);
    uapi_gpio_set_dir(ENCODER_B1_PIN, GPIO_DIRECTION_INPUT);    
    uapi_gpio_register_isr_func(ENCODER_B1_PIN, GPIO_INTERRUPT_RISING_EDGE, REncoder_callback_func);

    uapi_pin_set_mode(ENCODER_B2_PIN, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_pull(ENCODER_B2_PIN, PIN_PULL_TYPE_DOWN);
    uapi_gpio_set_dir(ENCODER_B2_PIN, GPIO_DIRECTION_INPUT);

    uapi_timer_init();
    uapi_timer_adapter(TIMER_INDEX, TIMER_1_IRQN, TIMER_PRIO);
    uapi_timer_create(TIMER_INDEX, &timer_index[0]);
    uapi_timer_start(timer_index[0],10000, timer_timeout_callback, 0);

}

