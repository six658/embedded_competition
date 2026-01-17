#include "app_init.h"
#include "watchdog.h"
#include "tcxo.h"
#include "systick.h"
#include "los_memory.h"
#include "securec.h"
#include "errcode.h"
#include "osal_addr.h"
#include "soc_osal.h"
#include "common_def.h"
#include "pm_clock.h"

#include "sle_common.h"
#include "sle_errcode.h"
#include "sle_ssap_server.h"
#include "sle_connection_manager.h"
#include "sle_device_discovery.h"
#include "sle_transmition_manager.h"
#include "nv.h"

#include "sle_server_my_adv.h"
#include "sle_server_my.h"

#define OCTET_BIT_LEN           8
#define UUID_LEN_2              2
#define UUID_INDEX              14
#define BT_INDEX_4              4
#define BT_INDEX_5              5
#define BT_INDEX_0              0
#define SEND_BUFF_LENGTH        0x200
#define SLE_SERVER_BUFF_MAX_SIZE 600

/*低时延模式几个宏，暂时不会用*/
// uint8_t g_buff[SLE_SERVER_BUFF_MAX_SIZE] = {0};
// uint16_t g_send_buff_len = 0;
// uint8_t g_buff_data_valid = 0;

#define DEFAULT_SLE_SPEED_DATA_LEN 1500
#define DEFAULT_SLE_SPEED_MTU_SIZE 1500
#define SPEED_DEFAULT_TIMEOUT_MULTIPLIER 0x1f4
#define SPEED_DEFAULT_SCAN_INTERVAL 400
#define SPEED_DEFAULT_SCAN_WINDOW 20
#define SPEED_DEFAULT_CONN_INTERVAL 100
#define SLE_UART_SEND_DATA_FLOW_DELAY_MS 1000

#define SLE_SERVER_TASK_STACK_SIZE   0x2200
#define SLE_SERVER_TASK_PRIORITY     26

uint16_t server_send_time = 0;

/* 广播ID */
#define SLE_ADV_HANDLE_DEFAULT  1
/* sle server app uuid for myself */
static char g_sle_uuid_app_uuid[UUID_LEN_2] = { 0x12, 0x53 };
/* server notify property uuid for test */
static char g_sle_property_value[OCTET_BIT_LEN] = { 0x0, 0x0, 0x0, 0x0, 0x0, 0x0 };
/* sle connect acb handle */
static uint16_t g_conn_id = 0;
/* sle server handle */
static uint8_t g_server_id = 0;
/* sle service handle */
static uint16_t g_service_handle = 0;
/* sle ntf property handle */
static uint16_t g_property_handle = 0;
/* sle pair acb handle */
uint16_t g_sle_pair_hdl;

sle_link_state_info_t g_qos_link_info = {0};

#define UUID_16BIT_LEN 2
#define UUID_128BIT_LEN 16
#define sample_at_log_print(fmt, args...) osal_printk(fmt, ##args)
#define SLE_UART_SERVER_LOG "[sle server mjr]"//后面代码改完再一起把宏改成MY

static uint8_t g_sle_my_base[] = { 0x37, 0xBE, 0xA8, 0x80, 0xFC, 0x70, 0x11, 0xEA, \
    0xB7, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };//uuid基础值

