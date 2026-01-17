#include <stdio.h>
#include <unistd.h>
#include <math.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "hi_io.h"
#include "hi_gpio.h"
#include "hi_pwm.h"
#include "iot_watchdog.h"

#include "bsp_adc.h"
#include "bsp_ds18b20.h"
#include "bsp_wifi.h"
#include "bsp_mqtt.h"
#include "bsp_uart.h"

#include "lwip/netifapi.h"
#include "lwip/sockets.h"
#include "lwip/api_shell.h"

#include "cJSON.h"


//WIFI连接热点和密码
#define WIFI_SSID "uFi_29F198"
#define WIFI_PAWD "1234567890"

//注册华为云后需要更新的信息
// 设备ID
#define DEVICE_ID "68615e8d32771f177b471bc6"
// MQTT客户端ID
#define MQTT_CLIENT_ID "68615e8d32771f177b471bc6_hi3861_led_0_0_2025062915" 
// MQTT用户名
#define MQTT_USER_NAME "68615e8d32771f177b471bc6_hi3861_led"
// MQTT密码
#define MQTT_PASS_WORD "e6dd7506f543b0b1722c1a9cc98eda5ac1f10be07f2c6964cafad426964bf523"
// 华为云平台的IP地址
#define SERVER_IP_ADDR "117.78.5.125"
// 华为云平台的IP端口号
#define SERVER_IP_PORT 1883
// 订阅 接收控制命令的主题 固定的不需要改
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
    uint8_t ledState;        // LED灯当前的状态
    float LUX;
    float temperature;  // 当前的温度值
    float PH;           //当前的PH读数
    float NTU;          //当前浊度 悬浮固体量
} msg_sensorData_t;
msg_sensorData_t sensorData = {0}; // 传感器的数据
osThreadId_t mqtt_send_task_id; // mqtt 发布数据任务ID
osThreadId_t mqtt_recv_task_id; // mqtt 接收数据任务ID
#define MQTT_SEND_TASK_TIME 3 // s
#define MQTT_RECV_TASK_TIME 1 // s
#define TASK_INIT_TIME 2 // s
#define DISPLAY_BUFF_MAX 64
#define MQTT_DATA_MAX 256
uint8_t publish_topic[MQTT_DATA_MAX] = {0};
uint8_t mqtt_data[MQTT_DATA_MAX] = {0};
bool motor_state=0;
char led_ctrl[6]="OFF";
uint8_t fishCheck=0;
bool feedingState=0;
#define LED1         HI_IO_NAME_GPIO_10
#define LED2         HI_IO_NAME_GPIO_2
#define LED3         HI_IO_NAME_GPIO_9
#define LED4         HI_IO_NAME_GPIO_8
#define motor_pin_func        HI_IO_NAME_GPIO_6
#define feeding_pin  		 HI_IO_NAME_GPIO_5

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
    cJSON_AddNumberToObject(properties, "ledNum", (int)sensorData.ledState);
    cJSON_AddNumberToObject(properties, "LUX", (int)sensorData.LUX);
    cJSON_AddNumberToObject(properties, "temperature", (float)sensorData.temperature);
    cJSON_AddNumberToObject(properties, "PH", (float)sensorData.PH);
    cJSON_AddNumberToObject(properties, "NTU", (float)sensorData.NTU);
    cJSON_AddStringToObject(properties, "Motor", motor_state ? "ON" : "OFF");
    cJSON_AddStringToObject(properties, "feedingMachine", feedingState ? "ON" : "OFF");
    cJSON_AddStringToObject(properties, "fishState", fishCheck>2 ? "Warning" : "Healthy");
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

int get_jsonData_value(const cJSON *const object)
{
    cJSON *json_value1 = NULL;
    cJSON *json_value2 = NULL;
    cJSON *json_value3 = NULL;
    int ret = -1;
    json_value1 = cJSON_GetObjectItem(object, "ledControl");
    json_value2 = cJSON_GetObjectItem(object, "motorControl");
    json_value3 = cJSON_GetObjectItem(object, "feedingControl");
    if (json_value1) {
        strcpy(led_ctrl, json_value1->valuestring);
    }
    if(json_value2){
        motor_state=(!strcmp(json_value2->valuestring, "ON"));
    }
    if(json_value3){
        feedingState=(!strcmp(json_value3->valuestring, "ON"));
    }
    json_value1 = json_value2 = json_value3 = NULL;
    ret = 0;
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
            if (!strcmp(command_name->valuestring, "Control")) //可以通过增加else if判断是否为其他的字段实现其他控制功能
            {
                ret_code = get_jsonData_value(paras); //存入.led用于控制led
            }
        }
    }
    cJSON_Delete(root);
    root = command_name = paras = value = red = green = blue = NULL;
    return ret_code;
}

