#include "stdio.h"
#include "string.h"
#include "soc_osal.h"
#include "securec.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "bsp/sle_server.h"
#include "bsp/sle_server_adv.h"
#include "bsp/hal_bsp_ap3216.h"
#include "bsp/hal_bsp_sht20.h"
#include "bsp/fingerprint_lock.h"
#include "bsp/hal_bsp_pcf8574.h"
#include "bsp/hal_bsp_AGS10.h"
#include "bsp/bsp_init.h"
#include "app_init.h"
#include "osal_task.h"
#include "watchdog.h"
#include "product.h"
#include "bts_le_gap.h"
#include "uart.h"
#include "pinctrl.h"
#include "common_def.h"
#include "sle_errcode.h"
#include "sle_connection_manager.h"
#include "sle_device_discovery.h"

osThreadId_t Task1_ID;
osThreadId_t Task2_ID;
osThreadId_t Task3_ID;
osThreadId_t Task4_ID;
osThreadId_t Task5_ID;

int hum_flag=0;
int door_flag=0;

uint8_t send_flag=1;
int Number=0;

void finger_main_task(const char *arg)
{
    unused(arg);
    myfinger_main_task();
}

void finger_mode_select(const char *arg)
{
    unused(arg);
    myfinger_mode_select();
}

void finger_recv_tas(const char *arg)
{
    unused(arg);
    myfinger_recv_task();
}

