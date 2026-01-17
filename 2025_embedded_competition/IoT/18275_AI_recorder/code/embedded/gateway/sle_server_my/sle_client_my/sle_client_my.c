
#include "common_def.h"
#include "soc_osal.h"
#include "securec.h"
#include "product.h"
#include "bts_le_gap.h"
#include "bts_device_manager.h"
#include "sle_device_manager.h"
#include "sle_device_discovery.h"
#include "sle_connection_manager.h"
#include "sle_client_my.h"
#include "pm_clock.h"

#include "sle_low_latency.h"//没能用上呢

#include "app_init.h"
#include "systick.h"
#include "tcxo.h"
#include "los_memory.h"

#include "uart.h"

#define UART_BAUDRATE                      115200
static uint8_t g_app_uart_rx_buff[512] = { 0 };
static uart_buffer_config_t g_app_uart_buffer_config = {
    .rx_buffer = g_app_uart_rx_buff,
    .rx_buffer_size = 512
};


#define SLE_MTU_SIZE_DEFAULT            600
#define SLE_SEEK_INTERVAL_DEFAULT       100
#define SLE_SEEK_WINDOW_DEFAULT         100
#define UUID_16BIT_LEN                  2
#define UUID_128BIT_LEN                 16
#define SLE_UART_QPSK_MCS               11
//#define SLE_UART_TASK_DELAY_MS          1000
#define SLE_UART_WAIT_SLE_CORE_READY_MS 5000
#define SLE_UART_RECV_CNT               1000
#define SLE_UART_LOW_LATENCY_2K         2000
#define BT_INDEX_4                      4
#define BT_INDEX_0                      0
#define BT_INDEX_5                      5

#define SLE_CLIENT_TASK_STACK_SIZE      0x2000
#define SLE_CLIENT_TASK_PRIORITY        26

#ifndef SLE_UART_SERVER_NAME
#define SLE_UART_SERVER_NAME            "sle_server_mjr"//1,这些宏的名字到时候写完再来改吧
#endif
#define SLE_UART_CLIENT_LOG             "[sle client mjr]"

static ssapc_find_service_result_t g_sle_find_service_result = { 0 };
static sle_dev_manager_callbacks_t g_sle_dev_mgr_cbk = { 0 };
static sle_announce_seek_callbacks_t g_sle_seek_cbk = { 0 };
static sle_connection_callbacks_t g_sle_connect_cbk = { 0 };
static ssapc_callbacks_t g_sle_ssapc_cbk = { 0 };
static sle_addr_t g_sle_remote_addr = { 0 };

ssapc_write_param_t g_sle_send_param = { 0 };
uint16_t g_sle_conn_id = 0;
uint16_t noti_cb_time = 0;
uint8_t rece_data[600] = {0};

uint16_t get_g_sle_conn_id(void)
{
    return g_sle_conn_id;
}

ssapc_write_param_t *get_g_sle_send_param(void)
{
    return &g_sle_send_param;
}

void sle_start_scan(void)
{
    sle_seek_param_t param = { 0 };
    param.own_addr_type = 0;
    param.filter_duplicates = 0;
    param.seek_filter_policy = 0;
    param.seek_phys = 1;
    param.seek_type[0] = 1;
    param.seek_interval[0] = SLE_SEEK_INTERVAL_DEFAULT;
    param.seek_window[0] = SLE_SEEK_WINDOW_DEFAULT;
    sle_set_seek_param(&param);
    sle_start_seek();
}

static void sle_client_sample_sle_power_on_cbk(uint8_t status)
{
    osal_printk("sle power on: %d.\r\n", status);
    enable_sle();
}
//server那边的客户端配置描述符是0x0001，所以这边只会触发notification
void sle_notification_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,
    errcode_t status)
{
    unused(client_id);
    unused(conn_id);
    unused(status);
    osal_printk("noti_cb_time:%02d\r\n",++noti_cb_time);
    osal_printk("noti recv data_len:%d\r\n",data->data_len);
    //memcpy(rece_data,data->data,data->data_len);
    //用信号量还是直接在这用串口发
    //L610_PUB(data->data);
}
void sle_indication_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,
    errcode_t status)
{
    unused(client_id);
    unused(conn_id);
    unused(status);
    osal_printk(" ind_cb recived data : %s\r\n", data->data);//应该不会触发，就不细改了
    
}


