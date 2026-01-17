
// MQTT回调函数
void delivered(void *context, MQTTClient_deliveryToken dt) {
    unused(context);
    printf("消息投递确认, token: %lu\n", dt);
}

void connlost(void *context, char *cause) {
    unused(context);
    printf("MQTT连接丢失: %s\n", cause);
}

int msgArrved(void *context, char *topic_name, int topic_len, MQTTClient_message *message) {
    unused(context);
    unused(topic_len);
    
    printf("收到MQTT消息: topic=%s, payload=%.*s\n", 
           topic_name, message->payloadlen, (char*)message->payload);
    
    // 这里可以添加命令处理逻辑
    
    MQTTClient_freeMessage(&message);
    MQTTClient_free(topic_name);
    return 1;
}

// 连接WiFi
int connect_wifi() {
    int ret = wifi_connect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD);
    if (ret != 0) {
        printf("WiFi连接失败: %d\n", ret);
        return -1;
    }
    printf("WiFi连接成功\n");
    return 0;
}

// 连接MQTT
int connect_mqtt() {
    MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer;
    int rc;
    
    printf("连接MQTT服务器...\n");
    
    // 创建MQTT客户端
    rc = MQTTClient_create(&client, MQTT_SERVER, CLIENT_ID, 
                          MQTTCLIENT_PERSISTENCE_NONE, NULL);
    if (rc != MQTTCLIENT_SUCCESS) {
        printf("MQTT客户端创建失败: %d\n", rc);
        return -1;
    }
    
    // 设置回调
    MQTTClient_setCallbacks(client, NULL, connlost, msgArrved, delivered);
    
    // 配置连接选项
    conn_opts.keepAliveInterval = 60;
    conn_opts.cleansession = 1;
    conn_opts.username = MQTT_USER;
    conn_opts.password = MQTT_PASSWORD;
    
    // 尝试连接
    if ((rc = MQTTClient_connect(client, &conn_opts)) != MQTTCLIENT_SUCCESS) {
        printf("MQTT连接失败: %d\n", rc);
        MQTTClient_destroy(&client);
        return -1;
    }
    
    printf("MQTT连接成功\n");
    return 0;
}

// 发布RFID数据到MQTT
int publish_rfid_data(const char *uid, const uint8_t *data, size_t data_len) {
    if (!MQTTClient_isConnected(client)) {
        printf("MQTT未连接，尝试重连\n");
        if (connect_mqtt() != 0) {
            return -1;
        }
    }
    
    // 创建JSON对象
    cJSON *root = cJSON_CreateObject();
    cJSON *services = cJSON_CreateArray();
    cJSON *service = cJSON_CreateObject();
    
    cJSON_AddItemToObject(service, "service_id", cJSON_CreateString("RFID_Read"));
    
    cJSON *properties = cJSON_CreateObject();
    cJSON_AddItemToObject(properties, "uid", cJSON_CreateString(uid));
    
    // 添加扇区数据
    char data_hex[48] = {0}; // 16字节*3字符(XX ) + 结束符
    char *ptr = data_hex;
    for (size_t i = 0; i < data_len; i++) {
        ptr += sprintf(ptr, "%02X ", data[i]);
    }
    cJSON_AddItemToObject(properties, "sector_data", cJSON_CreateString(data_hex));
    
    cJSON_AddItemToObject(service, "properties", properties);
    cJSON_AddItemToArray(services, service);
    cJSON_AddItemToObject(root, "services", services);
    
    // 生成JSON字符串
    char *json_str = cJSON_PrintUnformatted(root);
    if (!json_str) {
        printf("JSON生成失败\n");
        cJSON_Delete(root);
        return -1;
    }
    // 发布消息
    MQTTClient_message pubmsg = MQTTClient_message_initializer;
    pubmsg.payload = json_str;
    pubmsg.payloadlen = strlen(json_str);
    pubmsg.qos = 1;
    pubmsg.retained = 0;
    
    MQTTClient_deliveryToken token;
    int rc = MQTTClient_publishMessage(client, report_topic, &pubmsg, &token);
    if (rc != MQTTCLIENT_SUCCESS) {
        printf("MQTT发布失败: %d\n", rc);
    } else {
        printf("已发布RFID数据: %s\n", json_str);
    }
    
    // 清理资源
    cJSON_free(json_str);
    cJSON_Delete(root);
    
    return (rc == MQTTCLIENT_SUCCESS) ? 0 : -1;
}

