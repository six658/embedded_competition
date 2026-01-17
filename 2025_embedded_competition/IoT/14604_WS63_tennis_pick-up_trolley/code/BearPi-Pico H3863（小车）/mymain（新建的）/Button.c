#include "Button.h"

void Button_Init(void){
    uapi_pin_set_mode(BUTTON_PIN1, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_pull(BUTTON_PIN1, PIN_PULL_TYPE_UP);
    uapi_gpio_set_dir(BUTTON_PIN1, GPIO_DIRECTION_INPUT);    
    uapi_gpio_register_isr_func(BUTTON_PIN1, GPIO_INTERRUPT_FALLING_EDGE, Btn1_callback_func);
    uapi_pin_set_mode(BUTTON_PIN2, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_pull(BUTTON_PIN2, PIN_PULL_TYPE_UP);
    uapi_gpio_set_dir(BUTTON_PIN2, GPIO_DIRECTION_INPUT);    
    uapi_gpio_register_isr_func(BUTTON_PIN2, GPIO_INTERRUPT_FALLING_EDGE, Btn2_callback_func);
}
static void Btn1_callback_func(pin_t pin, uintptr_t param){
    UNUSED(pin);
    UNUSED(param);
    isr_flag1 = 1;
    printf("Button1 pressed.\r\n");
}
static void Btn2_callback_func(pin_t pin, uintptr_t param){
    UNUSED(pin);
    UNUSED(param);
    isr_flag2 = 1;
    printf("Button2 pressed.\r\n");
}