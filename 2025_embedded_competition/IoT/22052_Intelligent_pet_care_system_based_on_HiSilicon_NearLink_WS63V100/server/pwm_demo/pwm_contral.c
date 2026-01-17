#include "pinctrl.h"             
#include "pwm.h"                
#include "osal_debug.h"         
#include "cmsis_os2.h"        
#include "app_init.h"          
#include "tcxo.h"              
#include "gpio.h"

#define PWM_GPIO                   2    
#define GPIO1                      11          
#define GPIO2                      12
#define GPIO3                      7          
#define GPIO4                      8
#define PWM_PIN_MODE               1                   
#define PWM_CHANNEL                2                     
#define PWM_GROUP_ID               0                     
#define TEST_MAX_TIMES             5                   
#define DALAY_MS                   100                   
#define TEST_TCXO_DELAY_1000MS     3000                  
#define PWM_TASK_STACK_SIZE        0x1000                
#define PWM_TASK_PRIO              (osPriority_t)(18)    


static errcode_t pwm_sample_callback(uint8_t channel)
{
    osal_printk("PWM %d, cycle done. \r\n", channel);
    return ERRCODE_SUCC; 
}

void qidong(void)
{
    uapi_pin_set_mode(GPIO1, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_mode(GPIO2, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(GPIO1, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(GPIO2, GPIO_DIRECTION_OUTPUT);
    uapi_pin_set_mode(GPIO3, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_mode(GPIO4, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(GPIO3, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(GPIO4, GPIO_DIRECTION_OUTPUT);
}

void pwm_task(const char *arg)
{
    int pwm; 
    int period = 1000; 
    UNUSED(arg); 
   
    pwm = 40; 

    int high_time = (period * pwm) / 100; 
    int low_time = period - high_time; 
    UNUSED(arg); 

    
    pwm_config_t cfg_no_repeat = {
        low_time,   
        high_time,    
        0,     
        0,      
        true    
    };

 
    uapi_pin_set_mode(PWM_GPIO, PWM_PIN_MODE);
    qidong();
    uapi_gpio_set_val(GPIO1, GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(GPIO2, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(GPIO3, GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(GPIO4, GPIO_LEVEL_LOW);
    uapi_pwm_deinit(); 
    uapi_pwm_init();   
    uapi_pwm_open(PWM_CHANNEL, &cfg_no_repeat);

 
    

    uapi_pwm_unregister_interrupt(PWM_CHANNEL);

    uapi_pwm_register_interrupt(PWM_CHANNEL, pwm_sample_callback);

    uint8_t channel_id = PWM_CHANNEL;
    
    uapi_pwm_set_group(PWM_GROUP_ID, &channel_id, 1);
   
    uapi_pwm_start_group(PWM_GROUP_ID); 

}
void stop(void)
{
    uapi_gpio_set_val(GPIO1, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(GPIO2, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(GPIO3, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(GPIO4, GPIO_LEVEL_LOW);
    uapi_pwm_close(PWM_GROUP_ID);
    uapi_pwm_deinit(); 
}

void fan(const char *arg)
{
    int pwm; 
    int period = 1000;
    UNUSED(arg); 

    pwm = 40; 

    int high_time = (period * pwm) / 100; 
    int low_time = period - high_time; 
    UNUSED(arg); 

  
    pwm_config_t cfg_no_repeat = {
        low_time,   
        high_time,   
        0,     
        0,    
        true   
    };

  
    uapi_pin_set_mode(PWM_GPIO, PWM_PIN_MODE);
    qidong();
    uapi_gpio_set_val(GPIO1, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(GPIO2, GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(GPIO3, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(GPIO4, GPIO_LEVEL_HIGH);
    uapi_pwm_deinit(); 
    uapi_pwm_init();   
    uapi_pwm_open(PWM_CHANNEL, &cfg_no_repeat); 
    

    uapi_pwm_unregister_interrupt(PWM_CHANNEL);
  
    uapi_pwm_register_interrupt(PWM_CHANNEL, pwm_sample_callback);

    uint8_t channel_id = PWM_CHANNEL; 
    
    uapi_pwm_set_group(PWM_GROUP_ID, &channel_id, 1);
   
    uapi_pwm_start_group(PWM_GROUP_ID); 
}

void right(const char *arg)
{
    int pwm; 
    int period = 1000; 
    UNUSED(arg); 

    pwm = 40; 

    int high_time = (period * pwm) / 100;
    int low_time = period - high_time;
    UNUSED(arg); 

    pwm_config_t cfg_no_repeat = {
        low_time,    
        high_time,   
        0,     
        0,     
        true  
    };

   
    uapi_pin_set_mode(PWM_GPIO, PWM_PIN_MODE);
    qidong();
    uapi_gpio_set_val(GPIO1, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(GPIO2, GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(GPIO3, GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(GPIO4, GPIO_LEVEL_LOW);
    uapi_pwm_deinit(); 
    uapi_pwm_init();   
    uapi_pwm_open(PWM_CHANNEL, &cfg_no_repeat); 
    

    uapi_pwm_unregister_interrupt(PWM_CHANNEL);
    
    uapi_pwm_register_interrupt(PWM_CHANNEL, pwm_sample_callback);

    uint8_t channel_id = PWM_CHANNEL; 
    
    uapi_pwm_set_group(PWM_GROUP_ID, &channel_id, 1);
   
    uapi_pwm_start_group(PWM_GROUP_ID); 
}

void left(const char *arg)
{
    int pwm; 
    int period = 1000; 
    UNUSED(arg); 

    pwm = 40; 

    int high_time = (period * pwm) / 100; 
    int low_time = period - high_time;
    UNUSED(arg); 


    pwm_config_t cfg_no_repeat = {
        low_time,    
        high_time,  
        0,    
        0,    
        true   
    };

    
    uapi_pin_set_mode(PWM_GPIO, PWM_PIN_MODE);
    qidong();
    uapi_gpio_set_val(GPIO1, GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(GPIO2, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(GPIO3, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(GPIO4, GPIO_LEVEL_HIGH);
    uapi_pwm_deinit(); 
    uapi_pwm_init();   
    uapi_pwm_open(PWM_CHANNEL, &cfg_no_repeat); 
    
  
    uapi_pwm_unregister_interrupt(PWM_CHANNEL);
 
    uapi_pwm_register_interrupt(PWM_CHANNEL, pwm_sample_callback);

    uint8_t channel_id = PWM_CHANNEL; 
    
    uapi_pwm_set_group(PWM_GROUP_ID, &channel_id, 1);
   
    uapi_pwm_start_group(PWM_GROUP_ID);
}