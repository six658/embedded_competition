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
//这里为以下要引用的。h文件，我没有仔细梳理具体那个文件被引用，所以就将可能会用到的文件和以后会用到的文件都加上去了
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
//#include "pwm.h"
#include <SC16IS7xx.h>
#include "SC16IS7xxConf.h"
#include "cJSON.h"
#include "net_demo.h"
#include "net_params.h"
#include <errno.h>
#include "wifi_connecter.h"
#define I2C_DATA_RATE  (400 * 1000)  // 400K
//此处为定义变量
uint32_t Tem;
uint32_t Tem_a;
uint32_t Hum;
uint32_t Hum_a;
float Tem_point_a,Hum_point_a;
float Tem_point_b,Hum_point_b;
float Tem_point,Hum_point;
uint32_t Light;
osThreadId_t data_id;
uint16_t suitable_temp=60;//这些没有想好标准值，就先赋了个值
uint16_t suitable_co2=30;
uint16_t suitable_humid=80;
uint16_t suitable_soil_temp=30;
uint16_t suitable_soil_humid=40;
uint16_t suitable_light=400;

//uint16_t dimming[11]={0,6,17,22,29,35,58,67,87,92,100};




/* attribute initiative to report */
#define TAKE_THE_INITIATIVE_TO_REPORT
#define ONE_SECOND                          (1000)
/* oc request id */
#define CN_COMMADN_INDEX         "commands/request_id="
#define WECHAT_SUBSCRIBE_LIGHT              "light1"
#define WECHAT_SUBSCRIBE_weather            "weather" 
#define WECHAT_SUBSCRIBE_fan1                "fan1"
#define WECHAT_SUBSCRIBE_fan2               "fan2"
#define WECHAT_SUBSCRIBE_auto               "auto"
#define WECHAT_SUBSCRIBE_pole               "pole"
#define WECHAT_SUBSCRIBE_mo               "mo"
#define WECHAT_SUBSCRIBE_jiaoshui         "jiaoshui"
#define WECHAT_SUBSCRIBE_place            "place"
#define WECHAT_SUBSCRIBE_lightfilm              "lightfilm"
#define WECHAT_SUBSCRIBE_time                    "time"
#define WECHAT_SUBSCRIBE_temperatureup        "temperatureup1"
#define WECHAT_SUBSCRIBE_temperaturedown      "temperaturedown1"
#define WECHAT_SUBSCRIBE_humidityup           "humidityup1"
#define WECHAT_SUBSCRIBE_humiditydown         "humiditydown1"
#define WECHAT_SUBSCRIBE_co2down                "co2down"
#define WECHAT_SUBSCRIBE_co2up                  "co2up"
#define WECHAT_SUBSCRIBE_light_intensitydown         "light_intensitydown"
#define WECHAT_SUBSCRIBE_light_intensityup          "light_intensityup"
#define WECHAT_SUBSCRIBE_phdown               "phdown"
#define WECHAT_SUBSCRIBE_phup                 "phup"
#define WECHAT_SUBSCRIBE_tuhumiditydown           "tuhumiditydown"
#define WECHAT_SUBSCRIBE_tuhumidityup          "tuhumidityup"
#define WECHAT_SUBSCRIBE_tutemperaturedown           "tutemperaturedown"
#define WECHAT_SUBSCRIBE_tutemperatureup           "tutemperatureup"
#define WECHAT_SUBSCRIBE_advance            "advance"
#define WECHAT_SUBSCRIBE_left               "left"
#define WECHAT_SUBSCRIBE_stop               "stop"
#define WECHAT_SUBSCRIBE_right              "right"
#define WECHAT_SUBSCRIBE_back               "back"
#define WECHAT_SUBSCRIBE_water                "water"  
#define WECHAT_SUBSCRIBE_LIGHT_ON_STATE     "1"
#define WECHAT_SUBSCRIBE_LIGHT_OFF_STATE    "0"
#define WECHAT_SUBSCRIBE_forward_ON_STATE     "1"
#define WECHAT_SUBSCRIBE_forward_OFF_STATE    "0"
#define WECHAT_SUBSCRIBE_fan1_ON_STATE          "1"
#define WECHAT_SUBSCRIBE_fan1_OFF_STATE          "0"
#define WECHAT_SUBSCRIBE_fan2_ON_STATE          "1"
#define WECHAT_SUBSCRIBE_fan2_OFF_STATE          "0"
#define WECHAT_SUBSCRIBE_auto_ON_STATE          "1"
#define WECHAT_SUBSCRIBE_auto_OFF_STATE          "0"
#define WECHAT_SUBSCRIBE_pole_ON_STATE          "1"
#define WECHAT_SUBSCRIBE_pole_OFF_STATE          "0"
#define WECHAT_SUBSCRIBE_water_ON_STATE          "1"
#define WECHAT_SUBSCRIBE_water_OFF_STATE          "0"