uint16_t get_connect_id(void)
{
    return g_conn_id;
}
/*小端字节序写uuid*/
static void encode2byte_little(uint8_t *_ptr, uint16_t data)
{
    *(uint8_t *)((_ptr) + 1) = (uint8_t)((data) >> 0x8);
    *(uint8_t *)(_ptr) = (uint8_t)(data);
}
/*设置uuid基础值*/
static void sle_uuid_set_base(sle_uuid_t *out)
{
    errcode_t ret;
    ret = memcpy_s(out->uuid, SLE_UUID_LEN, g_sle_my_base, SLE_UUID_LEN);
    if (ret != EOK) {
        sample_at_log_print("%s sle_uuid_set_base memcpy fail\n", SLE_UART_SERVER_LOG);
        out->len = 0;
        return ;
    }
    out->len = UUID_LEN_2;
}
/*通过设置基础uuid第14位创建新的uuid*/
static void sle_uuid_setu2(uint16_t u2, sle_uuid_t *out)
{
    sle_uuid_set_base(out);
    out->len = UUID_LEN_2;
    encode2byte_little(&out->uuid[UUID_INDEX], u2);
}
/*uuid打印方法，来源：21的uart例程*/
static void sle_uart_uuid_print(sle_uuid_t *uuid)
{
    if (uuid == NULL) {
        sample_at_log_print("%s uuid_print,uuid is null\r\n", SLE_UART_SERVER_LOG);
        return;
    }
    if (uuid->len == UUID_16BIT_LEN) {
        sample_at_log_print("%s uuid: %02x %02x.\n", SLE_UART_SERVER_LOG,
            uuid->uuid[14], uuid->uuid[15]); /* 14 15: uuid index */
    } else if (uuid->len == UUID_128BIT_LEN) {
        sample_at_log_print("%s uuid: \n", SLE_UART_SERVER_LOG); /* 14 15: uuid index */
        sample_at_log_print("%s 0x%02x 0x%02x 0x%02x \n", SLE_UART_SERVER_LOG, uuid->uuid[0], uuid->uuid[1],
            uuid->uuid[2], uuid->uuid[3]);
        sample_at_log_print("%s 0x%02x 0x%02x 0x%02x \n", SLE_UART_SERVER_LOG, uuid->uuid[4], uuid->uuid[5],
            uuid->uuid[6], uuid->uuid[7]);
        sample_at_log_print("%s 0x%02x 0x%02x 0x%02x \n", SLE_UART_SERVER_LOG, uuid->uuid[8], uuid->uuid[9],
            uuid->uuid[10], uuid->uuid[11]);
        sample_at_log_print("%s 0x%02x 0x%02x 0x%02x \n", SLE_UART_SERVER_LOG, uuid->uuid[12], uuid->uuid[13],
            uuid->uuid[14], uuid->uuid[15]);
    }
}

/*SSAPS回调函数接口部分*/

static void ssaps_mtu_changed_cbk(uint8_t server_id, uint16_t conn_id,  ssap_exchange_info_t *mtu_size,
    errcode_t status)
{
    sample_at_log_print("%s ssaps ssaps_mtu_changed_cbk callback server_id:%x, conn_id:%x, mtu_size:%x, status:%x\r\n",
        SLE_UART_SERVER_LOG, server_id, conn_id, mtu_size->mtu_size, status);
}

static void ssaps_start_service_cbk(uint8_t server_id, uint16_t handle, errcode_t status)
{
    sample_at_log_print("%s start service cbk callback server_id:%d, handle:%x, status:%x\r\n", SLE_UART_SERVER_LOG,
        server_id, handle, status);
}

