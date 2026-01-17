/*

 * Copyright (c) 2023 Beijing HuaQing YuanJian Education Technology Co., Ltd
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
   *
 * http://www.apache.org/licenses/LICENSE-2.0
    *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
   */

#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

#include "ohos_init.h"
#include "cmsis_os2.h"

#include "hal_bsp_wifi.h"
#include "hal_bsp_mqtt.h"
#include "hal_bsp_mpu.h"
#include "hal_bsp_gps.h"
#include "hal_bsp_uart.h"
#include "max30102.h"
#include "iot_watchdog.h"
#include "hi_io.h"   
#include "hi_gpio.h" 
#include "iot_gpio.h"
#include "hi_time.h"
#include "hi_i2c.h"
#include "max30102.h"
#include "algorithm.h"
#include "cJSON.h"



// 设备密码 fs12345678
// 设备ID
#define DEVICE_ID "684fafdb94a9a05c3368747a_hi3861"
// MQTT客户端ID
#define MQTT_CLIENT_ID "684fafdb94a9a05c3368747a_hi3861_0_0_2025061607"
// MQTT用户名
#define MQTT_USER_NAME "684fafdb94a9a05c3368747a_hi3861"
// MQTT密码
#define MQTT_PASS_WORD "5a0f53f436f58b6da1f1c5e16c889d2e00e07f8a38ba6de3b07a7ae7aa65745f"
// 华为云平台的IP地址
#define SERVER_IP_ADDR "124.70.218.131"
// 华为云平台的IP端口号
#define SERVER_IP_PORT 1883
// 订阅 接收控制命令的主题
#define MQTT_TOPIC_SUB_COMMANDS "$oc/devices/%s/sys/commands/#"
// 发布 成功接收到控制命令后的主题
#define MQTT_TOPIC_PUB_COMMANDS_REQ "$oc/devices/%s/sys/commands/response/request_id=%s"
#define MALLOC_MQTT_TOPIC_PUB_COMMANDS_REQ "$oc/devices//sys/commands/response/request_id="

// 发布 设备属性数据的主题
#define MQTT_TOPIC_PUB_PROPERTIES "$oc/devices/%s/sys/properties/report"
#define MALLOC_MQTT_TOPIC_PUB_PROPERTIES "$oc/devices//sys/properties/report"



//max30102的宏定义
#define MAX_SDA_IO0  0
#define MAX_SCL_IO1  1  
#define MAX_I2C_IDX  1  //hi3861 i2c-1
#define MAX_I2C_BAUDRATE 400*1000 //iic work frequency 400k (400*1000) 

//这里是max30102的IIC的寄存器地址
#define MAX30102_WR_address 0xAE
#define I2C_WRITE_ADDR 0xAE
#define I2C_READ_ADDR 0xAF

//这里是Max30102的寄存器的地址
#define REG_INTR_STATUS_1 0x00
#define REG_INTR_STATUS_2 0x01
#define REG_INTR_ENABLE_1 0x02
#define REG_INTR_ENABLE_2 0x03
#define REG_FIFO_WR_PTR 0x04
#define REG_OVF_COUNTER 0x05
#define REG_FIFO_RD_PTR 0x06
#define REG_FIFO_DATA 0x07
#define REG_FIFO_CONFIG 0x08
#define REG_MODE_CONFIG 0x09
#define REG_SPO2_CONFIG 0x0A
#define REG_LED1_PA 0x0C
#define REG_LED2_PA 0x0D
#define REG_PILOT_PA 0x10
#define REG_MULTI_LED_CTRL1 0x11
#define REG_MULTI_LED_CTRL2 0x12
#define REG_TEMP_INTR 0x1F
#define REG_TEMP_FRAC 0x20
#define REG_TEMP_CONFIG 0x21
#define REG_PROX_INT_THRESH 0x30
#define REG_REV_ID 0xFE  //get max30102 infomation 
#define REG_PART_ID 0xFF


#define CLOUD_TASK_STACK_SIZE (1024 * 10)
#define CLOUD_TASK_PRIO 24
#define SENSOR_TASK_STACK_SIZE (1024 * 4)
#define SENSOR_TASK_PRIO 25

#define FLIP_THRESHOLD 70  //MPU6050触发的阈值


