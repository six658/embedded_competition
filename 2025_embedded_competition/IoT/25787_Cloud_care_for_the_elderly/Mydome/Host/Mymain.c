#include "securec.h"
#include "sle_device_discovery.h"
#include "sle_connection_manager.h"
#include "sle_ssap_client.h"
#include "soc_osal.h"
#include "app_init.h"
#include "common_def.h"
#include "debug_print.h"
#include "pinctrl.h"
#include "gpio.h"
#include "../common/common.h"
#include "Sle_client.h"
#include "MQTTClient.h"
#include "MQTTClientPersistence.h"
#include "../Host/mqtt/mqtt_init.h"
#include "timer.h"
#include "tcxo.h"
#include "chip_core_irq.h"
#include "My_function.h"
#include "uart.h"
#include "My_uart.h"
osal_task *Mqtt_Sle_handle = NULL;
osal_task *Key_handle = NULL;
Key_function function=_none;
Mqtt_pub_data Mqtt_pub;
Data_Type pub_sen_type;
//通知事件上报钩子
 void Sle_notification(uint8_t cleint_id,
                                         uint16_t conn_id,
                                         ssapc_handle_value_t *data,
                                         errcode_t status)
{
   // unused(cleint_id);
   // unused(conn_id);
   if( function== _none)//空闲状态再接收数据
   {
    unused(status);
    PRINT("client_id:%d,conn_id:%d\r\n",cleint_id,conn_id);
    SensorDataPacket_Header *header = ParseSensorDataHeader(data->data, data->data_len);
    if (!header) {
        PRINT("[SLE Client] Failed to parse header.\r\n");
        return;
    }

    PRINT("[SLE Client] Device ID: 0x%02X\r\n", header->deviceId);
    PRINT("[SLE Client] Item Count: %d\r\n", header->itemCount);
    SensorDataItem *items = header->items;

    for (int i = 0; i < header->itemCount; i++) {
        PRINT("[SLE Client] Item[%d] Type: %d, Value: %d\r\n",i,items[i].dataType,items[i].value);
        switch (items[i].dataType)
        {
        case Mq2:
        pub_sen_type=Mq2;
        Mqtt_pub.Anfang.Mq2_value=items[i].value;    
            break;
        case Mq7:
        pub_sen_type=Mq7;
        Mqtt_pub.Anfang.Mq7_value=items[i].value;
            break;
        case Hr:
        pub_sen_type=Hr;
        Mqtt_pub.Hr_data=items[i].value;
            break;
        case Breathe:
        pub_sen_type=Breathe;
        Mqtt_pub.Br_data=items[i].value;
            break;
        case Body_Act:
        pub_sen_type=Body_Act;
        Mqtt_pub.Body_data=items[i].value;
            break;
        case Bed_Act:
        pub_sen_type=Bed_Act;
        Mqtt_pub.Sleep_10min_data._Bed=items[i].value;
            break;
        default:
            break;
        }
    }
    function=Mqtt_pub_dat;
   }

}


//指示事件上报钩子
 void Sle_indication(uint8_t client_id,
                                       uint16_t conn_id,
                                       ssapc_handle_value_t *data,
                                       errcode_t status)
{  
    unused(client_id);
    unused(conn_id);
    unused(status);
    osal_printk("\n sle uart recived data : %s\r\n", data->data);
}


static uint8_t key1=0,key2=0,key3=0;
static uint8_t key1_value=0,key2_value=0,key3_value=0;
static void Key1_callback_func(pin_t pin, uintptr_t param)
{
    UNUSED(pin);
    UNUSED(param);
    key1=1;
    key1_value=25;
}
static void Key2_callback_func(pin_t pin, uintptr_t param)
{
    UNUSED(pin);
    UNUSED(param);
    key2=1;
    key2_value=25;
}
static void Key3_callback_func(pin_t pin, uintptr_t param)
{
    UNUSED(pin);
    UNUSED(param);
    key3=1;
    key3_value=25;
}



timer_handle_t timer_index[1] = {0};
typedef struct timer_info {
    uint32_t start_time;
    uint32_t end_time;
    uint32_t delay_time;
} timer_info_t;
static timer_info_t g_timers_info[1] = {{0, 0, 8000}};

void Timer2Callback(uintptr_t data)
{
    uint32_t timer = (uint32_t)data;
    g_timers_info[timer].end_time = uapi_tcxo_get_ms();
    g_timers_info[0].start_time = g_timers_info[0].end_time;
    uapi_timer_start(timer_index[0], g_timers_info[0].delay_time, Timer2Callback,0); // 周期定时器
    if(key1_value)key1_value--;
    else if(key2_value)key2_value--;
    else if(key3_value)key3_value--;
}
static void app_uart_write_int_handler(const void *buffer, uint32_t length, const void *params)
{
    unused(params);
    unused(length);
    unused(buffer);
}

static uint16_t Temp=0;
static void uart_read_int_handler(const void *buffer, uint16_t length, bool error)
{
    unused(error);
    if (buffer == NULL || length == 0)
    {
        osal_printk("uart%d int mode transfer illegal data!\r\n", UART2_ID);
        return;
    }  
    if(Get_Body_Temp((uint8_t *)buffer,length,&Temp)!=0) function= measure_body_temperature; 
    Clear_Rx_buf();
}

