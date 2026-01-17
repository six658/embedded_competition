#include "mqtt_user.h" 

#define IOT  //云端mqtt
#ifdef IOT   //云端mqtt
char *g_username = "67f881aa5367f573f781c0c3_ws63_dev";  //用户，云端mqtt
char *g_password = "3be7d2a0fddb27e6520647d6cf98422ed0c2ba4dd65efadc14712b5f8973ce64";//密码，云端mqtt
#endif
char g_response_buf[] =   //云端mqtt
        "{\"result_code\": 0,\"response_name\": \"beep_cmd_res\",\"paras\": {\"result\": \"success\"}}"; // 响应json//云端mqtt
char g_send_buffer[512] = {0};  //云端mqtt
char g_response_id[100] = {0}; // 保存命令id缓冲区//云端mqtt
uint8_t g_cmdFlag; //云端mqtt

int clockwise_value=0;
int time_value=0;
int R = 0, G = 0, B = 0;
int speed_value=0;

uint8_t count_start=0;

char *rgb_str;
char *token;

extern volatile int home_window_value;

volatile MQTTClient_deliveryToken deliveredToken;
/* 回调函数，处理消息到达 */
void delivered(void *context, MQTTClient_deliveryToken dt)
{
    unused(context);
    printf("Message with token value %d delivery confirmed\n", dt);

    deliveredToken = dt;
}
/* 回调函数，处理连接丢失 */
void connlost(void *context, char *cause)
{
    unused(context);
    printf("Connection lost: %s\n", cause);
}
// 解析字符串并保存到数组中
void parse_after_equal(const char *input, char *output)
{
    const char *equalsign = strchr(input, '=');
    if (equalsign != NULL) {
        // 计算等于号后面的字符串长度
        strcpy(output, equalsign + 1);
    }
}


