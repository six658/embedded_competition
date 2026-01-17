
#include <stdio.h>
#include <unistd.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "bsp_led.h"
#include "bsp_oled.h"
#include "hi_i2c.h"
#include "bsp_adc.h"
#include "bsp_uart.h"
#include "bsp_wifi.h"
#include "bsp_mqtt.h"
#include "lwip/netifapi.h"
#include "lwip/sockets.h"
#include "lwip/api_shell.h"
#include "cJSON.h"
#include "hi_watchdog.h"

#define temperature_sensor_wr_id 0xfe
#define temperature_sensor_re_id 0xff
//WIFI连接热点和密码
#define WIFI_SSID "vivo X80 Pro"
#define WIFI_PAWD "1234567890"
//注册华为云后需要更新的信息
// 设备ID
#define DEVICE_ID "6853e8b932771f177b43b1f0"
// MQTT客户端ID
#define MQTT_CLIENT_ID "6853e8b932771f177b43b1f0_Modest_3861_0_0_2025061910" 
// MQTT用户名
#define MQTT_USER_NAME "6853e8b932771f177b43b1f0_Modest_3861"
// MQTT密码
#define MQTT_PASS_WORD "121bd1ba8e6beaebb7d2f5b88a6fb5ac70fc5572579efe73ae6bc880c0aca8cc"
// 华为云平台的IP地址
#define SERVER_IP_ADDR "117.78.5.125"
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
#define TASK_STACK_SIZE (1024 * 10)
#define MsgQueueObjectNumber 16 // 定义消息队列对象的个数
typedef struct message_sensorData {
    uint8_t led;        // LED灯当前的状态
    float temperature;  // 当前的温度值
    float electric;     // 当前的电流值
    float amplitude;  // 当前的振幅
} msg_sensorData_t;
msg_sensorData_t sensorData = {0}; // 传感器的数据

#define MQTT_SEND_TASK_TIME 3 // s
#define MQTT_RECV_TASK_TIME 1 // s
#define TASK_INIT_TIME 2 // s
#define DISPLAY_BUFF_MAX 64
#define MQTT_DATA_MAX 256
uint8_t publish_topic[MQTT_DATA_MAX] = {0};
uint8_t mqtt_data[MQTT_DATA_MAX] = {0};
uint8_t oled_string[30]={0};
uint16_t temp_h=255;
uint16_t temp_l=255;
uint16_t wd=0;
uint8_t led_1=0;
uint8_t i=0;
uint16_t adc_value=0;
float adc_vol;
uint8_t recbuf[5];
uint8_t len=0;
float rx=0;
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
    cJSON_AddStringToObject(array, "service_id", "attribute");
    properties = cJSON_CreateObject();
    cJSON_AddItemToObject(array, "properties", properties);
    cJSON_AddStringToObject(properties, "led", sensorData.led ? "ON" : "OFF");
    cJSON_AddNumberToObject(properties, "temperature", (int)sensorData.temperature);
    cJSON_AddNumberToObject(properties, "electric", sensorData.electric);
    cJSON_AddNumberToObject(properties, "amplitude",sensorData.amplitude);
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
        if (command_name)
        {
            if (!strcmp(command_name->valuestring, "led")) 
            {
                ret_code = get_jsonData_value(paras, &sensorData.led);
            } 
        }
    }
    cJSON_Delete(root);
    root = command_name = paras = value = red = green = blue = NULL;
    (sensorData.led == 1) ? LED(1) : LED(0);

    return ret_code;
}


/**
 * @brief MQTT  发布消息任务
 */
void mqtt_send_task(void)
{
    while (1) 
    {
        // 获取传感器的数据
        sensorData.temperature=(temp_h<<2)+(temp_l>>6);
        sensorData.electric=adc_vol;
        sensorData.amplitude=rx;
        // 组Topic
        memset_s(publish_topic, MQTT_DATA_MAX, 0, MQTT_DATA_MAX);
        if (sprintf_s(publish_topic, MQTT_DATA_MAX, MQTT_TOPIC_PUB_PROPERTIES, DEVICE_ID) > 0) 
        {
            // 组JSON数据
            Packaged_json_data();
            // 发布消息
            MQTTClient_pub(publish_topic, mqtt_data, strlen((char *)mqtt_data));
        }
        usleep(500 * 1000);
    }
}

