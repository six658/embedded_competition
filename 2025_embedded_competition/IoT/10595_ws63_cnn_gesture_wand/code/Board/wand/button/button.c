#include "button.h"

#include "common_def.h"
#include "gpio.h"
#include "pinctrl.h"
#include "platform_core_rom.h"
#include <stdint.h>
#include <stdio.h>

#define PIN_BUTTON_SAMPLE 0

int button_state = 0;

static void button_isr_callback_sample(pin_t pin, uintptr_t param) {
  unused(pin);
  unused(param);
  if (button_state == 1) {
    return;
  }
  printf("start to sample...\n");
  button_state = 1;
}

void button_init(void) {
  uapi_pin_set_mode(PIN_BUTTON_SAMPLE, HAL_PIO_FUNC_GPIO);
  uapi_pin_set_pull(PIN_BUTTON_SAMPLE, PIN_PULL_TYPE_UP);
  uapi_gpio_set_dir(PIN_BUTTON_SAMPLE, GPIO_DIRECTION_INPUT);
  uapi_gpio_register_isr_func(PIN_BUTTON_SAMPLE, GPIO_INTERRUPT_FALLING_EDGE,
                              button_isr_callback_sample);
}