void Sle_Mqtt_task(void)
{
   sle_client_init(Sle_notification,Sle_indication);//初始化星闪
   Mqtt_init();//初始化连接云平台
   Usart1_init();//初始化串口
   Uart2_init();
   if (uapi_uart_register_rx_callback(UART2_ID, UART_RX_CONDITION_FULL_OR_SUFFICIENT_DATA_OR_IDLE,
                                       1, uart_read_int_handler) == ERRCODE_SUCC)
    {
        osal_printk("uart%d int mode register receive callback succ!\r\n", UART2_ID);
    }
    Blood_Init();
}

void Key_task(void)
{  
    static uint8_t Send_command[7]={0xAA,0xA5,0x03,0x01,0x04,0x55};
    Key_Init(Key1_callback_func,Key2_callback_func,Key3_callback_func);
    uapi_timer_init();
    uapi_timer_adapter(1, TIMER_1_IRQN, 1);
    uapi_timer_create(1, &timer_index[0]);
    g_timers_info[0].start_time = uapi_tcxo_get_ms();
    uapi_timer_start(timer_index[0], g_timers_info[0].delay_time, Timer2Callback, 0); // 1代表定时器参数，用于传递给定时器回调函数
    while(1)
    {
        if(key1&&!key1_value)
        {
            key1=!key1; osal_printk("Key1 pressed.\r\n");
            function= measure_blood_pressure;
        }
        else  if(key2&&!key2_value)
        {
            key2=!key2; osal_printk("Key2 pressed.\r\n");
            uapi_uart_write_int(UART2_ID, Send_command, 7, 0, app_uart_write_int_handler);//发送测温命令
        }
         else  if(key3&&!key3_value)
        {
            key3=!key3; osal_printk("Key3 pressed.\r\n");            
            function= seek_help;
        }
          osal_msleep(100); 
    }
}


void Function_task(void)
{   
    blood_pressure_data blood_data={0};
    while(1)
    {
     switch (function)
     {
     case measure_blood_pressure:
     osal_kthread_suspend(Key_handle);
     function=Get_Blood_data(&blood_data);
     if(function==_none)
     {
       osal_printk("Blood_higt:%d,Blood_low:%d\r\n",blood_data.high_pressure,blood_data.low_pressure);
       tjc_up_data(1,2,blood_data.high_pressure);
       tjc_up_data(1,3,blood_data.low_pressure);
       tjc_skip_page(1);
       mqtt_publish_int("higt_pressure",blood_data.high_pressure);
       osal_mdelay(100);
       mqtt_publish_int("low_pressure",blood_data.low_pressure);
       osal_kthread_resume(Key_handle);
     } 
     osal_msleep(100); 
        break;
     case measure_body_temperature://收到体温数据 
           osal_printk("Body_Temp:%d.%d\r\n",Temp/10,Temp%10);
           mqtt_publish_float("temp",(float)Temp/10.0f);
           tjc_up_data(2,4,Temp/10);
           tjc_up_data(2,5,Temp%10);
           tjc_skip_page(2);

           function= _none;
        break;
     case seek_help:
        mqtt_publish_bool("KEY",1);
        function= _none;
        break;
     case Mqtt_pub_dat:
           switch (pub_sen_type)
        {
        case Mq2:
        mqtt_publish_int_two("mq2",Mqtt_pub.Anfang.Mq2_value,"co",Mqtt_pub.Anfang.Mq7_value);     
            break;
        case Mq7:
        mqtt_publish_int_two("mq2",Mqtt_pub.Anfang.Mq2_value,"co",Mqtt_pub.Anfang.Mq7_value); 
            break;
        case Hr:
        mqtt_publish_int("Hr",Mqtt_pub.Hr_data);
            break;
        case Breathe:
        mqtt_publish_int("Br",Mqtt_pub.Br_data);
            break;
        case Body_Act:
        mqtt_publish_bool("environment",Mqtt_pub.Body_data);
            break;
        case Bed_Act:
        mqtt_publish_bool("Bed",Mqtt_pub.Sleep_10min_data._Bed);
            break;
        default:
            break;
        }         
         function= _none;
         osal_mdelay(100); 
        break;
     case _none:
        osal_msleep(2000); 
        break;
     default:       
         function=_none;
        break;
     }
      
    }
}

static void Host_main(void)
{
    osal_task *task_handle = NULL;

    osal_kthread_lock();
    Mqtt_Sle_handle = osal_kthread_create((osal_kthread_handler)Sle_Mqtt_task, 0, "Mqtt_Sle_handle",
                                      0x3000);
    if (Mqtt_Sle_handle != NULL) {
        osal_kthread_set_priority(Mqtt_Sle_handle, 24);
    }

    Key_handle = osal_kthread_create((osal_kthread_handler)Key_task, 0, "Key_task",
                                      0x1000);
    if (Key_handle != NULL) {
        osal_kthread_set_priority(Key_handle, 23);
    }
    task_handle = osal_kthread_create((osal_kthread_handler)Function_task, 0, "Function_task",
                                      0x1000);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, 23);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();
}

/* Run the example_sle_led_server_entry. */
 app_run(Host_main);