static void sle_client_sample_sle_enable_cbk(uint8_t status)
{
    osal_printk("sle enable: %d.\r\n", status);
    sle_client_init(sle_notification_cb, sle_indication_cb);//这好几个都等到ssap层再来补充
    sle_start_scan();
}

static void sle_client_sample_seek_enable_cbk(errcode_t status)
{
    if (status != 0) {
        osal_printk("%s sle_client_sample_seek_enable_cbk,status error\r\n", SLE_UART_CLIENT_LOG);
    }
}

static void sle_client_sample_seek_result_info_cbk(sle_seek_result_info_t *seek_result_data)
{
    osal_printk("%s sle uart scan data :%s\r\n", SLE_UART_CLIENT_LOG, seek_result_data->data);//打印scan到的设备名称，有一点错误是data类型是uint8_t类型的
    if (seek_result_data == NULL) {                                   //这个类型转换是我自己加的，不知道有没有问题的,报：有的兄弟有的，类型转化出错了，已经删掉了
        osal_printk("status error\r\n");
    } else if (strstr((const char *)seek_result_data->data, SLE_UART_SERVER_NAME) != NULL) {//不是通过MAC而是server_name来找吗
        memcpy_s(&g_sle_remote_addr, sizeof(sle_addr_t), &seek_result_data->addr, sizeof(sle_addr_t));//虽然我觉得用MAC会更靠谱一些。。。到时候连不上就是这的问题
        sle_stop_seek();
    }
}

static void sle_client_sample_seek_disable_cbk(errcode_t status)
{
    if (status != 0) {
        osal_printk("%s sle_uart_client_sample_seek_disable_cbk,status error = %x\r\n", SLE_UART_CLIENT_LOG, status);
    } else {
        sle_connect_remote_device(&g_sle_remote_addr);//seek出结果后，用保存下来的对端地址去发起连接
    }
}
// void sle_client_sample_seek_result_info_cbk(sle_seek_result_info_t *seek_result_data)
// {
//     if (seek_result_data != NULL) {
//         uint8_t mac[SLE_ADDR_LEN] = {0x01, 0x04, 0x09, 0x08, 0x04, 0x00};//目标设备的MAC
//         if (memcmp(seek_result_data->addr.addr, mac, SLE_ADDR_LEN) == 0) {
//             (void)memcpy_s(&g_sle_remote_addr, sizeof(sle_addr_t), &seek_result_data->addr, sizeof(sle_addr_t));//记MAC到&g_remote_addr
//             sle_stop_seek();
//         }
//     }
// }

void sle_client_dev_cbk_register(void)
{
    g_sle_dev_mgr_cbk.sle_power_on_cb = sle_client_sample_sle_power_on_cbk;
    g_sle_dev_mgr_cbk.sle_enable_cb = sle_client_sample_sle_enable_cbk;
    sle_dev_manager_register_callbacks(&g_sle_dev_mgr_cbk);
#if (CORE_NUMS < 2)
    enable_sle();
#endif
}

static void sle_client_sample_seek_cbk_register(void)
{
    g_sle_seek_cbk.seek_enable_cb = sle_client_sample_seek_enable_cbk;
    g_sle_seek_cbk.seek_result_cb = sle_client_sample_seek_result_info_cbk;
    g_sle_seek_cbk.seek_disable_cb = sle_client_sample_seek_disable_cbk;
    errcode_t ret;
    ret = sle_announce_seek_register_callbacks(&g_sle_seek_cbk);
    if(ret != ERRCODE_SUCC){       
        osal_printk("sle_announce_seek_register_callbacks fail!\r\n");
        osal_printk("errcode:%08x\r\n",ret);
    }
}