#define TASK_STACK_SIZE (1024 * 10)
#define MsgQueueObjectNumber 16 // 定义消息队列对象的个数

_GPS_Data Gps_data;
typedef struct message_sensorData {
    int hr;             //当前的心率值
    int spo2;           //当前的血氧值
    int state;          //当前的状态
    float lon;          // 当前的经度
    float lat;          // 当前的纬度
} msg_sensorData_t;
msg_sensorData_t sensorData = {0}; // 传感器的数据
osThreadId_t mqtt_send_task_id; // mqtt 发布数据任务ID
osThreadId_t mqtt_recv_task_id; // mqtt 接收数据任务ID
#define MQTT_SEND_TASK_TIME 3 // s
#define MQTT_RECV_TASK_TIME 1 // s
#define TASK_INIT_TIME 2 // s
#define DISPLAY_BUFF_MAX 64
#define MQTT_DATA_MAX 256
#define SERIAL_BUFFER_SIZE 1024

float lat_dd = 29.34550;
float lon_dd = 105.93922;
char time_str[128];
char gnrmc_line[256];
uint8_t alarm_flag = 0;
osTimerId_t id1;
osStatus_t status_1;


uint8_t publish_topic[MQTT_DATA_MAX] = {0};
uint8_t mqtt_data[MQTT_DATA_MAX] = {0};
uint8_t displayBuffer[DISPLAY_BUFF_MAX] = {0};
uint32_t *pun_red_led;  //max30102红光数据的指针参数
uint32_t *pun_ir_led;   //max30102红外光数据的指针参数

uint32_t aun_ir_buffer[500]; //IR LED sensor data   红外数据，用于计算血氧
int32_t n_ir_buffer_length=500;    //data length  
uint32_t aun_red_buffer[500];    //Red LED sensor data  红光数据，用于计算心率曲线以及计算心率

int32_t n_sp02; //SPO2 value
int8_t ch_spo2_valid;   //indicator to show if the SP02 calculation is valid
int32_t n_heart_rate;   //heart rate value
int8_t  ch_hr_valid;    //indicator to show if the heart rate calculation is valid
#define MAX_BRIGHTNESS 255

/**

 * @brief 组JSON数据
   */
   int Packaged_json_data(void)
   {
   cJSON *root = NULL, *array = NULL, *services = NULL;
   cJSON *properties = NULL;
   int ret = 0;

   // 组JSON数据
   root = cJSON_CreateObject(); // 创建一个对象
   services = cJSON_CreateArray();
   cJSON_AddItemToObject(root, "services", services);
   array = cJSON_CreateObject();
   cJSON_AddStringToObject(array, "service_id", "msg");
   properties = cJSON_CreateObject();
   cJSON_AddItemToObject(array, "properties", properties);
   if(sensorData.lon == 0)
   {
    sensorData.lon = lon_dd;
    sensorData.lat = lat_dd;
   }
   cJSON_AddNumberToObject(properties, "lon", sensorData.lon);
   cJSON_AddNumberToObject(properties, "lat", sensorData.lat);
   cJSON_AddNumberToObject(properties, "hr", sensorData.hr);
   cJSON_AddNumberToObject(properties, "spo2", sensorData.spo2);
   cJSON_AddNumberToObject(properties, "state", sensorData.state);
   cJSON_AddItemToArray(services, array);  // 将对象添加到数组中

   /* 格式化打印创建的带数组的JSON对象 */
   char *str_print = cJSON_PrintUnformatted(root);
   if (str_print != NULL) {
       // printf("%s\n", str_print);
       if (strcpy_s(mqtt_data, strlen(str_print) + 1, str_print) == 0) {
           ret = 0;
       } else {
           ret = -1;
       }
       cJSON_free(str_print);
   } else {
       ret = -1;
   }
   if (root != NULL) {
       cJSON_Delete(root);
   } else {
       ret = -1;
   }
   properties = str_print = root = array = services = NULL;

   return ret;
   }


/**

 * @brief MQTT  发布消息任务
   */
   void mqtt_send_task(void)
   {
   while (1) {
       // 组Topic
       memset_s(publish_topic, MQTT_DATA_MAX, 0, MQTT_DATA_MAX);
       if (sprintf_s(publish_topic, MQTT_DATA_MAX, MQTT_TOPIC_PUB_PROPERTIES, DEVICE_ID) > 0) {
           // 组JSON数据
           Packaged_json_data();
           // 发布消息
           MQTTClient_pub(publish_topic, mqtt_data, strlen((char *)mqtt_data));
       }
       sleep(1);
   }
   sleep(MQTT_SEND_TASK_TIME);
   }