static void ssaps_add_service_cbk(uint8_t server_id, sle_uuid_t *uuid, uint16_t handle, errcode_t status)
{
    sample_at_log_print("%s add service cbk callback server_id:%x, handle:%x, status:%x\r\n", SLE_UART_SERVER_LOG,
        server_id, handle, status);
    sle_uart_uuid_print(uuid);
}
/*上面的这个handle会成为下面这个（对应的服务的）属性（特征）的service_handle*/
/*而下面的handle参数作为属性（特征）的自身handle*/
static void ssaps_add_property_cbk(uint8_t server_id, sle_uuid_t *uuid, uint16_t service_handle,
    uint16_t handle, errcode_t status)
{
    sample_at_log_print("%s add property cbk callback server_id:%x, service_handle:%x,handle:%x, status:%x\r\n",
        SLE_UART_SERVER_LOG, server_id, service_handle, handle, status);
    sle_uart_uuid_print(uuid);
}
/*为特征添加描述符*/
static void ssaps_add_descriptor_cbk(uint8_t server_id, sle_uuid_t *uuid, uint16_t service_handle,
    uint16_t property_handle, errcode_t status)
{
    sample_at_log_print("%s add descriptor cbk callback server_id:%x, service_handle:%x, property_handle:%x, \
        status:%x\r\n", SLE_UART_SERVER_LOG, server_id, service_handle, property_handle, status);
    sle_uart_uuid_print(uuid);
}
/*因为删除的是所有服务，所以只需要server_id*/
static void ssaps_delete_all_service_cbk(uint8_t server_id, errcode_t status)
{
    sample_at_log_print("%s delete all service callback server_id:%x, status:%x\r\n", SLE_UART_SERVER_LOG,
        server_id, status);
}
/*注册ssaps的回调函数*/
static errcode_t sle_ssaps_register_cbks(ssaps_read_request_callback ssaps_read_callback, ssaps_write_request_callback
    ssaps_write_callback)
{
    errcode_t ret;
    ssaps_callbacks_t ssaps_cbk = {0};
    ssaps_cbk.add_service_cb = ssaps_add_service_cbk;
    ssaps_cbk.add_property_cb = ssaps_add_property_cbk;
    ssaps_cbk.add_descriptor_cb = ssaps_add_descriptor_cbk;
    ssaps_cbk.start_service_cb = ssaps_start_service_cbk;
    ssaps_cbk.delete_all_service_cb = ssaps_delete_all_service_cbk;
    ssaps_cbk.mtu_changed_cb = ssaps_mtu_changed_cbk;
    ssaps_cbk.read_request_cb = ssaps_read_callback;
    ssaps_cbk.write_request_cb = ssaps_write_callback;
    ret = ssaps_register_callbacks(&ssaps_cbk);
    if (ret != ERRCODE_SLE_SUCCESS) {
        sample_at_log_print("%s sle_ssaps_register_cbks,ssaps_register_callbacks fail :%x\r\n", SLE_UART_SERVER_LOG,
            ret);
        return ret;
    }
    return ERRCODE_SLE_SUCCESS;
}

/*上面是回调函数，下面是添加操作，通过uuid来添加*/

/*通过uuid添加服务，并赋予一个handle值*/
static errcode_t sle_uuid_server_service_add(void)
{
    errcode_t ret;
    sle_uuid_t service_uuid = {0};
    sle_uuid_setu2(SLE_UUID_SERVER_SERVICE, &service_uuid);
    ret = ssaps_add_service_sync(g_server_id, &service_uuid, 1, &g_service_handle);
    if (ret != ERRCODE_SLE_SUCCESS) {
        sample_at_log_print("%s sle uuid add service fail, ret:%x\r\n", SLE_UART_SERVER_LOG, ret);
        return ERRCODE_SLE_FAIL;
    }
    return ERRCODE_SLE_SUCCESS;
}

