#include "pinctrl.h"
#include "pwm.h"
#include "gpio.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "tcxo.h"
#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include "pid.h" 
#include "math.h"

#define MOTOR_PWMA_PIN             0  
#define MOTOR_PWMB_PIN             1
#define MOTOR_PWMA_CHANNEL         0   // PWMA通道号
#define MOTOR_PWMB_CHANNEL         1
#define MOTOR_PWMA_GROUP_ID        0  
#define MOTOR_PWMB_GROUP_ID        1
#define MOTOR_PWM_PIN_MODE         1   // PWM引脚复用模式

#define MOTORA_DIR_PIN1            2   // A方向引脚1
#define MOTORB_DIR_PIN1            4
#define MOTORA_DIR_PIN2            3 // A方向引脚2
#define MOTORB_DIR_PIN2            5  
#define MOTOR_PIN_MODE             0   // GPIO模式

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#define RAD_TO_DEG (180.0 / M_PI)
#define DEG_TO_RAD (M_PI / 180.0)
 

extern pwm_config_t cfgA;
extern pwm_config_t cfgB;
extern char motorstr[10];
void Motor_Init(void);

/*dir方向，spd占空比*/
void MotorA_Set(bool dir,uint8_t spd);
void MotorB_Set(bool dir,uint8_t spd);

/*stop*/
void MotorA_Stop(void);
void MotorB_Stop(void);

void Car_stright_run(int8_t base_speed, PID_t *pid, int32_t Lspeed, int32_t Rspeed);

void get_rotation_direction_and_angle(float ref_angle, float target_angle, int *clockwise, float *angle);
float calculate_rotation_angle(float x1, float y1, float x2, float y2);