int messageArrived_local(void *context, char *topic_name, int topic_len, MQTTClient_message *message) {
    unused(context);
    unused(topic_len);
    printf("[Message recv topic]: %s\n", topic_name);
    printf("[Message]: %.*s\n", message->payloadlen, (char*)message->payload);

    // 解析JSON

    //控制开关组件部分
    if(strcmp(topic_name, "switch") == 0){
            cJSON *root = cJSON_ParseWithLength((char*)message->payload, message->payloadlen);
            
            if (root == NULL) {
                printf("json解析失败\n");
            }

            cJSON *state = cJSON_GetObjectItem(root, "state");
            
            // 检查是否为新格式
            if (cJSON_IsString(state)) {
                // 处理开关状态
                if (strcmp(state->valuestring, "ON") == 0) {
                    my_io_setval(GPIO_03, GPIO_LEVEL_LOW);
                    printf("设备已开启\n");
                } else {
                    my_io_setval(GPIO_03, GPIO_LEVEL_HIGH);
                    printf("设备已关闭\n");
                }
                
                cJSON_Delete(root);
                return 1; // 消息处理成功
            }
            
    
            cJSON_Delete(root);
            return 1;
    }

    else if(strcmp(topic_name, "switch2") == 0){
            cJSON *root = cJSON_ParseWithLength((char*)message->payload, message->payloadlen);
            
            if (root == NULL) {
                printf("json解析失败\n");
            }

            cJSON *state = cJSON_GetObjectItem(root, "state");
            
            // 检查是否为新格式
            if (cJSON_IsString(state)) {
                // 处理开关状态
                if (strcmp(state->valuestring, "ON") == 0) {
                    my_io_setval(GPIO_06, GPIO_LEVEL_LOW);
                    printf("设备已开启\n");
                } else {
                    my_io_setval(GPIO_06, GPIO_LEVEL_HIGH);
                    printf("设备已关闭\n");
                }
                
                cJSON_Delete(root);
                return 1; // 消息处理成功
            }
            
    
            cJSON_Delete(root);
            return 1;
    }

    else if(strcmp(topic_name, "switch3") == 0){
            cJSON *root = cJSON_ParseWithLength((char*)message->payload, message->payloadlen);
            
            if (root == NULL) {
                printf("json解析失败\n");
            }

            cJSON *state = cJSON_GetObjectItem(root, "state");
            
            // 检查是否为新格式
            if (cJSON_IsString(state)) {
                // 处理开关状态
                if (strcmp(state->valuestring, "ON") == 0) {
                    my_io_setval(GPIO_03, GPIO_LEVEL_LOW);
                    printf("设备已开启\n");
                } else {
                    my_io_setval(GPIO_03, GPIO_LEVEL_HIGH);
                    printf("设备已关闭\n");
                }
                
                cJSON_Delete(root);
                return 1; // 消息处理成功
            }
            
    
            cJSON_Delete(root);
            return 1;
    }
    //控制可调色LED部分
    else if(strcmp(topic_name, "pub_topic") == 0){
        cJSON *root = cJSON_ParseWithLength((char*)message->payload, message->payloadlen);
        if (root == NULL) {
            printf("json解析失败\n");
        }


        // 尝试解析Light格式: {"state":"ON","color":{"r":255,"g":188,"b":242}}
        cJSON *state = cJSON_GetObjectItem(root, "state");
        cJSON *color = cJSON_GetObjectItem(root, "color");
        // 检查是否为新格式
        if (cJSON_IsString(state)) {
            // 处理开关状态
            if (strcmp(state->valuestring, "ON") == 0) {
               
                AW2013_Control_RGB(255, 255, 255);
                printf("设备已开启\n");

                no_need_AI_flag=1;
            } else {
               
                AW2013_Control_RGB(0, 0, 0);
                printf("设备已关闭\n");

                no_need_AI_flag=1;
            }

            // 处理颜色信息
            cJSON *r = cJSON_GetObjectItem(color, "r");
            cJSON *g = cJSON_GetObjectItem(color, "g");
            cJSON *b = cJSON_GetObjectItem(color, "b");

            if (cJSON_IsNumber(r) && cJSON_IsNumber(g) && cJSON_IsNumber(b)) {
                printf("设置RGB颜色: R=%d, G=%d, B=%d\n", r->valueint, g->valueint, b->valueint);
                // TODO: 根据RGB值设置灯光颜色
                R=r->valueint;
                G=g->valueint;
                B=b->valueint;
                AW2013_Control_RGB(R, G, B);
                //AW2013_Control_RGB(50, 40, 30);
            }

            cJSON_Delete(root);
            return 1; // 消息处理成功
            }

            cJSON_Delete(root);
            return 1;
    }

    //风扇JSON解析部分
    else if(strcmp(topic_name, "fan") == 0){
            cJSON *root = cJSON_ParseWithLength((char*)message->payload, message->payloadlen);
            
            if (root == NULL) {
                printf("json解析失败\n");
            }

            cJSON *state = cJSON_GetObjectItem(root, "state");
            cJSON *percentage = cJSON_GetObjectItem(root, "percentage");
            // 检查是否为新格式
            if (cJSON_IsString(state)) {
                // 处理开关状态
                if (strcmp(state->valuestring, "ON") == 0) {
                    
                    printf("设备已开启\n");
                } else {
                    Motor_Speed_Run0(0);
                    printf("设备已关闭\n");
                }
                
                cJSON_Delete(root);
                return 1; // 消息处理成功
            }
            Motor_Speed_Run0(((percentage->valueint)*33));
    
            cJSON_Delete(root);
            return 1;
    }

    else if(strcmp(topic_name, "fan2") == 0){
            cJSON *root = cJSON_ParseWithLength((char*)message->payload, message->payloadlen);
            
            if (root == NULL) {
                printf("json解析失败\n");
            }

            cJSON *state = cJSON_GetObjectItem(root, "state");
            cJSON *percentage = cJSON_GetObjectItem(root, "percentage");
            // 检查是否为新格式
            if (cJSON_IsString(state)) {
                // 处理开关状态
                if (strcmp(state->valuestring, "ON") == 0) {
                    
                    printf("设备已开启\n");
                } else {
                    Motor_Speed_Run1(0);
                    printf("设备已关闭\n");
                }
                
                cJSON_Delete(root);
                return 1; // 消息处理成功
            }
            Motor_Speed_Run1(((percentage->valueint)*33));
    
            cJSON_Delete(root);
            return 1;
    }
    //步进电机解析部分
    else if(strcmp(topic_name, "motor") == 0){
            cJSON *root = cJSON_ParseWithLength((char*)message->payload, message->payloadlen);
            
            if (root == NULL) {
                printf("json解析失败\n");
            }

            cJSON *state = cJSON_GetObjectItem(root, "state");
            cJSON *percentage = cJSON_GetObjectItem(root, "percentage");
            int error;
            home_window_value = home_window_value + clockwise_value;
            error=(percentage->valueint-home_window_value);

            // 检查是否为新格式
            if (cJSON_IsString(state)) {
                // 处理开关状态
                if (strcmp(state->valuestring, "ON") == 0) {
                    
                    printf("设备已开启\n");
                } else {
                    step_motor_run(0,0);
                    printf("设备已关闭\n");
                }
                cJSON_Delete(root);
                return 1; // 消息处理成功
            }
            if(error>0)
            step_motor_run(error,1);
            else
            step_motor_run(-error,0);
    
            cJSON_Delete(root);
            return 1;
    }
    return 1; // 消息处理成功
}