static errcode_t sle_uuid_server_property_add(void)
{
    errcode_t ret;
    ssaps_property_info_t property = {0};
    ssaps_desc_info_t descriptor = {0};
    uint8_t ntf_value[] = { 0x01, 0x00 };//在这里体现了这个特征使能的是notication
    
    //特征值添加&初始化
    property.permissions = SLE_UUID_TEST_PROPERTIES;
    property.operate_indication = SLE_UUID_TEST_OPERATION_INDICATION;
    sle_uuid_setu2(SLE_UUID_SERVER_NTF_REPORT, &property.uuid);//把前面在宏里定义的特征uuid传进去
    property.value = (uint8_t *)osal_vmalloc(sizeof(g_sle_property_value));//send函数的数据来源是里面的临时缓冲区，不会用到这里的特征值，这里是给特征值一个初始值
    if (property.value == NULL) {
        return ERRCODE_SLE_FAIL;
    }
    if (memcpy_s(property.value, sizeof(g_sle_property_value), g_sle_property_value,
        sizeof(g_sle_property_value)) != EOK) {
        osal_vfree(property.value);
        return ERRCODE_SLE_FAIL;
    }
    ret = ssaps_add_property_sync(g_server_id, g_service_handle, &property,  &g_property_handle);
    if (ret != ERRCODE_SLE_SUCCESS) {
        sample_at_log_print("%s sle uart add property fail, ret:%x\r\n", SLE_UART_SERVER_LOG, ret);
        osal_vfree(property.value);
        return ERRCODE_SLE_FAIL;
    }

    //特征值添加描述符
    descriptor.permissions = SLE_UUID_TEST_DESCRIPTOR;
    descriptor.type = SSAP_DESCRIPTOR_CLIENT_CONFIGURATION;//被设置为 SSAP_DESCRIPTOR_CLIENT_CONFIGURATION，表明这个描述符是 CCCD
    descriptor.operate_indication = SLE_UUID_TEST_OPERATION_INDICATION;
    descriptor.value = (uint8_t *)osal_vmalloc(sizeof(ntf_value));
    descriptor.value_len = sizeof(ntf_value);
    if (descriptor.value == NULL) {
        osal_vfree(property.value);
        return ERRCODE_SLE_FAIL;
    }
    if (memcpy_s(descriptor.value, sizeof(ntf_value), ntf_value, sizeof(ntf_value)) != EOK) {
        osal_vfree(property.value);
        osal_vfree(descriptor.value);
        return ERRCODE_SLE_FAIL;
    }
    ret = ssaps_add_descriptor_sync(g_server_id, g_service_handle, g_property_handle, &descriptor);
    if (ret != ERRCODE_SLE_SUCCESS) {
        sample_at_log_print("%s sle uart add descriptor fail, ret:%x\r\n", SLE_UART_SERVER_LOG, ret);
        osal_vfree(property.value);
        osal_vfree(descriptor.value);
        return ERRCODE_SLE_FAIL;
    }

    osal_vfree(property.value);
    osal_vfree(descriptor.value);
    return ERRCODE_SLE_SUCCESS;
}
/*添加属性函数写完后，写创建一个server实体的函数*/
static errcode_t sle_server_add(void)
{
    errcode_t ret;
    sle_uuid_t app_uuid = {0};

    sample_at_log_print("%s sle my add service in\r\n", SLE_UART_SERVER_LOG);
    app_uuid.len = sizeof(g_sle_uuid_app_uuid);
    if (memcpy_s(app_uuid.uuid, app_uuid.len, g_sle_uuid_app_uuid, sizeof(g_sle_uuid_app_uuid)) != EOK) {
        return ERRCODE_SLE_FAIL;
    }
    ssaps_register_server(&app_uuid, &g_server_id);//创建一个server实体

    if (sle_uuid_server_service_add() != ERRCODE_SLE_SUCCESS) {
        ssaps_unregister_server(g_server_id);
        return ERRCODE_SLE_FAIL;
    }
    if (sle_uuid_server_property_add() != ERRCODE_SLE_SUCCESS) {
        ssaps_unregister_server(g_server_id);
        return ERRCODE_SLE_FAIL;
    }
    sample_at_log_print("%s sle my add service, server_id:0x%x, service_handle:0x%x, property_handle:0x%x\r\n",
        SLE_UART_SERVER_LOG, g_server_id, g_service_handle, g_property_handle);
    ret = ssaps_start_service(g_server_id, g_service_handle);
    if (ret != ERRCODE_SLE_SUCCESS) {
        sample_at_log_print("%s sle my add service fail, ret:%x\r\n", SLE_UART_SERVER_LOG, ret);
        return ERRCODE_SLE_FAIL;
    }
    sample_at_log_print("%s sle my add service out\r\n", SLE_UART_SERVER_LOG);//有一直执行到这，服务添加是成功了的
    return ERRCODE_SLE_SUCCESS;
}
//差点忘记补上这个T_T
errcode_t sle_my_enable_server_cbk(void)
{
    errcode_t ret;
    ret = sle_server_add();
    if (ret != ERRCODE_SLE_SUCCESS) {
        sample_at_log_print("%s sle_server_init,sle_uart_server_add fail :%x\r\n", SLE_UART_SERVER_LOG, ret);
        return ret;
    }
    return ERRCODE_SLE_SUCCESS;
}

