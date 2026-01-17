#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifiiot_errno.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "hi_adc.h"
#include "blue.h"
hi_u16 value;
char If_Person=22;

void PERSON_TASK(void)
{
     GpioInit();
     IoSetFunc(WIFI_IOT_IO_NAME_GPIO_14, WIFI_IOT_IO_FUNC_GPIO_14_GPIO);
     GpioSetDir(WIFI_IOT_IO_NAME_GPIO_14, WIFI_IOT_GPIO_DIR_OUT);

    while(1){
        hi_adc_read(HI_ADC_CHANNEL_6, &value, HI_ADC_EQU_MODEL_4, HI_ADC_CUR_BAIS_DEFAULT, 0);
        osDelay(10);
        //printf("%d\r\n",value);
        if(Person_state==8){

            if(value>500){
               GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_14, 0);
                If_Person=11;
               }else{
                 GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_14, 1);
               If_Person=10;
                }
     
        }else{
          GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_14, 1);
          If_Person=10;
        }
      osDelay(10);

    }

}
// APP_FEATURE_INIT(PERSON_TASK);