////////////////////第一次使用，要更改WIFI、TCP的IP和本地MQTT的URL。详细步骤请看readme.md的配置与调试
#include "stdlib.h"
#include "app_init.h"
#include "cmsis_os2.h"
#include "common_def.h"

#include "wifi_device.h"
#include "wifi_event.h"
#include "wifi_hotspot.h"
#include "wifi_hotspot_config.h"

#include "uart.h"
#include "MQTTClientPersistence.h"

#include "devices/wifi_connect.h"
#include "devices/mqtt_user.h"
#include "devices/ble_init.h"
#include "devices/sle_init.h"
#include "devices/TCP.h"
#include "devices/hal_bsp_sht20.h"
#include "devices/step_motor.h"
#include "devices/hal_bsp_ap3216.h"
#include "devices/hal_bsp_aw2013.h"
#include "devices/hal_bsp_ssd1306.h"
#include "devices/DC_motor.h"
#include "devices/uart_yuy.h"

extern int MQTTClient_init(void);

volatile int need_reinit_tcp = 0;
volatile int need_reinit_mqtt_local = 0;
volatile int need_reinit_mqtt_cloud = 0; 

volatile int home_window_value=0;

float humidity = 0;    // 湿度值
float temperature = 0; // 温度值
uint16_t ir = 0;
uint16_t als = 0;//光照传感器
uint16_t ps = 0; 


/* 外设初始化 */////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
static uint8_t init_once(void) {
    static int initialized = 0;
    if (!initialized) 
    {
        if (wifi_connect("lhj","20242023") == ERRCODE_SUCC) {//////////////////////////////////////////////////////

            SHT20_Init();//温湿度传感器
            my_gpio_init(SENSOR_IO,GPIO_LEVEL_LOW);//蜂鸣器
            my_gpio_init(LED_IO,GPIO_LEVEL_HIGH);//板载LED
            my_gpio_init(GPIO_06,GPIO_LEVEL_LOW);//客厅
            my_gpio_init(GPIO_03,GPIO_LEVEL_LOW);//客厅灯
            
            AW2013_Init();//环境光收集传感器
            AP3216C_Init();//RGB灯
            MQTTClient_init();
            PWM_Init();//风扇、窗帘
            UART_Init();//语音模块
            initialized = 1;
            return 1; // 初始化成功返回 1
        }
        return 0; // 初始化失败返回 0
    }
    return 1; // 已经初始化过返回 1
}


/* TCP 通信函数 */////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
void tcp_communication_task(void *argument) {
    unused(argument);

    uint8_t init_status = 0;
    while (!init_status) {
        init_status = init_once();
        if (!init_status) {
            osal_msleep(1000);
            printf("TCP正在等待wifi初始化\n");
        }
    }

    //软件APP所在设备的IP地址。
    char *tcp_server_ip="192.168.43.204";


    char recv_buf[512];
    int recv_len;
    // static const char *TCP_SEND_DATA = "end\r\n";
    int tcp_client_1;
    uint8_t* answers = NULL;
    int answer_waiting_state = -1;
    int answer_reported[MAX_QUESTIONS] = {0};
    int need_send_uart = 0;
    int question_num = 4;
    int keep;

    while (1) 
    {
        tcp_client_1=TCP_client_init(tcp_server_ip);

        answer_waiting_state = -1;
        memset(answer_reported, 0, MAX_QUESTIONS * sizeof(int));
        answers = NULL;
        SSD1306_CLS();
        SSD1306_ShowStr(OLED_TEXT16_COLUMN_10, OLED_TEXT16_LINE_3, "TCP_CONNECT", TEXT_SIZE_16);
        
        while(1) 
        {
            memset(recv_buf, 0, sizeof(recv_buf));
            osal_msleep(100);

            keep = send(tcp_client_1, "keep", strlen("keep"), 0); 
            if (keep <= 0) {
                SSD1306_CLS();
                SSD1306_ShowStr(OLED_TEXT16_COLUMN_10, OLED_TEXT16_LINE_3, "TCP_DISCONNECT", TEXT_SIZE_16);
                break;
            }

            recv_len = recv(tcp_client_1, recv_buf, sizeof(recv_buf) - 1, MSG_DONTWAIT);
            
            process_received_data(tcp_client_1, recv_buf, recv_len, &answers, &answer_waiting_state, &need_send_uart, answer_reported);

            if (need_reinit_tcp == 1) {
                SSD1306_CLS();
                SSD1306_ShowStr(OLED_TEXT16_COLUMN_10, OLED_TEXT16_LINE_3, "TCP_DISCONNECT", TEXT_SIZE_16);
                tcp_server_ip = lhj_ip;
                printf("我在换网");
                need_reinit_tcp=0;
                break;
            }

            if (answer_waiting_state >= 0 && answer_waiting_state <= question_num && answers != NULL) {
                process_answer_state_machine(tcp_client_1, answers, &answer_waiting_state, answer_reported, &need_send_uart, question_num);
            }

            osal_mdelay(50);
        }
        
        lwip_close(tcp_client_1);
        printf("服务器已断开连接或者正在换网\n");
    }
    
    osal_msleep(100);
}