static void sle_client_sample_set_phy_param(void)
{
    sle_set_phy_t param = {0};
    param.tx_format = 3;         // 0 :无线帧类型1(GFSK); 1:无线帧类型2(QPSK)
    param.rx_format = 3;         //
    param.tx_phy = 2;            // 0：1M; 1:2M; 2:4M;
    param.rx_phy = 2;            //
    param.tx_pilot_density = 0x2;  // 导频密度16:1
    param.rx_pilot_density = 0x2;  // 导频密度16:1
    param.g_feedback = 0;
    param.t_feedback = 0;
    if (sle_set_phy_param(get_g_sle_conn_id(), &param) != 0) {
        osal_printk("%s sle_set_phy_param fail\r\n", SLE_UART_CLIENT_LOG);
        return;
    }
    osal_printk("%s sle_set_phy_param success\r\n", SLE_UART_CLIENT_LOG);

    return;
}

static void sle_client_sample_connect_state_changed_cbk(uint16_t conn_id, const sle_addr_t *addr,
                                                             sle_acb_state_t conn_state, sle_pair_state_t pair_state,
                                                             sle_disc_reason_t disc_reason)
{
    unused(pair_state);
    osal_printk("%s conn state changed disc_reason:0x%x\r\n", SLE_UART_CLIENT_LOG, disc_reason);
    g_sle_conn_id = conn_id;
    if (conn_state == SLE_ACB_STATE_CONNECTED) {
        osal_printk("%s SLE_ACB_STATE_CONNECTED\r\n", SLE_UART_CLIENT_LOG);
        sle_pair_remote_device(addr);
    }
    else if (conn_state == SLE_ACB_STATE_NONE) {
        osal_printk("%s SLE_ACB_STATE_NONE\r\n", SLE_UART_CLIENT_LOG);
    } else if (conn_state == SLE_ACB_STATE_DISCONNECTED) {
        osal_printk("%s SLE_ACB_STATE_DISCONNECTED\r\n", SLE_UART_CLIENT_LOG);
        sle_remove_paired_remote_device(addr);
        sle_start_scan();
    } else {
        osal_printk("conn_state%s status error\r\n", SLE_UART_CLIENT_LOG);
    }
}

static void sle_pair_complete_cbk(uint16_t conn_id, const sle_addr_t *addr, errcode_t status)
{
        errcode_t ret;
        // sle_low_latency_rx_enable();
        // sle_low_latency_set(get_g_sle_conn_id(), true, SLE_UART_LOW_LATENCY_2K);
        sle_client_sample_set_phy_param();//这里在server那边回调里显示是设置成功了的
        //osal_msleep(SLE_UART_TASK_DELAY_MS);
        ret = sle_set_mcs(get_g_sle_conn_id(), SLE_UART_QPSK_MCS);
        osal_printk("sle_set_mcs ret:%08x\r\n",ret);
        //osal_printk("%s sle_low_latency_rx_enable \r\n", SLE_UART_CLIENT_LOG);
        //放到打印前面来执行看看，把if判断去掉
        ssap_exchange_info_t info = {0};
        info.mtu_size = 512;
        info.version = 1;  
        ret = ssapc_exchange_info_req(1, g_sle_conn_id, &info);//配对完成后发起信息交换请求
        osal_printk("MTU set ret:%08x\r\n",ret);

    

        osal_printk("%s pair complete conn_id:%02x, status:%x\r\n", SLE_UART_CLIENT_LOG,
        conn_id, status);
        osal_printk("%s pair complete addr:%02x:**:**:**:%02x:%02x\r\n", SLE_UART_CLIENT_LOG,
        addr->addr[BT_INDEX_0], addr->addr[BT_INDEX_4],addr->addr[BT_INDEX_5]);

}

