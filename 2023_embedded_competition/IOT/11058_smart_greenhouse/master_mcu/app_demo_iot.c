/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <stdio.h>
#include <hi_task.h>
#include <string.h>
#include <hi_wifi_api.h>
#include <hi_mux.h>
#include <hi_io.h>
#include <hi_gpio.h>
#include "iot_config.h"
#include "iot_log.h"
#include "iot_main.h"
#include "iot_profile.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "soil_sensor.h"
#include "iot_gpio_ex.h"
#include <unistd.h>
#include "STH30.h"
#include "hi_i2c.h"
#include <stdint.h>
#include "iot_i2c.h"
#include "iot_errno.h"
#include "iot_watchdog.h"
#include "hi_errno.h"
#include "GY20.h"
#include "GSM.h"
#include "pwm.h"
#include <SC16IS7xx.h>
#include "SC16IS7xxConf.h"
#include "cJSON.h"
#define I2C_DATA_RATE  (400 * 1000)  // 400K
uint32_t Tem;
uint32_t Tem_a;
uint32_t Hum;
uint32_t Hum_a;
float Tem_point_a,Hum_point_a;
float Tem_point_b,Hum_point_b;
float Tem_point,Hum_point;
uint32_t Light;
osThreadId_t data_id;
uint16_t suitable_temp=60;
uint16_t suitable_co2=30;
uint16_t suitable_humid=80;
uint16_t suitable_soil_temp=30;
uint16_t suitable_soil_humid=40;
uint16_t suitable_light=400;

uint16_t dimming[11]={0,6,17,22,29,35,58,67,87,92,100};




/* attribute initiative to report */
#define TAKE_THE_INITIATIVE_TO_REPORT
#define ONE_SECOND                          (1000)
/* oc request id */
#define CN_COMMADN_INDEX         "commands/request_id="
#define WECHAT_SUBSCRIBE_LIGHT         "light"
#define WECHAT_SUBSCRIBE_fan            "fan"
#define WECHAT_SUBSCRIBE_pole            "pole"
#define WECHAT_SUBSCRIBE_lightfilm        "lightfilm"
#define WECHAT_SUBSCRIBE_time            "time"
#define WECHAT_SUBSCRIBE_temperatureup         "temperatureup"
#define WECHAT_SUBSCRIBE_temperaturedown     "temperaturedown"
#define WECHAT_SUBSCRIBE_humidityup           "humidityup"
#define WECHAT_SUBSCRIBE_humiditydown           "humiditydown"
#define WECHAT_SUBSCRIBE_co2down             "co2down"
#define WECHAT_SUBSCRIBE_co2up                "co2up"
#define WECHAT_SUBSCRIBE_light_intensitydown                "light_intensitydown"
#define WECHAT_SUBSCRIBE_light_intensityup                "light_intensityup"
#define WECHAT_SUBSCRIBE_phdown                 "phdown"
#define WECHAT_SUBSCRIBE_phup                 "phup"
#define WECHAT_SUBSCRIBE_soilhumiditydown                 "soilhumiditydown"
#define WECHAT_SUBSCRIBE_tuhumidityup                "tuhumidityup"
#define WECHAT_SUBSCRIBE_tutemperaturedown                 "tutemperaturedown"
#define WECHAT_SUBSCRIBE_tutemperatureup                "tutemperatureup"
#define WECHAT_SUBSCRIBE_advance                "advance"
#define WECHAT_SUBSCRIBE_left                 "left"
#define WECHAT_SUBSCRIBE_stop                 "stop"
#define WECHAT_SUBSCRIBE_right                "right"
#define WECHAT_SUBSCRIBE_back                 "back"
#define WECHAT_SUBSCRIBE_water                "water"  
#define WECHAT_SUBSCRIBE_LIGHT_ON_STATE                 "1"
#define WECHAT_SUBSCRIBE_LIGHT_OFF_STATE                "0"
#define WECHAT_SUBSCRIBE_forward_ON_STATE                "1"
#define WECHAT_SUBSCRIBE_forward_OFF_STATE                "0"
#define WECHAT_SUBSCRIBE_fan_ON_STATE                "1"
#define WECHAT_SUBSCRIBE_fan_OFF_STATE                "0"
#define WECHAT_SUBSCRIBE_pole_ON_STATE                "1"
#define WECHAT_SUBSCRIBE_pole_OFF_STATE                "0"
#define WECHAT_SUBSCRIBE_water_ON_STATE                "1"
#define WECHAT_SUBSCRIBE_water_OFF_STATE                "0"

int i=0,controlactionn=0;
int g_ligthStatus = -1;
int g_forwardStatus=-1;
int g_fanStatus=-1;
int g_poleStatus=-1;
int g_waterStatus=-1;
int hours=0;
uint8_t push_pole=0;//推杆状态
uint8_t push_pole_bit=0;//自动与手动标志位：0是自动状态；1是手动状态
uint8_t fan_bit=0;//风扇标志位：0是自动状态；1是手动状态；
typedef void (*FnMsgCallBack)(hi_gpio_value val);