int get_jsonData_value(const cJSON *const object, uint8_t *value)
{
    cJSON *json_value = NULL;
    int ret = -1;
    json_value = cJSON_GetObjectItem(object, "value");
    if (json_value) {
        if (!strcmp(json_value->valuestring, "ON")) {
            *value = 1;
            json_value = NULL;
            ret = 0; // 0为成功
        } else if (!strcmp(json_value->valuestring, "OFF")) {
            *value = 0;
            json_value = NULL;
            ret = 0;
        }
    }
    json_value = NULL;
    return ret; // -1为失败
}

/**

 * @brief 解析JSON数据
   */
   int Parsing_json_data(const char *payload)
   {
   cJSON *root = NULL, *command_name = NULL, *paras = NULL, *value = NULL;
   cJSON *red = NULL, *green = NULL, *blue = NULL;
   int ret_code = 1;
   root = cJSON_Parse((const char *)payload);
   if (root) {
       // 解析JSON数据
       command_name = cJSON_GetObjectItem(root, "command_name");
       paras = cJSON_GetObjectItem(root, "paras");
   }
   cJSON_Delete(root);
   root = command_name = paras = value = red = green = blue = NULL;
   return ret_code;
   }


void Timer1_Callback(void *arg)
{
    (void)arg;
    alarm_flag = 0;
}
// 向云端发送返回值
void send_cloud_request_code(const char *request_id, int ret_code, int request_len)
{
    char *request_topic = (char *)malloc(strlen(MALLOC_MQTT_TOPIC_PUB_COMMANDS_REQ) +
                                            strlen(DEVICE_ID) + request_len + 1);
    if (request_topic != NULL) {
        memset_s(request_topic,
                 strlen(DEVICE_ID) + strlen(MALLOC_MQTT_TOPIC_PUB_COMMANDS_REQ) + request_len + 1,
                 0,
                 strlen(DEVICE_ID) + strlen(MALLOC_MQTT_TOPIC_PUB_COMMANDS_REQ) + request_len + 1);
        if (sprintf_s(request_topic,
                      strlen(DEVICE_ID) + strlen(MALLOC_MQTT_TOPIC_PUB_COMMANDS_REQ) + request_len + 1,
                      MQTT_TOPIC_PUB_COMMANDS_REQ, DEVICE_ID, request_id) > 0) {
            if (ret_code == 0) {
                MQTTClient_pub(request_topic, "{\"result_code\":0}", strlen("{\"result_code\":0}"));
            } else if (ret_code == 1) {
                MQTTClient_pub(request_topic, "{\"result_code\":1}", strlen("{\"result_code\":1}"));
            }
        }
        free(request_topic);
        request_topic = NULL;
    }
}
/**

 * @brief MQTT接收数据的回调函数
   */
   int8_t mqttClient_sub_callback(unsigned char *topic, unsigned char *payload)
   {
   if ((topic == NULL) || (payload == NULL)) {
       return -1;
   } else {
       printf("topic: %s\r\n", topic);
       printf("payload: %s\r\n", payload);

       // 提取出topic中的request_id
       char request_id[50] = {0};
       int ret_code = 1; // 1为失败
       if (0 == strcpy_s(request_id, sizeof(request_id),
                         topic + strlen(DEVICE_ID) + strlen("$oc/devices//sys/commands/request_id="))) {
           printf("request_id: %s\r\n", request_id);
           // 解析JSON数据
           ret_code = Parsing_json_data(payload);
           send_cloud_request_code(request_id, ret_code, sizeof(request_id));
       }
   }
   return 0;
   }

/**

 * @brief MQTT  接收消息任务
   */
   void mqtt_recv_task(void)
   {
   while (1) {
       MQTTClient_sub();
       sleep(MQTT_RECV_TASK_TIME);
   }
   }