static void sle_client_sample_connect_cbk_register(void)
{
    g_sle_connect_cbk.connect_state_changed_cb = sle_client_sample_connect_state_changed_cbk;
    g_sle_connect_cbk.pair_complete_cb = sle_pair_complete_cbk;
    errcode_t ret;
    ret = sle_connection_register_callbacks(&g_sle_connect_cbk);
    if(ret != ERRCODE_SUCC){       
        osal_printk("sle_connection_register_callbacks fail!\r\n");
        osal_printk("errcode:%08x\r\n",ret);
    }  
}

static void sle_client_sample_exchange_info_cbk(uint8_t client_id, uint16_t conn_id, ssap_exchange_info_t *param,
                                                     errcode_t status)
{
    osal_printk("%s exchange_info_cbk,pair complete client id:%d status:%d\r\n",
                SLE_UART_CLIENT_LOG, client_id, status);
    osal_printk("%s exchange mtu, mtu size: %d, version: %d.\r\n", SLE_UART_CLIENT_LOG,
                param->mtu_size, param->version);

    // errcode_t ret;            server那边设置这个就好了，client这边不用
    // ret = sle_set_data_len(get_g_sle_conn_id(),550);
    // osal_printk("sle_set_data_len ret:%08x\r\n",ret);
    //属性是服务、特征以及描述符的统称，每个属性都有特定的 UUID 和句柄。
    ssapc_find_structure_param_t find_param = { 0 };
    find_param.type = SSAP_FIND_TYPE_PROPERTY;
    find_param.start_hdl = 1;
    find_param.end_hdl = 0xFFFF;//遍历整个属性表
    ssapc_find_structure(0, conn_id, &find_param);
}

static void sle_client_sample_find_structure_cbk(uint8_t client_id, uint16_t conn_id,
                                                      ssapc_find_service_result_t *service,
                                                      errcode_t status)
{
    osal_printk("%s find structure cbk client: %d conn_id:%d status: %d \r\n", SLE_UART_CLIENT_LOG,
                client_id, conn_id, status);
    osal_printk("%s find structure start_hdl:[0x%02x], end_hdl:[0x%02x], uuid len:%d\r\n", SLE_UART_CLIENT_LOG,
                service->start_hdl, service->end_hdl, service->uuid.len);
    g_sle_find_service_result.start_hdl = service->start_hdl;
    g_sle_find_service_result.end_hdl = service->end_hdl;
    //查找到的服务的起始句柄、结束句柄和 UUID 都被存储在这个全局变量里
    memcpy_s(&g_sle_find_service_result.uuid, sizeof(sle_uuid_t), &service->uuid, sizeof(sle_uuid_t));
}

static void sle_uart_client_sample_find_structure_cmp_cbk(uint8_t client_id, uint16_t conn_id,
                                                          ssapc_find_structure_result_t *structure_result,
                                                          errcode_t status)
{
    unused(conn_id);
    osal_printk("%s sle_client_find_structure_cmp_cbk,client id:%d status:%d type:%d uuid len:%d \r\n",
                SLE_UART_CLIENT_LOG, client_id, status, structure_result->type, structure_result->uuid.len);
}
/*property:属性，用于赋予特征的支持的操作类型：读、写、通知、指示、广播和扩展*/
static void sle_client_sample_find_property_cbk(uint8_t client_id, uint16_t conn_id,
                                                     ssapc_find_property_result_t *property, errcode_t status)
{
    osal_printk("%s sle_client_sample_find_property_cbk, client id: %d, conn id: %d, operate ind: %d, "
                "descriptors count: %d status:%d property->handle %d\r\n", SLE_UART_CLIENT_LOG,
                client_id, conn_id, property->operate_indication,
                property->descriptors_count, status, property->handle);
    //这个写入参数只赋了这两个，数据在uart那个例子里从串口读中断传入
    g_sle_send_param.handle = property->handle;
    g_sle_send_param.type = SSAP_PROPERTY_TYPE_VALUE;
}
static void sle_client_sample_write_cfm_cb(uint8_t client_id, uint16_t conn_id,
                                                ssapc_write_result_t *write_result, errcode_t status)
{
    osal_printk("%s sle_uart_client_sample_write_cfm_cb, conn_id:%d client id:%d status:%d handle:%02x type:%02x\r\n",
                SLE_UART_CLIENT_LOG, conn_id, client_id, status, write_result->handle, write_result->type);
    //没有打印写响应的数据，可能用不到，但还是先注册下吧
}
void sle_sample_read_cfm_cbk(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *read_data,
    errcode_t status)
{
    osal_printk("[ssap client] read cfm cbk client id: %d conn id: %d status: %d\n",
        client_id, conn_id, status);
    osal_printk("[ssap client] read cfm cbk handle: %d, type: %d , len: %d\n",
        read_data->handle, read_data->type, read_data->data_len);
    //向对端某个属性通过句柄发送读请求，然后这里原本有一个打印改属性特征值的函数
    //该函数来自speed例程，21uart例程中没写这个读请求回调
}