//两种发送方法

/* device通过uuid向host发送数据：report ，好处是通用性高，但对系统要查找，开销大*/
//通用性高：只要知道 UUID，就能在不同设备间准确识别对应的服务或特征
errcode_t sle_server_send_report_by_uuid(const uint8_t *data, uint8_t len)
{
    errcode_t ret;
    ssaps_ntf_ind_by_uuid_t param = {0};
    param.type = SSAP_PROPERTY_TYPE_VALUE;
    param.start_handle = g_service_handle;
    param.end_handle = g_property_handle;
    param.value_len = len;
    param.value = (uint8_t *)osal_vmalloc(len);
    if (param.value == NULL) {
        sample_at_log_print("%s send report new fail\r\n", SLE_UART_SERVER_LOG);
        return ERRCODE_SLE_FAIL;
    }
    if (memcpy_s(param.value, param.value_len, data, len) != EOK) {
        sample_at_log_print("%s send input report memcpy fail\r\n", SLE_UART_SERVER_LOG);
        osal_vfree(param.value);
        return ERRCODE_SLE_FAIL;
    }
    sle_uuid_setu2(SLE_UUID_SERVER_NTF_REPORT, &param.uuid);//把特征值的uuid传进去
    ret = ssaps_notify_indicate_by_uuid(g_server_id, g_conn_id, &param);
    if (ret != ERRCODE_SLE_SUCCESS) {
        sample_at_log_print("%s sle_uart_server_send_report_by_uuid,ssaps_notify_indicate_by_uuid fail :%x\r\n",
            SLE_UART_SERVER_LOG, ret);
        osal_vfree(param.value);
        return ret;
    }
    osal_vfree(param.value);
    return ERRCODE_SLE_SUCCESS;
}
/* device通过handle向host发送数据：report ，句柄只用于本地设备上的唯一标识服务、特征和描述符，只在设备连接期间有效*/
//由于句柄是直接指向目标特征的，不需要额外的查找过程，因此性能相对较高。
errcode_t sle_server_send_report_by_handle(const uint8_t *data, uint16_t len)
{
    ssaps_ntf_ind_t param = {0};
    uint8_t receive_buf[SEND_BUFF_LENGTH] = { 0 }; /* max receive length. */
    param.handle = g_property_handle;//bro的代码现在只有这一个服务：发送
    param.type = SSAP_PROPERTY_TYPE_VALUE;
    param.value = receive_buf;
    param.value_len = len;
    if (memcpy_s(param.value, param.value_len, data, len) != EOK) {
        return ERRCODE_SLE_FAIL;
    }
    osal_printk("set param.value test:%02x\r\n",param.value[500]);//检查有没有成功传进去

/*控流部分代码*/
    if (g_qos_link_info.link_state == SLE_QOS_FLOWCTRL) {
        osal_printk("sle server link state is flowctrl,delay 1000ms\r\n");//改成20看下,10ms底层又爆了，改成1s看看会不会从流控改为空闲
        osal_msleep(SLE_UART_SEND_DATA_FLOW_DELAY_MS);
    } else if (g_qos_link_info.link_state == SLE_QOS_BUSY) {
        osal_printk("sle server link state is busy\r\n");//这个会导致丢包吗,好像会的，并不是这个机制的问题，它只是提醒由于底层缓冲区不足这包不得不丢
        return ERRCODE_SLE_BUSY;
    }
    // if (++g_ssaps_send_pkts % SLE_UART_SSAPS_PRINTF_LOG_INTERVAL == 0) {
    //     osal_printk("sle_uart_server_write send pkts %u.\r\n", g_ssaps_send_pkts);
    // }

    //osal_printk("sle_uart_server_write send data len: %u.\r\n", param.value_len);
    return ssaps_notify_indicate(g_server_id, g_conn_id, &param);
}