static void mpu_task(void)
{
    uint8_t ret;
    uint32_t exec1;
    MPUData data;
    uint32_t timerDelay;
    char send_buff[256];
    static int X,Y,Z;
    Uart1_Init();
    Uart1_Config();
    ret = MPU_Init();
    if (ret != 0) {
        printf("E53_SC2 Init failed!\r\n");
        return;
    }
    exec1 = 8U;
    id1 = osTimerNew(Timer1_Callback, osTimerOnce, &exec1, NULL);
    while(1)
    {
        ret = MPU_ReadData(&data);
        if (ret != 0) {
            printf("E53_SC2 Read Data!\r\n");
            return;
        }
        if (abs((int)data.Accel[ACCEL_X_AXIS] - X) > FLIP_THRESHOLD ||
            abs((int)data.Accel[ACCEL_Y_AXIS] - Y) > FLIP_THRESHOLD ||
            abs((int)data.Accel[ACCEL_Z_AXIS] - Z) > FLIP_THRESHOLD) 
        {
            X = (int)data.Accel[ACCEL_X_AXIS];
            Y = (int)data.Accel[ACCEL_Y_AXIS];
            Z = (int)data.Accel[ACCEL_Z_AXIS];
            sensorData.state = 1;
            if(!alarm_flag)
            {
                timerDelay = 2000U; //调节定时器的时间
                status_1 = osTimerStart(id1, timerDelay); // 定时器开始
                snprintf(send_buff, sizeof(send_buff), "time:%s,lat:%lf,lon:%lf,end\r\n", time_str, lat_dd, lon_dd);
                Uart1_Send_Msg(send_buff);
                memset(send_buff, 0, sizeof(send_buff));
                alarm_flag = 1;
            }
        } else {
            sensorData.state = 0;
            printf("not motion\r\n");
        }
        sleep(3); 
    }     
}


static void max30102_task(const char *arg)
{
    uint32_t un_min, un_max, un_prev_data;  
	int i,j;
	int32_t n_brightness;
	float f_temp;
	uint8_t temp[6];

    //500个中断一次
    int number_500 = 0;
    IoTGpioInit(MAX_SDA_IO13);
	IoTGpioInit(MAX_SCL_IO14);
    hi_io_set_func(MAX_SDA_IO13, HI_IO_FUNC_GPIO_13_I2C0_SDA);
    hi_io_set_func(MAX_SCL_IO14, HI_IO_FUNC_GPIO_14_I2C0_SCL);
    hi_i2c_init(MAX_I2C_IDX, MAX_I2C_BAUDRATE);
	IoTGpioInit(9);
    IoTGpioSetDir(9,IOT_GPIO_DIR_OUT);
    max30102_init();
    while(1)
    {
        maxim_max30102_read_fifo(&pun_red_led, &pun_ir_led);
        aun_red_buffer[number_500] = pun_red_led;
        aun_ir_buffer[number_500] = pun_ir_led;
        number_500 ++;
        osDelay(10U);

        un_min=0x3FFFF;
	    un_max=0;
        n_ir_buffer_length=200; //缓冲区长度100存储5秒的运行在100sps的样本
	    //读取前500个样本，确定信号范围
        if (number_500 % 200 == 0)
        {
            for(i=0;i<n_ir_buffer_length;i++)
            {
                // aun_red_buffer[i] =  pun_red_led;  //  将值合并得到实际数字
                // aun_ir_buffer[i] =   pun_ir_led; //  将值合并得到实际数字
                if(un_min>aun_red_buffer[i])
                        un_min=aun_red_buffer[i];//更新计算最小值
                if(un_max<aun_red_buffer[i])
                        un_max=aun_red_buffer[i];//更新计算最大值
            }
            
            //在计算心率前取100组样本，取的数据放在400-500缓存数组中
            for(i=100;i<200;i++){
                un_prev_data=aun_red_buffer[i-1];//临时记录上一次读取数据
                if(aun_red_buffer[i]>un_prev_data){//用新获取的一个数值与上一个数值对比
                    f_temp=aun_red_buffer[i]-un_prev_data;
                    f_temp /=(un_max-un_min);
                    f_temp*=MAX_BRIGHTNESS;//公式（心率曲线）=（新数值-旧数值）/（最大值-最小值）*255
                    n_brightness-=(int)f_temp;
                    if(n_brightness<0)
                        n_brightness=0;
                }
                else{
                    f_temp=un_prev_data-aun_red_buffer[i];
                    f_temp/=(un_max-un_min);
                    f_temp*=MAX_BRIGHTNESS;//公式（心率曲线）=（旧数值-新数值）/（最大值-最小值）*255
                    n_brightness+=(int)f_temp;
                    if(n_brightness>MAX_BRIGHTNESS)
                        n_brightness=MAX_BRIGHTNESS;
                }
						
            //un_prev_data=aun_red_buffer[i];
            //获取数据最后一个数值，没有用，主程序中未马上使用被替换
            //计算前500个样本(前5秒样本)后的心率和SpO2
            maxim_heart_rate_and_oxygen_saturation(aun_ir_buffer, n_ir_buffer_length, aun_red_buffer, &n_sp02, &ch_spo2_valid, &n_heart_rate, &ch_hr_valid); 
            }
            sensorData.hr = n_heart_rate;
            sensorData.spo2 = n_sp02;
            printf("%d\n",n_heart_rate);
            printf("%d\n",(int)n_sp02);
            number_500 = 0;
        }        
    }
}