// 向云端发送返回值
void send_cloud_request_code(const char *request_id, int ret_code, int request_len)
{
    char *request_topic = (char *)malloc(strlen(MALLOC_MQTT_TOPIC_PUB_COMMANDS_REQ) +
                                            strlen(DEVICE_ID) + request_len + 1);
    if (request_topic != NULL) 
    {
        memset_s(request_topic,
                 strlen(DEVICE_ID) + strlen(MALLOC_MQTT_TOPIC_PUB_COMMANDS_REQ) + request_len + 1,
                 0,
                 strlen(DEVICE_ID) + strlen(MALLOC_MQTT_TOPIC_PUB_COMMANDS_REQ) + request_len + 1);
        if (sprintf_s(request_topic,
                      strlen(DEVICE_ID) + strlen(MALLOC_MQTT_TOPIC_PUB_COMMANDS_REQ) + request_len + 1,
                      MQTT_TOPIC_PUB_COMMANDS_REQ, DEVICE_ID, request_id) > 0) 
        {
            if (ret_code == 0) 
            {
                MQTTClient_pub(request_topic, "{\"result_code\":0}", strlen("{\"result_code\":0}"));
            } 
            else if (ret_code == 1) 
            {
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
    if ((topic == NULL) || (payload == NULL)) 
    {
        return -1;
    } 
    else 
    {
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
///////////////////////////////////////////////////////////////////////////////////////////////
void sensor_init()                                             //红外温度传感器初始化
{
    uint32_t result;
	hi_gpio_init();
    // gpio_9 复用为 I2C_SCL
    hi_io_set_pull(HI_IO_NAME_GPIO_1, HI_IO_PULL_UP);
    hi_io_set_func(HI_IO_NAME_GPIO_1, HI_IO_FUNC_GPIO_1_I2C1_SCL);
    // gpio_10 复用为 I2C_SDA
    hi_io_set_pull(HI_IO_NAME_GPIO_0, HI_IO_PULL_UP);
    hi_io_set_func(HI_IO_NAME_GPIO_0, HI_IO_FUNC_GPIO_0_I2C1_SDA);

    result = hi_i2c_init(HI_I2C_IDX_1, 400000);
    if (result != HI_ERR_SUCCESS) 
	{
        printf("I2C sensor Init status is 0x%x!!!\r\n", result);
        return result;
    }
	usleep(100*1000);//100ms
}
uint8_t temperature_sensor_Bus_Write(uint8_t Register_Address, uint8_t Word_Data)//i2c写数据
{
	uint8_t buffer[] = {Register_Address, Word_Data};
	hi_i2c_data i2cData = {0};
    i2cData.send_buf = buffer;
    i2cData.send_len = sizeof(buffer);
 
    return hi_i2c_write(HI_I2C_IDX_1, temperature_sensor_wr_id, &i2cData);
}
uint8_t temperature_sensor_Bus_Read(uint8_t Register_Address)//i2c读数据
{
	uint8_t data1;
	uint32_t result;
	uint8_t data[1];
	uint8_t buffer[] = {Register_Address};
	hi_i2c_data i2cData = {0};
    i2cData.send_buf = buffer;
    i2cData.send_len = sizeof(buffer);
 
	result = hi_i2c_write(HI_I2C_IDX_1, temperature_sensor_wr_id, &i2cData);
	if (result != HI_ERR_SUCCESS) {
        printf("I2C AP3216C status = 0x%x!!!\r\n", result);
        return result;
    }
	hi_i2c_data i2cData1 = {0};
    i2cData1.receive_buf = data;
    i2cData1.receive_len = 1;
 
    result = hi_i2c_read(HI_I2C_IDX_1,  temperature_sensor_re_id, &i2cData1);
	if (result != HI_ERR_SUCCESS) {
        printf("I2C AP3216C status = 0x%x!!!\r\n", result);
        return result;
    }
	data1=data[0];
	return data1;
}
void cmd_init()//温度传感器初始化
{
    temperature_sensor_Bus_Write(0x30,0x00);
    temperature_sensor_Bus_Write(0x30,0x08);
}
//i2c_task//////
void iic_Task(void)
{
    sensor_init();//iic初始化
    cmd_init();
    usleep(3);
    while (1) 
    {
        temp_h=temperature_sensor_Bus_Read(0x10);
        temp_l=temperature_sensor_Bus_Read(0x11);
        wd=(temp_h<<2)+(temp_l>>6);
        usleep(10*1000); //10ms
    }
}
void switch_Task(void)
{   
     while (1)
     {
        hi_gpio_get_input_val(HI_IO_NAME_GPIO_10,&led_1);
        if(led_1==1)
        {
           hi_gpio_set_ouput_val(HI_IO_NAME_GPIO_7,1);         
        }
        else if(led_1==0)
        {
           hi_gpio_set_ouput_val(HI_IO_NAME_GPIO_7,0);
        } 
         usleep(10*1000); //10ms
     }
     
}
void mqtt_recv_task(void)
{
    while (1) 
    {
        MQTTClient_sub();
        sleep(MQTT_RECV_TASK_TIME);
    }
}

//硬件初始化
void hardware_init(void)
{
    led_init();//LED初始化
    p_MQTTClient_sub_callback = &mqttClient_sub_callback;

    // 连接WiFi
    if (WiFi_connectHotspots(WIFI_SSID, WIFI_PAWD) != WIFI_SUCCESS) {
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
}
void ADC_Task()
{
    adc5_init();
    while (1) 
    {
            adc_value=get_adc5_value();
            adc_vol=get_adc5_voltage();
           // printf("adc_vol=%.1f\r\n",adc_vol);
        usleep(10*1000); //10ms
    }
}
void UART_Task(void)
{
    uart0_init(9600);
    
    while (1) 
    {
        len=uart0_read_data(recbuf,5);
        if(recbuf[0]==45)
        {
            rx=(recbuf[1]-48)*1000+(recbuf[3]-48)*100+(recbuf[4]-48)*10;
            rx=0-(float)rx/1000;
        }
        else
        {
            rx=(recbuf[0]-48)*1000+(recbuf[2]-48)*100+(recbuf[3]-48)*10+(recbuf[4]-48);
            rx=(float)rx/1000;
        }
        if(len>0)uart0_send_data(recbuf,len);
        memset(recbuf,0,5);
    }
}
//oled_task/////
void OLED_Task(void)
{
    oled_init();
    oled_clear();
    while (1) 
    {
        sprintf((char*)oled_string,"Temperature:%d  ",wd);
        oled_showstring(0,0,oled_string,12);
        sprintf((char*)oled_string,"TEMP_H:%d  ",temp_h);
        oled_showstring(0,10,oled_string,12);
        sprintf((char*)oled_string,"TEMP_L:%d  ",temp_l);
        oled_showstring(0,20,oled_string,12);
        sprintf((char*)oled_string,"voltage:%.2f  ",adc_vol);
        oled_showstring(0,30,oled_string,12);
        sprintf((char*)oled_string,"uart:%.4f   ",rx);
        oled_showstring(0,40,oled_string,12);
        oled_refresh_gram();
        
        usleep(10*1000); //10ms
    }
}
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//iic任务
osThreadId_t iic_Task_ID; //iic任务ID
//iic任务创建
void iic_task_create(void)
{
    osThreadAttr_t taskOptions;
    taskOptions.name = "iicTask";            // 任务的名字
    taskOptions.attr_bits = 0;               // 属性位
    taskOptions.cb_mem = NULL;               // 堆空间地址
    taskOptions.cb_size = 0;                 // 堆空间大小
    taskOptions.stack_mem = NULL;            // 栈空间地址
    taskOptions.stack_size = 4096;           // 栈空间大小 单位:字节
    taskOptions.priority = osPriorityNormal; // 任务的优先级

    iic_Task_ID = osThreadNew((osThreadFunc_t)iic_Task, NULL, &taskOptions); // 创建任务1
    if (iic_Task_ID != NULL)
    {
        printf("ID = %d, Create iic_Task_ID is OK!\n", iic_Task_ID);
    }
}
//控制任务
osThreadId_t OLED_Task_ID; //任务ID
//任务创建
void oled_task_create(void)
{
    osThreadAttr_t taskOptions;
    taskOptions.name = "oledTask";       // 任务的名字
    taskOptions.attr_bits = 0;               // 属性位
    taskOptions.cb_mem = NULL;               // 堆空间地址
    taskOptions.cb_size = 0;                 // 堆空间大小
    taskOptions.stack_mem = NULL;            // 栈空间地址
    taskOptions.stack_size = 4096;           // 栈空间大小 单位:字节
    taskOptions.priority = osPriorityNormal; // 任务的优先级

    OLED_Task_ID = osThreadNew((osThreadFunc_t)OLED_Task, NULL, &taskOptions); // 创建任务
    if (OLED_Task_ID != NULL)
    {
        printf("ID = %d, oled_Task Create OK!\n", OLED_Task_ID);
    }
}
osThreadId_t switch_Task_ID; //任务ID
//任务创建
void switch_task_create(void)
{
    osThreadAttr_t taskOptions;
    taskOptions.name = "switchTask";       // 任务的名字
    taskOptions.attr_bits = 0;               // 属性位
    taskOptions.cb_mem = NULL;               // 堆空间地址
    taskOptions.cb_size = 0;                 // 堆空间大小
    taskOptions.stack_mem = NULL;            // 栈空间地址
    taskOptions.stack_size = 4096;           // 栈空间大小 单位:字节
    taskOptions.priority = osPriorityNormal; // 任务的优先级

    switch_Task_ID = osThreadNew((osThreadFunc_t)switch_Task, NULL, &taskOptions); // 创建任务
    if (switch_Task_ID != NULL)
    {
        printf("ID = %d, switch_Task Create OK!\n", switch_Task_ID);
    }
}
osThreadId_t mqtt_send_task_id; // mqtt 发布数据任务ID
osThreadId_t mqtt_recv_task_id; // mqtt 接收数据任务ID
//任务创建
void wifi_iotda_task_create(void)
{
    osThreadAttr_t taskOptions;
     hardware_init();//硬件初始化
    taskOptions.name = "mqtt_send_task";       // 任务的名字
    taskOptions.attr_bits = 0;               // 属性位
    taskOptions.cb_mem = NULL;               // 堆空间地址
    taskOptions.cb_size = 0;                 // 堆空间大小
    taskOptions.stack_mem = NULL;            // 栈空间地址
    taskOptions.stack_size = TASK_STACK_SIZE;           // 栈空间大小 单位:字节
    taskOptions.priority = osPriorityNormal; // 任务的优先级
    mqtt_send_task_id = osThreadNew((osThreadFunc_t)mqtt_send_task, NULL, &taskOptions); // 创建任务
    if (mqtt_send_task_id != NULL)
    {
        printf("ID = %d, mqtt_send_task_id Create OK!\n", mqtt_send_task_id);
    }

    taskOptions.name = "mqtt_recv_task";
    taskOptions.stack_size = TASK_STACK_SIZE;
    mqtt_recv_task_id = osThreadNew((osThreadFunc_t)mqtt_recv_task, NULL, &taskOptions);
    if (mqtt_recv_task_id != NULL) {
        printf("ID = %d, Create mqtt_recv_task_id is OK!\r\n", mqtt_recv_task_id);
    }
}
//控制任务
osThreadId_t ADC_Task_ID; //任务ID
//任务创建
void adc_task_create(void)
{
    osThreadAttr_t taskOptions;
    taskOptions.name = "adcTask";       // 任务的名字
    taskOptions.attr_bits = 0;               // 属性位
    taskOptions.cb_mem = NULL;               // 堆空间地址
    taskOptions.cb_size = 0;                 // 堆空间大小
    taskOptions.stack_mem = NULL;            // 栈空间地址
    taskOptions.stack_size = 4096;           // 栈空间大小 单位:字节
    taskOptions.priority = osPriorityNormal; // 任务的优先级

    ADC_Task_ID = osThreadNew((osThreadFunc_t)ADC_Task, NULL, &taskOptions); // 创建任务
    if (ADC_Task_ID != NULL)
    {
        printf("ID = %d, Task Create OK!\n", ADC_Task_ID);
    }
}
osThreadId_t UART_Task_ID; //任务ID
//任务创建
void uart_task_create(void)
{
    osThreadAttr_t taskOptions;
    taskOptions.name = "uartTask";       // 任务的名字
    taskOptions.attr_bits = 0;               // 属性位
    taskOptions.cb_mem = NULL;               // 堆空间地址
    taskOptions.cb_size = 0;                 // 堆空间大小
    taskOptions.stack_mem = NULL;            // 栈空间地址
    taskOptions.stack_size = 4096;           // 栈空间大小 单位:字节
    taskOptions.priority = osPriorityNormal; // 任务的优先级

    UART_Task_ID = osThreadNew((osThreadFunc_t)UART_Task, NULL, &taskOptions); // 创建任务
    if (UART_Task_ID != NULL)
    {
        printf("ID = %d, Task Create OK!\n", UART_Task_ID);
    }
}
/**
 * @description: 初始化并创建任务
 * @param {*}
 * @return {*}
 */
static void template_demo(void)
{
    printf("普中-Hi3861开发板--WIFI 华为IoTDA设备接入实验\r\n");
    iic_task_create();//iic任务创建
    oled_task_create();//oled任务创建
    switch_task_create();//switch任务创建
    adc_task_create();//adc任务创建
    uart_task_create();//uart任务创建
    wifi_iotda_task_create();//wifi任务创建
   
}
SYS_RUN(template_demo);
