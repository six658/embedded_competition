#include "pinctrl.h"
#include "soc_osal.h"
#include "adc.h"
#include "adc_porting.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "user_drone.h"
#include "stdio.h"
#include "gpio.h"
#include "pwm.h"

uint8_t key;
static uint8_t key_last_state = GPIO_LEVEL_HIGH;
int8_t duty = 0;

void *botton_task(const char *arg){

    uapi_pin_set_mode(0, HAL_PIO_FUNC_GPIO);    //设置引脚复用模式为GPIO
    uapi_pin_set_pull(0, PIN_PULL_TYPE_UP);     //设置GPIO为上拉模式
    uapi_gpio_set_dir(0, GPIO_DIRECTION_INPUT); //设置GPIO方向为输入方向    


    pwm_config_t cfg_no_repeat = {
        50,     //低电平
        0,    //高电平
        0,
        0,
        true
    };

    uapi_pin_set_mode(2, 1);  //设置引脚复用模式为PWM
    
    uapi_pwm_init();           //初始化PWM 

     uapi_pwm_start(2);  
    
    while(1){
        uint8_t current_state = uapi_gpio_get_val(0);
    
        // 检测下降沿（按下事件）
        if ((key_last_state == GPIO_LEVEL_HIGH) && (current_state == GPIO_LEVEL_LOW)) {
            osal_msleep(20); // 消抖
            if (uapi_gpio_get_val(0) == GPIO_LEVEL_LOW) { // 确认按下
                key = 1; // 标记按键按下
                osal_printk("ok\r\n");
                duty+=10;
                if(duty>100) duty = 10;//让占空比在10-100循环
                {
                
                osal_printk("duty = %d\r\n",duty);
                
                DUTY_update(2,duty);
                }
            }
        }
        // 检测上升沿（松开事件）
        else if ((key_last_state == GPIO_LEVEL_LOW) && (current_state == GPIO_LEVEL_HIGH)) {
            osal_msleep(20); // 消抖
            if (uapi_gpio_get_val(0) == GPIO_LEVEL_HIGH) { // 确认松开
                key = 0; // 标记按键松开
                // 这里可以触发松开事件
            }
        }
        
        key_last_state = current_state; // 更新状态
        osal_msleep(5); // 降低CPU占用
    }

}

static void button_entry(void)
{
    osThreadAttr_t attr;

    attr.name = "bottonTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 0x1000;
    attr.priority = (osPriority_t)(17);

    if (osThreadNew((osThreadFunc_t)botton_task, NULL, &attr) == NULL) {
        /* Create task fail. */
    }
}
//app_run(button_entry);