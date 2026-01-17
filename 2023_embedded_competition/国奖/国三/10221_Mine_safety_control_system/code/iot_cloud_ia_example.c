#include "iot_main.h"
osSemaphoreId_t g_semaphoreId;
unsigned char uartReadBuff[UART_BUFF_SIZE] = {0};
unsigned char oled_str[32] = {0};
const char* request = "GET https://api.seniverse.com/v3/weather/now.json?key=S6GDMHWAAaG7Uhg44&location=xiamen&language=zh-Hans&unit=c\r\n";
E53ST1Data data;
struct Weather my_weather;
int oled_flag = 0;
volatile char start_wifi_config_flg = 0;
volatile char start_suecces_wifi_config_flg = 0;
volatile char wifi_ready = 0;
const char* my_mac_addr = "fc584a61072b";
void get_weather(void);
// uint8_t time[9];

int g_ligthStatus = -1;
typedef void (*FnMsgCallBack)(hi_gpio_value val);

typedef struct FunctionCallback {
    hi_bool  stop;
    hi_u32 conLost;
    hi_u32 queueID;
    hi_u32 iotTaskID;
    FnMsgCallBack    msgCallBack;
}FunctionCallback;
FunctionCallback g_functinoCallback;

/* CPU Sleep time Set */
unsigned int TaskMsleep(unsigned int ms)
{
    if (ms <= 0) {
        return HI_ERR_FAILURE;
    }
    return hi_sleep((hi_u32)ms);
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

// < this is the callback function, set to the mqtt, and if any messages come, it will be called
// < The payload here is the json string
static void DemoMsgRcvCallBack(int qos, const char *topic, const char *payload)
{
    IOT_LOG_DEBUG("RCVMSG:QOS:%d TOPIC:%s PAYLOAD:%s\r\n", qos, topic, payload);
    /* 云端下发命令后，板端的操作处理 */
    if (strstr(payload, WECHAT_SUBSCRIBE_LIGHT) != NULL) {
        if (strstr(payload, WECHAT_SUBSCRIBE_LIGHT_OFF_STATE) != NULL) {
            wechatControlDeviceMsg(HI_GPIO_VALUE1);
            g_ligthStatus = HI_FALSE;
            // data.sos = 0;
            printf("call back recv sucess!!!\n");
        } else {
            wechatControlDeviceMsg(HI_GPIO_VALUE0);
            g_ligthStatus = HI_TRUE;
            // data.sos = 1;
            printf("call back recv sucess!!!\n");
        }
    }
    return HI_NULL;
}

/* publish sample */
hi_void IotPublishSample(E53ST1Data* DATA)
{
    /* reported attribute */
    WeChatProfile weChatProfile = {
        .subscribeType = "type",
        .status.subState = "state",
        .status.subReport = "reported",
        .status.reportVersion = "version",
        .status.Token = "clientToken",
        /* report temperature */
        .reportAction.subDeviceActionTemperature = "temperature",
        .reportAction.temperatureData = DATA->tmp, /* 30 :temperature data */
        /* report humidity */
        .reportAction.subDeviceActionHumidity = "humidity",
        .reportAction.humidityActionData = DATA->hum, /* humidity data */
        
        .reportAction.mq2str = "mq2",
        .reportAction.mq2 = (float)((int)(DATA->mq2 * 100)) / 100,

        .reportAction.mq4str = "mq4",
        .reportAction.mq4 = (float)((int)(DATA->mq4 * 100)) / 100,

        .reportAction.mq7str = "mq7",
        .reportAction.mq7 = (float)((int)(DATA->mq7 * 100)) / 100,

        .reportAction.hum_temp_str = "hum_temp",
        .reportAction.hum_temp = (float)((int)(DATA->hu_tmp * 100)) / 100,

        .reportAction.X_str = "X",
        .reportAction.X = DATA->X,

        .reportAction.Y_str = "Y",
        .reportAction.Y = DATA->Y,

        .reportAction.AnchorA_str = "AnchorA",
        .reportAction.AnchorA = DATA->AnchorA,

        .reportAction.AnchorB_str = "AnchorB",
        .reportAction.AnchorB = DATA->AnchorB,

        .reportAction.AnchorC_str = "AnchorC",
        .reportAction.AnchorC = DATA->AnchorC,

        .reportAction.AnchorD_str = "AnchorD",
        .reportAction.AnchorD = DATA->AnchorD,        

        .reportAction.sos_str = "sos",
        .reportAction.sos = DATA->sos,

        .reportAction.dishat_str = "dishat",
        .reportAction.dishat = DATA->dishat,

        .reportAction.heart_str = "heart",
        .reportAction.heart = DATA->hear_rate,

        .reportAction.spo2_str = "spo2",
        .reportAction.spo2 = DATA->spo2,

        .reportAction.InArea_str = "InArea",
        .reportAction.InArea = DATA->status,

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
    /* profile report */
    IoTProfilePropertyReport(CONFIG_USER_ID, &weChatProfile);
}

// < This is the demo entry, we create a task here,
// and all the works has been done in the demo_entry
#define CN_IOT_TASK_STACKSIZE  0x1000
#define CN_IOT_TASK_PRIOR 25
#define CN_IOT_TASK_NAME "IOTDEMO"

void Tidy_double(E53ST1Data* data){
    data->mq7 = (float)((int)(data->mq7 * 100)) / 100;
    data->mq2 = (float)((int)(data->mq2 * 100)) / 100;
    data->mq4 = (float)((int)(data->mq4 * 100)) / 100;
    data->tmp = (float)((int)(data->tmp * 100)) / 100;
    data->hum = (float)((int)(data->hum * 100)) / 100;
    data->hu_tmp = (float)((int)(data->hu_tmp * 100)) / 100;
}

void print_value(E53ST1Data* data){
    printf("----- time : %s -------\n", data->time);
    printf("----- hum : %.2f-------\n", data->hum);
    printf("----- tmp : %.2f-------\n", data->tmp);
    printf("----- mq2 ppm : %.2f-------\n", data->mq2);
    printf("----- mq4 ppm : %.2f-------\n", data->mq4);
    printf("----- mq7 ppm : %.2f-------\n", data->mq7);
    printf("----- hum_tmp : %.2f-------\n", data->hu_tmp);
    printf("----- heart_rate : %d-------\n", data->hear_rate);
    printf("----- spo2 : %d%%-------\n", data->spo2);
    printf("----- X : %dcm-------\n", data->X);
    printf("----- Y : %dcm ------\n", data->Y);
    printf("----- AnchorA : %dcm-------\n", data->AnchorA);
    printf("----- AnchorB : %dcm-------\n", data->AnchorB);
    printf("----- AnchorC : %dcm-------\n", data->AnchorC);
    printf("----- AnchorD : %dcm-------\n", data->AnchorD);
    printf("------ sos: %d ---------\n", data->sos);
    printf("------status: %d ------------\n", data->status);
    // if(data->mq4 > 6 || data->mq7 > 6)
    //     data->sos_flag = 1;
    // else data->sos_flag = 0;
}

void Led_ctrl(void){
    traffic_gpio_init();
    data.sos_flag = 0;
    printf("inter led ctrl\n");
    while(1){
        TrafficLightTask(&data);
        osDelay(THREAD_DELAY_10MS);
    }
}

static void UartTask(void)
{
    uint32_t len = 0;

    // 对UART1的一些初始化 Some initialization of UART1
    Uart1GpioInit();
    // 对UART1参数的一些配置 Some configurations of UART1 parameters
    Uart1Config();
    // printf("inter UartTask\n");
    while (1) {
        len = IoTUartRead(HI_UART_IDX_1, uartReadBuff, UART_BUFF_SIZE);
        if (len > 0) {
            // printf("inter while UartTask\n");
            // printf("%s\n", uartReadBuff);
            uart_get_main(uartReadBuff, &data);
        }
        // usleep(U_SLEEP_TIME);
        sleep(1);
    }
}


static void UartTask2(void)
{
    uint32_t len = 0;
    // 对UART2的一些初始化 Some initialization of UART1
    Uart2GpioInit();
    // 对UART2参数的一些配置 Some configurations of UART1 parameters
    Uart2Config();
    
    // printf("inter uart2 task\n");
    while (1) {
        len = IoTUartRead(HI_UART_IDX_2, uartReadBuff, UART_BUFF_SIZE);
        if (len > 0) {
            memset(oled_str, 0, sizeof oled_str);
            strcpy(oled_str, uartReadBuff);
            // printf("%s\n", oled_str);
            cJSON *root = cJSON_Parse(oled_str);
            if(root != NULL){
                data.hear_rate = cJSON_GetObjectItem(root, "Ir")->valueint;
                data.spo2 = cJSON_GetObjectItem(root, "SpO2")->valueint;
            }
            cJSON_Delete(root);
            memset(uartReadBuff, 0, sizeof uartReadBuff);
        
        }
        sleep(1);
    }
}


static void oled(void){
    oled_init();
    OLED_DisPlay_On();
    bool flag = 0;
    while(1){
        show_init(&data);
        if(strstr(oled_str, "psend")){
            OLED_Clear();
            show_pos(&data);
            sleep(5);
            OLED_Clear();
        }else if(strstr(oled_str, "lsend")){
            OLED_Clear();
            show_body(&data);
            sleep(5);
            OLED_Clear();
        }else if(strstr(oled_str, "esend")){
            OLED_Clear();
            show_env(&data);
            sleep(5);
            OLED_Clear();
        }else if(strstr(oled_str, "sos")){
            data.sos_flag = 1;
            memset(oled_str, 0, sizeof oled_str);
        }
        usleep(U_SLEEP_TIME);
    }
}

/* ap配网 */

/* gpio callback func */
hi_void my_gpio_isr_func(hi_void *arg)
{
    hi_unref_param(arg);
    printf("----- gpio isr success -----\r\n");

    //启动配网功能
    start_wifi_config_flg = 1;
}

/* 设置 按键中断响应 */
hi_void my_gpio_isr_demo(hi_void)
{
    hi_u32 ret;

    printf("----- gpio isr demo -----\r\n");

    (hi_void)hi_gpio_init();
    
    hi_io_set_func(HI_IO_NAME_GPIO_5, HI_IO_FUNC_GPIO_5_GPIO); /* uart1 rx */

    ret = hi_gpio_set_dir(HI_GPIO_IDX_5, HI_GPIO_DIR_IN);
    if (ret != HI_ERR_SUCCESS) {
        printf("===== ERROR ======gpio -> hi_gpio_set_dir1 ret:%d\r\n", ret);
        return;
    }

    ret = hi_gpio_register_isr_function(HI_GPIO_IDX_5, HI_INT_TYPE_EDGE,
                                        HI_GPIO_EDGE_RISE_LEVEL_HIGH, my_gpio_isr_func, HI_NULL);
    if (ret != HI_ERR_SUCCESS) {
        printf("===== ERROR ======gpio -> hi_gpio_register_isr_function ret:%d\r\n", ret);
    }
}

void *wifi_config_thread(const char *arg)
{
    arg = arg;
    my_gpio_isr_demo();

    while(start_wifi_config_flg == 0)
    {
        usleep(300000);
    }

    printf("wifi_start_softap \r\n");
    wifi_start_softap();
    start_suecces_wifi_config_flg = 1;
    osThreadExit();
    return NULL;
}

// < this is the demo main task entry,here we will set the wifi/cjson/mqtt ready and
// < wait if any work to do in the while
static hi_void *DemoEntry(const char *arg)
{
    int idx;
    // WifiConnect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD, &idx);
    my_gpio_isr_demo();

    // while(start_wifi_config_flg == 0)
    // {
    //     usleep(300000);
    // }

    // printf("wifi_start_softap \r\n");
    wifi_start_softap();
    // printf("next !!!!!!!!!!\n");
    wifi_ready = 1;

    cJsonInit();
    IoTMain();
    /* 云端下发回调 */
    IoTSetMsgCallback(DemoMsgRcvCallBack);
    /* 主动上报 */
    data.sos = 0; 
    init_sht30();
#ifdef TAKE_THE_INITIATIVE_TO_REPORT
    while (1) {
        /* 用户可以在这调用发布函数进行发布，需要用户自己写调用函数 */
        e53_ia_read_data(&data);
        print_value(&data);
        // Tidy_double(&data);
        IotPublishSample(&data); // 发布例程
#endif
        TaskMsleep(ONE_SECOND);
    }
    return NULL;
}

static void udp_send_recv_msg_task(void) {
    int idx;
    uint8_t message[256] = {0};
    // WifiConnect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD, &idx);
    // wifi_ready = 1;
    while(!wifi_ready) sleep(1);

    int sock_fd, retval;
    int ret;
    //使能 udp 模式
    sock_fd = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock_fd < 0) {
        perror("sock_fd create error\r\n");
        return;
    }

    // set broadcast mode
    int yes = 1;
    ret = setsockopt(sock_fd, SOL_SOCKET, SO_BROADCAST, (char *) &yes, sizeof(yes));
    if (ret == -1) {
        perror("setsockopt error\r\n");
        return;
    }

    //client addr
    struct sockaddr_in clientAddr = {0};
    socklen_t clientAddrLen = sizeof(clientAddr);

    //广播设置
    struct sockaddr_in broadcast_addr;
    socklen_t broadcast_addr_len = sizeof(broadcast_addr);
    memset((void *) &broadcast_addr, 0, broadcast_addr_len);
    broadcast_addr.sin_family = AF_INET;
    broadcast_addr.sin_addr.s_addr = htonl(INADDR_BROADCAST);
    broadcast_addr.sin_port = htons(8080);

    // 绑定本地地址
    struct sockaddr_in local_addr;
    socklen_t local_addr_len = sizeof(local_addr);
    memset((void*)&local_addr, 0, local_addr_len);
    local_addr.sin_family = AF_INET;
    local_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    local_addr.sin_port = htons(8080);

    if (bind(sock_fd, (struct sockaddr*)&local_addr, local_addr_len) == -1) {
        perror("bind error");
        return;
    }
    // 将 socket阻 设置为非塞模式
    int flags = fcntl(sock_fd, F_GETFL, 0);
    if (flags == -1) {
        perror("fcntl F_GETFL");
        close(sock_fd);
        return -1;
    }
    flags |= O_NONBLOCK;
    ret = fcntl(sock_fd, F_SETFL, flags);
    if (ret == -1) {
        perror("fcntl F_SETFL O_NONBLOCK");
        close(sock_fd);
        return -1;
    }

    cJSON* retmsg = NULL;
    cJSON* mac_addr = NULL;
    cJSON* status_flag = NULL;
    cJSON* ret_time = NULL;
    char* msg = NULL;
    while (1) {
        msg = get_json_msg1(&data);
        memset((void*)& clientAddr, 0, clientAddrLen);
        memset(message, 0, sizeof message);
        ret = sendto(sock_fd, msg, strlen(msg), 0, (struct sockaddr *) &broadcast_addr, broadcast_addr_len);
        cJSON_free(msg);
        retval = recvfrom(sock_fd, message, sizeof(message), 0, (struct sockaddr *)&clientAddr, &clientAddrLen);
        if(retval > 0){
            retmsg = cJSON_Parse(message);
            if(retmsg != NULL){
                mac_addr = cJSON_GetObjectItem(retmsg, "mac_addr");
                status_flag = cJSON_GetObjectItem(retmsg, "status");
                ret_time = cJSON_GetObjectItem(retmsg, "time");
                if(mac_addr != NULL && status_flag != NULL && ret_time != NULL){ 
                    if(mac_addr->valuestring != NULL && strcmp(mac_addr->valuestring, my_mac_addr) == 0)
                        data.leave_area = status_flag->valueint;
                }
                cJSON_Delete(retmsg);                
            }
        }
        usleep(2 * 1000 * 1000);
    }

    close(sock_fd);
}

static void get_ntp_server()
{
    int idx;
    // WifiConnect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD, &idx);
    // wifi_ready = 1;
    while(!wifi_ready) sleep(1);

    int sockfd, n;
    char recv_buf[48] = {0};
    uint8_t show_buf[48];
    struct sockaddr_in serv_addr;
    struct hostent *server;
    time_t current_time;
    struct tm *timeinfo;
    // 创建套接字
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket creation failed");
        exit(1);
    }

    // 将 socket阻 设置为非塞模式
    int flags = fcntl(sockfd, F_GETFL, 0);
    if (flags == -1) {
        perror("fcntl F_GETFL");
        close(sockfd);
        return -1;
    }
    flags |= O_NONBLOCK;
    int ret = fcntl(sockfd, F_SETFL, flags);
    if (ret == -1) {
        perror("fcntl F_SETFL O_NONBLOCK");
        close(sockfd);
        return -1;
    }

    // 设置服务器地址
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(123); // NTP 服务器的端口号是 123
    inet_pton(AF_INET, "120.25.115.20", &(serv_addr.sin_addr));

    // 构造 NTP 请求数据包
    memset(recv_buf, 0, sizeof(recv_buf));
    recv_buf[0] = 0x1b;
    int now = -1, last = -1;
    while(1){
        n = sendto(sockfd, recv_buf, sizeof(recv_buf), 0, (struct sockaddr*)&serv_addr, sizeof(serv_addr));
        if (n < 0) {
            perror("sendto failed");
        }

        // 接收服务器响应
        n = recvfrom(sockfd, show_buf, sizeof(show_buf), 0, NULL, NULL);
        // 关闭套接字
        
        /* 获取时间 */
        uint32_t result = 0;
        for (int i = 40; i <= 43; i++) {
            result = (result << 8) | show_buf[i];
        }

        result -= (uint32_t)2208988800;
        time_t timestamp = result; // 时间戳值
        struct tm *bj_time;             // 北京时间
        time_t bj_timestamp;           // 北京时间戳
        // 计算北京时间戳
        bj_timestamp = timestamp + 8 * 3600;
        // 将北京时间戳转换为北京时间
        bj_time = gmtime(&bj_timestamp);
        sprintf(data.time, "%d-%02d-%02d %02d:%02d:%02d", bj_time->tm_year + 1900, bj_time->tm_mon + 1, bj_time->tm_mday,
                bj_time->tm_hour, bj_time->tm_min, bj_time->tm_sec);

        data.m_t.tm_year = bj_time->tm_year + 1900;
        data.m_t.tm_mon = bj_time->tm_mon + 1;
        data.m_t.tm_mday = bj_time->tm_mday;
        data.m_t.tm_hour = bj_time->tm_hour;
        data.m_t.tm_min = bj_time->tm_min;
        data.m_t.tm_sec = bj_time->tm_sec;
        now = data.m_t.tm_hour;
        if(last == -1 || abs(now - last) >= 1){
            last = now;
            // get_weather();
        }
        sleep(1);
    }
    close(sockfd);
}
void get_weather(void) {
    uint8_t response[512];
    int sockfd, idx;
    int rv;
    // WifiConnect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD, &idx);

    struct sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(80);
    if (inet_pton(AF_INET, "116.62.81.138", &serverAddr.sin_addr) <= 0) {
        printf("inet_pton failed!\r\n");
    }

    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    // 尝试和目标主机建立连接，连接成功会返回0 ，失败返回 -1
    if (connect(sockfd, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) < 0) {
        printf("connect failed!\r\n");
    }
    memset(response, 0, sizeof response);
    // 发送HTTP请求
    if (send(sockfd, request, strlen(request), 0) == -1) 

        printf("send failed\n");
    
    printf("send success\n");

    // 接收HTTP响应
    int len = recv(sockfd, response, sizeof response, 0);
    if (len == -1) 
        printf("recv failed\n");
    printf("recv success\n");
    response[len] = '\0';

    printf("len is:%d\n", strlen(response));
    for(int i = 0; i < strlen(response); i ++)
        printf("%c", response[i]);
    printf("\n");

    my_parse_json(response, &my_weather);

    // 关闭socket
    close(sockfd);
}

