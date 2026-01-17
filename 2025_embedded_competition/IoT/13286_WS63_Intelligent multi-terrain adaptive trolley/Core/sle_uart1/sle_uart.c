/**
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 *
 * Description: SLE UART Sample Source. \n
 *
 * History: \n
 * 2023-07-17, Create file. \n
 */
#include "common_def.h"
#include "soc_osal.h"
#include "app_init.h"
#include "pinctrl.h"
#include "uart.h"
// #include "pm_clock.h"
#include "sle_low_latency.h"
#include "string.h"
#if defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT)
#define SLE_UART_TASK_STACK_SIZE            0xffff
#include "sle_connection_manager.h"
#include "sle_ssap_client.h"
#include "sle_uart_client.h"
#endif  /* CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT */
#include "myudp_wifi.h"
#include "HC_SR04.h"
#include "mqtt.h"
#include "Calculate.h"
#include "MPU6050.h"
#include "myudp_wifi.h"
#include <MQTTClient.h>
#include "Myusart.h"
#include "mygps.h"
#include "mypwm.h"

#define SLE_UART_TASK_PRIO                  28
#define SLE_UART_TASK_DURATION_MS           2000
//USART1和USART2的初始化
#define SLE_UART_BAUDRATE                  115200
#define UART_DATA_BITS                     3
#define UART_STOP_BITS                     1
#define UART_PARITY_BIT                    0
#define SLE_UART_TRANSFER_SIZE             512
#define CONFIG_UART_BUS_ID                 2

//对于定位器数据的处理
unsigned char Longitude_Latitude_Hearding_Buff[4];

typedef struct {
	uint8_t Effect_Flag;
	uint8_t Month;
	uint8_t Day;
	uint8_t Hours;
	uint8_t Minutes;
	char Longitude_Direction;
	char Latitude_Direction;
	double Longitude;
	double Latitude;
    double Hearding;

} Position_Struct;

typedef struct{
					unsigned int Mode;
					unsigned int Peed;
					unsigned int Servo;
                    unsigned int Servo_speed;
					unsigned int Motor;
                    unsigned int Motor_speed;
                    unsigned int Warn;
                    char Servo_speed_buff[3];
                    char Motor_speed_buff[3];
				  }DATA;
DATA Oder,Current;

Position_Struct Position_Analyse,Position_Analyse_Net;
char buffer1[50];
char buffer2[50];
char buffer3[50];
char send_data[256];


void *context;
char* RxFlag_Instance=0;

char Sel_Send_Buff[25];
char topicName[]={"stm32"};


uint8_t Net_recv_Flag=0;
uint8_t Net_recv_set_Flag=0;
uint8_t GPS_recv_Flag=0;
uint8_t Net_recv_Init_Flag=0;
char Message[128]; 
uint8_t Reset_Flag=0;
uint8_t Reset_Flag1=0;
uint8_t Mode_Flag=0;
uint8_t Gps_Send_Array[] = {0x01,0x03,0x00,0xC8,0x00,0x11,0x04,0x38};
uint8_t test_array[] = {"Hello,I am your band"};
char HC_Tow='D';

extern uint8_t Distance_Danger_Flag;
extern char recvBuff[];

SensorData data8;

int udp_client_sample_task1(void )
{
    // 连接Wifi
    wifi_connect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD);
    mqtt_init();
    return 0;
}


