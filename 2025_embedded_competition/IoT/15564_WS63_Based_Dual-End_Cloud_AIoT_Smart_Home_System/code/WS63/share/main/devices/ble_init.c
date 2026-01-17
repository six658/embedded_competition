#include "ble_init.h"

/* 串口接收缓冲区大小 */
#define UART_RX_MAX 512
uint8_t g_uart_rx_buffer[UART_RX_MAX];
/* 串口接收io */
#define CONFIG_UART0_TXD_PIN 17
#define CONFIG_UART0_RXD_PIN 18
#define CONFIG_UART0_PIN_MODE 1

/* 消息队列结构体 */
//osMessageQueueId_t g_msg_queue = NULL;
unsigned long g_msg_queue_ble = 0;
unsigned int g_msg_rev_size_ble = sizeof(msg_data_t);

char *wifi;
char *wifi_SSID;
char *wifi_PASSWORD;
char *lhj_ip;
char *orange;
uint8_t ble_need_reset;

// 设置全局标志变量
extern int need_reinit_tcp;
extern int need_reinit_mqtt_local;
extern int need_reinit_mqtt_cloud;

/* ble connect state */
uint8_t orange_connection_state=0;


/* max transport unit, default is 512 */
static uint16_t g_uart_mtu = 512;
/* server app uuid for test */
//char g_uuid_app_uuid[] = {0x0, 0x0};
//static uint8_t g_ble_uart_server_addr[] = {0x12, 0x34, 0x56, 0x78, 0x90, 0x00};
/* ble notification att handle */
uint16_t g_notification_characteristic_att_hdl = 0;

/* ble connect handle */
uint16_t g_conn_hdl = 0;

/* ble server id */
uint8_t g_server_id = 0;
/* octets of 16 bits */
#define UUID_LEN_2 2


//static uint8_t wifi_connect_state=0;


/* 将uint16的uuid数字转化为bt_uuid_t */
void stream_data_to_uuid(uint16_t uuid_data, bt_uuid_t *out_uuid)
{
    char uuid[] = {(uint8_t)(uuid_data >> 8), (uint8_t)uuid_data}; // 保存服务的高8位和低8位
    out_uuid->uuid_len = UUID_LEN_2;
    if (memcpy_s(out_uuid->uuid, out_uuid->uuid_len, uuid, UUID_LEN_2) != EOK) { // 将服务的uuid拷贝出来
        return;
    }
}

errcode_t compare_service_uuid(bt_uuid_t *uuid1, bt_uuid_t *uuid2)
{
    if (uuid1->uuid_len != uuid2->uuid_len) {
        return ERRCODE_BT_FAIL;
    }
    if (memcmp(uuid1->uuid, uuid2->uuid, uuid1->uuid_len) != 0) {
        return ERRCODE_BT_FAIL;
    }
    return ERRCODE_BT_SUCCESS;
}

/* 添加HID服务的所有特征和描述符  添加描述符：客户端特性配置 */
static void ble_server_add_characters_and_descriptors(uint32_t server_id, uint32_t srvc_handle)
{
    bt_uuid_t server_uuid = {0};
    uint8_t server_value[] = {0x12, 0x34};          //添加这个特征
    osal_printk("[ble_server_add_characters] Beginning add characteristic\r\n");
    stream_data_to_uuid(BLE_UUID_UUID_SERVER_REPORT, &server_uuid);  //将0xCDEF设置为特征uuid
    gatts_add_chara_info_t character;
    character.chara_uuid = server_uuid;
    character.properties = GATT_CHARACTER_PROPERTY_BIT_READ | GATT_CHARACTER_PROPERTY_BIT_NOTIFY |
                           GATT_CHARACTER_PROPERTY_BIT_WRITE_NO_RSP;
    character.permissions = GATT_ATTRIBUTE_PERMISSION_READ | GATT_ATTRIBUTE_PERMISSION_WRITE;
    character.value_len = sizeof(server_value);
    character.value = server_value;
    gatts_add_characteristic(server_id, srvc_handle, &character);  //添加特征

    bt_uuid_t ccc_uuid = {0};
    uint8_t ccc_data_val[] = {0x00, 0x00};
    osal_printk("[ble_server_add_descriptors] Beginning add descriptors\r\n");
    stream_data_to_uuid(BLE_UUID_CLIENT_CHARACTERISTIC_CONFIGURATION, &ccc_uuid);  //将0x2902设置为描述uuid
    gatts_add_desc_info_t descriptor;
    descriptor.desc_uuid = ccc_uuid;
    descriptor.permissions = GATT_ATTRIBUTE_PERMISSION_READ | GATT_ATTRIBUTE_PERMISSION_WRITE;
    descriptor.value_len = sizeof(ccc_data_val);
    descriptor.value = ccc_data_val;
    gatts_add_descriptor(server_id, srvc_handle, &descriptor); //添加客户端配置描述符

    g_server_id=server_id;

    osal_vfree(ccc_uuid.uuid);
}