/* MQTT_local(本地) 通信函数 *///////////////////////////////////////////////////////////////////////////////////////////////////////////
void mqtt_communication_task(void *argument) 
{
    unused(argument);

    // wifi、开发板外设初始化
    uint8_t init_status = 0;
    while (!init_status) {        //（若在其他任务中初始化过，便不会执行这段代码）
        init_status = init_once();
        if (!init_status) {
            osal_msleep(1000);
            printf("本地mqtt客户端正在等待wifi初始化\n");
        }
    }

    // 本地MQTT处理
    char text[50];
    while(1)
    {
        MQTTClient mqtt_client_1 = mqtt_local_init();    
        if(mqtt_client_1==NULL)
        {
            printf("服务器未开启");
            break;
        }

        mqtt_subscribe(mqtt_client_1, "switch");   
        mqtt_subscribe(mqtt_client_1, "switch2");  
        mqtt_subscribe(mqtt_client_1, "switch3");   
        mqtt_subscribe(mqtt_client_1, "pub_topic");   
        mqtt_subscribe(mqtt_client_1, "fan");   
        mqtt_subscribe(mqtt_client_1, "fan2");   
        mqtt_subscribe(mqtt_client_1, "motor");   
         
        while (1) 
        {
            osal_msleep(500);
            sprintf(text, "{ \"temperature\": %.2f, \"humidity\": %.2f, \"brightness\": %.2f }", temperature, humidity,(float)als);
            if (mqtt_publish(mqtt_client_1, MQTT_TOPIC_PUB, text) != ERRCODE_SUCC) {   
                printf("Failed to publish MQTT_local message\n");
            }


            //换网
            if(need_reinit_mqtt_local==1)
            {
                need_reinit_mqtt_local=0;
                break;
            }
        }
        osal_msleep(200);
        MQTTClient_destroy(&mqtt_client_1);
    }
}