//connection manager的部分

static void sle_connect_state_changed_cbk(uint16_t conn_id, const sle_addr_t *addr,
    sle_acb_state_t conn_state, sle_pair_state_t pair_state, sle_disc_reason_t disc_reason)
{
    //uint8_t sle_connect_state[] = "sle_dis_connect";
    sample_at_log_print("%s connect state changed callback conn_id:0x%02x, conn_state:0x%x, pair_state:0x%x, \
        disc_reason:0x%x\r\n", SLE_UART_SERVER_LOG,conn_id, conn_state, pair_state, disc_reason);
    sample_at_log_print("%s connect state changed callback addr:%02x:**:**:**:%02x:%02x\r\n", SLE_UART_SERVER_LOG,
        addr->addr[BT_INDEX_0], addr->addr[BT_INDEX_4],addr->addr[BT_INDEX_5]);//还少了一个参数的原来
    if (conn_state == SLE_ACB_STATE_CONNECTED) {
        g_conn_id = conn_id;
        g_qos_link_info.link_state = SLE_QOS_IDLE;
    }
    if (conn_state == SLE_ACB_STATE_DISCONNECTED) {
        g_conn_id = 0;
        g_sle_pair_hdl = 0;
        osal_printk("sle_dis_connect...\r\n");
        //考虑发起重连
    }
}
/*有点担心这个不触发，报：可以正常触发，没问题*/
static void sle_phy_update_complete_cbk(uint16_t conn_id, errcode_t status, const sle_set_phy_t *param)
{
    if (sle_set_mcs(conn_id, 11) != 0) { // mcs10
        osal_printk("%s sle_set_mcs fail\r\n", SLE_UART_SERVER_LOG);
        return;
    }
    else{
        osal_printk("%s sle_set_mcs success\r\n", SLE_UART_SERVER_LOG);
    }
    osal_printk("sle_phy_update_complete_cbk, conn_id:0x%x status:0x%x, format:0x%x, phy:0x%x, pilot:0x%x\r\n",
        conn_id, status, param->tx_format, param->tx_phy, param->tx_pilot_density);
}

static void sle_pair_complete_cbk(uint16_t conn_id, const sle_addr_t *addr, errcode_t status)
{
    sample_at_log_print("%s pair complete conn_id:%02x, status:%x\r\n", SLE_UART_SERVER_LOG,
        conn_id, status);
    sample_at_log_print("%s pair complete addr:%02x:**:**:**:%02x:%02x\r\n", SLE_UART_SERVER_LOG,
        addr->addr[BT_INDEX_0], addr->addr[BT_INDEX_4],addr->addr[BT_INDEX_5]);
    g_sle_pair_hdl = conn_id + 1;
    ssap_exchange_info_t parameter = { 0 };
    parameter.mtu_size = 600;
    parameter.version = 1;
    errcode_t ret;
    ret = ssaps_set_info(g_server_id, &parameter);
    osal_printk("ssaps_set_MTU ret:0x%x\r\n",ret);//这边这俩确实都没问题，是client那边MTU没设置成功
    ret = sle_set_data_len(g_conn_id, 550);
    osal_printk("sle_set_data_len ret:0x%x\r\n",ret);
}


static errcode_t sle_conn_register_cbks(void)
{
    errcode_t ret;
    sle_connection_callbacks_t conn_cbks = {0};
    conn_cbks.connect_state_changed_cb = sle_connect_state_changed_cbk;
    conn_cbks.pair_complete_cb = sle_pair_complete_cbk;
    conn_cbks.set_phy_cb = sle_phy_update_complete_cbk;
    ret = sle_connection_register_callbacks(&conn_cbks);
    if (ret != ERRCODE_SLE_SUCCESS) {
        sample_at_log_print("%s sle_conn_register_cbks, sle_connection_register_callbacks fail :%x\r\n",
            SLE_UART_SERVER_LOG, ret);
        return ret;
    }
    return ERRCODE_SLE_SUCCESS;
}