static void EnvironmentDemo(void)
{
    osThreadAttr_t attr, attr1, attr2, attr3, attr4, attr5, attr6, attr7;
    hi_io_set_func(HI_IO_NAME_GPIO_13, HI_IO_FUNC_GPIO_13_I2C0_SDA);
    hi_io_set_func(HI_IO_NAME_GPIO_14, HI_IO_FUNC_GPIO_14_I2C0_SCL);

    hi_i2c_init(HI_I2C_IDX_0, I2C_DATA_RATE);
    attr.name = "IOTDEMO";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 20 * 1024;
    attr.priority = CN_IOT_TASK_PRIOR;

    if (osThreadNew((osThreadFunc_t)DemoEntry, NULL, &attr) == NULL) {
        printf("[mqtt] Falied to create IOTDEMO!\n");
    }

    attr1.name = "Led_ctrl";
    attr1.attr_bits = 0U;
    attr1.cb_mem = NULL;
    attr1.cb_size = 0U;
    attr1.stack_mem = NULL;
    attr1.stack_size = 10 * 1024; // 任务栈大小*1024 stack size 10*1024
    attr1.priority = 26;

    if (osThreadNew((osThreadFunc_t)Led_ctrl, NULL, &attr1) == NULL) {
        printf("[Led_ctrl] Led_ctrl to create Led_ctrl!\n");
    }


    attr2.name = "UartTask";
    attr2.attr_bits = 0U;
    attr2.cb_mem = NULL;
    attr2.cb_size = 0U;
    attr2.stack_mem = NULL;
    attr2.stack_size = 10 * 1024; // 任务栈大小*1024 stack size 10*1024
    attr2.priority = 27;

    if (osThreadNew((osThreadFunc_t)UartTask, NULL, &attr2) == NULL) {
        printf("[UartTask] Failed to create UartTask!\n");
    }

    attr3.name = "UartTask2";
    attr3.attr_bits = 0U;
    attr3.cb_mem = NULL;
    attr3.cb_size = 0U;
    attr3.stack_mem = NULL;
    attr3.stack_size = 10 * 1024; // 任务栈大小*1024 stack size 10*1024
    attr3.priority = 27;

    if (osThreadNew((osThreadFunc_t)UartTask2, NULL, &attr3) == NULL) {
        printf("[UartTask2] Failed to create UartTask2!\n");
    }

    attr4.name = "oled";
    attr4.attr_bits = 0U;
    attr4.cb_mem = NULL;
    attr4.cb_size = 0U;
    attr4.stack_mem = NULL;
    attr4.stack_size = 10 * 1024; // 任务栈大小*1024 stack size 10*1024
    attr4.priority = 27;

    if (osThreadNew((osThreadFunc_t)oled, NULL, &attr4) == NULL) {
        printf("[oled] Failed to create oled!\n");
    }

    attr5.name = "udp_send_recv_msg_task";
    attr5.attr_bits = 0U;
    attr5.cb_mem = NULL;
    attr5.cb_size = 0U;
    attr5.stack_mem = NULL;
    attr5.stack_size = 4096;
    attr5.priority = 35;

    if (osThreadNew((osThreadFunc_t)udp_send_recv_msg_task, NULL, &attr5) == NULL) {
        printf("[LedExample] Falied to create udp_send_recv_msg_task!\n");
    }

    attr6.name = "get_ntp_server";
    attr6.attr_bits = 0U;
    attr6.cb_mem = NULL;
    attr6.cb_size = 0U;
    attr6.stack_mem = NULL;
    attr6.stack_size = 4096;
    attr6.priority = 35;

    if (osThreadNew((osThreadFunc_t)get_ntp_server, NULL, &attr6) == NULL) {
        printf("[LedExample] Falied to create get_ntp_server!\n");
    }
}

APP_FEATURE_INIT(EnvironmentDemo);