void sle_client_sample_ssapc_cbk_register(ssapc_notification_callback notification_cb,
    ssapc_notification_callback indication_cb)
{
    g_sle_ssapc_cbk.exchange_info_cb = sle_client_sample_exchange_info_cbk;
    g_sle_ssapc_cbk.find_structure_cb = sle_client_sample_find_structure_cbk;
    g_sle_ssapc_cbk.ssapc_find_property_cbk = sle_client_sample_find_property_cbk;
    g_sle_ssapc_cbk.find_structure_cmp_cb = sle_uart_client_sample_find_structure_cmp_cbk;
    g_sle_ssapc_cbk.write_cfm_cb = sle_client_sample_write_cfm_cb;
    g_sle_ssapc_cbk.read_cfm_cb = sle_sample_read_cfm_cbk;
    g_sle_ssapc_cbk.notification_cb = notification_cb;
    g_sle_ssapc_cbk.indication_cb = indication_cb;
    errcode_t ret;
    ret = ssapc_register_callbacks(&g_sle_ssapc_cbk);
    if(ret != ERRCODE_SUCC){       
        osal_printk("ssapc_register_callbacks fail!\r\n");
        osal_printk("errcode:%08x\r\n",ret);
    }      
}

void sle_client_init(ssapc_notification_callback notification_cb, ssapc_indication_callback indication_cb)
{
    uint8_t local_addr[SLE_ADDR_LEN] = {0x01, 0x06, 0x05, 0x09, 0x06, 0x06};//我觉得自己这边肯定要设置的，虽然server那边也没看到
    sle_addr_t local_address;                                               //报：server那边在广播参数中设置MAC了
    local_address.type = 0;
    (void)memcpy_s(local_address.addr, SLE_ADDR_LEN, local_addr, SLE_ADDR_LEN);    
    sle_client_sample_seek_cbk_register();
    sle_client_sample_connect_cbk_register();
    sle_client_sample_ssapc_cbk_register(notification_cb, indication_cb);
    errcode_t ret;
    ret = sle_set_local_addr(&local_address);
    if(ret != ERRCODE_SUCC){       
        osal_printk("sle_set_local_addr fail!\r\n");
        osal_printk("errcode:%08x\r\n",ret);
    } 
    
}
//有一个问题是这边没设置地址，server那边也没要找的意思  报：uart例程中找是通过扫描和比对设备名称而不是像speed例程那样用MAC

static void* my_sle_client_task(const char *arg)
{
    unused(arg);
    sle_client_init(sle_notification_cb,sle_indication_cb);

    return NULL;
}


/*串口部分代码*/
static void uart_init(void)
{
    uapi_pin_set_mode(18,25);
    uapi_pin_set_mode(17,24);//rx,设置这组bus_id为1

    uart_attr_t attr = {
        .baud_rate = UART_BAUDRATE,
        .data_bits = UART_DATA_BIT_8,
        .stop_bits = UART_STOP_BIT_1,
        .parity = UART_PARITY_NONE
    };

    uart_pin_config_t pin_config = {
        .tx_pin = 18,
        .rx_pin = 17,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE
    };

    uapi_uart_init(1, &pin_config, &attr, NULL, &g_app_uart_buffer_config);//第一个参数是BUS_ID
}

