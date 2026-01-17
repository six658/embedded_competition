#ifndef __STEP_MOTOR_H
#define __STEP_MOTOR_H
#include "pinctrl.h"
#include "gpio.h"
#include "cmsis_os2.h"
#include "platform_core_rom.h"
#include "soc_osal.h"
#define bule_line GPIO_09
#define pink_line GPIO_10
#define yellow_line GPIO_11
#define orange_line GPIO_12

void step_motor_run(uint16_t angle,uint8_t dir);

#endif // MACRO