/* MQTT_cloud（云端） 通信函数 *//////////////////////////////////////////////////////////////////////////////////////////////////////////////
void mqtt_cloud_communication_task(void *argument)
{
    unused(argument);
    
    //wifi、开发板外设初始化
    uint8_t init_status = 0;
    while (!init_status)     //（若在其他任务中初始化过，便不会执行这段代码）
    {
        init_status = init_once();
        if (!init_status) {
            osal_msleep(1000);
            printf("云端mqtt客户端正在等待wifi初始化\n");
        }
    }
    
    char temp_str[50];
    char humi_str[50];
    char als_str[50];

    //云端MQTT处理
    while(1)
    {  
        AW2013_Control_RGB(0, 0, 0);
        Motor_Speed_Run0(0);
        Motor_Speed_Run1(0);

        SHT20_Init();//再次初始化。极具玄学的一步，若没有这一步，sht20的湿度部分失效。

        MQTTClient mqtt_client_2=mqtt_cloud_init();
        mqtt_subscribe(mqtt_client_2,MQTT_CMDTOPIC_SUB);

        while (1)
        {
            //显示温湿度、光照度
            SHT20_ReadData(&temperature, &humidity);
            AP3216C_ReadData(&ir, &als, &ps);
            snprintf(temp_str, sizeof(temp_str), "Temp: %.2f C", temperature);
            snprintf(humi_str, sizeof(humi_str), "Humi: %.2f %%",humidity);
            snprintf(als_str, sizeof(als_str), "Light: %04d ",als);        
            SSD1306_ShowStr(OLED_TEXT16_COLUMN_10, OLED_TEXT16_LINE_0, temp_str, TEXT_SIZE_16);
            SSD1306_ShowStr(OLED_TEXT16_COLUMN_10, OLED_TEXT16_LINE_1, humi_str, TEXT_SIZE_16);
            SSD1306_ShowStr(OLED_TEXT16_COLUMN_10, OLED_TEXT16_LINE_2, als_str, TEXT_SIZE_16);

            //其他处理
            UART_ProcessReceivedData(RSSI_main, RSSI_vice);

            //云侧MQTT
            osal_msleep(100); // 需要延时 否则会发布失败
            response_mqtt_cloud(mqtt_client_2);
            
            osal_msleep(50);
            publish_mqtt_bool_attribute(mqtt_client_2, DATA_ATTR_NAME_LED, my_io_readval(LED_IO) ? "false" : "true");
            
            osal_msleep(20);
            publish_mqtt_int_attribute(mqtt_client_2, DATA_ATTR_NAME_temperature, (int)temperature);
            
            osal_msleep(20);
            publish_mqtt_int_attribute(mqtt_client_2, DATA_ATTR_NAME_humidity, (int)humidity);

            osal_msleep(20);
            publish_mqtt_int_attribute(mqtt_client_2, DATA_ATTR_NAME_window_openRate, home_window_value);

            osal_msleep(30);
            publish_mqtt_int_attribute(mqtt_client_2, DATA_ATTR_NAME_light_value, (int)als);

            
            //换网
            if(need_reinit_mqtt_cloud==1)
            {
                need_reinit_mqtt_cloud=0;
                break;
            }

        }
        osal_msleep(200);
        MQTTClient_destroy(&mqtt_client_2);

    }
}