int i=0,controlactionn=0;
int g_ligthStatus = -1;
int g_forwardStatus=-1;
int g_fan1Status=-1;
int g_fan2Status=-1;
int g_autoStatus=-1;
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
uint8_t plant[1]={0};
osSemaphoreId_t semp_id;
osThreadId_t  data_id;
int pole_value_former=0;
int pole_value_present=0;
int pole_num=0;
int weather_value=0;
uint16_t control_bit=0;   //0是手动；1自动
int       tuhumiditydown_value=5;
#define BUFFER_SIZE 1U
void I2C_INIT()//此处为初始化IIC要用到的引脚并将引脚复用为IIC的SDA和SCL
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



static void DeviceConfigInit(hi_gpio_value val)//此处为初始化引脚后根据该函数的形参控制引脚的高低电平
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
            
            cJSON *light1 = cJSON_GetObjectItem(root, "light1");
            if (light1 == NULL) {
                printf("Error getting 'light1' item from JSON\n");
                cJSON_Delete(root);
            }
            
            int light1_value = light1->valueint;
            printf("The value of 'light1' is: %d\n", light1_value);
            
            cJSON_Delete(root);
            // printf(typeof(payload));
            // int length = sizeof(payload);
            // printf("\n length is %d \n", length);
            // printf("\n str22 is %s \n", payload[length-1])
            // printf(payload->light);
        
    }

            if (strstr(payload, WECHAT_SUBSCRIBE_pole) != NULL) {
            printf("\n pole is : %s \n", payload);
             cJSON *root = cJSON_Parse(payload);
            if (root == NULL) {
                printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
                return 1;
            }
            
            cJSON *pole = cJSON_GetObjectItem(root, "pole");
            if (pole == NULL) {
                printf("Error getting 'pole' item from JSON\n");
                cJSON_Delete(root);
            }
            int pole_value_present = pole->valueint;
            pole_num=pole_value_present-pole_value_former;
            if(weather_value==0&&(control_bit==0)){//(hours>6&&hours<18)
                //这个if语句根据天气和用户所选择的推杆来控制推杆的角度
            //如果天气不是晴天或多云，则用户不能控制推杆的角度
            //如果用户所选择的角度是0°，则推杆会强制回到初始位置；     这里有点缺陷，即在程序初始化时没有将推杆初始化为0°，这样就可能受
            //推杆原本的角度的影响。
            //以下则是通过用户选择的角度与当前的角度做计算，得出差值进而通过差值控制推杆推出或收回的延时时间，
            //来控制推杆的角度（这个时间由大量实验得到）
            if(pole_value_present==0)
            {
                IoTGpioSetOutputVal(7, 0);
                IoTGpioSetOutputVal(8, 1);
                osDelay(500);
                IoTGpioSetOutputVal(7, 0);
                IoTGpioSetOutputVal(8, 0);
            }
            else
            {
            if (pole_num>0)
            {
                IoTGpioSetOutputVal(7, 1);
                IoTGpioSetOutputVal(8, 0);
                osDelay(70*pole_num);
                IoTGpioSetOutputVal(7, 0);
                IoTGpioSetOutputVal(8, 0);
            }
            if(pole_value_present<pole_value_former)
            {
                IoTGpioSetOutputVal(7, 0);
                IoTGpioSetOutputVal(8, 1);
                osDelay(65*(pole_value_former-pole_value_present));
                IoTGpioSetOutputVal(7, 0);
                IoTGpioSetOutputVal(8, 0);
            }}
            pole_value_former=pole_value_present;
            printf("The value of 'pole' is: %d\n", pole_value_present);}
            cJSON_Delete(root);
    }


    if (strstr(payload, WECHAT_SUBSCRIBE_mo) != NULL) {
            // printf("\n mo is : %s \n", payload);
             cJSON *root = cJSON_Parse(payload);
            if (root == NULL) {
                printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
                return 1;
            }
            
            cJSON *mo = cJSON_GetObjectItem(root, "mo");
            if (mo == NULL) {
                printf("Error getting 'mo' item from JSON\n");
                cJSON_Delete(root);
            }
            unsigned char dim[1]={0};
            int mo_value = mo->valueint;

            printf("The value of 'mo' is: %d\n", mo_value);
            cJSON_Delete(root);
            printf("xxxxx");
            //此处是先通过实验找到控制透光膜中间状态PWM的占空比，再根据用户所选择的的透光率将该透光率所对应的PWM占空
            //比发送到STM32上，驱动它生成SPWM，进而控制透光膜的透光率
            if(mo_value==0)
            {
                dim[0]=0;
                sc16is7xxDataWrite_2(0,dim,1);//这个函数为外设UART使用函数。因为hi3861主控板上只有2个UART，所以我们采用外设IIC转UART，这样就解决了uart的问题
                osDelay(5);
            }
            if(mo_value==1)
            {
                dim[0]=3;
                sc16is7xxDataWrite_2(0,dim,1);
                osDelay(5);
            }
            if(mo_value==2)
            {
                dim[0]=5;
                sc16is7xxDataWrite_2(0,dim,1);
                osDelay(5);
            }
            if(mo_value==3)
            {
                dim[0]=7;
                sc16is7xxDataWrite_2(0,dim,1);
                osDelay(5);
            }
            if(mo_value==4)
            {
                dim[0]=9;
                sc16is7xxDataWrite_2(0,dim,1);
                osDelay(5);
            }
            if(mo_value==5)
            {
                dim[0]=16;
                sc16is7xxDataWrite_2(0,dim,1);
                osDelay(5);
            }
        
    }


        if (strstr(payload, WECHAT_SUBSCRIBE_jiaoshui) != NULL) {
            // printf("\n mo is : %s \n", payload);
             cJSON *root = cJSON_Parse(payload);
            if (root == NULL) {
                printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
                return 1;
            }
            
            cJSON *jiaoshui = cJSON_GetObjectItem(root, "jiaoshui");
            if (jiaoshui == NULL) {
                printf("Error getting 'jiaoshui' item from JSON\n");
                cJSON_Delete(root);
            }
            //uint8_t plant[1]={0};
             uint8_t len=0;
            int jiaoshui_value = jiaoshui->valueint;

            printf("The value of 'jiaoshui' is: %d\n", jiaoshui_value);
            cJSON_Delete(root);
            printf("xxxxx");
            if(jiaoshui_value==8)//环境主控板与小车的通讯为TCP
                                 //用户选择浇那几块地，就向小车发送相应的8位数据
            {
                plant[0]=8;
                tcp_send(plant);
                osDelay(5);
                
                GSM_send(2);
            }
            else
            {
            if(jiaoshui_value>0&&jiaoshui_value<8)
            {
            hi_io_set_func(HI_IO_NAME_GPIO_14, 4);
            hi_gpio_set_dir(HI_GPIO_IDX_14, HI_GPIO_DIR_OUT);
            hi_gpio_set_ouput_val(HI_GPIO_IDX_14, 1);
            osDelay(200);
            hi_gpio_set_ouput_val(HI_GPIO_IDX_14, 0);
            if(jiaoshui_value==1)
            {
                plant[0]=1;
                len=tcp_send(plant);
                printf("len=%d\n",len);
                osDelay(5);
                
                
                GSM_send(2);
            }
            if(jiaoshui_value==2)
            {
                plant[0]=2;
                tcp_send(plant);
                osDelay(5);
                
                GSM_send(2);
            }
            if(jiaoshui_value==3)
            {
                plant[0]=3;
                tcp_send(plant);
                osDelay(5);
               
                GSM_send(2);
            }
            if(jiaoshui_value==4)
            {
                plant[0]=4;
                tcp_send(plant);
                osDelay(5);
                
                GSM_send(2);
            }
            if(jiaoshui_value==5)
            {
                plant[0]=5;
                tcp_send(plant);
                osDelay(5);
                
                GSM_send(2);
            }
            if(jiaoshui_value==6)
            {
                plant[0]=6;
                tcp_send(plant);
                osDelay(5);
                
                GSM_send(2);
            }
        if(jiaoshui_value==7)
            {
                plant[0]=7;
                tcp_send(plant);
                osDelay(5);
                
                GSM_send(2);
            }
            }
            
            }
            
            
    }



    
     if (strstr(payload, WECHAT_SUBSCRIBE_weather) != NULL) {
            printf("\n weather is : %s \n", payload);
             cJSON *root = cJSON_Parse(payload);
            if (root == NULL) {
                printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
                return 1;
            }
            
            cJSON *weather = cJSON_GetObjectItem(root, "weather");
            if (weather == NULL) {
                printf("Error getting 'weather' item from JSON\n");
                cJSON_Delete(root);
            }
            
             weather_value = weather->valueint;
            if(weather_value==1)//当微信小程序监测到当前的天气不适合发电时，就下发天气数据将推杆收回
            {
                IoTGpioSetOutputVal(7, 0);
                IoTGpioSetOutputVal(8, 1);
                osDelay(500);
                IoTGpioSetOutputVal(7, 0);
                IoTGpioSetOutputVal(8, 0);
            }
            printf("The value of 'weather' is: %d\n", weather_value);
            
            cJSON_Delete(root);
        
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
                // if(hours<6|hours>18)
                // {
                // IoTGpioSetOutputVal(7, 0);
                // IoTGpioSetOutputVal(8, 1);
                // osDelay(500);
                // IoTGpioSetOutputVal(7, 0);
                // IoTGpioSetOutputVal(8, 0);
                // push_pole==0;
                // }
            

            // printf(typeof(payload));
            // int length = sizeof(payload);
            // printf("\n length is %d \n", length);
            // printf("\n str22 is %s \n", payload[length-1])
            // printf(payload->light);
        
     }