/* 服务添加回调 */
static void ble_server_service_add_cbk(uint8_t server_id, bt_uuid_t *uuid, uint16_t handle, errcode_t status)
{
    bt_uuid_t service_uuid = {0};
    osal_printk(
        "ble_server_service_add_cbk] Add service cbk: server: %d, status: %d, srv_handle: %d, uuid_len: %d,uuid:",
        server_id, status, handle, uuid->uuid_len);
    for (int8_t i = 0; i < uuid->uuid_len; i++) {
        osal_printk("%02x", (uint8_t)uuid->uuid[i]);
    }
    osal_printk("\n");
    stream_data_to_uuid(BLE_UUID_UUID_SERVER_SERVICE, &service_uuid);
    if (compare_service_uuid(uuid, &service_uuid) == ERRCODE_BT_SUCCESS) {
        ble_server_add_characters_and_descriptors(server_id, handle);                   //添加特征和描述
        osal_printk("[ble_server_service_add_cbk] Start service\r\n");
        gatts_start_service(server_id, handle);
    } else {
        osal_printk("[ble_server_service_add_cbk] Unknown service uuid\r\n");
        return;
    }
}

/* 特征添加回调 */
static void ble_server_characteristic_add_cbk(uint8_t server_id,
                                              bt_uuid_t *uuid,
                                              uint16_t service_handle,
                                              gatts_add_character_result_t *result,
                                              errcode_t status)
{
    int8_t i = 0;
    osal_printk(
        "[ble_server_characteristic_add_cbk] Add characteristic cbk: server: %d, status: %d, srv_hdl: %d "
        "char_hdl: %x, char_val_hdl: %x, uuid_len: %d, uuid: ",
        server_id, status, service_handle, result->handle, result->value_handle, uuid->uuid_len);
    for (i = 0; i < uuid->uuid_len; i++) {
        osal_printk("%02x", (uint8_t)uuid->uuid[i]);
    }
    osal_printk("\n");
    g_notification_characteristic_att_hdl = result->value_handle;
}

/* 描述符添加回调 */
static void ble_server_descriptor_add_cbk(uint8_t server_id,
                                          bt_uuid_t *uuid,
                                          uint16_t service_handle,
                                          uint16_t handle,
                                          errcode_t status)
{
    int8_t i = 0;
    osal_printk(
        "[ble_server_descriptor_add_cbk] Add descriptor cbk : server: %d, status: %d, srv_hdl: %d, desc_hdl: %x ,"
        "uuid_len:%d, uuid: ",
        server_id, status, service_handle, handle, uuid->uuid_len);
    for (i = 0; i < uuid->uuid_len; i++) {
        osal_printk("%02x", (uint8_t)uuid->uuid[i]);
    }
    osal_printk("\n");
}

/* 开始服务回调 */
static void ble_server_service_start_cbk(uint8_t server_id, uint16_t handle, errcode_t status)
{
    osal_printk("[ble_server_service_start_cbk] Start service cbk : server: %d status: %d srv_hdl: %d\n", server_id,
                handle, status);
}