typedef struct FunctionCallback {
    hi_bool  stop;
    hi_u32 conLost;
    hi_u32 queueID;
    hi_u32 iotTaskID;
    FnMsgCallBack    msgCallBack;
}FunctionCallback;
FunctionCallback g_functinoCallback;

/* CPU Sleep time Set
unsigned int TaskMsleep(unsigned int ms)
{
    if (ms <= 0) {
        return HI_ERR_FAILURE;
    }
    return hi_sleep((hi_u32)ms);
} */
uint16_t ph_num[3]={0,};
uint16_t average_ph=0;
uint16_t humides[3]={0,};
uint16_t average_humides=0;
uint16_t atomes[3]={0,};
uint16_t average_atomes=0;
uint16_t co2_1=0;
uint16_t co2_2=0;
uint16_t co2=0;
osSemaphoreId_t semp_id;
osThreadId_t  data_id;
#define BUFFER_SIZE 1U
void I2C_INIT()
{
    IoSetFunc(0, HI_IO_FUNC_GPIO_0_I2C1_SDA);
    IoSetFunc(1, HI_IO_FUNC_GPIO_1_I2C1_SCL);
    //IoTI2cInit(HI_I2C_IDX_0, I2C_DATA_RATE);
   // IoTI2cSetBaudrate(HI_I2C_IDX_0,I2C_DATA_RATE);
    IoTI2cInit(HI_I2C_IDX_1, I2C_DATA_RATE);
    IoTI2cSetBaudrate(HI_I2C_IDX_1,I2C_DATA_RATE);
     IoSetFunc(HI_IO_NAME_GPIO_9, HI_IO_FUNC_GPIO_9_I2C0_SCL);
    IoSetFunc(HI_IO_NAME_GPIO_10, HI_IO_FUNC_GPIO_10_I2C0_SDA);
    IoTI2cInit(HI_I2C_IDX_0, I2C_DATA_RATE);
    IoTI2cSetBaudrate(HI_I2C_IDX_0,I2C_DATA_RATE);
}



static void DeviceConfigInit(hi_gpio_value val)
{
    hi_io_set_func(HI_IO_NAME_GPIO_2, HI_IO_FUNC_GPIO_2_GPIO);
    hi_gpio_set_dir(HI_GPIO_IDX_2, HI_GPIO_DIR_OUT);
    hi_gpio_set_ouput_val(HI_GPIO_IDX_2, val);
}

static int  DeviceMsgCallback(FnMsgCallBack msgCallBack)
{
    g_functinoCallback.msgCallBack = msgCallBack;
    return 0;
}

static void wechatControlDeviceMsg(hi_gpio_value val)
{
    DeviceConfigInit(val);
}
static void wechatControlDeviceMsg1(int ans)
{
  switch (ans)
  {
  case 1:   controlactionn=1;  break;
  case 2:   controlactionn=2;  break;
  case 3:   controlactionn=3;  break;
  case 4:   controlactionn=4;  break;
  case 5:   controlactionn=5;  break;
  case 6:   controlactionn=6;  break;
  case 7:   controlactionn=7;  break;
  default:  controlactionn=0;  break;
  }
}

