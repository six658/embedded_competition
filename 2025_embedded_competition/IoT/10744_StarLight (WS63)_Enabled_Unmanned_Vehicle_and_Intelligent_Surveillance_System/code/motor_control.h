
#include <stdio.h>
#include "pinctrl.h"
#include "common_def.h"
// 定义I2C主机地址和波特率
#define I2C_MASTER_ADDR     0x00
#define I2C_SET_BANDRATE    8000

// PWM控制器地址及通道定义
#define PWM_ADDR_LEFT_CH1     0x70
#define PWM_ADDR_LEFT_CH2     0x80
#define PWM_ADDR_RIGHT_CH1    0x90
#define PWM_ADDR_RIGHT_CH2    0xA0

#define I2C_MASTER_BUS_ID 1

struct pwm_info
{
    uint16_t TIM1_PSCR;
    uint16_t TIM1_ARR;
    uint16_t TIM1_CCR1;
    uint16_t TIM1_CCR2;
    uint16_t TIM1_CCR3;
    uint16_t TIM1_CCR4;
    uint16_t TIM2_PSCR;
    uint16_t TIM2_ARR;
    uint16_t TIM2_CCR1;
    uint16_t TIM2_CCR2;
    uint16_t TIM2_CCR3;
};
void pwm_init(void);
void pwm_ReadData(struct pwm_info* PWM_info);
void pwm_write(uint8_t reg_data);
void pwm_writes(uint8_t* reg_data);
void left_wheel_set(uint16_t CRR,uint16_t limit,bool dir);
void right_wheel_set(uint16_t CRR,uint16_t limit,bool dir);