//服务器发送消息给客户端
errcode_t ble_server_send_report(uint8_t *data, uint16_t len,uint16_t conn_id)
{
    gatts_ntf_ind_t param = {0};
    //uint16_t conn_id = g_conn_hdl;
    param.attr_handle = g_notification_characteristic_att_hdl;
    param.value_len = len;
    param.value = data;
    osal_printk("send input report indicate_handle:%d\n", g_notification_characteristic_att_hdl);
    gatts_notify_indicate(g_server_id, conn_id, &param); //......
    return ERRCODE_BT_SUCCESS;
}
/* 接收来自客户端的消息 */
static void ble_server_receive_write_req_cbk(uint8_t server_id,
                                             uint16_t conn_id,
                                             gatts_req_write_cb_t *write_cb_para,
                                             errcode_t status)
{
    osal_printk("[ble_server_receive_write_req_cbk]server_id:%d conn_id:%d,status:%d ", server_id, conn_id, status);
    osal_printk("request_id:%d att_handle:%d\n", write_cb_para->request_id, write_cb_para->handle);
    osal_printk("data_len:%d data:\n", write_cb_para->length);
    for (uint16_t i = 0; i < write_cb_para->length; i++) {
        osal_printk("%c", write_cb_para->value[i]);
    }
    osal_printk("\n");

    char *orange_connection = strchr((char *)write_cb_para->value, '@');
    if(orange_connection !=NULL)
    {
        orange_connection_state=1;
        printf("香橙派已经连接");
        //free(orange_connection);
    }
    char *orange_pos = strchr((char *)write_cb_para->value, '!');
    if (orange_pos != NULL) 
    {
        size_t orange_len = write_cb_para->length;
        orange =(char *)malloc(orange_len + 1);
        if(orange !=NULL)
        {
            memcpy(orange, write_cb_para->value, orange_len);
            wifi[orange_len] = '\0';
        }
        else
        {
            osal_printk("Memory allocation failed\n");
            if (orange != NULL) {
                free(orange);
            }

        }
        printf("我已将香橙派标志位置1");
        
    }


    // 查找第一个冒号的位置
    char *colon_pos1 = strchr((char *)write_cb_para->value, ':');
    if (colon_pos1 != NULL) {
        // 查找第二个冒号的位置
        char *colon_pos2 = strchr(colon_pos1 + 1, ':');
        if (colon_pos2 != NULL) {
            // 计算各部分的长度
            size_t wifi_len = write_cb_para->length;
            size_t ssid_len = colon_pos1 - (char *)write_cb_para->value;
            size_t password_len = colon_pos2 - colon_pos1 - 1;
            size_t ip_len = write_cb_para->length - ssid_len - password_len - 2;

            // 为各字符串分配内存
            wifi=(char *)malloc(wifi_len + 1);
            wifi_SSID = (char *)malloc(ssid_len + 1);
            wifi_PASSWORD =  (char *)malloc(password_len + 1);
            lhj_ip = (char *)malloc(ip_len + 1);

            if (wifi_SSID != NULL && wifi_PASSWORD != NULL && lhj_ip != NULL) {
                
                // 复制wifi和ip
                memcpy(wifi, write_cb_para->value, wifi_len);
                wifi[wifi_len] = '\0';

                // 复制SSID
                 memcpy(wifi_SSID, write_cb_para->value, ssid_len);
                wifi_SSID[ssid_len] = '\0';

                // 复制密码
                memcpy(wifi_PASSWORD, colon_pos1 + 1, password_len);
                wifi_PASSWORD[password_len] = '\0';

                // 复制IP地址
                memcpy(lhj_ip, colon_pos2 + 1, ip_len);
                lhj_ip[ip_len] = '\0';

                osal_printk("wifi_SSID: %s\n", wifi_SSID);
                osal_printk("wifi_PASSWORD: %s\n", wifi_PASSWORD);
                osal_printk("lhj_ip: %s\n", lhj_ip);
            } else {
                osal_printk("Memory allocation failed\n");
                // 释放已分配的内存
                if (wifi!=NULL) free(wifi);
                if (wifi_SSID != NULL) free(wifi_SSID);
                if (wifi_PASSWORD != NULL) free(wifi_PASSWORD);
                if (lhj_ip != NULL) free(lhj_ip);
            }
        } else {
            osal_printk("Invalid format: Missing second colon\n");
        }
    } else {
        osal_printk("Invalid format: Missing first colon\n");
}

    


}