//加热：通过小程序下发的数据判断是否加热，若加热则将13引脚的电平拉高
         if (strstr(payload, WECHAT_SUBSCRIBE_fan1) != NULL) {//加热
        if (strstr(payload, WECHAT_SUBSCRIBE_fan1_OFF_STATE) != NULL) {
            if(control_bit==0){
            hi_io_set_func(HI_IO_NAME_GPIO_13, 4);
            hi_gpio_set_dir(HI_GPIO_IDX_13, HI_GPIO_DIR_OUT);
            hi_gpio_set_ouput_val(HI_GPIO_IDX_13, 0);
            g_fan1Status = HI_FALSE;}
        } else {
            if(control_bit==0){
           hi_io_set_func(HI_IO_NAME_GPIO_13, 4);
            hi_gpio_set_dir(HI_GPIO_IDX_13, HI_GPIO_DIR_OUT);
            hi_gpio_set_ouput_val(HI_GPIO_IDX_13, 1);
            g_fan1Status = HI_TRUE;}
        }
    }
    //通风：通过小程序下发的数据判断是否通风，若加热则将2引脚的电平拉高
        if (strstr(payload, WECHAT_SUBSCRIBE_fan2) != NULL) {//通风
        if (strstr(payload, WECHAT_SUBSCRIBE_fan2_OFF_STATE) != NULL) {
            if(control_bit==0){
           wechatControlDeviceMsg(HI_GPIO_VALUE0);
            g_fan2Status = HI_FALSE;}
        } else {
            if(control_bit==0){
           wechatControlDeviceMsg(HI_GPIO_VALUE1);
            g_fan2Status = HI_TRUE;}
        }

    }

        if (strstr(payload, WECHAT_SUBSCRIBE_auto) != NULL) {//自动或手动
        if (strstr(payload, WECHAT_SUBSCRIBE_auto_OFF_STATE) != NULL) {
            control_bit=1;
            g_autoStatus = HI_FALSE;
        } else {
            control_bit=0;
            g_autoStatus = HI_TRUE;
        }

    }
    //     if (strstr(payload, WECHAT_SUBSCRIBE_pole) != NULL) {
    //         push_pole_bit=!push_pole_bit;
    //     if (strstr(payload, WECHAT_SUBSCRIBE_pole_OFF_STATE) != NULL) {
            


    //         IoTGpioSetOutputVal(7, IOT_GPIO_VALUE0);
    //             IoTGpioSetOutputVal(8, IOT_GPIO_VALUE1);
    //             osDelay(200);
    //             IoTGpioSetOutputVal(7, IOT_GPIO_VALUE0);
    //             IoTGpioSetOutputVal(8, IOT_GPIO_VALUE0);
    //             push_pole==0;
    //         g_poleStatus = HI_FALSE;
    //     } else {
            

    //         IoTGpioSetOutputVal(7, IOT_GPIO_VALUE1);
    //             IoTGpioSetOutputVal(8, IOT_GPIO_VALUE0);
    //             osDelay(200);
    //             IoTGpioSetOutputVal(7, IOT_GPIO_VALUE0);
    //             IoTGpioSetOutputVal(8, IOT_GPIO_VALUE0);
    //             push_pole==1;
    //         g_poleStatus = HI_TRUE;
    //     }
    // }

    //补水：通过小程序下发的数据判断是否补水，若加热则将14引脚的电平拉高
     if (strstr(payload, WECHAT_SUBSCRIBE_water) != NULL) {
        if (strstr(payload, WECHAT_SUBSCRIBE_water_OFF_STATE) != NULL) {
            if(control_bit==0){
            hi_io_set_func(HI_IO_NAME_GPIO_14, 4);
            hi_gpio_set_dir(HI_GPIO_IDX_14, HI_GPIO_DIR_OUT);
            hi_gpio_set_ouput_val(HI_GPIO_IDX_14, 0);
            g_waterStatus = HI_FALSE;}
        } else {
            if(control_bit==0){
            hi_io_set_func(HI_IO_NAME_GPIO_14, 4);
            hi_gpio_set_dir(HI_GPIO_IDX_14, HI_GPIO_DIR_OUT);
            hi_gpio_set_ouput_val(HI_GPIO_IDX_14, 1);
            g_waterStatus = HI_TRUE;}
        }
    }
    if (strstr(payload, WECHAT_SUBSCRIBE_temperatureup) != NULL) {
            printf("\n str2 is : %s \n", payload);
             cJSON *root = cJSON_Parse(payload);
            if (root == NULL) {
                printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
                return 1;
            }
            
            cJSON *temperatureup1 = cJSON_GetObjectItem(root, "temperatureup1");
            if (temperatureup1 == NULL) {
                printf("Error getting 'temperatureup1' item from JSON\n");
                cJSON_Delete(root);
            }
            
            int temperatureup1_value = temperatureup1->valueint;
            printf("The value of 'temperatureup1' is: %d\n", temperatureup1_value);
            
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
            cJSON *temperaturedown1 = cJSON_GetObjectItem(root, "temperaturedown1");
            if (temperaturedown1 == NULL) 
            {
                printf("Error getting 'temperaturedown1' item from JSON\n");
                cJSON_Delete(root);
            }
            int temperaturedown1_value =temperaturedown1->valueint;
            printf("The value of 'temperaturedown1' is: %d\n", temperaturedown1_value);
            cJSON_Delete(root);    
    } 


        if (strstr(payload, WECHAT_SUBSCRIBE_humidityup) != NULL) {
            printf("\n str2 is : %s \n", payload);
             cJSON *root = cJSON_Parse(payload);
            if (root == NULL) {
                printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
                return 1;
            }
            cJSON *humidityup1 = cJSON_GetObjectItem(root, "humidityup1");
            if (humidityup1 == NULL) 
            {
                printf("Error getting 'humidityup1' item from JSON\n");
                cJSON_Delete(root);
            }
            int humidityup1_value =humidityup1->valueint;
            
            
            
            printf("The value of 'humidityup1' is: %d\n", humidityup1_value);
            cJSON_Delete(root);    
    } 

     if (strstr(payload, WECHAT_SUBSCRIBE_humiditydown) != NULL) {
            printf("\n str2 is : %s \n", payload);
             cJSON *root = cJSON_Parse(payload);
            if (root == NULL) {
                printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
                return 1;
            }
            cJSON *humiditydown1 = cJSON_GetObjectItem(root, "humiditydown1");
            if (humiditydown1 == NULL) 
            {
                printf("Error getting 'humiditydown' item from JSON\n");
                cJSON_Delete(root);
            }
            int humiditydown_value =humiditydown1->valueint;
            printf("The value of 'humiditydown' is: %d\n", humiditydown_value);
            cJSON_Delete(root);    
    } 

        if (strstr(payload, WECHAT_SUBSCRIBE_co2down) != NULL) {
            printf("\n str2 is : %s \n", payload);
             cJSON *root = cJSON_Parse(payload);
            if (root == NULL) {
                printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
                return 1;
            }
            cJSON *co2down = cJSON_GetObjectItem(root, "co2down");
            if (co2down == NULL) 
            {
                printf("Error getting 'co2down' item from JSON\n");
                cJSON_Delete(root);
            }
            int co2down_value =co2down->valueint;
            printf("The value of 'co2down' is: %d\n", co2down_value);
            cJSON_Delete(root);    
    } 

        if (strstr(payload, WECHAT_SUBSCRIBE_co2up) != NULL) {
            printf("\n str2 is : %s \n", payload);
             cJSON *root = cJSON_Parse(payload);
            if (root == NULL) {
                printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
                return 1;
            }
            cJSON *co2up = cJSON_GetObjectItem(root, "co2up");
            if (co2up == NULL) 
            {
                printf("Error getting 'co2up' item from JSON\n");
                cJSON_Delete(root);
            }
            int co2up_value =co2up->valueint;
            printf("The value of 'co2up' is: %d\n", co2up_value);
            cJSON_Delete(root);    
    } 

        if (strstr(payload, WECHAT_SUBSCRIBE_light_intensitydown) != NULL) {
            printf("\n str2 is : %s \n", payload);
             cJSON *root = cJSON_Parse(payload);
            if (root == NULL) {
                printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
                return 1;
            }
            cJSON *light_intensitydown = cJSON_GetObjectItem(root, "light_intensitydown");
            if (light_intensitydown == NULL) 
            {
                printf("Error getting 'light_intensitydown' item from JSON\n");
                cJSON_Delete(root);
            }
            int light_intensitydown_value =light_intensitydown->valueint;
            printf("The value of 'light_intensitydown' is: %d\n", light_intensitydown_value);
            cJSON_Delete(root);    
    } 


        if (strstr(payload, WECHAT_SUBSCRIBE_light_intensityup) != NULL) {
            printf("\n str2 is : %s \n", payload);
             cJSON *root = cJSON_Parse(payload);
            if (root == NULL) {
                printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
                return 1;
            }
            cJSON *light_intensityup = cJSON_GetObjectItem(root, "light_intensityup");
            if (light_intensityup == NULL) 
            {
                printf("Error getting 'light_intensityup' item from JSON\n");
                cJSON_Delete(root);
            }
            int light_intensityup_value =light_intensityup->valueint;
            printf("The value of 'light_intensityup' is: %d\n", light_intensityup_value);
            cJSON_Delete(root);    
    } 


        if (strstr(payload, WECHAT_SUBSCRIBE_phdown ) != NULL) {
            printf("\n str2 is : %s \n", payload);
             cJSON *root = cJSON_Parse(payload);
            if (root == NULL) {
                printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
                return 1;
            }
            cJSON *phdown = cJSON_GetObjectItem(root, "phdown");
            if (phdown == NULL) 
            {
                printf("Error getting 'phdown' item from JSON\n");
                cJSON_Delete(root);
            }
            int phdown_value =phdown->valueint;
            printf("The value of 'phdown' is: %d\n", phdown_value);
            cJSON_Delete(root);    
    } 


        if (strstr(payload, WECHAT_SUBSCRIBE_phup ) != NULL) {
            printf("\n str2 is : %s \n", payload);
             cJSON *root = cJSON_Parse(payload);
            if (root == NULL) {
                printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
                return 1;
            }
            cJSON *phup = cJSON_GetObjectItem(root, "phup");
            if (phup == NULL) 
            {
                printf("Error getting 'phup' item from JSON\n");
                cJSON_Delete(root);
            }
            int phup_value =phup->valueint;
            printf("The value of 'phup' is: %d\n", phup_value);
            cJSON_Delete(root);    
    } 


        if (strstr(payload, WECHAT_SUBSCRIBE_tuhumiditydown) != NULL) {
            printf("\n str2 is : %s \n", payload);
             cJSON *root = cJSON_Parse(payload);
            if (root == NULL) {
                printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
                return 1;
            }
            cJSON *tuhumiditydown = cJSON_GetObjectItem(root, "tuhumiditydown");
            if (tuhumiditydown == NULL) 
            {
                printf("Error getting 'tuhumiditydown' item from JSON\n");
                cJSON_Delete(root);
            }
            tuhumiditydown_value =tuhumiditydown->valueint;
            printf("The value of 'tuhumiditydown' is: %d\n", tuhumiditydown_value);
            cJSON_Delete(root);    
    } 


        if (strstr(payload, WECHAT_SUBSCRIBE_tuhumidityup) != NULL) {
            printf("\n str2 is : %s \n", payload);
             cJSON *root = cJSON_Parse(payload);
            if (root == NULL) {
                printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
                return 1;
            }
            cJSON *tuhumidityup = cJSON_GetObjectItem(root, "tuhumidityup");
            if (tuhumidityup == NULL) 
            {
                printf("Error getting 'tuhumidityup' item from JSON\n");
                cJSON_Delete(root);
            }
            int tuhumidityup_value =tuhumidityup->valueint;
            printf("The value of 'tuhumidityup' is: %d\n", tuhumidityup_value);
            cJSON_Delete(root);    
    } 



        if (strstr(payload, WECHAT_SUBSCRIBE_tutemperaturedown ) != NULL) {
            printf("\n str2 is : %s \n", payload);
             cJSON *root = cJSON_Parse(payload);
            if (root == NULL) {
                printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
                return 1;
            }
            cJSON *tutemperaturedown = cJSON_GetObjectItem(root, "tutemperaturedown");
            if (tutemperaturedown == NULL) 
            {
                printf("Error getting 'tutemperaturedown' item from JSON\n");
                cJSON_Delete(root);
            }
            int tutemperaturedown_value =tutemperaturedown->valueint;
            printf("The value of 'tutemperaturedown' is: %d\n", tutemperaturedown_value);
            cJSON_Delete(root);    
    } 


        if (strstr(payload, WECHAT_SUBSCRIBE_tutemperatureup ) != NULL) {
            printf("\n str2 is : %s \n", payload);
             cJSON *root = cJSON_Parse(payload);
            if (root == NULL) {
                printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
                return 1;
            }
            cJSON *tutemperatureup = cJSON_GetObjectItem(root, "tutemperatureup");
            if (tutemperatureup == NULL) 
            {
                printf("Error getting 'tutemperatureup' item from JSON\n");
                cJSON_Delete(root);
            }
            int tutemperatureup_value =tutemperatureup->valueint;
            printf("The value of 'tutemperatureup' is: %d\n", tutemperatureup_value);
            cJSON_Delete(root);    
    } 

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
        .reportAction.temperatureData = (int)(Tem_point), /* 30 :temperature data */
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
    if (g_fan1Status == HI_TRUE) {
      weChatProfile.reportAction.subDeviceActionfan1 = "fan1";
       weChatProfile.reportAction.fan1ActionStatus = 1; /* 1: light on */
      } else if (g_fan1Status == HI_FALSE) {
       weChatProfile.reportAction.subDeviceActionfan1 = "fan1";
       weChatProfile.reportAction.fan1ActionStatus = 0; /* 0: light off */
      } else {
       weChatProfile.reportAction.subDeviceActionfan1 = "fan1";
       weChatProfile.reportAction.fan1ActionStatus = 0; /* 0: light off */
      }

          if (g_fan2Status == HI_TRUE) {
      weChatProfile.reportAction.subDeviceActionfan2 = "fan2";
       weChatProfile.reportAction.fan2ActionStatus = 1; /* 1: light on */
      } else if (g_fan2Status == HI_FALSE) {
       weChatProfile.reportAction.subDeviceActionfan2 = "fan2";
       weChatProfile.reportAction.fan2ActionStatus = 0; /* 0: light off */
      } else {
       weChatProfile.reportAction.subDeviceActionfan2 = "fan2";
       weChatProfile.reportAction.fan2ActionStatus = 0; /* 0: light off */
      }

          if (g_autoStatus == HI_TRUE) {
      weChatProfile.reportAction.subDeviceActionauto = "auto";
       weChatProfile.reportAction.autoActionStatus = 1; /* 1: light on */
      } else if (g_autoStatus == HI_FALSE) {
       weChatProfile.reportAction.subDeviceActionauto = "auto";
       weChatProfile.reportAction.autoActionStatus = 0; /* 0: light off */
      } else {
       weChatProfile.reportAction.subDeviceActionauto = "auto";
       weChatProfile.reportAction.autoActionStatus = 0; /* 0: light off */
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
//该线程执行初始化，只执行一次
void TemTestTask()
{
   // TcpServer_init(PARAM_SERVER_PORT, PARAM_SERVER_ADDR);
    I2C_INIT();//初始化IIC引脚
    GY20_Init();//初始化GY20传感器
    SGP_init();//初始化SGP30
    Uart2Init(9600);//初始化UART引脚，并设置波特率为9600
    Uart1Init(9600);
    sc16is7xxInit_1(9600,1);//初始化外设IIC转UART，并设置波特率为9600
    sc16is7xxInit_1(9600,0);
    sc16is7xxInit_2(9600,1);
    sc16is7xxInit_2(9600,0);
    PWM_init(14,5);//初始化14引脚为PWM输出
    //PWM_init(13,4);
    IoTGpioInit(2);
    IoTGpioSetDir(2, 1);
    IoTGpioInit(7);
    IoTGpioSetDir(7, 1);
    IoTGpioInit(8);
    IoTGpioSetDir(8, 1);
    IoTGpioSetOutputVal(2, 0);
    IoTGpioSetOutputVal(7, 0);
    IoTGpioSetOutputVal(8, 0);

    IoTGpioInit(13);
    IoTGpioSetDir(13, 1);
    IoTGpioSetOutputVal(13, 0);
    
    int netId;
    netId = ConnectToHotspot();//连接热点
   
    
    TcpServer_init(PARAM_SERVER_PORT, PARAM_SERVER_ADDR);//初始化TCP，即进行三次握手

    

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
        
       UartTask_ph(ph_num,&average_ph);//测量土壤的PH，将数据存储到数组中
     GY_GetData(&Light);//测量光照强度
        STH_GetData(&Tem,&Hum,&Tem_a,&Hum_a);//测量空气中温湿度
        UartTask_tem_humid(humides,atomes,&average_humides,&average_atomes);//土壤中的温湿度并存储在数组中
        SGP_DetMeasureResult(&co2_1);//获取SGP1的测量结果
        printf("co2_1=%d\n",co2_1);
        SGP_DetMeasureResult_B(&co2_2);//获取SGP2的测量结果
        printf("co2_2=%d\n",co2_2);
        co2=co2_1;//(co2_1+co2_2)/2;
        printf("co2=%d\n",co2);

        printf("Light:%d\n",Light);
        //此处为测量数据转化为我们熟知的温湿度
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
        screen_read(Tem_point_a*10,Hum_point_a*10,co2,Light,average_atomes,average_humides,average_ph);//将各类数据传输在串口显示屏上
       // osSemaphoreRelease(semp_id);
        /* 用户可以在这调用发布函数进行发布，需要用户自己写调用函数 */
        IotPublishSample(); // 发布例程
        uint8_t temp_i=0;
    uint8_t n=0;
    uint8_t i=0;
    uint8_t a=0;
    uint8_t soil_humid_i=0;
    unsigned char  blue_locate[3]={0,};
    printf("tuhumid=%d\n",tuhumiditydown_value);
    TaskMsleep(ONE_SECOND*5);
//     if(co2>suitable_co2)
//     {
//        // hi_io_set_func(2,1); //开风扇使co2浓度降低
//     }
//     if(humides[0]<(suitable_humid-15) | humides[1]<(suitable_humid-15) |humides[2]<(suitable_humid-15))
//     {
//         GSM_send(2);
//     }
// if(Light>(suitable_light+500))
//     {
//         GSM_send(3);
//     }
// if((Tem_point<(suitable_temp-10))|(Tem_point>(suitable_temp+20)))
//     {
//        GSM_send(1);
//     }
   // osThreadSuspend(data_id);}
//    tcp_receive(plant);
//    printf("receive_plant=%d\n",plant[0]);
//     if(plant[0]==9)
//         {
//         hi_io_set_func(HI_IO_NAME_GPIO_14, 4);
//         hi_gpio_set_dir(HI_GPIO_IDX_14, HI_GPIO_DIR_OUT);
//         hi_gpio_set_ouput_val(HI_GPIO_IDX_14, 1);
//         osDelay(200);
//         hi_gpio_set_ouput_val(HI_GPIO_IDX_14, 0);
//         plant[0]=0;
//         }

#endif
        TaskMsleep(ONE_SECOND);
    }
    return NULL;
}