// < this is the callback function, set to the mqtt, and if any messages come, it will be called
// < The payload here is the json string
static void DemoMsgRcvCallBack(int qos, const char *topic, const char *payload)
{
    IOT_LOG_DEBUG("RCVMSG:QOS:%d TOPIC:%s PAYLOAD:%s\r\n", qos, topic, payload);
    /* 云端下发命令后，板端的操作处理 */
    if (strstr(payload, WECHAT_SUBSCRIBE_LIGHT) != NULL) {
            wechatControlDeviceMsg(HI_GPIO_VALUE1);
            printf("\n str2 is : %s \n", payload);
             cJSON *root = cJSON_Parse(payload);
            if (root == NULL) {
                printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
                return 1;
            }
            
            cJSON *light = cJSON_GetObjectItem(root, "light");
            if (light == NULL) {
                printf("Error getting 'light' item from JSON\n");
                cJSON_Delete(root);
            }
            
            int light_value = light->valueint;
            printf("The value of 'light' is: %d\n", light_value);
            
            cJSON_Delete(root);
            // printf(typeof(payload));
            // int length = sizeof(payload);
            // printf("\n length is %d \n", length);
            // printf("\n str22 is %s \n", payload[length-1])
            // printf(payload->light);
        
    }


     if (strstr(payload, WECHAT_SUBSCRIBE_time) != NULL) {
            printf("\n str2 is : %s \n", payload);
             cJSON *root = cJSON_Parse(payload);
            if (root == NULL) {
                printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
                return 1;
            }
            
            cJSON *time = cJSON_GetObjectItem(root, "time");
            if (time == NULL) {
                printf("Error getting 'time' item from JSON\n");
                cJSON_Delete(root);
            }
            
            int time_value = time->valueint;
            printf("The value of 'time' is: %d\n", time_value);
            cJSON_Delete(root);
            hours=time_value;
            if(push_pole_bit==0)
          { 
          if(push_pole==0)
            {
            if(time_value>6&time_value<18)
            {

                IoTGpioSetOutputVal(7, IOT_GPIO_VALUE1);
                IoTGpioSetOutputVal(8, IOT_GPIO_VALUE0);
                osDelay(100);
                IoTGpioSetOutputVal(7, IOT_GPIO_VALUE0);
                IoTGpioSetOutputVal(8, IOT_GPIO_VALUE0);
                push_pole=1;
            }}
            if(push_pole==1)
            {
                if(time_value<6|time_value>18)
                {
                IoTGpioSetOutputVal(7, IOT_GPIO_VALUE0);
                IoTGpioSetOutputVal(8, IOT_GPIO_VALUE1);
                osDelay(100);
                IoTGpioSetOutputVal(7, IOT_GPIO_VALUE0);
                IoTGpioSetOutputVal(8, IOT_GPIO_VALUE0);
                push_pole==0;
                }
            }} 

            // printf(typeof(payload));
            // int length = sizeof(payload);
            // printf("\n length is %d \n", length);
            // printf("\n str22 is %s \n", payload[length-1])
            // printf(payload->light);
        
    }

        if (strstr(payload, WECHAT_SUBSCRIBE_fan) != NULL) {
            fan_bit=!fan_bit;
        if (strstr(payload, WECHAT_SUBSCRIBE_fan_OFF_STATE) != NULL) {
            hi_io_set_func(HI_IO_NAME_GPIO_13, 4);
            hi_gpio_set_dir(HI_GPIO_IDX_13, HI_GPIO_DIR_OUT);
            hi_gpio_set_ouput_val(HI_GPIO_IDX_13, 0);
            g_fanStatus = HI_FALSE;
        } else {
            hi_io_set_func(HI_IO_NAME_GPIO_13, 4);
            hi_gpio_set_dir(HI_GPIO_IDX_13, HI_GPIO_DIR_OUT);
            hi_gpio_set_ouput_val(HI_GPIO_IDX_13, 1);
            g_fanStatus = HI_TRUE;
        }

    }
        if (strstr(payload, WECHAT_SUBSCRIBE_pole) != NULL) {
            push_pole_bit=!push_pole_bit;
        if (strstr(payload, WECHAT_SUBSCRIBE_pole_OFF_STATE) != NULL) {
            


            IoTGpioSetOutputVal(7, IOT_GPIO_VALUE0);
                IoTGpioSetOutputVal(8, IOT_GPIO_VALUE1);
                osDelay(200);
                IoTGpioSetOutputVal(7, IOT_GPIO_VALUE0);
                IoTGpioSetOutputVal(8, IOT_GPIO_VALUE0);
                push_pole==0;
            g_poleStatus = HI_FALSE;
        } else {
            

            IoTGpioSetOutputVal(7, IOT_GPIO_VALUE1);
                IoTGpioSetOutputVal(8, IOT_GPIO_VALUE0);
                osDelay(200);
                IoTGpioSetOutputVal(7, IOT_GPIO_VALUE0);
                IoTGpioSetOutputVal(8, IOT_GPIO_VALUE0);
                push_pole==1;
            g_poleStatus = HI_TRUE;
        }
    }


     if (strstr(payload, WECHAT_SUBSCRIBE_water) != NULL) {
        if (strstr(payload, WECHAT_SUBSCRIBE_water_OFF_STATE) != NULL) {
            wechatControlDeviceMsg(HI_GPIO_VALUE0);
            g_waterStatus = HI_FALSE;
        } else {
            wechatControlDeviceMsg(HI_GPIO_VALUE1);
            g_waterStatus = HI_TRUE;
        }
    }

    if (strstr(payload, WECHAT_SUBSCRIBE_lightfilm) != NULL) {
            printf("\n str2 is : %s \n", payload);
             cJSON *root = cJSON_Parse(payload);
            if (root == NULL) {
                printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
                // return 1;
            }
            cJSON *lightfilm = cJSON_GetObjectItem(root, "lightfilm");
            if (lightfilm == NULL) 
            {
                printf("Error getting 'lightfilm' item from JSON\n");
                cJSON_Delete(root);
            }
            int lightfilm_value =lightfilm->valueint;
            printf("The value of 'lightfilm' is: %d\n", lightfilm_value);
        PWM(5,dimming[lightfilm_value/10],50);
            cJSON_Delete(root);    
    } 
     
    if (strstr(payload, WECHAT_SUBSCRIBE_temperatureup) != NULL) {
            printf("\n str2 is : %s \n", payload);
             cJSON *root = cJSON_Parse(payload);
            if (root == NULL) {
                printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
                return 1;
            }
            
            cJSON *temperatureup = cJSON_GetObjectItem(root, "temperatureup");
            if (temperatureup == NULL) {
                printf("Error getting 'temperatureup' item from JSON\n");
                cJSON_Delete(root);
            }
            
            int temperatureup_value = temperatureup->valueint;
            printf("The value of 'temperatureup' is: %d\n", temperatureup_value);
            
            cJSON_Delete(root);
            // printf(typeof(payload));
            // int length = sizeof(payload);
            // printf("\n length is %d \n", length);
            // printf("\n str22 is %s \n", payload[length-1])
            // printf(payload->light);
        
    } 


    if (strstr(payload, WECHAT_SUBSCRIBE_temperaturedown) != NULL) {
            printf("\n str2 is : %s \n", payload);
             cJSON *root = cJSON_Parse(payload);
            if (root == NULL) {
                printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
                return 1;
            }
            cJSON *temperaturedown = cJSON_GetObjectItem(root, "temperaturedown");
            if (temperaturedown == NULL) 
            {
                printf("Error getting 'temperaturedown' item from JSON\n");
                cJSON_Delete(root);
            }
            int temperaturedown_value =temperaturedown->valueint;
            printf("The value of 'temperaturedown' is: %d\n", temperaturedown_value);
            cJSON_Delete(root);    
    } 


        if (strstr(payload, WECHAT_SUBSCRIBE_humidityup) != NULL) {
            printf("\n str2 is : %s \n", payload);
             cJSON *root = cJSON_Parse(payload);
            if (root == NULL) {
                printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
                return 1;
            }
            cJSON *humidityup = cJSON_GetObjectItem(root, "humidityup");
            if (humidityup == NULL) 
            {
                printf("Error getting 'humidityup' item from JSON\n");
                cJSON_Delete(root);
            }
            int humidityup_value =humidityup->valueint;
            
            
            
            printf("The value of 'humidityup' is: %d\n", humidityup_value);
            cJSON_Delete(root);    
    } 

    //     if (strstr(payload, WECHAT_SUBSCRIBE_humiditydown) != NULL) {
    //         printf("\n str2 is : %s \n", payload);
    //          cJSON *root = cJSON_Parse(payload);
    //         if (root == NULL) {
    //             printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
    //             return 1;
    //         }
    //         cJSON *humiditydown = cJSON_GetObjectItem(root, "humiditydown");
    //         if (humiditydown == NULL) 
    //         {
    //             printf("Error getting 'humiditydown' item from JSON\n");
    //             cJSON_Delete(root);
    //         }
    //         int humiditydown_value =humiditydown->valueint;
    //         printf("The value of 'humiditydown' is: %d\n", humiditydown_value);
    //         cJSON_Delete(root);    
    // } 

    //     if (strstr(payload, WECHAT_SUBSCRIBE_co2down) != NULL) {
    //         printf("\n str2 is : %s \n", payload);
    //          cJSON *root = cJSON_Parse(payload);
    //         if (root == NULL) {
    //             printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
    //             return 1;
    //         }
    //         cJSON *co2down = cJSON_GetObjectItem(root, "co2down");
    //         if (co2down == NULL) 
    //         {
    //             printf("Error getting 'co2down' item from JSON\n");
    //             cJSON_Delete(root);
    //         }
    //         int co2down_value =co2down->valueint;
    //         printf("The value of 'co2down' is: %d\n", co2down_value);
    //         cJSON_Delete(root);    
    // } 

    //     if (strstr(payload, WECHAT_SUBSCRIBE_co2up) != NULL) {
    //         printf("\n str2 is : %s \n", payload);
    //          cJSON *root = cJSON_Parse(payload);
    //         if (root == NULL) {
    //             printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
    //             return 1;
    //         }
    //         cJSON *co2up = cJSON_GetObjectItem(root, "co2up");
    //         if (co2up == NULL) 
    //         {
    //             printf("Error getting 'co2up' item from JSON\n");
    //             cJSON_Delete(root);
    //         }
    //         int co2up_value =co2up->valueint;
    //         printf("The value of 'co2up' is: %d\n", co2up_value);
    //         cJSON_Delete(root);    
    // } 

    //     if (strstr(payload, WECHAT_SUBSCRIBE_light_intensitydown) != NULL) {
    //         printf("\n str2 is : %s \n", payload);
    //          cJSON *root = cJSON_Parse(payload);
    //         if (root == NULL) {
    //             printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
    //             return 1;
    //         }
    //         cJSON *light_intensitydown = cJSON_GetObjectItem(root, "light_intensitydown");
    //         if (light_intensitydown == NULL) 
    //         {
    //             printf("Error getting 'light_intensitydown' item from JSON\n");
    //             cJSON_Delete(root);
    //         }
    //         int light_intensitydown_value =light_intensitydown->valueint;
    //         printf("The value of 'light_intensitydown' is: %d\n", light_intensitydown_value);
    //         cJSON_Delete(root);    
    // } 


    //     if (strstr(payload, WECHAT_SUBSCRIBE_light_intensityup) != NULL) {
    //         printf("\n str2 is : %s \n", payload);
    //          cJSON *root = cJSON_Parse(payload);
    //         if (root == NULL) {
    //             printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
    //             return 1;
    //         }
    //         cJSON *light_intensityup = cJSON_GetObjectItem(root, "light_intensityup");
    //         if (light_intensityup == NULL) 
    //         {
    //             printf("Error getting 'light_intensityup' item from JSON\n");
    //             cJSON_Delete(root);
    //         }
    //         int light_intensityup_value =light_intensityup->valueint;
    //         printf("The value of 'light_intensityup' is: %d\n", light_intensityup_value);
    //         cJSON_Delete(root);    
    // } 


    //     if (strstr(payload, WECHAT_SUBSCRIBE_phdown ) != NULL) {
    //         printf("\n str2 is : %s \n", payload);
    //          cJSON *root = cJSON_Parse(payload);
    //         if (root == NULL) {
    //             printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
    //             return 1;
    //         }
    //         cJSON *phdown = cJSON_GetObjectItem(root, "phdown");
    //         if (phdown == NULL) 
    //         {
    //             printf("Error getting 'phdown' item from JSON\n");
    //             cJSON_Delete(root);
    //         }
    //         int phdown_value =phdown->valueint;
    //         printf("The value of 'phdown' is: %d\n", phdown_value);
    //         cJSON_Delete(root);    
    // } 


    //     if (strstr(payload, WECHAT_SUBSCRIBE_phup ) != NULL) {
    //         printf("\n str2 is : %s \n", payload);
    //          cJSON *root = cJSON_Parse(payload);
    //         if (root == NULL) {
    //             printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
    //             return 1;
    //         }
    //         cJSON *phup = cJSON_GetObjectItem(root, "phup");
    //         if (phup == NULL) 
    //         {
    //             printf("Error getting 'phup' item from JSON\n");
    //             cJSON_Delete(root);
    //         }
    //         int phup_value =phup->valueint;
    //         printf("The value of 'phup' is: %d\n", phup_value);
    //         cJSON_Delete(root);    
    // } 


    //     if (strstr(payload, WECHAT_SUBSCRIBE_soilhumiditydown) != NULL) {
    //         printf("\n str2 is : %s \n", payload);
    //          cJSON *root = cJSON_Parse(payload);
    //         if (root == NULL) {
    //             printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
    //             return 1;
    //         }
    //         cJSON *soilhumiditydown = cJSON_GetObjectItem(root, "soilhumiditydown");
    //         if (soilhumiditydown == NULL) 
    //         {
    //             printf("Error getting 'soilhumiditydown' item from JSON\n");
    //             cJSON_Delete(root);
    //         }
    //         int soilhumiditydown_value =soilhumiditydown->valueint;
    //         printf("The value of 'soilhumiditydown' is: %d\n", soilhumiditydown_value);
    //         cJSON_Delete(root);    
    // } 


    //     if (strstr(payload, WECHAT_SUBSCRIBE_tuhumidityup) != NULL) {
    //         printf("\n str2 is : %s \n", payload);
    //          cJSON *root = cJSON_Parse(payload);
    //         if (root == NULL) {
    //             printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
    //             return 1;
    //         }
    //         cJSON *tuhumidityup = cJSON_GetObjectItem(root, "tuhumidityup");
    //         if (tuhumidityup == NULL) 
    //         {
    //             printf("Error getting 'tuhumidityup' item from JSON\n");
    //             cJSON_Delete(root);
    //         }
    //         int tuhumidityup_value =tuhumidityup->valueint;
    //         printf("The value of 'tuhumidityup' is: %d\n", tuhumidityup_value);
    //         cJSON_Delete(root);    
    // } 



    //     if (strstr(payload, WECHAT_SUBSCRIBE_tutemperaturedown ) != NULL) {
    //         printf("\n str2 is : %s \n", payload);
    //          cJSON *root = cJSON_Parse(payload);
    //         if (root == NULL) {
    //             printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
    //             return 1;
    //         }
    //         cJSON *tutemperaturedown = cJSON_GetObjectItem(root, "tutemperaturedown");
    //         if (tutemperaturedown == NULL) 
    //         {
    //             printf("Error getting 'tutemperaturedown' item from JSON\n");
    //             cJSON_Delete(root);
    //         }
    //         int tutemperaturedown_value =tutemperaturedown->valueint;
    //         printf("The value of 'tutemperaturedown' is: %d\n", tutemperaturedown_value);
    //         cJSON_Delete(root);    
    // } 


    //     if (strstr(payload, WECHAT_SUBSCRIBE_tutemperatureup ) != NULL) {
    //         printf("\n str2 is : %s \n", payload);
    //          cJSON *root = cJSON_Parse(payload);
    //         if (root == NULL) {
    //             printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
    //             return 1;
    //         }
    //         cJSON *tutemperatureup = cJSON_GetObjectItem(root, "tutemperatureup");
    //         if (tutemperatureup == NULL) 
    //         {
    //             printf("Error getting 'tutemperatureup' item from JSON\n");
    //             cJSON_Delete(root);
    //         }
    //         int tutemperatureup_value =tutemperatureup->valueint;
    //         printf("The value of 'tutemperatureup' is: %d\n", tutemperatureup_value);
    //         cJSON_Delete(root);    
    // } 

    return HI_NULL;
}
/* publish sample */
hi_void IotPublishSample(void)
{
    /* reported attribute */
    WeChatProfile weChatProfile = {
        .subscribeType = "type",
        .status.subState = "state",
        .status.subReport = "reported",
        .status.reportVersion = "version",
        .status.Token = "clientToken",
        /* report motor */
        .reportAction.subDeviceActionMotor = "motor",
        .reportAction.motorActionStatus = i, /* 0 : motor off */
        /* report temperature */
        .reportAction.subDeviceActionTemperature = "temperature",
        .reportAction.temperatureData = (int)(Tem_point-10), /* 30 :temperature data */
        /* report tutemperature */
        .reportAction.subDeviceActiontuTemperature = "tutemperature",
        .reportAction.tutemperatureData = average_atomes, /* 30 :tutemperature data */
        /* report humidity */
        .reportAction.subDeviceActionHumidity = "humidity",
        .reportAction.humidityActionData = (int)(Hum_point), /* humidity data */
        .reportAction.subDeviceActionco2 = "co2",
        .reportAction.co2Data = co2*10, /* 60 : light_intensity */
       

        /* report tuhumidity */
        .reportAction.subDeviceActiontuHumidity = "tuhumidity",
        .reportAction.tuhumidityActionData = average_humides, /* tuhumidity data */

        /* report ph_intensity */
        .reportAction.subDeviceActionph = "ph",
        .reportAction.phData = average_ph, /* ph data */
        /* report light_intensity */
        .reportAction.subDeviceActionLightIntensity = "light_intensity",
        .reportAction.lightIntensityActionData = Light, /* 60 : light_intensity */
    };

    /* report light */
    if (g_ligthStatus == HI_TRUE) {
        weChatProfile.reportAction.subDeviceActionLight = "light";
        weChatProfile.reportAction.lightActionStatus = 1; /* 1: light on */
    } else if (g_ligthStatus == HI_FALSE) {
        weChatProfile.reportAction.subDeviceActionLight = "light";
        weChatProfile.reportAction.lightActionStatus = 0; /* 0: light off */
    } else {
        weChatProfile.reportAction.subDeviceActionLight = "light";
        weChatProfile.reportAction.lightActionStatus = 0; /* 0: light off */
    }
    if (g_fanStatus == HI_TRUE) {
      weChatProfile.reportAction.subDeviceActionfan = "fan";
       weChatProfile.reportAction.fanActionStatus = 1; /* 1: light on */
      } else if (g_fanStatus == HI_FALSE) {
       weChatProfile.reportAction.subDeviceActionfan = "fan";
       weChatProfile.reportAction.fanActionStatus = 0; /* 0: light off */
      } else {
       weChatProfile.reportAction.subDeviceActionfan = "fan";
       weChatProfile.reportAction.fanActionStatus = 0; /* 0: light off */
      }

       if (g_waterStatus == HI_TRUE) {
       weChatProfile.reportAction.subDeviceActionwater = "water";
       weChatProfile.reportAction.waterActionStatus = 1; /* 1: light on */
       } else if (g_waterStatus == HI_FALSE) {
       weChatProfile.reportAction.subDeviceActionwater = "water";
       weChatProfile.reportAction.waterActionStatus = 0; /* 0: light off */
       } else {
       weChatProfile.reportAction.subDeviceActionwater = "water";
       weChatProfile.reportAction.waterActionStatus = 0; /* 0: light off */
       }
      if (g_poleStatus == HI_TRUE) {
       weChatProfile.reportAction.subDeviceActionpole = "pole";
       weChatProfile.reportAction.poleActionStatus = 1; /* 1: light on */
       } else if (g_poleStatus == HI_FALSE) {
       weChatProfile.reportAction.subDeviceActionpole = "pole";
       weChatProfile.reportAction.poleActionStatus = 0; /* 0: light off */
       } else {
       weChatProfile.reportAction.subDeviceActionpole = "pole";
       weChatProfile.reportAction.poleActionStatus = 0; /* 0: light off */
      }
     if (g_forwardStatus == HI_TRUE) {
        weChatProfile.reportAction.subDeviceActionforward = "forward";
        weChatProfile.reportAction.forwardActionStatus = 1; /* 1: light on */
    } else if (g_forwardStatus == HI_FALSE) {
        weChatProfile.reportAction.subDeviceActionforward = "forward";
        weChatProfile.reportAction.forwardActionStatus = 0; /* 0: light off */
    } else {
        weChatProfile.reportAction.subDeviceActionforward = "forward";
        weChatProfile.reportAction.forwardActionStatus = 0; /* 0: light off */
    }
    
    /* profile report */
    IoTProfilePropertyReport(CONFIG_USER_ID, &weChatProfile);
}
void TemTestTask()
{
    I2C_INIT();
    GY20_Init();
    SGP_init();
    Uart2Init(9600);
    Uart1Init(9600);
    sc16is7xxInit(9600,1);
    sc16is7xxInit(9600,0);
    PWM_init(14,5);
    //PWM_init(13,4);
    IoTGpioInit(2);
    IoTGpioSetDir(2, IOT_GPIO_DIR_OUT);
    IoTGpioInit(7);
    IoTGpioSetDir(7, IOT_GPIO_DIR_OUT);
    IoTGpioInit(8);
    IoTGpioSetDir(8, IOT_GPIO_DIR_OUT);
    IoTGpioSetOutputVal(2, 0);
    IoTGpioSetOutputVal(7, 0);
    IoTGpioSetOutputVal(8, 0);

    IoTGpioInit(13);
    IoTGpioSetDir(13, IOT_GPIO_DIR_OUT);
    IoTGpioSetOutputVal(13, 0);
   }