#if defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT)
//连接串口屏的回复信息
void sle_uart_notification_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,errcode_t status)
{
    unused(client_id);
    unused(conn_id);
    unused(status);
        if(strstr((const char *)data->data,"####")!=NULL&&strstr((const char *)data->data,"ENDL")!=NULL)
		{
			RxFlag_Instance=strstr((const char *)data->data,"MODE");
			if(RxFlag_Instance!=NULL)
			{
				Oder.Mode= (*(RxFlag_Instance+4)-48);
                if(Current.Mode!=Oder.Mode)
                {
                    Current.Mode=Oder.Mode;
                    Mode_Flag=Current.Mode;
                    if(Mode_Flag==2)
                    Net_recv_Init_Flag=1;
                    else
                    Net_recv_Init_Flag=0;
                    sprintf(Message,"MODE%d",Current.Mode);
                    uapi_uart_write(CONFIG_UART_BUS_ID,(uint8_t*)Message,strlen(Message), 50);
                }
			}
            RxFlag_Instance=strstr((const char *)data->data,"SERVO");
			if(RxFlag_Instance!=NULL)
			{
                Oder.Servo= (*(RxFlag_Instance+5)-48);
                Oder.Servo_speed= (*(RxFlag_Instance+6)-48)*100+(*(RxFlag_Instance+7)-48)*10+(*(RxFlag_Instance+8)-48);
                Oder.Servo_speed_buff[0]= (*(RxFlag_Instance+6));
                Oder.Servo_speed_buff[1]= (*(RxFlag_Instance+7));
                Oder.Servo_speed_buff[1]= (*(RxFlag_Instance+8));
                if(Current.Servo!=Oder.Servo||Current.Servo_speed!=Oder.Servo_speed)
                {
                    Current.Servo_speed=Oder.Servo_speed;
                    Current.Servo=Oder.Servo;
                    sprintf(Message,"SERVO%d%c%c%c",Current.Servo,*(RxFlag_Instance+6),*(RxFlag_Instance+7),*(RxFlag_Instance+8));
                    uapi_uart_write(CONFIG_UART_BUS_ID,(uint8_t*)Message,strlen(Message), 50);
                }
				
			}
            RxFlag_Instance=strstr((const char *)data->data,"MOTOR");
			if(RxFlag_Instance!=NULL)
			{
				Oder.Motor= (*(RxFlag_Instance+5)-48);
                Oder.Motor_speed= (*(RxFlag_Instance+6)-48)*100+(*(RxFlag_Instance+7)-48)*10+(*(RxFlag_Instance+8)-48);
                Oder.Motor_speed_buff[0]= (*(RxFlag_Instance+6));
                Oder.Motor_speed_buff[1]= (*(RxFlag_Instance+7));
                Oder.Motor_speed_buff[2]= (*(RxFlag_Instance+8));
                if(Current.Motor!=Oder.Motor||Current.Motor_speed!=Oder.Motor_speed)
                {
                    Current.Motor=Oder.Motor;
                    Current.Motor_speed=Oder.Motor_speed;
                    sprintf(Message,"MOTOR%d%c%c%c",Current.Motor,*(RxFlag_Instance+6),*(RxFlag_Instance+7),*(RxFlag_Instance+8));
                    uapi_uart_write(CONFIG_UART_BUS_ID,(uint8_t*)Message,strlen(Message), 50);
                }
			}
            RxFlag_Instance=strstr((const char *)data->data,"Warn");
			if(RxFlag_Instance!=NULL)
			{
				Oder.Warn= (*(RxFlag_Instance+4)-48);
                if(Oder.Warn==1)
                {
                    Distance_Danger_Flag=1;
                }
                 if(Oder.Warn==0)
                {
                    Distance_Danger_Flag=0;
                }
			}
      }
    osal_printk("\n sle uart recived data : %s\r\n", data->data);
}





void sle_uart_indication_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,
    errcode_t status)
{
    unused(client_id);
    unused(conn_id);
    unused(status);
    osal_printk("\n sle uart recived data : %s\r\n", data->data);
    uapi_uart_write(CONFIG_UART_BUS_ID, (uint8_t *)(data->data), data->data_len, 50);
}
//连接小车的回复信息
static void sle_uart_client_read_int_handler(const void *buffer, uint16_t length, bool error)
{
    unused(error);
    ssapc_write_param_t *sle_uart_send_param = get_g_sle_uart_send_param();
    uint16_t g_sle_uart_conn_id = get_g_sle_uart_conn_id();
    sle_uart_send_param->data_len = length;
    sle_uart_send_param->data = (uint8_t *)buffer;
    ssapc_write_req(0, g_sle_uart_conn_id, sle_uart_send_param);
}