static void app_uart_write_int_handler(const void *buffer, uint32_t length, const void *params)
{
    unused(params);
    unused(length);
    unused(buffer);
    //uint8_t *buff = (void *)buffer;
    //osal_printk("TX_buff:%s\r\n", buff);//方便看调试信息，后面可以加个全局开关处理这些
}

/*L610初始化步骤函数*/
 void L610_activate(void)
{
    uint8_t  msg1[] = "ATE0\r\n";
    uint8_t  msg8[] = "AT+MIPCALL=1\r\n";
    uapi_uart_write_int(1,msg1,sizeof(msg1),0 ,app_uart_write_int_handler);
    osal_msleep(2000);  
    uapi_uart_write_int(1,msg8,sizeof(msg8),0,app_uart_write_int_handler );
    osal_msleep(2000);
}

void L610_CONNECT_MQTT(void){
    uint8_t  msg11[] = "AT+MQTTOPEN=1,\"120.237.20.252\",50041,1,60\r\n";
    uapi_uart_write_int(UART_BUS_1,msg11,sizeof(msg11),0 ,app_uart_write_int_handler);
    osal_msleep(2000);
}

void L610_SUB(void){
    uint8_t  msg12[] = "AT+MQTTSUB=1,\"device/data\",0\r\n";
    uapi_uart_write_int(UART_BUS_1,msg12,sizeof(msg12),0 ,app_uart_write_int_handler);
    osal_msleep(2000);
}

/*test能不能发出去*/
void L610_PUB_demo(void){
    uint8_t  msg13[] = "AT+MQTTPUB=1,\"device/data\",0,0,\"{\\22PLight\\22:1253}\"\r\n";
    uapi_uart_write_int(UART_BUS_1,msg13,sizeof(msg13),0 ,app_uart_write_int_handler);
    osal_msleep(1000);
}

void L610_PUB(uint8_t *data_from_server) {
   
    char msg13[1080];
    // 格式化 MQTT 发布命令，将 data_from_server 作为有效负载
    snprintf(msg13, sizeof(msg13), "AT+MQTTPUB=1,\"device/data\",0,0,\"%s\"\r\n", (const char *)data_from_server);
    // 调用串口写入函数发送数据
    osal_printk("uart_r:%02d",uapi_uart_write(UART_BUS_1, (const uint8_t *)msg13, 285, 10));//不用中断的原因是怕影响到sle_notification_cbk

}

static void* my_uart_task(const char *arg)
{
    uart_init();
    osal_msleep(50);
    L610_activate();
    L610_CONNECT_MQTT();
    L610_SUB();
    L610_PUB_demo();

}



static void sle_client_entry(void)
{
    osal_task *task_handle = NULL;
    if (uapi_clock_control(CLOCK_CONTROL_FREQ_LEVEL_CONFIG, CLOCK_FREQ_LEVEL_HIGH) == ERRCODE_SUCC) {//设置时钟频率64M
        osal_printk("Clock config succ.\r\n");
    } else {
        osal_printk("Clock config fail.\r\n");
    }
    osal_kthread_lock();
    sle_client_dev_cbk_register();
    task_handle = osal_kthread_create((osal_kthread_handler)my_sle_client_task, 0, "MySLEClientTask",
                                      SLE_CLIENT_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, SLE_CLIENT_TASK_PRIORITY);
    }

    task_handle = osal_kthread_create((osal_kthread_handler)my_uart_task, 0, "MyUARTTask",
                                      SLE_CLIENT_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, SLE_CLIENT_TASK_PRIORITY+1);
    }

    osal_kthread_unlock();                                  
}

app_run(sle_client_entry);