float LUX_getdata(void){
    float voltage, R, LUX;
    voltage=get_adc0_voltage();
    R=(10.0*voltage)/(3.3-voltage);
    LUX=pow(10.0, 3.4179)*pow(R, -1.111);

    return LUX;
}

float PH_getdata(void){
    float PH;
    PH=-5.7541*get_adc5_voltage()+16.654; //5V供电时的！
    if(PH>14.0) PH=14.0;
    else if(PH<0) PH=0.0;
    return PH;
}

float NTU_getdata(void){
    float NTU;
    NTU=-865.68*get_adc6_voltage()+2901.07; //必须使用5V供电
    NTU=NTU+0.0192*(sensorData.temperature-25);//温度补偿校准
    if(NTU<0) NTU=0.0;
    return NTU;
}

void LED_Control(void){
    if (led_ctrl[1] == 'F') {
        sensorData.ledState= 0;
    } else if (led_ctrl[1] == 'n') {
            sensorData.ledState= 1;
    } else if (led_ctrl[1] == 'w') {
        sensorData.ledState= 2;
    } else if (led_ctrl[1] == 'h') {
            sensorData.ledState= 3;
    } else if (led_ctrl[1] == 'o') {
        sensorData.ledState= 4;
    }else if(led_ctrl[1] == 'u'){
        if(sensorData.LUX<300 && sensorData.ledState<4)  {sensorData.ledState+=1;}
        else if(sensorData.LUX>600 && sensorData.ledState>0)    {sensorData.ledState-=1;}
    }
    hi_gpio_set_ouput_val(LED1,sensorData.ledState>0);
    hi_gpio_set_ouput_val(LED2,sensorData.ledState>1);
    hi_gpio_set_ouput_val(LED3,sensorData.ledState>2);
    hi_gpio_set_ouput_val(LED4,sensorData.ledState>3);
}

void feeding_Control(void){
    hi_gpio_set_ouput_val(feeding_pin,feedingState);
}

/**
 * @brief MQTT  发布消息任务
 */