int messageArrived_cloud(void *context, char *topic_name, int topic_len, MQTTClient_message *message) {
    unused(context);
    unused(topic_len);
    printf("[Message recv topic]: %s\n", topic_name);
    printf("[Message]: %s\n", (char *)message->payload);

    cJSON *root = cJSON_Parse((char *)message->payload);
    if (root == NULL) 
    {
        printf("json解析失败");       
        return 0; // 解析失败，返回 0 表示消息未处理
    }

    cJSON *service_id = cJSON_GetObjectItem(root, "service_id");
    cJSON *command_name = cJSON_GetObjectItem(root, "command_name");
    cJSON *paras = cJSON_GetObjectItem(root, "paras");

    cJSON *cmd = NULL;
    cJSON *time= NULL;
    cJSON *clockwise= NULL;
    cJSON *RGB_value=NULL;
    cJSON *speed=NULL;
   

    if (cJSON_IsString(service_id) && cJSON_IsString(command_name) && cJSON_IsObject(paras)) {

        cmd = cJSON_GetObjectItem(paras, "cmd");    //要求华为云端的命令下发的下发参数设置为cm        
        if (cJSON_IsBool(cmd)) { // 判断 cmd 是否为布尔类型
            if (strcmp(service_id->valuestring, "Switch") == 0) {
                if (strcmp(command_name->valuestring, "beep_switch") == 0) 
                {
                    if (cJSON_IsTrue(cmd)) {
                        
                        my_io_setval(SENSOR_IO, GPIO_LEVEL_HIGH);
                    } else {
                        my_io_setval(SENSOR_IO, GPIO_LEVEL_LOW);
                    }
                } 
                else if (strcmp(command_name->valuestring, "LED_control") == 0) 
                {
                    if (cJSON_IsTrue(cmd)) {
                        printf("正在开灯");
                        my_io_setval(LED_IO, GPIO_LEVEL_LOW);
                        UART_SendFrame(0xAA, 0x55, 0x09, 0x09, 0x00, 0x00, 0x00, 0x55, 0xAA);
                    } else {
                        printf("正在关灯");
                        my_io_setval(LED_IO, GPIO_LEVEL_HIGH);
                    }
                }
                
            }
        }

        clockwise = cJSON_GetObjectItem(paras, "clockwise"); 
        if(cJSON_IsNumber(clockwise)){
            if (strcmp(service_id->valuestring, "Switch") == 0){
                if(strcmp(command_name->valuestring,"step_motor")==0){
                    clockwise_value=(clockwise->valueint)*2;                                       
                    //step_motor_run(clockwise_value,1);                    
                } 
            }
        }

        time = cJSON_GetObjectItem(paras, "time"); 
        if(cJSON_IsNumber(time)){
            if (strcmp(service_id->valuestring, "Switch") == 0){
                if(strcmp(command_name->valuestring,"step_motor")==0){
                    time_value=time->valueint;                   
                    printf("间隔时间为:%d\n",time_value);
                    //step_motor_run(180,1);
                    UART_SendFrame(0xAA, 0x55, 0x05, time_value, 0x00, 0x00, 0x00, 0x55, 0xAA);
                    count_start=1;
                    no_need_AI_flag=0;
                } 
            }
        }

        RGB_value = cJSON_GetObjectItem(paras,"RGB_value");
        if(cJSON_IsString(RGB_value)){
            if (strcmp(service_id->valuestring, "Switch") == 0){
                if(strcmp(command_name->valuestring,"RGB")==0){
                    // 解析RGB值                   
                    rgb_str = RGB_value->valuestring;                               
                    // 使用分隔符"、"分割字符串
                    token = strtok(rgb_str, "、");
                    while(token != NULL) {
                        if(strncmp(token, "R:", 2) == 0) {
                            R = atoi(token + 2); // 跳过"R:"
                        } else if(strncmp(token, "G:", 2) == 0) {
                            G = atoi(token + 2); // 跳过"G:"
                        } else if(strncmp(token, "B:", 2) == 0) {
                            B = atoi(token + 2); // 跳过"B:"
                        }
                        token = strtok(NULL, "、");
                    }           
                    // 限制数值范围在0-255
                    R = (R < 0) ? 0 : (R > 255) ? 255 : R;
                    G = (G < 0) ? 0 : (G > 255) ? 255 : G;
                    B = (B < 0) ? 0 : (B > 255) ? 255 : B;            
                    // 调用RGB控制函数
                    printf("设置RGB颜色: R=%d, G=%d, B=%d\n", R, G, B);
                    AW2013_Control_RGB(R, G, B);     
                   
                    UART_SendFrame(0xAA, 0x55, 0x04, 0x04, 0x00, 0x00, 0x00, 0x55, 0xAA);            
                } 
            }
        }

        speed = cJSON_GetObjectItem(paras, "speed"); 
        if(cJSON_IsNumber(speed)){
            if (strcmp(service_id->valuestring, "Switch") == 0){
                if(strcmp(command_name->valuestring,"DC_motor")==0){
                    speed_value=speed->valueint;                   
                    printf("风扇速度为:%d\n",speed_value);
                    Motor_Speed_Run0(speed_value);
                    UART_SendFrame(0xAA, 0x55, 0x0E, speed_value, 0x00, 0x00, 0x00, 0x55, 0xAA);
                    //UART_SendFrame(0xAA, 0x55, 0x04, 0x04, 0x00, 0x00, 0x00, 0x55, 0xAA);
                } 
            }
        }




        
    }

    // 解析命令id
    parse_after_equal(topic_name, g_response_id);
    g_cmdFlag = 1;

    cJSON_Delete(root);
    memset((char *)message->payload, 0, message->payloadlen);

    return 1; // 表示消息已被处理
}


