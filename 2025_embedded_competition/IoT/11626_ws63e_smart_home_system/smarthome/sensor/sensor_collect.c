#include "pinctrl.h"
#include "adc.h"
#include "adc_porting.h"
#include "common_def.h"
#include "soc_osal.h"
#include "app_init.h"
#include "tcxo.h"
#include "math.h"
#include "gpio.h"
#include "hal_gpio.h"
#include "pwm.h"
#include "sensor_collect.h"
#include "pwm_demo.h"
#include "ws2812.h"
#include "uart_key.h"
#define  WS2812B_CNT 30
#define PWM_GROUP_ID 1

#define YUZHI                           20

void LED_task(char *led)
{
    if(strcmp(led,"ON")==0)
    {
        osal_printk("led_on\r\n");
        uint32_t grb_data[WS2812B_CNT];
        for (int i = 0; i < WS2812B_CNT; i++) {
        grb_data[i] = 0xFFFFFF;  // 每个 LED 都设置颜色     
        }
        ws2812b_send_color_8(grb_data);
    }
    if(strcmp(led,"OFF")==0){
        uint32_t led_colors[WS2812B_CNT] = {0};
        {
            ws2812b_send_color_8(led_colors);
        }
        osal_printk("led_off\r\n");
    }
}

uint32_t adc_task(adc_msg *msg)
{
    osal_printk("start adc sample\r\n");
    uint8_t adc_channel1 = 4;           //烟雾传感器
    uint8_t adc_channel2 = 3;           //光照
    uint8_t adc_channel3 = 5;           //雨水
    uint16_t voltage = 0;
    uint16_t voltage1 = 0;
    uint16_t voltage2 = 0;
    adc_port_read(adc_channel1, &voltage);
    adc_port_read(adc_channel2, &voltage1);
    adc_port_read(adc_channel3, &voltage2);
    osal_printk("voltage1: %d mv\r\n", voltage);
    osal_printk("voltage2: %d mv\r\n", voltage1);
    osal_printk("voltage3: %d mv\r\n", voltage2);
    float Vg=voltage*0.001;
    float yushui=voltage2;
    float nongdu=Vg/3.3*100;
    msg->CO2=nongdu;
    float light_vg=(voltage1*0.001);
    msg->light=10*pow((4*(3.3-light_vg)/light_vg),(10/7));
    uapi_pin_set_mode(14,0);
    uapi_gpio_set_dir(14,GPIO_DIRECTION_INPUT);
    uint32_t ret=uapi_gpio_get_val(14);
    osal_printk("%d\r\n",ret);
    if(key==0)
    {
    if(msg->light<=100)
    {
        LED_task("ON");
        strcpy(msg->LED, "ON");
    }
    else
    {
        LED_task("OFF");
        strcpy(msg->LED, "OFF");
    }
    if(nongdu>=YUZHI)
    {
        strcpy(msg->beep, "ON");
        pwm_task(msg->beep);
    }
    else
    {
        strcpy(msg->beep, "OFF");
        pwm_task(msg->beep);
    }
    if(yushui<=1000)
    {
        strcpy(msg->SW1, "OFF");
        Sg92R4Task("OFF");
    }
    else
    {
        strcpy(msg->SW1, "ON");
        Sg92R4Task("ON");
    }
    strcpy(msg->fan, "OFF");
    fan_task(msg->fan);
    }
    return 0;   
}