// 读取RFID标签
void read_rfid_tag() {
    uint8_t uid[10];
    uint8_t uid_len;
    // 检测新卡
    if (!rc522_picc_is_new_card_present(rc522)) {
        return;
    }
    // 读取卡片序列号
    if (!rc522_picc_read_card_serial(rc522, uid, &uid_len)) {
        printf("读取卡片序列号失败\n");
        return;
    }
    // 将UID转换为十六进制字符串
    char uid_hex[21] = {0}; // 10字节*2字符 + 结束符
    for (uint8_t i = 0; i < uid_len; i++) {
        sprintf(uid_hex + (i * 2), "%02X", uid[i]);
    }
    printf("检测到RFID标签: UID=%s\n", uid_hex);
    // 认证扇区
    int sector = 1;
    int blockAddr = 4;
    
    if (!rc522_pcd_authenticate(rc522, PICC_CMD_MF_AUTH_KEY_A, blockAddr, keyA, uid, uid_len)) {
        printf("扇区认证失败\n");
        rc522_picc_halt_a(rc522);
        return;
    }
    // 读取扇区数据
    uint8_t buffer[18];
    uint8_t size = sizeof(buffer);
    
    if (!rc522_mifare_read(rc522, blockAddr, buffer, &size)) {
        printf("读取扇区数据失败\n");
        rc522_picc_halt_a(rc522);
        return;
    }
    printf("扇区数据: ");
    for (uint8_t i = 0; i < size; i++) {
        printf("%02X ", buffer[i]);
    }
    printf("\n");
    // 发布数据到MQTT
    publish_rfid_data(uid_hex, buffer, size);
    // 停止与卡片的通信
    rc522_picc_halt_a(rc522);
}

// 写入RFID标签
void write_rfid_tag(const char *data) {
    uint8_t uid[10];
    uint8_t uid_len;
    
    // 检测新卡
    if (!rc522_picc_is_new_card_present(rc522)) {
        printf("未检测到RFID标签\n");
        return;
    }
    
    // 读取卡片序列号
    if (!rc522_picc_read_card_serial(rc522, uid, &uid_len)) {
        printf("读取卡片序列号失败\n");
        return;
    }
    
    // 将UID转换为十六进制字符串
    char uid_hex[21] = {0};
    for (uint8_t i = 0; i < uid_len; i++) {
        sprintf(uid_hex + (i * 2), "%02X", uid[i]);
    }
    printf("检测到RFID标签: UID=%s\n", uid_hex);
    
    // 认证扇区
    int sector = 1;
    int blockAddr = 4;
    
    if (!rc522_pcd_authenticate(rc522, PICC_CMD_MF_AUTH_KEY_A, blockAddr, keyA, uid, uid_len)) {
        printf("扇区认证失败\n");
        rc522_picc_halt_a(rc522);
        return;
    }
    
    // 准备写入数据 (最多16字节)
    uint8_t data_block[16] = {0};
    size_t data_len = strlen(data);
    if (data_len > 16) data_len = 16;
    memcpy(data_block, data, data_len);
    
    // 写入数据
    if (!rc522_mifare_write(rc522, blockAddr, data_block, 16)) {
        printf("写入扇区数据失败\n");
    } else {
        printf("数据写入成功: %.*s\n", 16, data_block);
    }
    // 停止与卡片的通信
    rc522_picc_halt_a(rc522);
}

// 主任务函数
static void main_task(void *arg) {
    unused(arg);
    
    // 初始化看门狗
    uapi_watchdog_disable();
    // 构建报告主题
    snprintf(report_topic, REPORT_TOPIC_LEN, REPORT_TOPIC_FORMAT, DEVICE_ID);
    // 连接WiFi
    if (connect_wifi() != 0) {
        printf("无法连接WiFi，任务退出\n");
        return;
    }
    // 连接MQTT
    if (connect_mqtt() != 0) {
        printf("无法连接MQTT，任务退出\n");
        return;
    }
    // 初始化RC522
    rc522 = rc522_init(RC522_SS_PIN, RC522_RST_PIN);
    if (!rc522) {
        printf("RC522初始化失败\n");
        return;
    }
    printf("RC522初始化成功\n");
    // 主循环
    while (1) {
        // 处理MQTT消息
        MQTTClient_yield();
        // 读取RFID标签
        read_rfid_tag();
        // 休眠500ms降低CPU使用率
        usleep(500000);
    }
    // 清理资源
    rc522_deinit(rc522);
    MQTTClient_disconnect(client, 1000);
    MQTTClient_destroy(&client);
}

// 应用入口
static void app_entry(void) {
    // 创建主任务
    osal_kthread_lock();
    main_task_handle = osal_kthread_create(main_task, NULL, "MainTask", MAIN_TASK_STACK_SIZE);
    if (main_task_handle) {
        osal_kthread_set_priority(main_task_handle, MAIN_TASK_PRIO);
        printf("主任务创建成功\n");
    } else {
        printf("主任务创建失败\n");
    }
    osal_kthread_unlock();
}

// 启动应用
app_run(app_entry);