// static void Uart_task(void)
// {
//     uint32_t len = 0;
//     char send_buff[256];
//     Uart_Init();
//     Uart_Config();

//     while(1)
//     {
//         usleep(U_SLEEP_TIME);
//         if(sensorData.state)
//         {
//             snprintf(send_buff, sizeof(send_buff), "time:%s", time_str);
//             SendMsg(send_buff);
//             memset(send_buff, 0, sizeof(send_buff));

//             snprintf(send_buff, sizeof(send_buff), "lat:%lf", lat_dd);
//             SendMsg(send_buff);
//             memset(send_buff, 0, sizeof(send_buff));

//             snprintf(send_buff, sizeof(send_buff), "lon:%lf", lon_dd);
//             SendMsg(send_buff);
//             memset(send_buff, 0, sizeof(send_buff));
//         } 
//     }
// }



void Parse_GNRMC(const char *line)
{
    // 拷贝一份以避免破坏原始内容
    char line_copy[256];
    strncpy(line_copy, line, sizeof(line_copy) - 1);
    line_copy[sizeof(line_copy) - 1] = '\0';

    char *nmea_fields[20];
    int i = 0;
    char *token = strtok(line_copy, ",");

    while (token != NULL && i < 20) {
        nmea_fields[i++] = token;
        token = strtok(NULL, ",");
    }

    if (i >= 7 && strcmp(nmea_fields[2], "A") == 0) {
        const char *utc_time = nmea_fields[1];
        if (strlen(utc_time) >= 6) {
            int hour = (utc_time[0] - '0') * 10 + (utc_time[1] - '0');
            int minute = (utc_time[2] - '0') * 10 + (utc_time[3] - '0');
            int second = (utc_time[4] - '0') * 10 + (utc_time[5] - '0');

            hour += 8;  // UTC+8 时区
            if (hour >= 24) hour -= 24;
            snprintf(time_str, sizeof(time_str), "%.2d:%.2d:%.2d", hour, minute, second);
            printf("[GNRMC] UTC Time: %s\n", time_str);
        }

        double lat_dm = atof(nmea_fields[3]);
        double lon_dm = atof(nmea_fields[5]);

        lat_dd = dm_to_dd(lat_dm);
        lon_dd = dm_to_dd(lon_dm);

        if (strcmp(nmea_fields[4], "S") == 0) lat_dd = -lat_dd;
        if (strcmp(nmea_fields[6], "W") == 0) lon_dd = -lon_dd;

        sensorData.lat = lat_dd;
        sensorData.lon = lon_dd;

        printf("[GNRMC] Latitude:  %.5lf\n", lat_dd);
        printf("[GNRMC] Longitude: %.5lf\n", lon_dd);
    } else {
        printf("[GNRMC] Invalid GPS data or missing fields\n");
    }
}

