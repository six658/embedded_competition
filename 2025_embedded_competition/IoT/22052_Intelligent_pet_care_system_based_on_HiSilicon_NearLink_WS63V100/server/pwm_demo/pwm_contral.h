#ifndef PWM_CONTRAL_H
#define PWM_CONTRAL_H

#include "pinctrl.h"
#include "pwm.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "tcxo.h"
#include "gpio.h"

#define PWM_GPIO 2
#define GPIO1 11
#define GPIO2 12
#define GPIO3 7
#define GPIO4 8
#define PWM_PIN_MODE 1
#define PWM_CHANNEL 2
#define PWM_GROUP_ID 0
#define TEST_MAX_TIMES 5
#define DALAY_MS 100
#define TEST_TCXO_DELAY_1000MS 3000
#define PWM_TASK_STACK_SIZE 0x1000
#define PWM_TASK_PRIO (osPriority_t)(18)

void qidong(void);

void pwm_task(const char *arg);

void stop(void);

void fan(const char *arg);

void right(const char *arg);

void left(const char *arg);

#endif