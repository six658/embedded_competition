/**
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 *
 * Description: ADC Sample Source. \n
 *
 * History: \n
 * 2023-07-06, Create file. \n
 */
#include "pinctrl.h"
#include "soc_osal.h"
#include "adc.h"
#include "adc_porting.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "user_remote.h"
#include "stdio.h"
#include "gpio.h"

#define ADC_AUTO_SAMPLE_TEST_TIMES        1000

uint8_t mode_control[3];
int8_t flag_sw2 = 0;
uint16_t adc_data[4];
uint8_t key_get = 0;

uint8_t read_key(pin_t pin_num)
{
    uint8_t return_num = 3;
    if(uapi_gpio_get_val(pin_num) == GPIO_LEVEL_LOW)    
        {
            osal_msleep(20);
            if(uapi_gpio_get_val(pin_num) == GPIO_LEVEL_LOW) 
            {
                return_num = 1;
            }
            
        }
    if(uapi_gpio_get_val(pin_num) == GPIO_LEVEL_HIGH)    
        {
            osal_msleep(20);
            if(uapi_gpio_get_val(pin_num) == GPIO_LEVEL_HIGH) 
            {
                flag_sw2 = 0;
                return_num = 0;
            }
        }
    return return_num;
}



char buff[100];
adc_scan_config_t config = {
        .type = 0,
        .freq = 1,
};

bool error = 1;

void test_adc_callback(uint8_t ch, uint32_t *buffer, uint32_t length, bool *next) 
{ 
    adc_data[ch] = buffer[0];
    //osal_printk("callback\r\n");
    if (ch == 3)
    {
        sprintf(buff,"%dcontrol:%d,adc1:%dmv,adc2:%dmv,adc3:%dmv,adc4:%dmv,%d\r\n",
                drone_num[0]-1,key_get,adc_data[0],adc_data[1],adc_data[2],adc_data[3],mode_user);
        key_get = 0;
       
       // osal_printk(buff);
       if(mode_user!=2){
        sle_uart_client_read_int_handler(buff,strlen(buff),error);
        sprintf(buff,"%dcontrol:%d,adc1:%dmv,adc2:%dmv,adc3:%dmv,adc4:%dmv,%d\r\n",
                drone_num[1]-1,key_get,adc_data[0],adc_data[1],adc_data[2],adc_data[3],mode_user);
        sle_uart_client_read_int_handler(buff,strlen(buff),error);
        sprintf(buff,"%dcontrol:%d,adc1:%dmv,adc2:%dmv,adc3:%dmv,adc4:%dmv,%d\r\n",
                drone_num[2]-1,key_get,adc_data[0],adc_data[1],adc_data[2],adc_data[3],mode_user);
        sle_uart_client_read_int_handler(buff,strlen(buff),error);
        memset(buff,0,100);
       }
       else {
        sprintf(buff,"%d,wx_control = %d\r\n",drone_num[0]-1,wx_control);
       // osal_printk(buff);
        key_get = 0;
        sle_uart_client_read_int_handler(buff,strlen(buff),error);
         sprintf(buff,"%d,wx_control = %d\r\n",drone_num[1]-1,wx_control);
        sle_uart_client_read_int_handler(buff,strlen(buff),error);
        sprintf(buff,"%d,wx_control = %d\r\n",drone_num[2]-1,wx_control);
        sle_uart_client_read_int_handler(buff,strlen(buff),error);
       }

    }
}

static void adc_get(uint8_t ADC_CHANNEL)
{
    uapi_adc_auto_scan_ch_enable(ADC_CHANNEL, config, test_adc_callback);
    uapi_adc_auto_scan_ch_disable(ADC_CHANNEL);
}

void *joystick_task(const char *arg)
{
   UNUSED(arg);
    osal_printk("start adc sample test");
    uapi_adc_init(ADC_CLOCK_500KHZ);
    uapi_adc_power_en(AFE_SCAN_MODE_MAX_NUM, true);

    uapi_pin_set_mode(0, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_pull(0, PIN_PULL_TYPE_UP);
    uapi_gpio_set_dir(0, GPIO_DIRECTION_INPUT);

    while (1)
    {
        if(read_key(0) == 1 && flag_sw2 == 0)
        {
            flag_sw2 = 1;
            key_get = 1;
        }
        for(int i = 0;i < 4;i++)
        {
            adc_get(i);
        }
        
        
        osal_msleep(500);
    }
    
    return NULL;

}