void sensor_collect_task(void *argument)
{
    unused(argument);
    while (1) 
    {
        if(uapi_gpio_get_val(FINGER_KEY) == 1)
        {
            Number++;
            osDelay(500);
            if(Number==1)
            {
            open_the_door();
            my_peripheral_statues.isDoorOpen=1;

            sys_msg_data.selectedMode=1;
            come_home=1;

            my_peripheral_statues.isLamp_livingroomOn=1;
            uapi_gpio_set_val(Lamp_livingroom, GPIO_LEVEL_HIGH);
            }
            else if(Number==3)
            {
                uapi_gpio_set_val(USER_BEEP, GPIO_LEVEL_LOW);
                osDelay(200);
                uapi_gpio_set_val(USER_BEEP, GPIO_LEVEL_HIGH);
            }
            Number=4;
        }
        // 调用 AP3216C_ReadData 函数读取红外、环境光和接近感应数据
        IIC1_AP3216C_ReadData(&sys_msg_data.irData, &sys_msg_data.alsData, &sys_msg_data.psData);
        // 调用 SHT20_ReadData 函数读取温度和湿度数据
        IIC1_SHT20_ReadData(&sys_msg_data.temperature, &sys_msg_data.humidity);
        //IIC0_SHT20_ReadData(&sys_msg_data.temperature2, &sys_msg_data.humidity2);
        
        //读取空气质量传感器数值
        AGS10_ReadData(&sys_msg_data.AirQuality);
        
        if (uapi_gpio_get_val(12) == 0) 
        { // 如果火焰传感器对应的 GPIO 引脚为输出0，表示存在火焰
            printf("isFire!\n");
            sys_msg_data.isFire=1;
        } 
        else if(uapi_gpio_get_val(12) == 1)
        {
            printf("noFire\n");
            sys_msg_data.isFire=0;
        }
        
        //根据环境数据与阈值比较结果设置外设状态
        my_peripheral_statues.isPeopleAroundDoor = (sys_msg_data.psData < sys_msg_data.threshold_value.ps_threshold_value ? 1 : 0);
        my_peripheral_statues.isAirDamage=(sys_msg_data.AirQuality > 5000 ? 1 : 0); 

        if(my_peripheral_statues.isAirDamage==1)
        {
            uapi_pwm_open(PWM2_CHANNEL, &PWM1_Level1);//排气扇最大功率
            uapi_pwm_start(PWM2_CHANNEL);
            my_peripheral_statues.isFanAirOpen=1;
            my_peripheral_statues.fan_level=1;
        }

        if(emergency_ventilation==1)//紧急通风
        {
            uapi_pwm_open(PWM2_CHANNEL, &PWM1_Level3);  
            uapi_pwm_start(PWM2_CHANNEL);
            my_peripheral_statues.isFanAirOpen=1;
            my_peripheral_statues.fan_level=3;

            my_peripheral_statues.isCurtainOpen=1;
            open_the_curtain();
        }

        hum_flag=(sys_msg_data.humidity>sys_msg_data.threshold_value.humidityThresholdMax?1:0);

        if((sys_msg_data.isFire==1))
        {
            uapi_gpio_set_val(USER_BEEP, GPIO_LEVEL_LOW);
        }//可以再语音通知一下,还有空气危险什么的
        else if(my_peripheral_statues.isPeopleAroundDoor==1&&my_peripheral_statues.isAlert==0)
        {
            uapi_gpio_set_val(USER_BEEP, GPIO_LEVEL_LOW);
        }
        else
        {
            uapi_gpio_set_val(USER_BEEP, GPIO_LEVEL_HIGH);
        }

        if(sys_msg_data.selectedMode==0)
        {
            printf("\nSelf-Defined Mode\r\n");
            door_flag=0;
        }
        else if(sys_msg_data.selectedMode==1)
        {
            printf("\nStay-Living Mode\r\n");
            
            /*打开卧室灯*/
            my_peripheral_statues.isLamp_livingroomOn=1;
            uapi_gpio_set_val(Lamp_bedroom, GPIO_LEVEL_HIGH);

            /*如果湿度较低，打开加湿器*/
            if(hum_flag==0)
            {
                open_the_Humidifier();
                my_peripheral_statues.isHumidifierOpen=1;
            }
            else 
            {
                close_the_Humidifier();
                my_peripheral_statues.isHumidifierOpen=0;
            }

            /*如果温度较高，打开空调*/
            my_peripheral_statues.isFanOpen=(sys_msg_data.temperature>sys_msg_data.threshold_value.temperatureThresholdMax?1:0);
            if(my_peripheral_statues.isFanOpen==1)
            {
                open_the_air();
            }
            else 
            {
                close_the_air();
            }
            if(emergency_ventilation==0)
            {
                if(sys_msg_data.temperature2>sys_msg_data.threshold_value.temperatureThresholdMax)
                {
                    uapi_pwm_open(PWM2_CHANNEL, &PWM1_Level1);  
                    uapi_pwm_start(PWM2_CHANNEL);
                    my_peripheral_statues.isFanAirOpen=1;
                    my_peripheral_statues.fan_level=1;
                }
                else if(sys_msg_data.temperature2<sys_msg_data.threshold_value.temperatureThresholdMax)
                {
                    uapi_pwm_open(PWM2_CHANNEL, &PWM1_Level0);  
                    uapi_pwm_start(PWM2_CHANNEL);
                    my_peripheral_statues.isFanAirOpen=0;
                    my_peripheral_statues.fan_level=0;
                }
                else if((sys_msg_data.temperature2-sys_msg_data.threshold_value.temperatureThresholdMax)>3.0)
                {
                    uapi_pwm_open(PWM2_CHANNEL, &PWM1_Level2);  
                    uapi_pwm_start(PWM2_CHANNEL);
                    my_peripheral_statues.isFanAirOpen=1;
                    my_peripheral_statues.fan_level=2;
                }
            }
            
        }
        else if(sys_msg_data.selectedMode==2)
        {
            printf("\nE-Saving Mode\r\n");
            my_peripheral_statues.isAlert=1;
            my_peripheral_statues.isHumidifierOpen=my_peripheral_statues.isLamp_bedroomOn=my_peripheral_statues.isFanOpen=0;
            my_peripheral_statues.isLamp_kitchenOn=my_peripheral_statues.isLamp_livingroomOn=my_peripheral_statues.isLamp_toiletOn=0;
            uapi_gpio_set_val(Lamp_livingroom, GPIO_LEVEL_LOW);
            uapi_gpio_set_val(Lamp_toilet, GPIO_LEVEL_LOW);
            uapi_gpio_set_val(Lamp_kitchen, GPIO_LEVEL_LOW);
            uapi_gpio_set_val(Lamp_bedroom, GPIO_LEVEL_LOW);
            if(emergency_ventilation==0)
            {
                my_peripheral_statues.isCurtainOpen=1;
                open_the_curtain();
                uapi_pwm_open(PWM2_CHANNEL, &PWM1_Level1);  
                uapi_pwm_start(PWM2_CHANNEL);          
                my_peripheral_statues.fan_level=1;
                my_peripheral_statues.isFanAirOpen=1;
            }
            close_the_Humidifier();
            close_the_air();
            my_peripheral_statues.isDoorOpen=0;
            close_the_door();
            
        }
        else if(sys_msg_data.selectedMode==3)
        {
            printf("\nOFF-Living\r\n");
            my_peripheral_statues.isAlert=1;
            my_peripheral_statues.isHumidifierOpen=my_peripheral_statues.isLamp_bedroomOn=my_peripheral_statues.isFanOpen=0;
            my_peripheral_statues.isLamp_kitchenOn=my_peripheral_statues.isLamp_livingroomOn=my_peripheral_statues.isLamp_toiletOn=0;
            uapi_gpio_set_val(Lamp_livingroom, GPIO_LEVEL_LOW);
            uapi_gpio_set_val(Lamp_toilet, GPIO_LEVEL_LOW);
            uapi_gpio_set_val(Lamp_kitchen, GPIO_LEVEL_LOW);
            uapi_gpio_set_val(Lamp_bedroom, GPIO_LEVEL_LOW);
            if(emergency_ventilation==0)
            {
                my_peripheral_statues.isCurtainOpen=0;
                close_the_curtain();
                uapi_pwm_open(PWM2_CHANNEL, &PWM1_Level0);  
                uapi_pwm_start(PWM2_CHANNEL);
                my_peripheral_statues.fan_level=0;
                my_peripheral_statues.isFanAirOpen=0;
            }
            close_the_Humidifier();
            close_the_air();
            if(door_flag==0)
            {
                my_peripheral_statues.isDoorOpen=0;
                close_the_door();
                door_flag=1;
            }
            
        }
        osal_mdelay(100);
    }
}