/* 读特征值请求回调 */
static void ble_server_receive_read_req_cbk(uint8_t server_id,
                                            uint16_t conn_id,
                                            gatts_req_read_cb_t *read_cb_para,
                                            errcode_t status)
{
    osal_printk("[ble_server_receive_read_req_cbk]server_id:%d conn_id:%d,status:%d\n", server_id, conn_id, status);
    osal_printk("request_id:%d att_handle:%d \n", read_cb_para->request_id, read_cb_para->handle);
}

static void ble_server_adv_enable_cbk(uint8_t adv_id, adv_status_t status)
{
    osal_printk("[ble_server_adv_enable_cbk] Adv enable adv_id: %d, status:%d\n", adv_id, status);
}

static void ble_server_adv_disable_cbk(uint8_t adv_id, adv_status_t status)
{
    osal_printk("[ble_server_adv_disable_cbk] adv_id: %d, status:%d\n", adv_id, status);
}

void ble_server_connect_change_cbk(uint16_t conn_id,
                                   bd_addr_t *addr,
                                   gap_ble_conn_state_t conn_state,
                                   gap_ble_pair_state_t pair_state,
                                   gap_ble_disc_reason_t disc_reason)
{
    osal_printk(
        "[ble_server_connect_change_cbk] Connect state change conn_id: %d, status: %d, pair_status:%d, addr %x "
        "disc_reason %x\n",
        conn_id, conn_state, pair_state, addr[0], disc_reason);





    if(conn_state==GAP_BLE_STATE_DISCONNECTED)
    {
        ble_need_reset=1;
        printf("ble需要重新初始化");
    }

    
    g_conn_hdl = conn_id;
    //g_connection_state = (uint8_t)conn_state;
}

void ble_server_mtu_changed_cbk(uint8_t server_id, uint16_t conn_id, uint16_t mtu_size, errcode_t status)
{
    osal_printk("[ble_server_mtu_changed_cbk] Mtu change change server_id: %d, conn_id: %d, mtu_size: %d, status:%d \n",
                server_id, conn_id, mtu_size, status);
}

void ble_server_enable_cbk(errcode_t status)
{
    osal_printk("[ble_server_enable_cbk] Ble server enable status: %d\n", status);
    //if (gatts_set_mtu_size(g_server_id, g_uart_mtu) == ERRCODE_SUCC) {  //改过
    //    osal_printk("gatts_set_mtu_size 100\n");
    //}
    //..........
}

/* 2.创建服务 */
uint8_t ble_uuid_add_service(uint8_t server_id)//.......
{
    if (gatts_set_mtu_size(server_id, g_uart_mtu) == ERRCODE_SUCC) {  //改过
        osal_printk("gatts_set_mtu_size 100\n");
    }
    osal_printk("[ble_uuid_add_service] Ble uuid add service in\r\n");
    bt_uuid_t service_uuid = {0};
    stream_data_to_uuid(BLE_UUID_UUID_SERVER_SERVICE, &service_uuid); // 将UUID转换到结构体中
    gatts_add_service(server_id, &service_uuid, true);              // 添加服务   ，这里还会调用一个函数，调用ble_server_service_add_cbk 118行
    osal_printk("[ble_uuid_add_service] Ble uuid add service out\r\n");
    return ERRCODE_BT_SUCCESS;
}