int mqtt_subscribe(MQTTClient client,const char *topic)
{
    printf("subscribe start\r\n");
    MQTTClient_subscribe(client, topic, 1);
    return 0;
}
int mqtt_publish(MQTTClient client,const char *topic, char *msg)
{
    MQTTClient_message pubmsg = MQTTClient_message_initializer;
    MQTTClient_deliveryToken token;
    int ret = 0;
    pubmsg.payload = msg;
    pubmsg.payloadlen = (int)strlen(msg);
    pubmsg.qos = 1;
    pubmsg.retained = 0;
    printf("[payload]:  %s, [topic]: %s\r\n", msg, topic);
    ret = MQTTClient_publishMessage(client, topic, &pubmsg, &token);
    if (ret != MQTTCLIENT_SUCCESS) {
        printf("mqtt publish failed\r\n");
        return ret;
    }

    return ret;
}


MQTTClient mqtt_local_init(void)
{
    
    //MQTT: 创建客户端
    MQTTClient mqtt_client_1;
    int ret1;
    //此处MQTT_SERVER_1_URL要根据情况修改。IP地址+端口号; MQTT_CLIENT_1_ID为client_ID
    ret1 = MQTTClient_create(&mqtt_client_1, MQTT_SERVER_1_URL, MQTT_CLIENT_1_ID, MQTTCLIENT_PERSISTENCE_NONE, NULL); 
    if (ret1 != MQTTCLIENT_SUCCESS) 
    {
        printf("Failed to create MQTT client 1, return code %d\n", ret1);
        return NULL; 
    }

    // MQTT: 客户端连接服务器
    MQTTClient_setCallbacks(mqtt_client_1, NULL, connlost, messageArrived_local, delivered);
    MQTTClient_connectOptions conn_opts_1 = MQTTClient_connectOptions_initializer;  //连接的约定
    conn_opts_1.keepAliveInterval = 120;                                            //连接的约定
    conn_opts_1.cleansession = 1;                                                   //连接的约定
    conn_opts_1.username = MQTT_CLIENT_USER_NAME;                                   //连接的约定,此处MQTT_CLIENT_USER_NAME要根据情况修改，用户名
    conn_opts_1.password = MQTT_CLIENT_USER_PASSWORD;                               //连接的约定,此处MQTT_CLIENT_USER_PASSWORD要根据情况修改,密码
    if ((ret1 = MQTTClient_connect(mqtt_client_1, &conn_opts_1)) != MQTTCLIENT_SUCCESS) {  //连接失败处理
        printf("Failed to connect to MQTT broker 1, return code %d\n", ret1);              //连接失败处理
        MQTTClient_destroy(&mqtt_client_1);                                                //连接失败处理
        return NULL;                                                                       //连接失败处理
    }
    printf("Connected to MQTT broker_1!\n");//连接成功
    osal_msleep(100);
    return mqtt_client_1;
}