/*流控机制回调注册*/
static void sle_tm_send_data_busy_cbk(uint16_t conn_id, sle_link_qos_state_t link_state)
{
    sample_at_log_print("%s send data complete conn_id:%u, link_state:%u\r\n", SLE_UART_SERVER_LOG,
        conn_id, link_state);
    g_qos_link_info.conn_id = conn_id;
    g_qos_link_info.link_state = link_state;
}

static errcode_t sle_tm_register_cbks(void)
{
    sle_transmission_callbacks_t tm_cbks = {0};
    tm_cbks.send_data_cb = sle_tm_send_data_busy_cbk;//这个cb可能太垃圾了，也有可能这里逻辑有问题，只会变忙，不会更新成IDLE的，也不会从繁忙变成流控的
    errcode_t ret = sle_transmission_register_callbacks(&tm_cbks);
    if (ret != ERRCODE_SLE_SUCCESS) {
        sample_at_log_print("%s sle_tm_register_cbks, sle_transmission_register_callbacks fail :%x\r\n",
            SLE_UART_SERVER_LOG, ret);
        return ret;
    }
    return ERRCODE_SLE_SUCCESS;
}


uint16_t sle_my_client_is_connected(void)
{
    return g_sle_pair_hdl;
}

//sle_server初始化！
errcode_t sle_my_server_init(ssaps_read_request_callback ssaps_read_callback, ssaps_write_request_callback
    ssaps_write_callback)
{
    errcode_t ret;
    /*启动低时延发送*/
    // ret = sle_low_latency_tx_enable();
    // if (ret != ERRCODE_SLE_SUCCESS) {
    //     sample_at_log_print("%s sle_uart_server_init,sle_low_latency_tx_enable fail :%x\r\n", SLE_UART_SERVER_LOG, ret);
    //     return ret;
    // }
        ret = sle_tm_register_cbks();
    if (ret != ERRCODE_SLE_SUCCESS) {
        sample_at_log_print("%s sle_uart_server_init,sle_tm_register_cbks fail :%x\r\n", SLE_UART_SERVER_LOG, ret);
        return ret;
    }
    ret = sle_conn_register_cbks();
    if (ret != ERRCODE_SLE_SUCCESS) {
        sample_at_log_print("%s sle_my_server_init,sle_conn_register_cbks fail :%x\r\n", SLE_UART_SERVER_LOG, ret);
        return ret;
    }
    ret = sle_ssaps_register_cbks(ssaps_read_callback, ssaps_write_callback);
    if (ret != ERRCODE_SLE_SUCCESS) {
        sample_at_log_print("%s sle_my_server_init,sle_ssaps_register_cbks fail :%x\r\n", SLE_UART_SERVER_LOG, ret);
        return ret;
    }
    ret = sle_my_announce_register_cbks();//在adv那边
    if (ret != ERRCODE_SLE_SUCCESS) {
        sample_at_log_print("%s sle_uart_server_init,sle_my_announce_register_cbks fail :%x\r\n",
        SLE_UART_SERVER_LOG, ret);
        return ret;
    }
    sample_at_log_print("%s init ok\r\n", SLE_UART_SERVER_LOG);
    return ERRCODE_SLE_SUCCESS;

}