/* BLE通信函数 *///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
void ble_main_task(const char *arg)
{
    SSD1306_Init(); // OLED 显示屏初始化
    SSD1306_CLS();  // 清屏
    SSD1306_ShowStr(OLED_TEXT16_COLUMN_10, OLED_TEXT16_LINE_0, "initialition", TEXT_SIZE_16);

    arg = arg;
    static uint8_t next_change_wifi=0;
    //uint8_t ble_count=0;
    // 定义两个Server的配置
    ble_server_config_t server1 = {
        .addr = {.type = BLE_PUBLIC_DEVICE_ADDRESS, .addr = {0x12, 0x34, 0x56, 0x78, 0x90, 0x00}},  
        .app_uuid = {.uuid_len = 2, .uuid = {0x0, 0x0}},  
        .server_id =0,
        .local_name = {'l', 'h', 'j', '_', 'z', 'k', 's', '_', 'n', 'c', 'q', '_', 'b', 'l', 'e'}
    };

    ble_server_config_t server2 = {
        .addr = {.type = BLE_PUBLIC_DEVICE_ADDRESS, .addr = {0x12, 0x34, 0x56, 0x78, 0x90, 0x01}},  // 地址2
        .app_uuid = {.uuid_len = 2, .uuid = {0x02, 0x00}},  
        .server_id =0,
        .local_name = {'l', 'h', 'j', '_', 't', 'e', 's', 't', '_', 's', 'e', 'r', 'v', 'e', 'r'}
    };
    while(1)
    {
    ble_server_init(&server1);
    while (1) {

        if(ble_need_reset==1)
           {
                ble_need_reset=0;
                next_change_wifi=0;
                orange_connection_state=0;
                disable_ble();
                printf("进入ble重新初始化");
                break;
           }

        if(wifi_SSID!=NULL&&wifi_PASSWORD!=NULL) 
        {
           SSD1306_CLS();  // 清屏
           SSD1306_ShowStr(OLED_TEXT16_COLUMN_10, OLED_TEXT16_LINE_3, "changing_wifi", TEXT_SIZE_16);         
           if(wifi_disconnect()==ERRCODE_SUCC)
           {
                printf("断开网络成功");
                osal_printk("wifi_SSID: %s\n", wifi_SSID);
                osal_printk("wifi_PASSWORD: %s\n", wifi_PASSWORD);
                osal_printk("当前网络IP为:%s\n",lhj_ip);
                if(wifi_connect(wifi_SSID,wifi_PASSWORD)==ERRCODE_SUCC)
                {
                    printf("连接新的网络成功");
                    SSD1306_CLS();  // 清屏
                    SSD1306_ShowStr(OLED_TEXT16_COLUMN_10, OLED_TEXT16_LINE_3, "changWifiSucc", TEXT_SIZE_16);
                    printf(wifi_ip_address);
                    // 设置全局标志变量
                    need_reinit_tcp = 1;
                    need_reinit_mqtt_local = 1;
                    need_reinit_mqtt_cloud = 1;                    
                    // 释放内存
                    osal_vfree(wifi_SSID);
                    osal_vfree(wifi_PASSWORD);
                    wifi_SSID=NULL;
                    wifi_PASSWORD=NULL;
                    ble_server_init(&server2);
                    
                    while(1)
                    {     
                        osal_msleep(500);
                        

                        if(ble_need_reset==1)
                        {
                            
                            next_change_wifi=0;
                            orange_connection_state=0;
                            disable_ble();
                            printf("进入ble重新初始化");
                            break;
                        }

                        if (orange_connection_state==1 || next_change_wifi==1)
                        {
                            osal_msleep(200);
                            ble_server_send_report((uint8_t *)wifi,strlen(wifi),1);
                            printf("我已经发送wifi信息给香橙派了");
                            orange_connection_state=0;
                            next_change_wifi=0;
                        }
                        printf("此刻，我正在等待香橙派回复");
                        if (orange != NULL )
                        {   
                            printf("香橙派已回复");
                            osal_vfree(orange);
                            orange=NULL;
                            my_io_setval(LED_IO, GPIO_LEVEL_LOW);
                            osal_mdelay(1000);
                            my_io_setval(LED_IO, GPIO_LEVEL_HIGH);
                            next_change_wifi=1;
                           
                            break;
                        }
                    }

                }
           }
        }
        osal_msleep(200);
    }
    osal_msleep(200);
    }
}



/* sle通信函数 */////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// 
void *sle_server_task(const char *arg)
{
    unused(arg);
    osal_msleep(500); /* 500: 延时500ms */
    sle_server_init();
     
    uint32_t lhj_count=0;
    uint8_t next_state=0;
      
    msg_data_sle_t msg_data_sle = {0};
    char sle_send[100]={0};
    memset(sle_send,0,sizeof(sle_send));
    sprintf(sle_send,"{main_conn:%d}",g_sle_conn_flag);
    msg_data_sle.value=(uint8_t *)sle_send;
    msg_data_sle.value_len=strlen(sle_send);
    
    while (1) 
    {
        osal_msleep(1000);//粗糙的定时器
        
        sle_server_send_report_by_handle(msg_data_sle);   

        //利用粗糙的定时器进行其他处理
        if(count_start==1&&next_state==0&&no_need_AI_flag==0)
        {
            lhj_count=lhj_count+1;
            
            if(lhj_count>(uint16_t)time_value)
            {
                step_motor_run(clockwise_value,1);
                Motor_Speed_Run0(0);
                home_window_value = home_window_value + clockwise_value;
                lhj_count=0;

                count_start=0;               
                next_state=1;
            }
        }
        else if(next_state==1&&no_need_AI_flag==0)
        {
            lhj_count=lhj_count+1;
            printf("正在谋划关闭窗户,lhj_count计时%d秒\n",lhj_count);
             if(lhj_count>(uint16_t)time_value)
             {
                step_motor_run(clockwise_value,0);
                Motor_Speed_Run0(speed_value);
                home_window_value = home_window_value - clockwise_value;
                lhj_count=0;

                count_start=1;
                next_state=0;
             }
        }
    }
    return NULL;
}