MQTTClient mqtt_cloud_init(void)
{
    //MQTT: 创建客户端
    MQTTClient mqtt_client_2;
    int ret2;
    ret2 = MQTTClient_create(&mqtt_client_2, MQTT_SERVER_2_IP_ADDR, MQTT_CLIENT_2_ID, MQTTCLIENT_PERSISTENCE_NONE, NULL);
    if (ret2 != MQTTCLIENT_SUCCESS) {
        printf("Failed to create MQTT client 2, return code %d\n", ret2);
        return NULL;
    }
    //MQTT: 连接 云 服务器
    MQTTClient_setCallbacks(mqtt_client_2, NULL, connlost, messageArrived_cloud, delivered);
    MQTTClient_connectOptions conn_opts_2 = MQTTClient_connectOptions_initializer;
    conn_opts_2.keepAliveInterval = 120;
    conn_opts_2.cleansession = 1;
#ifdef IOT
    conn_opts_2.username = g_username;
    conn_opts_2.password = g_password;
#endif
    if ((ret2 = MQTTClient_connect(mqtt_client_2, &conn_opts_2)) != MQTTCLIENT_SUCCESS) {
        printf("Failed to connect to MQTT broker 2, return code %d\n", ret2);
        MQTTClient_destroy(&mqtt_client_2);
        return NULL;
    }
    printf("Connected to MQTT broker_2!\n");
    osal_msleep(100);
    return mqtt_client_2;
}

void response_mqtt_cloud(MQTTClient client)
{
    if (g_cmdFlag) {
        sprintf(g_send_buffer, MQTT_CLIENT_RESPONSE, g_response_id);
        // 设备响应命令
        mqtt_publish(client,g_send_buffer, g_response_buf);
        g_cmdFlag = 0;
        memset(g_response_id, 0, sizeof(g_response_id) / sizeof(g_response_id[0]));
    }
}

void publish_mqtt_bool_attribute(MQTTClient client,const char* attrName,const char* attrValue) {
    memset(g_send_buffer, 0, sizeof(g_send_buffer));
    sprintf(g_send_buffer, MQTT_DATA_SEND, DATA_SEVER_NAME, attrName, attrValue);
    mqtt_publish(client, MQTT_DATATOPIC_PUB, g_send_buffer);
}

void publish_mqtt_int_attribute(MQTTClient client, const char* attrName, int attrValue) {
    memset(g_send_buffer, 0, sizeof(g_send_buffer));
    sprintf(g_send_buffer, MQTT_DATA_INT_SEND, DATA_SEVER_NAME, attrName, attrValue);
    mqtt_publish(client, MQTT_DATATOPIC_PUB, g_send_buffer);
}