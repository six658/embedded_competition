#include "motor.h"

/* motor.c
 *
 * 电机驱动模块封装实现
 * 使用 HISpark StdIO 库中的引脚、PWM、GPIO 接口
 */


/* 引脚与通道配置 */
char motorstr[10];

void Motor_Init(void)
{
    errcode_t ret;
    uint8_t chA = MOTOR_PWMA_CHANNEL;
    uint8_t chB = MOTOR_PWMB_CHANNEL;

    uapi_pin_set_mode(MOTOR_PWMA_PIN, MOTOR_PWM_PIN_MODE);
    uapi_pin_set_mode(MOTOR_PWMB_PIN, MOTOR_PWM_PIN_MODE);
    uapi_pwm_deinit();
    uapi_pwm_init();

    cfgA.low_time    = 100; 
    cfgA.high_time   = 0;
    cfgA.offset_time = 0;
    cfgA.cycles      = 0;
    cfgA.repeat      = true;

    cfgB.low_time    = 100; 
    cfgB.high_time   = 0;
    cfgB.offset_time = 0;
    cfgB.cycles      = 0;
    cfgB.repeat      = true;

    /*  打开 PWM 通道 */
    uapi_pwm_open(MOTOR_PWMA_CHANNEL, &cfgA);
    uapi_pwm_open(MOTOR_PWMB_CHANNEL, &cfgB);

    /* .将通道加入组并启动组 */
    uapi_pwm_set_group(MOTOR_PWMA_GROUP_ID, &chA, 1);
    ret = uapi_pwm_start_group(MOTOR_PWMA_GROUP_ID);
    if (ret != ERRCODE_SUCC) {
        printf("[MotorA] pwm_start_group failed: 0x%X\r\n", ret);
    }
    uapi_pwm_set_group(MOTOR_PWMB_GROUP_ID, &chB, 1);
    ret = uapi_pwm_start_group(MOTOR_PWMB_GROUP_ID);
    if (ret != ERRCODE_SUCC) {
        printf("[MotorB] pwm_start_group failed: 0x%X\r\n", ret);
    }
    /*  配置方向控制引脚为 GPIO 输出，停止状态 */
    uapi_pin_set_mode(MOTORA_DIR_PIN1, MOTOR_PIN_MODE);
    uapi_pin_set_mode(MOTORA_DIR_PIN2, MOTOR_PIN_MODE);
    uapi_gpio_set_dir(MOTORA_DIR_PIN1, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(MOTORA_DIR_PIN2, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(MOTORA_DIR_PIN1, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(MOTORA_DIR_PIN2, GPIO_LEVEL_LOW);

    uapi_pin_set_mode(MOTORB_DIR_PIN1, 2);
    uapi_pin_set_mode(MOTORB_DIR_PIN2, 4);
    uapi_gpio_set_dir(MOTORB_DIR_PIN1, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(MOTORB_DIR_PIN2, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(MOTORB_DIR_PIN1, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(MOTORB_DIR_PIN2, GPIO_LEVEL_LOW);
    osal_printk("Motor Init success\r\n");
}

void MotorA_Set(bool dir, uint8_t spd)
{

    /*  方向控制 */
    if (!dir) {    uint32_t speed;
        uapi_gpio_set_val(MOTORA_DIR_PIN1, GPIO_LEVEL_LOW);
        uapi_gpio_set_val(MOTORA_DIR_PIN2, GPIO_LEVEL_HIGH);
 
    } else {
       uapi_gpio_set_val(MOTORA_DIR_PIN2, GPIO_LEVEL_LOW);        
       uapi_gpio_set_val(MOTORA_DIR_PIN1, GPIO_LEVEL_HIGH);

    }

    if (spd > 80) spd = 80;   

    cfgA.high_time   = 5 * spd;
    cfgA.low_time    = 500 - cfgA.high_time;
    cfgA.offset_time = 0;
    cfgA.cycles      = 0;      //重复
    cfgA.repeat      = true;

    uapi_pwm_open(MOTOR_PWMA_CHANNEL, &cfgA);
    uint8_t chA = MOTOR_PWMA_CHANNEL;

    uapi_pwm_set_group(MOTOR_PWMA_GROUP_ID, &chA, 1);
    uapi_pwm_start_group(MOTOR_PWMA_GROUP_ID);
    ssd1306_SetCursor(0, 0);
    sprintf(motorstr, "PWMA:%d", spd);
    ssd1306_DrawString(motorstr, Font_7x10, White);
}

/*
 *  1. 将 PWM 占空比置为 0  
 *  2. 将方向引脚全部拉低  
 */
void MotorA_Stop(void)
{

    //占空比设置为 0 
    cfgA.high_time   = 0;
    cfgA.low_time    = 100;
    cfgA.offset_time = 0;
    cfgA.cycles      = 0;
    cfgA.repeat      = true;

    uapi_pwm_open(MOTOR_PWMA_CHANNEL, &cfgA);
    uint8_t chA = MOTOR_PWMA_CHANNEL;
    /* .将通道加入组并启动组 */
    uapi_pwm_set_group(MOTOR_PWMA_GROUP_ID, &chA, 1);
    uapi_pwm_start_group(MOTOR_PWMA_GROUP_ID);
    ssd1306_SetCursor(0, 0);
    sprintf(motorstr, "PWMA:00");
    ssd1306_DrawString(motorstr, Font_7x10, White);
    
}


void MotorB_Set(bool dir, uint8_t spd)
{
    
    if (!dir) {
        uapi_gpio_set_val(MOTORB_DIR_PIN1, GPIO_LEVEL_LOW);
        uapi_gpio_set_val(MOTORB_DIR_PIN2, GPIO_LEVEL_HIGH);
    } else {
        uapi_gpio_set_val(MOTORB_DIR_PIN2, GPIO_LEVEL_LOW);        
        uapi_gpio_set_val(MOTORB_DIR_PIN1, GPIO_LEVEL_HIGH);

    }

    if (spd > 80) spd = 80;

    cfgB.high_time   = 5 * spd;
    cfgB.low_time    = 500 - cfgA.high_time;
    cfgB.offset_time = 0;
    cfgB.cycles      = 0;      //重复
    cfgB.repeat      = true;

    uapi_pwm_open(MOTOR_PWMB_CHANNEL, &cfgB);
    uint8_t chB = MOTOR_PWMB_CHANNEL;
  
    uapi_pwm_set_group(MOTOR_PWMB_GROUP_ID, &chB, 1);
    uapi_pwm_start_group(MOTOR_PWMB_GROUP_ID);
    ssd1306_SetCursor(0, 12);
    sprintf(motorstr, "PWMB:%d", spd);
    ssd1306_DrawString(motorstr, Font_7x10, White);
}


void MotorB_Stop(void)
{
    // 占空比设置为 0 
    cfgB.high_time   = 0;
    cfgB.low_time    = 100;
    cfgB.offset_time = 0;
    cfgB.cycles      = 0;
    cfgB.repeat      = true;

    uapi_pwm_open(MOTOR_PWMB_CHANNEL, &cfgB);
    uint8_t chB = MOTOR_PWMB_CHANNEL;
    
    uapi_pwm_set_group(MOTOR_PWMB_GROUP_ID, &chB, 1);
    uapi_pwm_start_group(MOTOR_PWMB_GROUP_ID);
    ssd1306_SetCursor(0, 12);
    sprintf(motorstr, "PWMB:00");
    ssd1306_DrawString(motorstr, Font_7x10, White);
}


float calculate_rotation_angle(float x1, float y1, float x2, float y2) {
    // 计算向量差
    float dx = x2 - x1;
    float dy = y2 - y1;
    
    // 计算角度（弧度）
    float angle_rad = atan2f(dy, dx);
    
    // 转换为角度值（0-360度）
    float angle_deg = angle_rad * RAD_TO_DEG;
    if (angle_deg < 0) {
        angle_deg += 360.0f;
    }
    
    return angle_deg;
}

// 计算从参考角度到目标角度的最短旋转方向和角度
void get_rotation_direction_and_angle(float ref_angle, float target_angle, int *clockwise, float *angle) {
    // 规范化角度到0-360范围
    ref_angle = fmodf(ref_angle, 360.0f);
    if (ref_angle < 0) ref_angle += 360.0f;
    
    target_angle = fmodf(target_angle, 360.0f);
    if (target_angle < 0) target_angle += 360.0f;
    
    // 计算角度差
    float diff = target_angle - ref_angle;
    
    // 确定最短旋转方向
    if (diff > 180.0f) {
        diff -= 360.0f;
    } else if (diff < -180.0f) {
        diff += 360.0f;
    }
    
    // 设置输出参数
    *clockwise = (diff > 0) ? 0 : 1; // 0表示逆时针，1表示顺时针
    *angle = fabsf(diff);
}