// < this is the demo main task entry,here we will set the wifi/cjson/mqtt ready and
// < wait if any work to do in the while
static hi_void *DemoEntry(const char *arg)
{
    uint8_t i=0;
    WifiStaReadyWait();
    cJsonInit();
    IoTMain();
    /* 云端下发回调 */
    IoTSetMsgCallback(DemoMsgRcvCallBack);
    /* 主动上报 */
#ifdef TAKE_THE_INITIATIVE_TO_REPORT
    while (1) {
        
       UartTask_ph(ph_num,&average_ph);
     GY_GetData(&Light);
        STH_GetData(&Tem,&Hum,&Tem_a,&Hum_a);
        UartTask_tem_humid(humides,atomes,&average_humides,&average_atomes);
        SGP_DetMeasureResult(&co2_1);
        printf("co2_1=%d\n",co2_1);
        SGP_DetMeasureResult_B(&co2_2);
     //   printf("co2_2=%d\n",co2_2);
        co2=co2_1;//(co2_1+co2_2)/2;
     //   printf("co2=%d\n",co2);

     //   printf("Light:%d\n",Light);
        

        Tem_point_a=175.0*(float)Tem/65535.0-45.0 ;
        Hum_point_a=100.0*(float)Hum/65535.0;
        Tem_point_b=175.0*(float)Tem_a/65535.0-45.0 ;
        Hum_point_b=100.0*(float)Hum_a/65535.0;
        Tem_point=Tem_point_a*10;//10*(Tem_point_a+Tem_point_b)/2;
        Hum_point=Hum_point_a*10;//10*(Hum_point_a+Hum_point_b)/2;
        printf("Tem_a:%f\n",Tem_point_a);
        printf("Tem_b:%f\n",Tem_point_b);
        printf("Hum_a:%f\n",Hum_point_a);
        printf("Hum_b:%f\n",Hum_point_b);
        
        screen_read(Tem_point_a*10-10,Hum_point_a*10,co2,Light,average_atomes,average_humides*10,average_ph);
       // osSemaphoreRelease(semp_id);
        
        /* 用户可以在这调用发布函数进行发布，需要用户自己写调用函数 */
        IotPublishSample(); // 发布例程
        uint8_t temp_i=0;
    uint8_t n=0;
    uint8_t i=0;
    uint8_t a=0;
    uint8_t soil_humid_i=0;
    unsigned char  blue_locate[3]={0,};
   
             //土壤湿度部分：驱动智能小车自动浇水；通过GSM模块向大棚管理发短信以示警报
    if(humides[0]<(suitable_soil_humid-5))//土略微干时
    {
      blue_locate[0]=1;       //bluetooth
      n=1;
    }
    if(humides[1]<(suitable_soil_humid-5))
    {
       blue_locate[1]=1;      //bluetooth
       n=1;
    }
    if(humides[2]<(suitable_soil_humid-5))
    {
       blue_locate[2]=1;      //bluetooth
       n=1;
    }
    if(n==1)
    {
        printf("xxxxxxxxxx\n");
        blue_locate[0]=blue_locate[0]+blue_locate[1]*2+blue_locate[2]*4;
        sc16is7xxDataWrite(1,blue_locate,1);
        for(i=0;i<3;i++)
        {
            blue_locate[i]=0;
        }
        n=0;
    }

    
    if(co2>suitable_co2)
    {
       // hi_io_set_func(2,1); //开风扇使co2浓度降低
    }
    if(humides[0]<(suitable_humid-15) | humides[1]<(suitable_humid-15) |humides[2]<(suitable_humid-15))
    {
        GSM_send(2);
    }
if(Light>(suitable_light+500))
    {
        GSM_send(3);
    }
if((Tem_point<(suitable_temp-10))|(Tem_point>(suitable_temp+20)))
    {
       GSM_send(1);
    }
   // osThreadSuspend(data_id);}

#endif
        TaskMsleep(ONE_SECOND);
    }
    return NULL;
}