// void tcp_receive_a(void)
// {
//     uint16_t receive_data=0;
//     while(1)
//     {
//         receive_data=0;
//         //while(receive_data==0)
//         //{
//             tcp_receive(&receive_data);
//             printf("receive_data=%d\n",receive_data);
//         //}
//         printf("receive_data=%d\n",receive_data);
//         if(receive_data==9)
//         {
//         hi_io_set_func(HI_IO_NAME_GPIO_14, 4);
//         hi_gpio_set_dir(HI_GPIO_IDX_14, HI_GPIO_DIR_OUT);
//         hi_gpio_set_ouput_val(HI_GPIO_IDX_14, 1);
//         osDelay(200);
//         hi_gpio_set_ouput_val(HI_GPIO_IDX_14, 0);
//         }
//     }

// }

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

// static void data_analyse(void)
// {
//     osThreadAttr_t attr;
//     IoTWatchDogDisable();
//     attr.name = "data_analysse";
//     attr.attr_bits = 0U;
//     attr.cb_mem = NULL;
//     attr.cb_size = 0U;
//     attr.stack_mem = NULL;
//     attr.stack_size = CN_IOT_TASK_STACKSIZE;
//     attr.priority = 24;
//     data_id=osThreadNew((osThreadFunc_t)tcp_receive_a, NULL, &attr);
//     if (data_id == NULL) {
//         printf("[data] Falied to create IOTDEMO!\n");
        
//     }
//     osThreadSuspend(data_id);
     
// }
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
    attr.priority = 23;
    if (osThreadNew((osThreadFunc_t)TemTestTask, NULL, &attr) == NULL) {
    printf("[SGP30Task] Failed to create SGP30TaskSampleTask!\n");
    }
}
SYS_RUN(AppDemoIot);
APP_FEATURE_INIT(device_init);
//APP_FEATURE_INIT(data_analyse);