//sle_init所需俩函数参数，暂时client那边没有读写的需求。。
static void ssaps_server_read_request_cbk(uint8_t server_id, uint16_t conn_id, ssaps_req_read_cb_t *read_cb_para,
    errcode_t status)
{//这里可能要丢点东西进来
    osal_printk("%s ssaps read request cbk callback server_id:%x, conn_id:%x, handle:%x, status:%x\r\n",
        SLE_UART_SERVER_LOG, server_id, conn_id, read_cb_para->handle, status);
}
static void ssaps_server_write_request_cbk(uint8_t server_id, uint16_t conn_id, ssaps_req_write_cb_t *write_cb_para,
    errcode_t status)
{
    osal_printk("%s ssaps write request callback cbk server_id:%x, conn_id:%x, handle:%x, status:%x\r\n",
        SLE_UART_SERVER_LOG, server_id, conn_id, write_cb_para->handle, status);
    // if ((write_cb_para->length > 0) && write_cb_para->value) {
    //     uapi_uart_write(CONFIG_SLE_UART_BUS, (uint8_t *)write_cb_para->value, write_cb_para->length, 0);
    // }把操作的句柄和内容打印出来
}

// void sle_connect_param_init(void)                目前感觉不用了
// {
//     sle_default_connect_param_t param = {0};
//     param.enable_filter_policy = 0;
//     param.gt_negotiate = 0;
//     param.initiate_phys = 2;
//     param.max_interval = SPEED_DEFAULT_CONN_INTERVAL;
//     param.min_interval = SPEED_DEFAULT_CONN_INTERVAL;
//     param.scan_interval = SPEED_DEFAULT_SCAN_INTERVAL;
//     param.scan_window = SPEED_DEFAULT_SCAN_WINDOW;
//     param.timeout = SPEED_DEFAULT_TIMEOUT_MULTIPLIER;
//     sle_default_connection_param_set(&param);
// }

// /*设置本地MAC*/                   广播里设置了，应该不需要再设置了
// void sle_set_local_addr_init(void)
// {
//     sle_addr_t addr = {0};
//     uint8_t mac[SLE_ADDR_LEN] = {0x01, 0x04, 0x09, 0x08, 0x04, 0x00 };
//     addr.type = 0;
//     memcpy_s(addr.addr, SLE_ADDR_LEN, mac, SLE_ADDR_LEN);
//     errcode_t ret;
//     ret = sle_set_local_addr(&addr);
// }

//创建线程和任务了
static void*my_sle_server_task(const char *arg)
{
    unused(arg);
    //sle server初始化
    
    sle_my_server_init(ssaps_server_read_request_cbk, ssaps_server_write_request_cbk);
    //sle_set_local_addr_init();
    //start announce

    sle_my_server_adv_announce_init();
    //uart例程那边还有个重连机制的

    uint8_t test_send[512];
    for(int i = 0;i<512;++i){
        test_send[i] = i%256;
    }
    errcode_t ret;
    osal_msleep(6000);
    while(1)
    {
       if(!sle_my_client_is_connected()){
          osal_printk("client not connected...\r\n");
          server_send_time = 0;
          osal_msleep(2000);
          continue;
       }
       
       ret = sle_server_send_report_by_handle(test_send,512);
       if(ret == ERRCODE_SUCC){
        osal_printk("server send time:%d\r\n",++server_send_time);
       }
       else{
        osal_printk("send fail errcode:%08x\r\n",ret);
       }
       osal_msleep(5);//系统休眠一下，另外另一边的连接间隔是12.5ms，也就是1s发80次,这里算是再验证一下21这边的底层
       

    }
    return NULL;
}

static void sle_server_entry(void)
{
    osal_task *task_handle = NULL;
    if (uapi_clock_control(CLOCK_CONTROL_FREQ_LEVEL_CONFIG, CLOCK_FREQ_LEVEL_HIGH) == ERRCODE_SUCC) {//设置时钟频率64M
        osal_printk("Clock config succ.\r\n");
    } else {
        osal_printk("Clock config fail.\r\n");
    }
    osal_kthread_lock();
    sle_server_dev_register_cbks();
    task_handle = osal_kthread_create((osal_kthread_handler)my_sle_server_task, 0, "MySLEServerTask",
                                      SLE_SERVER_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, SLE_SERVER_TASK_PRIORITY);
    }
    osal_kthread_unlock();                                  
}

app_run(sle_server_entry);