void data_analyse_s(void)
{
    uint8_t temp_i=0;
    uint8_t n=0;
    uint8_t i=0;
    uint8_t a=0;
    uint8_t soil_humid_i=0;
    unsigned char  blue_locate[3]={0,};
    while(1)
    {
             //土壤湿度部分：驱动智能小车自动浇水；通过GSM模块向大棚管理发短信以示警报
    if(humides[0]<(suitable_soil_humid-5))//土略微干时
    {
      blue_locate[0]=1;       //bluetooth
      n=1;
    }
    if(humides[1]<(suitable_soil_humid-5))
    {
       blue_locate[1]=1;      //bluetooth
       n=1;
    }
    if(humides[2]<(suitable_soil_humid-5))
    {
       blue_locate[2]=1;      //bluetooth
       n=1;
    }
    if(n==1)
    {
        printf("xxxxxxxxxx\n");
        blue_locate[0]=blue_locate[0]+blue_locate[1]*2+blue_locate[2]*4;
        sc16is7xxDataWrite(1,blue_locate,1);
        for(i=0;i<3;i++)
        {
            blue_locate[i]=0;
        }
        n=0;
    }

    
    if(co2>suitable_co2)
    {
       // hi_io_set_func(2,1); //开风扇使co2浓度降低
    }

    //温度部分：通过PID算法控制大棚内温度；同时因加热设备损坏或意外发送而导致温度骤降时，通过GSM模块向大棚管理人员发送短信以示警报
    
    // if(fan_bit==0)
    // {
    //     if(Tem_point<=suitable_temp)
    // {
        
        
    //     IoTGpioSetOutputVal(13, 1);//开风扇
    //     g_fanStatus = HI_TRUE;
    // }
    // if(Tem_point>suitable_temp)
    // {
    //     IoTGpioSetOutputVal(13, 0); //关风扇
    //     g_fanStatus = HI_FALSE;

    // }}
    //光照部分：根据当前光照强度及当前透光膜的透光率调节大棚内的光照
if(humides[0]<(suitable_humid-15) | humides[1]<(suitable_humid-15) |humides[2]<(suitable_humid-15))
    {
        GSM_send(2);
    }
if(Light>(suitable_light+500))
    {
        GSM_send(3);
    }
if((Tem_point<(suitable_temp-10))|(Tem_point>(suitable_temp+20)))
    {
       GSM_send(1);
    }
    //osThreadSuspend(data_id);
    }
}