void main_task(void *argument)
{
    unused(argument);
    user_led_init();
    KEY_Init();
    user_beep_init();
    fire_senor_init();
    the_curtain_init();
    user_airc_init();
    the_door_init();
    user_pwm_init();
    user_Humidifier_init();
    IIC1_SHT20_Init();
    IIC1_AP3216C_Init();
    AGS10_Init();
    /*建立星闪连接*/
    sle_server_init();
    my_peripheral_statues.isAlert=1;
    my_peripheral_statues.isDoorOpen=0;
    close_the_door();
    uapi_pwm_open(PWM2_CHANNEL, &PWM1_Level0);  
    uapi_pwm_start(PWM2_CHANNEL);
    my_peripheral_statues.fan_level=0;
    my_peripheral_statues.isFanAirOpen=0;
    while (1) {
        send_flag=1;
        senor_state_report(send_flag);
        osal_mdelay(400);
    }
}

/* 外设初始化 */
void my_peripheral_init(void)
{
    KEY_Init();
    //app_uart_init_config();
    fingerprint_app_uart_init_config();
    sys_msg_data.threshold_value.als_threshold_value = 200;
    sys_msg_data.threshold_value.ps_threshold_value = 1;
    sys_msg_data.threshold_value.temperatureThresholdMax = 26.0;
    sys_msg_data.threshold_value.humidityThresholdMax = 40.0;
    uapi_watchdog_disable();
}

static void sle_server_entry(void)
{
    Mutex_ID = osMutexNew(NULL);
    if (Mutex_ID != NULL) {
        printf("ID = %d, Create Mutex_ID is OK!\n", Mutex_ID);
    }
    printf("Enter fingerprint_lock_demo()!\r\n");
    int ret = osal_msg_queue_create("uart_msg", fingerprint_msg_rev_size, &fingerprint_g_msg_queue, 0, fingerprint_msg_rev_size);
    if (ret != OSAL_SUCCESS) {
        printf("create queue failure!,error:%x\n", ret);
    }
    printf("Enter smart_farm_demo()!\r\n");
    my_peripheral_init();
    osThreadAttr_t attr;
    attr.name = "Task1";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 0x2000;
    attr.priority = osPriorityNormal;

    Task1_ID = osThreadNew((osThreadFunc_t)finger_main_task, NULL, &attr);
    if (Task1_ID != NULL) {
        printf("ID = %d, Create Task1_ID is OK!\r\n", Task1_ID);
    }
    Task2_ID = osThreadNew((osThreadFunc_t)finger_mode_select, NULL, &attr);
    if (Task2_ID != NULL) {
        printf("ID = %d, Create Task2_ID is OK!\r\n", Task2_ID);
    }
    attr.priority = 26;
    Task3_ID = osThreadNew((osThreadFunc_t)finger_recv_tas, NULL, &attr);
    if (Task3_ID != NULL) {
        printf("ID = %d, Create Task3_ID is OK!\r\n", Task3_ID);
    }


    Task4_ID = osThreadNew((osThreadFunc_t)main_task, NULL, &attr);
    if (Task4_ID != NULL) {
        printf("ID = %d, Create Task4_ID is OK!\r\n", Task4_ID);
    }

    Task5_ID = osThreadNew((osThreadFunc_t)sensor_collect_task, NULL, &attr);
    if (Task5_ID != NULL) {
        printf("ID = %d, Create Task5_ID is OK!\r\n", Task5_ID);
    }
}

/* Run the sle_entry. */
app_run(sle_server_entry);