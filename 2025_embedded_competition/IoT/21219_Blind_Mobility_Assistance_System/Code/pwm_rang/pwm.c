#include "pinctrl.h"
#include "pwm.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "tcxo.h"  
#include "common_def.h"
#include "soc_osal.h"
#include "gpio.h"
#include "hal_gpio.h"
#include "./rang.h"

#define PWM_GPIO                   9  
#define PWM_GPIO_eg                2  
#define PWM_PIN_MODE               1  
#define PWM_CHANNEL                1  
#define PWM_CHANNEL_eg             2  
#define PWM_GROUP_ID               0  
#define TEST_MAX_TIMES             5  
#define DALAY_MS                   100  
#define TEST_TCXO_DELAY_1000MS     1000  
#define PWM_TASK_STACK_SIZE        0x1000  
#define PWM_TASK_PRIO              (osPriority_t)(17)  
#define GPIO_LED_PIN_3  3 
#define GPIO_LED_PIN_4  6  
#define GPIO_LED_PIN_5  7  
#define GPIO_LED_PIN_7  8  
#define MQTT_STA_TASK_PRIO 24
#define MQTT_STA_TASK_STACK_SIZE 0x1000

static errcode_t pwm_sample_callback(uint8_t channel)
{
    osal_printk("PWM %d, cycle done. \r\n", channel); 
    return ERRCODE_SUCC;
}

static void task_init(void)
{
    pwm_config_t cfg_no_repeat_1 = {
        50,    
        50,    
        0,   
        0,    
        true    
    };

    pwm_config_t cfg_no_repeat_2 = {
        50,     
        50,   
        0,   
        0,  
        true   
    };

    uapi_pin_set_mode(PWM_GPIO_eg, PWM_PIN_MODE);
    uapi_pin_set_mode(GPIO_LED_PIN_5,HAL_PIO_FUNC_GPIO);
    uapi_pin_set_mode(GPIO_LED_PIN_7,HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(GPIO_LED_PIN_5,GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(GPIO_LED_PIN_7,GPIO_DIRECTION_OUTPUT);
    uapi_pin_set_mode(PWM_GPIO, PWM_PIN_MODE);
    uapi_pin_set_mode(GPIO_LED_PIN_3,HAL_PIO_FUNC_GPIO);
    uapi_pin_set_mode(GPIO_LED_PIN_4,HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(GPIO_LED_PIN_3,GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(GPIO_LED_PIN_4,GPIO_DIRECTION_OUTPUT);
    uapi_pwm_deinit(); 
    uapi_pwm_init();   
    uapi_pwm_open(PWM_CHANNEL, &cfg_no_repeat_1);
    uapi_pwm_open(PWM_CHANNEL_eg, &cfg_no_repeat_2);
    uapi_tcxo_delay_ms((uint32_t)TEST_TCXO_DELAY_1000MS);
    uapi_pwm_unregister_interrupt(PWM_CHANNEL);
    uapi_pwm_unregister_interrupt(PWM_CHANNEL_eg);
    uapi_pwm_register_interrupt(PWM_CHANNEL, pwm_sample_callback);
    uapi_pwm_register_interrupt(PWM_CHANNEL_eg, pwm_sample_callback);
    uint8_t channel_id = PWM_CHANNEL;  
    uint8_t channel_id_eg = PWM_CHANNEL_eg;  
    uapi_pwm_set_group(PWM_GROUP_ID, &channel_id_eg, 1);  
    uapi_pwm_set_group(1, &channel_id, 1);  
}

static void *pwm_back(void) {
    uapi_tcxo_delay_us(10); 
    uapi_gpio_set_val(GPIO_LED_PIN_3, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(GPIO_LED_PIN_4, GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(GPIO_LED_PIN_5, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(GPIO_LED_PIN_7, GPIO_LEVEL_HIGH);
    uapi_pwm_start_group(PWM_GROUP_ID);
    uapi_pwm_start_group(1);
    uapi_tcxo_delay_ms(200);  
    uapi_pwm_stop_group(PWM_GROUP_ID);
    uapi_pwm_stop_group(1);
    return NULL;
}

static void *pwm_right(void) {
    uapi_tcxo_delay_us(10); 
    uapi_gpio_set_val(GPIO_LED_PIN_3, GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(GPIO_LED_PIN_4, GPIO_LEVEL_LOW);
    uapi_pwm_start_group(PWM_GROUP_ID);
    uapi_tcxo_delay_ms(250);  
    uapi_pwm_stop_group(PWM_GROUP_ID);
    return NULL;
}

static void *pwm_left(void) {
    uapi_tcxo_delay_us(10);  
    uapi_gpio_set_val(GPIO_LED_PIN_5, GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(GPIO_LED_PIN_7, GPIO_LEVEL_LOW);
    uapi_pwm_start_group(1);
    uapi_tcxo_delay_ms(250);
    uapi_pwm_stop_group(1);
    return NULL;
}

static void *pwm_task(const char *arg)
{
    UNUSED(arg);
    task_init();
    DtofResult result;
    int mathloog;
    char* status;
    while (1) {
        result = dtof_task();
        mathloog = result.mathloog;
        status = result.direction;
        printf("Current mathloog: %d\n", mathloog);
            if (mathloog == 2) {
                printf("制止模式\n");
                pwm_back();
                osDelay(100);
            }else if (mathloog == 3)
            {
                if (strcmp(status, "左") == 0)
                {
                    uapi_tcxo_delay_us(10);
                    printf("左转模式\n");
                    pwm_left();
                    osDelay(100);
                }
                else if (strcmp(status, "右") == 0)
                {
                    uapi_tcxo_delay_us(10);
                    printf("右转模式\n");
                    pwm_right();
                    osDelay(100); 
                }
                else
                {
                    uapi_tcxo_delay_us(10);
                    printf("行进模式\n");
                    osDelay(100);
                }
            }
            else{
                uapi_tcxo_delay_us(10);
                printf("行进模式\n");
                osDelay(100); 
            }
    }
    uapi_pwm_deinit();
    return NULL;
}
static void pwm_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)pwm_task, 0, "PWMDemoTask", MQTT_STA_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, MQTT_STA_TASK_PRIO);
    }
    osal_kthread_unlock();
    
}

app_run(pwm_entry);