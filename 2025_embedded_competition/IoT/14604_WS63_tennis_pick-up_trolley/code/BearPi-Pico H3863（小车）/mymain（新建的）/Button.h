#include "pinctrl.h"
#include "gpio.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "tcxo.h"


#define BUTTON_PIN1     11
#define BUTTON_PIN2     12
extern bool isr_flag1, isr_flag2;


void Button_Init(void);

static void Btn1_callback_func(pin_t pin, uintptr_t param);

static void Btn2_callback_func(pin_t pin, uintptr_t param);