static void Gps_Uart_Task(void)
{
    uint32_t len = 0;
    unsigned char uartReadBuff[UART_BUFF_SIZE] = {0};
    Gps_Uart_Init();
    Gps_Uart_Config();

    while (1) {
        len = IoTUartRead(HI_UART_IDX_2, uartReadBuff, UART_BUFF_SIZE - 1);
        if (len > 0) 
        {
            printf("------------------------------------------------------\r\n");
            printf("%s\r\n", uartReadBuff);
            // 查找$GNRMC所在的行
            char *start = strstr(uartReadBuff, "$GNRMC");
            if(start)
            {
                char *end = strchr(start, '\n');
                if(end)
                {
                    size_t line_len = end - start + 1;
                    if (line_len < sizeof(gnrmc_line)) {
                        memcpy(gnrmc_line, start, line_len);
                        gnrmc_line[line_len] = '\0';
                        printf("[GNRMC LINE]: %s", gnrmc_line);
                        Parse_GNRMC(gnrmc_line);
                        memset(gnrmc_line, 0, sizeof(gnrmc_line));
                    }
                }
            }
        }
        memset(uartReadBuff, 0, sizeof(uartReadBuff));
        sleep(1); 
    }
}

static void network_wifi_mqtt(void)
{
    p_MQTTClient_sub_callback = &mqttClient_sub_callback;
    
    // 连接WiFi
    if (WiFi_connectHotspots("ones", "dwh424666") != WIFI_SUCCESS) {
        printf("[error] connectWiFiHotspots\r\n");
    }
    sleep(TASK_INIT_TIME);
    
    // 连接MQTT服务器
    if (MQTTClient_connectServer(SERVER_IP_ADDR, SERVER_IP_PORT) != WIFI_SUCCESS) {
        printf("[error] mqttClient_connectServer\r\n");
    }
    sleep(TASK_INIT_TIME);
    
    // 初始化MQTT客户端
    if (MQTTClient_init(MQTT_CLIENT_ID, MQTT_USER_NAME, MQTT_PASS_WORD) != WIFI_SUCCESS) {
        printf("[error] mqttClient_init\r\n");
    }
    sleep(TASK_INIT_TIME);
    
    // 订阅主题
    if (MQTTClient_subscribe(MQTT_TOPIC_SUB_COMMANDS) != WIFI_SUCCESS) {
        printf("[error] mqttClient_subscribe\r\n");
    }
    sleep(TASK_INIT_TIME);
    
    //  创建线程
    osThreadAttr_t options;
    options.name = "mqtt_send_task";
    options.attr_bits = 0;
    options.cb_mem = NULL;
    options.cb_size = 0;
    options.stack_mem = NULL;
    options.stack_size = TASK_STACK_SIZE;
    options.priority = osPriorityNormal;
    mqtt_send_task_id = osThreadNew((osThreadFunc_t)mqtt_send_task, NULL, &options);
    if (mqtt_send_task_id != NULL) {
        printf("ID = %d, Create mqtt_send_task_id is OK!\r\n", mqtt_send_task_id);
    }
    
    options.name = "mqtt_recv_task";
    options.stack_size = TASK_STACK_SIZE;
    mqtt_recv_task_id = osThreadNew((osThreadFunc_t)mqtt_recv_task, NULL, &options);
    if (mqtt_recv_task_id != NULL) {
        printf("ID = %d, Create mqtt_recv_task_id is OK!\r\n", mqtt_recv_task_id);
    }

    options.stack_size = SENSOR_TASK_STACK_SIZE;
    options.priority = 26;
    options.name = "mpu_task";
    if (osThreadNew((osThreadFunc_t)mpu_task, NULL, &options) == NULL) {
        printf("Failed to create mpu_task!\n");
    }
    
    options.stack_size = SENSOR_TASK_STACK_SIZE;
    options.priority = SENSOR_TASK_PRIO;
    options.name = "Max30102TaskEntry";
    if (osThreadNew((osThreadFunc_t)max30102_task, NULL, &options) == NULL) {
        printf("Failed to create Max30102TaskEntry!\n");
    }

    options.stack_size = TASK_STACK_SIZE;
    options.priority = 27;
    options.name = "GPSTask";
    if (osThreadNew((osThreadFunc_t)Gps_Uart_Task, NULL, &options) == NULL) {
        printf("Failed to create Max30102TaskEntry!\n");
    }

    // options.stack_size = 1024;
    // options.priority = SENSOR_TASK_PRIO;
    // options.name = "UartTask";
    // if (osThreadNew((osThreadFunc_t)Uart_task, NULL, &options) == NULL) {
    //     printf("Failed to create Max30102TaskEntry!\n");
    // }
}

SYS_RUN(network_wifi_mqtt);