// < This is the demo entry, we create a task here,
// and all the works has been done in the demo_entry
#define CN_IOT_TASK_STACKSIZE  0x1000
#define CN_IOT_TASK_PRIOR 25
#define CN_IOT_TASK_NAME "IOTDEMO"

static void AppDemoIot(void)
{
    osThreadAttr_t attr;
    IoTWatchDogDisable();

    attr.name = "IOTDEMO";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = CN_IOT_TASK_STACKSIZE*5;
    attr.priority = CN_IOT_TASK_PRIOR;

    if (osThreadNew((osThreadFunc_t)DemoEntry, NULL, &attr) == NULL) {
        printf("[mqtt] Falied to create IOTDEMO!\n");
    }
     
}
static void data_analyse(void)
{
    osThreadAttr_t attr;
    
    IoTWatchDogDisable();

    attr.name = "data_analysse";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = CN_IOT_TASK_STACKSIZE;
    attr.priority = 15;
    data_id=osThreadNew((osThreadFunc_t)data_analyse_s, NULL, &attr);
    if (data_id == NULL) {
        printf("[data] Falied to create IOTDEMO!\n");
        
    }
    osThreadSuspend(data_id);
     
}
void device_init(void)
{
    osThreadAttr_t attr;
    IoTWatchDogDisable();
    attr.name = "TemTestTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024 * 5; // 堆栈大小为1024*5，The stack size is 1024 * 5
    attr.priority = 24;
    if (osThreadNew((osThreadFunc_t)TemTestTask, NULL, &attr) == NULL) {
    printf("[SGP30Task] Failed to create SGP30TaskSampleTask!\n");
    }
}
SYS_RUN(AppDemoIot);
APP_FEATURE_INIT(device_init);
APP_FEATURE_INIT(data_analyse);