void mqtt_send_task(void)
{   
    sensorData.ledState=0;
    while (1) 
    {
        // 获取传感器的数据
        sensorData.temperature=ds18b20_gettemperture();
        sensorData.PH=PH_getdata(); //5V供电！
        sensorData.NTU=NTU_getdata(); //5V供电！
        sensorData.LUX=LUX_getdata();//3.3V供电

        // 组Topic
        memset_s(publish_topic, MQTT_DATA_MAX, 0, MQTT_DATA_MAX);
        if (sprintf_s(publish_topic, MQTT_DATA_MAX, MQTT_TOPIC_PUB_PROPERTIES, DEVICE_ID) > 0) 
        {
            // 组JSON数据
            Packaged_json_data(); //temperature和led的作为全局变量是直接被该函数使用的，不用传入
            // 发布消息
            MQTTClient_pub(publish_topic, mqtt_data, strlen((char *)mqtt_data)); //mqtt_data由上面那个Packaged_json_data()组好
        }
        LED_Control();
        feeding_Control();
        fishCheck=fishCheck<3?0:fishCheck;
        sleep(MQTT_SEND_TASK_TIME); //间隔3秒发送一次数据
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
            ret_code = Parsing_json_data(payload); //解析得到响应码 该函数里面还有处理接收到控制信息的关键代码！！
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
    while (1) 
    {
        MQTTClient_sub();
        sleep(MQTT_RECV_TASK_TIME);
    }
}

void led_init(void)
{
    hi_gpio_init();                                          // GPIO初始化
    hi_io_set_pull(LED1, HI_IO_PULL_DOWN);                  // 设置GPIO下拉
    hi_io_set_func(LED1, HI_IO_FUNC_GPIO_10_GPIO);          // 设置IO为GPIO功能
    hi_gpio_set_dir(LED1, HI_GPIO_DIR_OUT);                 // 设置GPIO为输出模式
    hi_io_set_pull(LED2, HI_IO_PULL_DOWN);
    hi_io_set_func(LED2, HI_IO_FUNC_GPIO_2_GPIO);
    hi_gpio_set_dir(LED2, HI_GPIO_DIR_OUT);
    hi_io_set_pull(LED3, HI_IO_PULL_DOWN);
    hi_io_set_func(LED3, HI_IO_FUNC_GPIO_9_GPIO);
    hi_gpio_set_dir(LED3, HI_GPIO_DIR_OUT);
    hi_io_set_pull(LED4, HI_IO_PULL_DOWN);
    hi_io_set_func(LED4, HI_IO_FUNC_GPIO_8_GPIO);
    hi_gpio_set_dir(LED4, HI_GPIO_DIR_OUT);
}

void feeding_init(void){
    hi_gpio_init();
    hi_io_set_pull(feeding_pin, HI_IO_PULL_DOWN);
    hi_io_set_func(feeding_pin, HI_IO_FUNC_GPIO_5_GPIO);
    hi_gpio_set_dir(feeding_pin, HI_GPIO_DIR_OUT);
}

//硬件初始化
void hardware_init(void)
{
    led_init();//LED初始化
    ds18b20_init();//DS18B20初始化
    adc5_init();//PH adc初始化
    adc6_init();//NTU浊度 adc初始化
    adc0_init();//LUX亮度初始化
    feeding_init();

    p_MQTTClient_sub_callback = &mqttClient_sub_callback; //MQTT接收到数据时打印信息的回调函数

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

//任务创建
void wifi_iotda_task_create(void)
{
    osThreadAttr_t taskOptions;
    IoTWatchDogDisable();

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
osThreadId_t UART_Task_ID; //任务ID

void UART_Task(void)
{
    char recbuf[10];
    uint8_t len=0;

    uart1_init(115200);
    
    while (1) 
    {
        len=uart1_read_data(recbuf,10);
        if(len>0){
            if(!strcmp("sick", recbuf))       fishCheck+=1;
            else if(!strcmp("dead", recbuf))  fishCheck+=1;
            else if(!strcmp("healthy", recbuf))fishCheck=0;
            sleep(1);
        }
    }
}
//任务创建
void uart_task_create(void)
{
    osThreadAttr_t taskOptions;
    taskOptions.name = "uartTask";       // 任务的名字
    taskOptions.attr_bits = 0;               // 属性位
    taskOptions.cb_mem = NULL;               // 堆空间地址
    taskOptions.cb_size = 0;                 // 堆空间大小
    taskOptions.stack_mem = NULL;            // 栈空间地址
    taskOptions.stack_size = 1024;           // 栈空间大小 单位:字节
    taskOptions.priority = osPriorityNormal; // 任务的优先级

    UART_Task_ID = osThreadNew((osThreadFunc_t)UART_Task, NULL, &taskOptions); // 创建任务
    if (UART_Task_ID != NULL)
    {
        printf("ID = %d, Task Create OK!\n", UART_Task_ID);
    }
}

void motor_init(){
    hi_gpio_init();
    hi_io_set_func(motor_pin_func, HI_IO_FUNC_GPIO_6_PWM3_OUT);       // 设置IO为GPIO功能
    hi_gpio_set_dir(motor_pin_func, HI_GPIO_DIR_OUT);                 // 设置GPIO为输出模式
    hi_pwm_init(HI_PWM_PORT_PWM3);
}

//控制任务
osThreadId_t PWM_Task_ID; //任务ID

void PWM_Task(void){
    motor_init();
    hi_pwm_start(HI_PWM_PORT_PWM3,1,40000);
    bool shift=1;
    uint16_t duty=200;
    while(1){
        if(motor_state){
            if(shift){
                hi_pwm_start(HI_PWM_PORT_PWM3,duty,40000);
                duty+=200;
                if(duty==32800) shift=0;
            }else{
                hi_pwm_start(HI_PWM_PORT_PWM3,duty,40000);
                duty-=200;
                if(duty==200) shift=1;
            }
        }else {
            hi_pwm_start(HI_PWM_PORT_PWM3,1,40000);
            duty=200;
            shift=1;
        }
        usleep(10*1000);
    }
}

//任务创建
void pwm_task_create(void)
{
    osThreadAttr_t taskOptions;
    taskOptions.name = "pwmTask";       // 任务的名字
    taskOptions.attr_bits = 0;               // 属性位
    taskOptions.cb_mem = NULL;               // 堆空间地址
    taskOptions.cb_size = 0;                 // 堆空间大小
    taskOptions.stack_mem = NULL;            // 栈空间地址
    taskOptions.stack_size = 1024;           // 栈空间大小 单位:字节
    taskOptions.priority = osPriorityNormal; // 任务的优先级

    PWM_Task_ID = osThreadNew((osThreadFunc_t)PWM_Task, NULL, &taskOptions); // 创建任务
    if (PWM_Task_ID != NULL)
    {
        printf("ID = %d, Task Create OK!\n", PWM_Task_ID);
    }
}

/**
 * @description: 初始化并创建任务
 * @param {*}
 * @return {*}
 */
static void template_demo(void)
{
    hardware_init();//硬件初始化
    pwm_task_create();
    uart_task_create();
    wifi_iotda_task_create();//任务创建
}
SYS_RUN(template_demo);