//连接定位器的回复信息
static void uart_client_read_int_handler(const void *buffer, uint16_t length, bool error)
{
    uint8_t *data= (uint8_t *)buffer;
    unused(error);
    Uart_Position_Print(data);
}


void sle_uart_client_send_data(const uint8_t *data, uint16_t length)
{
    ssapc_write_param_t *sle_uart_send_param = get_g_sle_uart_send_param();
    uint16_t g_sle_uart_conn_id = get_g_sle_uart_conn_id();
    sle_uart_send_param->data_len = length;
    sle_uart_send_param->data = (uint8_t *)data;
    ssapc_write_req(0, g_sle_uart_conn_id, sle_uart_send_param);
}

static void *sle_uart_client_task(const char *arg)
{
    unused(arg);
//  udp_client_sample_task1();
    /* UART pinmux. */
    uart_init_pin();
    /* UART init config. */
    uart_init_config();
    uapi_uart_unregister_rx_callback(CONFIG_UART_BUS_ID);
    errcode_t ret = uapi_uart_register_rx_callback(CONFIG_UART_BUS_ID,
                                                   UART_RX_CONDITION_FULL_OR_IDLE,
                                                   1, uart_client_read_int_handler);
    sle_uart_client_init(sle_uart_notification_cb, sle_uart_indication_cb);
    if (ret != ERRCODE_SUCC) {
        osal_printk("Register uart1 callback fail.");
        return NULL;
    }
    app_i2c_init_pin();
    MPU6050_Init();		//MPU6050初始化
    pwm_init();
//  HC-SR04定时驱动
    timer_task();


    Coordinate current1 = {
        .latitude=39.984094,
        .longitude=116.307528
        };
    Coordinate target1 = {
        .latitude=39.984594,
        .longitude=116.308528
        };
    double current_heading = 90.0;
    Oder.Servo=1;
    Oder.Motor=1;
    Oder.Servo_speed_buff[0]='0';
    Oder.Servo_speed_buff[1]='5';
    Oder.Servo_speed_buff[2]='0';
    Oder.Motor_speed_buff[0]='0';
    Oder.Motor_speed_buff[1]='0';
    Oder.Motor_speed_buff[2]='0';
while(1)
{           
            sprintf(Message,"MOTOR1006SERVO1050");
            uapi_uart_write(CONFIG_UART_BUS_ID,(uint8_t*)Message,strlen(Message), 50);
    // if(Mode_Flag==1)//自控模式的主程序
    // {
        
    // }
    // if(Mode_Flag==2)//网络模式的主程序
    // {
    //     if(GPS_recv_Flag==0)
    //     {
    //         Net_recv_Init_Flag=1;
    //         uapi_uart_write(2, (uint8_t *)(Gps_Send_Array), sizeof(Gps_Send_Array), 50);
    //         osal_printk("Request for GPS Imfomations\r\n\r\n");
    //     }
    //     if(GPS_recv_Flag==1)
    //     {
    //         osal_printk("Set the imformation from Net\r\n\r\n");
    //         if(Net_recv_Flag==1)
    //         {
    //             RxFlag_Instance=strstr((const char *)recvBuff,"Latitude");
    //             Position_Analyse_Net.Latitude=
    //             (*(RxFlag_Instance+11)-48)*10+
    //             (*(RxFlag_Instance+12)-48)*1+
    //             (*(RxFlag_Instance+14)-48)/10.0+
    //             (*(RxFlag_Instance+15)-48)/100.0+
    //             (*(RxFlag_Instance+16)-48)/1000.0+
    //             (*(RxFlag_Instance+17)-48)/10000.0+
    //             (*(RxFlag_Instance+18)-48)/100000.0+
    //             (*(RxFlag_Instance+19)-48)/1000000.0;
    //             RxFlag_Instance=strstr((const char *)recvBuff,"Longitude");
    //             Position_Analyse_Net.Longitude=
    //             (*(RxFlag_Instance+12)-48)*100+
    //             (*(RxFlag_Instance+13)-48)*10+
    //             (*(RxFlag_Instance+14)-48)*1+
    //             (*(RxFlag_Instance+16)-48)/10.0+
    //             (*(RxFlag_Instance+17)-48)/100.0+
    //             (*(RxFlag_Instance+18)-48)/1000.0+
    //             (*(RxFlag_Instance+19)-48)/10000.0+
    //             (*(RxFlag_Instance+20)-48)/100000.0+
    //             (*(RxFlag_Instance+21)-48)/1000000.0;
    //         }
    //         current1.latitude=Position_Analyse.Latitude;
    //         current1.longitude=Position_Analyse.Longitude;
    //         current_heading=Position_Analyse.Hearding;

    //         target1.latitude=Position_Analyse_Net.Latitude;
    //         target1.longitude=Position_Analyse_Net.Longitude;



    //         double distance = calculate_distance(current1, target1);
    //         // 计算目标航向
    //         double target_heading = calculate_target_heading(current1, target1);
    //         // 计算需要调整的角度
    //         double turn_angle = calculate_turn_angle(current_heading, target_heading);


    //         //输出结果
    //         sprintf(Sel_Send_Buff,"当前位置: %.6f, %.6f\n", current1.latitude, current1.longitude);
    //         osal_printk("%s",Sel_Send_Buff);
    //         sprintf(Sel_Send_Buff,"目标位置: %.6f, %.6f\n", target1.latitude, target1.longitude);
    //         osal_printk("%s",Sel_Send_Buff);
    //         sprintf(Sel_Send_Buff,"当前航向: %.2f 度\n", current_heading);
    //         osal_printk("%s",Sel_Send_Buff);
    //         sprintf(Sel_Send_Buff,"目标航向: %.2f 度\n", target_heading);
    //         osal_printk("%s",Sel_Send_Buff);
    //         sprintf(Sel_Send_Buff,"需要调整的角度: %.2f 度\n", turn_angle);
    //         osal_printk("%s",Sel_Send_Buff);
    //         sprintf(Sel_Send_Buff,"到目标的距离: %.2f 米\n", distance);
    //         osal_printk("%s",Sel_Send_Buff);
            
    //         // 根据调整角度判断转向
    //         if (turn_angle > 5.0) {
    //         sprintf(Sel_Send_Buff,"SERVO2%.2f", turn_angle);
    //         // osal_printk("%s",Sel_Send_Buff);
    //         } else if (turn_angle < -5.0) {
    //         sprintf(Sel_Send_Buff,"SERVO1%.2f",-turn_angle);
    //         // osal_printk("%s",Sel_Send_Buff);
    //         } 
    //         // else {
    //         // sprintf(Sel_Send_Buff,"转向建议: 保持当前航向\n");
    //         // osal_printk("%s",Sel_Send_Buff);
    //         // }
    //         // osal_printk("Refresh the imformation for Screen\r\n\r\n");
    //         GPS_recv_Flag=0;
    //     }
    // }
    //  if(Mode_Flag==3)//记忆模式的主程序
    // {
        
    // }

generatePwm(2,0.077,1000);
// osal_msleep(1000);
if(Distance_Danger_Flag==0)
{
    sprintf(Message,"MOTOR0000");
    uapi_uart_write(CONFIG_UART_BUS_ID,(uint8_t*)Message,strlen(Message), 50);
    generatePwm(2,0.030,1000);
    // osal_msleep(1000);
    if(Distance_Danger_Flag==1)
    {
        sprintf(Message,"MOTOR3006SERVO2050");
        uapi_uart_write(CONFIG_UART_BUS_ID,(uint8_t*)Message,strlen(Message), 50);
        osal_mdelay(1000);
    }
    else{
        generatePwm(2,0.126,1000);
        // osal_msleep(1000);
        if(Distance_Danger_Flag==1)
        {
            sprintf(Message,"MOTOR4006SERVO2050");
            uapi_uart_write(CONFIG_UART_BUS_ID,(uint8_t*)Message,strlen(Message), 50);
            osal_mdelay(1000);
        }
    } 
}
// osal_msleep(1000);



    // if(Distance_Danger_Flag==0)
    // {
    //     sprintf(Message,"Danger");
    //     uapi_uart_write(CONFIG_UART_BUS_ID,(uint8_t*)Message,strlen(Message), 50);
    //     Reset_Flag+=1;
    //     Reset_Flag1=0;
    //     if(Reset_Flag==1)
    //     {
    //         generatePwm(2,0.030,1000);
    //         HC_Tow='L';
    //     }
    //     if(Reset_Flag==2)
    //     {
    //         generatePwm(2,0.126,1000);
    //         HC_Tow='R';
    //     }
    //     // osal_msleep(500);
    // }
    // if(Distance_Danger_Flag==1)
    // {
    //     sprintf(Message,"Indanger");
    //     uapi_uart_write(CONFIG_UART_BUS_ID,(uint8_t*)Message,strlen(Message), 50);
    //     sprintf(Sel_Send_Buff,"page1.bt1.val=1\xff\xff\xff");
    //     sle_uart_client_send_data((uint8_t*)Sel_Send_Buff,strlen(Sel_Send_Buff));
    //     sprintf(Sel_Send_Buff,"page6.bt1.val=1\xff\xff\xff");
    //     sle_uart_client_send_data((uint8_t*)Sel_Send_Buff,strlen(Sel_Send_Buff));
    //     sprintf(Sel_Send_Buff,"page7.bt1.val=1\xff\xff\xff");
    //     sle_uart_client_send_data((uint8_t*)Sel_Send_Buff,strlen(Sel_Send_Buff));
    //     osal_printk("%s",Sel_Send_Buff);
    //     if(HC_Tow=='L')
    //     {
    //         sprintf(Message,"MOTOR3006SERVO2050");
    //         uapi_uart_write(CONFIG_UART_BUS_ID,(uint8_t*)Message,strlen(Message), 50);
    //     }
    //     if(HC_Tow=='R')
    //     {
    //         sprintf(Message,"MOTOR4006SERVO2050");
    //         uapi_uart_write(CONFIG_UART_BUS_ID,(uint8_t*)Message,strlen(Message), 50);
    //     }
        
    //     // osal_msleep(1000);
    //     Reset_Flag=0;
    //     Reset_Flag1=1;
    // } 
    // // if(Reset_Flag1==1&&Distance_Danger_Flag==1)
    // // {
    // //     HC_Tow='D';
    // //     sprintf(Message,"MOTOR%d%c%c%cSERVO%d%c%c%c",Oder.Motor,Oder.Motor_speed_buff[0],Oder.Motor_speed_buff[1],Oder.Motor_speed_buff[2],Oder.Servo,Oder.Servo_speed_buff[0],Oder.Servo_speed_buff[1],Oder.Servo_speed_buff[2]);
    // //     uapi_uart_write(CONFIG_UART_BUS_ID,(uint8_t*)Message,strlen(Message), 50);
    // //     Reset_Flag1=0;
    // // }      
    // // osal_msleep(1000);
    // osal_mdelay(500);
    // generatePwm(2,0.077,1000);
}
return NULL;
}
#endif



static void sle_uart_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
#if defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT)
    task_handle = osal_kthread_create((osal_kthread_handler)sle_uart_client_task, 0, "SLEUartDongleTask",
                                      SLE_UART_TASK_STACK_SIZE);
#endif /* CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT */
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, SLE_UART_TASK_PRIO);
    }
    osal_kthread_unlock();
}

/* Run the sle_uart_entry. */
app_run(sle_uart_entry);