#include "pinctrl.h"
#include "gpio.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "tcxo.h"
#include "time.h"
#include "common_def.h"
#include "soc_osal.h"
#include "timer.h"
#include "chip_core_irq.h"
#include "systick.h"

#define ENCODER_A1_PIN     7
#define ENCODER_A2_PIN     8
#define ENCODER_B1_PIN     9
#define ENCODER_B2_PIN     10
#define TIMER_INDEX        1
#define TIMER_PRIO         1

extern int32_t Lspeed;
extern int32_t Rspeed;

extern uint32_t mynow, mylast;
extern uint16_t count_left;

// static void Encoder_callback_func(pin_t pin, uintptr_t data);

void Encoder_Init(void);

static void REncoder_callback_func(pin_t pin, uintptr_t data);

static void timer_timeout_callback(uintptr_t data);

void Encoder_callback_left_function(pin_t pin, uintptr_t data);