/* 主函数 *////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
void main_task(void) {

    // 创建 TCP 任务
    osThreadAttr_t tcp_attr;
    tcp_attr.name = "tcp_communication_task";
    tcp_attr.attr_bits = 0U;
    tcp_attr.cb_mem = NULL;
    tcp_attr.cb_size = 0U;
    tcp_attr.stack_mem = NULL;
    tcp_attr.stack_size = 0x2000;
    tcp_attr.priority = osPriorityBelowNormal; 
    osThreadId_t tcp_task_id = osThreadNew((osThreadFunc_t)tcp_communication_task, NULL, &tcp_attr);
    if (tcp_task_id == NULL) {
        printf("Create tcp_communication_task fail.\r\n");
    }
    printf("Create tcp_communication_task succ.\r\n");

    // 创建 MQTT（本地） 任务
    osThreadAttr_t mqtt_attr;
    mqtt_attr.name = "mqtt_communication_task";
    mqtt_attr.attr_bits = 0U;
    mqtt_attr.cb_mem = NULL;
    mqtt_attr.cb_size = 0U;
    mqtt_attr.stack_mem = NULL;
    mqtt_attr.stack_size = 0x2000;
    mqtt_attr.priority = osPriorityBelowNormal; 
    osThreadId_t mqtt_task_id = osThreadNew((osThreadFunc_t)mqtt_communication_task, NULL, &mqtt_attr);
    if (mqtt_task_id == NULL) {
        printf("Create mqtt_communication_task fail.\r\n");
    }
    printf("Create mqtt_communication_task succ.\r\n");

    // 创建 MQTT（云端） 任务
    osThreadAttr_t mqtt_cloud_attr;
    mqtt_cloud_attr.name = "mqtt_cloud_communication_task";
    mqtt_cloud_attr.attr_bits = 0U;
    mqtt_cloud_attr.cb_mem = NULL;
    mqtt_cloud_attr.cb_size = 0U;
    mqtt_cloud_attr.stack_mem = NULL;
    mqtt_cloud_attr.stack_size = 0x2000;
    mqtt_cloud_attr.priority = osPriorityBelowNormal; 
    osThreadId_t mqtt_cloud_task_id = osThreadNew((osThreadFunc_t)mqtt_cloud_communication_task, NULL, &mqtt_cloud_attr);
    if (mqtt_cloud_task_id == NULL) {
        printf("Create mqtt_cloud_communication_task fail.\r\n");
    }
    printf("Create mqtt_cloud_communication_task succ.\r\n");

    //创建ble任务
    osal_task *task_handle_ble = NULL;
    osal_kthread_lock();
    int ret_ble = osal_msg_queue_create("ble_msg", g_msg_rev_size_ble, &g_msg_queue_ble, 0, g_msg_rev_size_ble);
    if (ret_ble != OSAL_SUCCESS) {
        osal_printk("create queue failure!,error:%x\n", ret_ble);
    }
    task_handle_ble = osal_kthread_create((osal_kthread_handler)ble_main_task, 0, "ble_main_task", 0x2000);
    if (task_handle_ble != NULL) {
        osal_kthread_set_priority(task_handle_ble, 24);
        osal_kfree(task_handle_ble);
    }
    osal_kthread_unlock();


    //创建sle任务
    osal_task *task_handle_sle = NULL;
    osal_kthread_lock();
    int ret_sle = osal_msg_queue_create("sle_msg", g_msg_rev_size_sle, &g_msg_queue_sle, 0, g_msg_rev_size_sle);
    if (ret_sle != OSAL_SUCCESS) {
        printf("create queue failure!,error:%x\n", ret_sle);
    }
    task_handle_sle =
        osal_kthread_create((osal_kthread_handler)sle_server_task, 0, "sle_server_task", 0x2000);
    if (task_handle_sle != NULL) {
        osal_kthread_set_priority(task_handle_sle, 24);
        osal_kfree(task_handle_sle);
    }
    osal_kthread_unlock();
}

// 运行示例
app_run(main_task);