static errcode_t ble_server_register_callbacks(void)
{
    errcode_t ret;
    gap_ble_callbacks_t gap_cb = {0};
    gatts_callbacks_t service_cb = {0};

    gap_cb.start_adv_cb = ble_server_adv_enable_cbk;             // 开启广播回调函数
    gap_cb.stop_adv_cb = ble_server_adv_disable_cbk;             // 广播关闭回调函数
    gap_cb.conn_state_change_cb = ble_server_connect_change_cbk; // 连接状态改变回调函数
    gap_cb.ble_enable_cb = ble_server_enable_cbk;                // 开启蓝牙回调函数
    ret = gap_ble_register_callbacks(&gap_cb);
    if (ret != ERRCODE_BT_SUCCESS) {
        osal_printk("[ ble_server_register_callbacks ] Reg gap cbk failed\r\n");
        return ERRCODE_BT_FAIL;
    }

    service_cb.add_service_cb = ble_server_service_add_cbk;
    service_cb.add_characteristic_cb = ble_server_characteristic_add_cbk;
    service_cb.add_descriptor_cb = ble_server_descriptor_add_cbk;
    service_cb.start_service_cb = ble_server_service_start_cbk;
    service_cb.read_request_cb = ble_server_receive_read_req_cbk;
    service_cb.write_request_cb = ble_server_receive_write_req_cbk;
    service_cb.mtu_changed_cb = ble_server_mtu_changed_cbk;
    ret = gatts_register_callbacks(&service_cb);
    if (ret != ERRCODE_BT_SUCCESS) {
        osal_printk("[ ble_server_register_callbacks ] Reg service cbk failed\r\n");
        return ERRCODE_BT_FAIL;
    }
    return ret;
}



void ble_server_init(ble_server_config_t *config)
{
    osal_printk("BLE SERVER ENTRY.\n");
    /* 注册GATT server用户回调函数 */
    ble_server_register_callbacks();
    osal_printk("BLE START ENABLE.\n");
    /* 打开蓝牙开关 */
    enable_ble();

    gap_ble_set_local_addr(&config->addr);      
    /* 1.创建一个server */
    gatts_register_server(&config->app_uuid, &config->server_id);       
    /* 2.根据UUID创建service */
    ble_uuid_add_service(config->server_id);         
    /* 3.设置广播参数 */
    ble_start_adv(config->local_name);  
}




/**
 * 处理WiFi变更请求
 * @param config 第二个BLE服务器配置
 * @return 1表示WiFi变更成功，0表示失败或未变更
 */
int handle_wifi_change(ble_server_config_t *config) {
    if (wifi_SSID == NULL || wifi_PASSWORD == NULL) {
        return 0;
    }
    
    SSD1306_CLS();  // 清屏
    SSD1306_ShowStr(OLED_TEXT16_COLUMN_10, OLED_TEXT16_LINE_3, "changing_wifi", TEXT_SIZE_16);
    
    if (wifi_disconnect() != ERRCODE_SUCC) {
        return 0;
    }
    
    printf("断开网络成功\n");
    osal_printk("wifi_SSID: %s\n", wifi_SSID);
    osal_printk("wifi_PASSWORD: %s\n", wifi_PASSWORD);
    osal_printk("当前网络IP为:%s\n", lhj_ip);
    
    if (wifi_connect(wifi_SSID, wifi_PASSWORD) != ERRCODE_SUCC) {
        return 0;
    }
    
    printf("连接新的网络成功\n");
    SSD1306_CLS();  // 清屏
    SSD1306_ShowStr(OLED_TEXT16_COLUMN_10, OLED_TEXT16_LINE_3, "changWifiSucc", TEXT_SIZE_16);

    
    need_reinit_tcp = 1;
    need_reinit_mqtt_local = 1;
    need_reinit_mqtt_cloud = 1;
    
    // 释放内存
    osal_vfree(wifi_SSID);
    osal_vfree(wifi_PASSWORD);
    wifi_SSID = NULL;
    wifi_PASSWORD = NULL;
    
    // 初始化第二个BLE服务器
    ble_server_init(config);
    return 1;
}