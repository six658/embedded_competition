
#include "securec.h"
#include "errcode.h"
#include "osal_addr.h"
#include "sle_common.h"
#include "sle_errcode.h"
#include "sle_ssap_server.h"
#include "sle_connection_manager.h"
#include "sle_device_discovery.h"
#include "cmsis_os2.h"
#include "debug_print.h"
#include "soc_osal.h"
#include "app_init.h"
#include "common_def.h"

#define OCTET_BIT_LEN 8
#define UUID_LEN_2 2

// 小端模式编码2字节数据
#define encode2byte_little(_ptr, data)                     \
    do                                                     \
    {                                                      \
        *(uint8_t *)((_ptr) + 1) = (uint8_t)((data) >> 8); \
        *(uint8_t *)(_ptr) = (uint8_t)(data);              \
    } while (0)

/* 示例SLE服务器应用的UUID */
static char g_sle_uuid_app_uuid[UUID_LEN_2] = {0x0, 0x0};
/* 服务器属性值 */
static char g_sle_property_value[OCTET_BIT_LEN] = {0x0, 0x0, 0x0, 0x0, 0x0, 0x0};
/* SLE连接ID */
static uint16_t g_conn_id = 0;
/* SLE服务器ID */
static uint8_t g_server_id = 0;
/* SLE服务句柄 */
static uint16_t g_service_handle = 0;
/* SLE通知属性句柄 */
static uint16_t g_property_handle = 0;

// 控制指令定义
#define CMD_FORWARD   "FWD"
#define CMD_BACKWARD  "BACK"
#define CMD_LEFT      "LEFT"
#define CMD_STOP      "STOP"

// 通过句柄发送通知的函数声明
static errcode_t example_sle_server_send_notify_by_handle(const uint8_t *data, uint8_t len);

#define LED_CONTROL_TASK_STACK_SIZE 0x1000
#define LED_CONTROL_TASK_PRIO (osPriority_t)(17)

/**
 * LED控制任务函数
 */
static int example_led_control_task(const char *arg)
{
    unused(arg);
    PRINT("[SLE Server] start led control task\r\n");

    while (1)
    {
        // 发送前进指令
        example_sle_server_send_notify_by_handle((uint8_t*)CMD_FORWARD, strlen(CMD_FORWARD));
        PRINT("服务端发送前进指令\n");
        osal_msleep(3000);
        
        // 发送后退指令
        example_sle_server_send_notify_by_handle((uint8_t*)CMD_BACKWARD, strlen(CMD_BACKWARD));
        PRINT("服务端发送后退指令\n");
        osal_msleep(3000);
        
        // 发送左转指令
        example_sle_server_send_notify_by_handle((uint8_t*)CMD_LEFT, strlen(CMD_LEFT));
        PRINT("服务端发送左转指令\n");
        osal_msleep(3000);
    }
    return 0;
}

/**
 * 创建LED控制任务
 */
static void example_led_control_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)example_led_control_task, 0, "LedControlTask",
                                      LED_CONTROL_TASK_STACK_SIZE);
    if (task_handle != NULL)
    {
        osal_kthread_set_priority(task_handle, LED_CONTROL_TASK_PRIO);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();
}

// SLE UUID基础值
static uint8_t sle_uuid_base[] = {0x37, 0xBE, 0xA8, 0x80, 0xFC, 0x70, 0x11, 0xEA,
                                  0xB7, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

/**
 * 设置SLE UUID基础值
 */
static void example_sle_uuid_set_base(sle_uuid_t *out)
{
    (void)memcpy_s(out->uuid, SLE_UUID_LEN, sle_uuid_base, SLE_UUID_LEN);
    out->len = UUID_LEN_2;
}

/**
 * 设置16位UUID值
 */
static void example_sle_uuid_setu2(uint16_t u2, sle_uuid_t *out)
{
    example_sle_uuid_set_base(out);
    out->len = UUID_LEN_2;
    encode2byte_little(&out->uuid[14], u2);
}

/**
 * SSAP读取请求回调函数
 */
static void example_ssaps_read_request_cbk(uint8_t server_id,
                                           uint16_t conn_id,
                                           ssaps_req_read_cb_t *read_cb_para,
                                           errcode_t status)
{
    PRINT("[SLE Server] ssaps read request cbk server_id:0x%x, conn_id:0x%x, handle:0x%x, type:0x%x, status:0x%x\r\n",
          server_id, conn_id, read_cb_para->handle, read_cb_para->type, status);
}

/**
 * SSAP写入请求回调函数
 */
static void example_ssaps_write_request_cbk(uint8_t server_id,
                                            uint16_t conn_id,
                                            ssaps_req_write_cb_t *write_cb_para,
                                            errcode_t status)
{
    PRINT("[SLE Server] ssaps write request cbk server_id:0x%x, conn_id:0x%x, handle:0x%x, status:0x%x\r\n", server_id,
          conn_id, write_cb_para->handle, status);
}

/**
 * SSAP MTU改变回调函数
 */
static void example_ssaps_mtu_changed_cbk(uint8_t server_id,
                                          uint16_t conn_id,
                                          ssap_exchange_info_t *mtu_size,
                                          errcode_t status)
{
    PRINT("[SLE Server] ssaps mtu changed cbk server_id:0x%x, conn_id:0x%x, mtu_size:0x%x, status:0x%x\r\n", server_id,
          conn_id, mtu_size->mtu_size, status);
}

/**
 * SSAP服务启动回调函数
 */
static void example_ssaps_start_service_cbk(uint8_t server_id, uint16_t handle, errcode_t status)
{
    PRINT("[SLE Server] start service cbk server_id:0x%x, handle:0x%x, status:0x%x\r\n", server_id, handle, status);
}

/**
 * 注册SSAP回调函数
 */
static errcode_t example_sle_ssaps_register_cbks(void)
{
    ssaps_callbacks_t ssaps_cbk = {0};
    ssaps_cbk.start_service_cb = example_ssaps_start_service_cbk;
    ssaps_cbk.mtu_changed_cb = example_ssaps_mtu_changed_cbk;
    ssaps_cbk.read_request_cb = example_ssaps_read_request_cbk;
    ssaps_cbk.write_request_cb = example_ssaps_write_request_cbk;
    return ssaps_register_callbacks(&ssaps_cbk);
}

/**
 * 添加SLE服务器服务
 */
static errcode_t example_sle_server_service_add(void)
{
    errcode_t ret = ERRCODE_FAIL;
    sle_uuid_t service_uuid = {0};
    example_sle_uuid_setu2(SLE_UUID_SERVER_SERVICE, &service_uuid);
    ret = ssaps_add_service_sync(g_server_id, &service_uuid, true, &g_service_handle);
    if (ret != ERRCODE_SUCC)
    {
        PRINT("[SLE Server] sle uuid add service fail, ret:0x%x\r\n", ret);
        return ERRCODE_FAIL;
    }
    return ERRCODE_SUCC;
}

/**
 * 添加SLE服务器属性
 */
static errcode_t example_sle_server_property_add(void)
{
    errcode_t ret = ERRCODE_FAIL;
    ssaps_property_info_t property = {0};
    ssaps_desc_info_t descriptor = {0};
    uint8_t ntf_value[] = {0x01, 0x0};

    property.permissions = SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE;
    example_sle_uuid_setu2(SLE_UUID_SERVER_PROPERTY, &property.uuid);

    property.value = osal_vmalloc(sizeof(g_sle_property_value));
    if (property.value == NULL)
    {
        PRINT("[SLE Server] sle property mem fail\r\n");
        return ERRCODE_MALLOC;
    }

    if (memcpy_s(property.value, sizeof(g_sle_property_value), g_sle_property_value, sizeof(g_sle_property_value)) != EOK)
    {
        osal_vfree(property.value);
        PRINT("[SLE Server] sle property mem cpy fail\r\n");
        return ERRCODE_MEMCPY;
    }

    ret = ssaps_add_property_sync(g_server_id, g_service_handle, &property, &g_property_handle);
    if (ret != ERRCODE_SUCC)
    {
        PRINT("[SLE Server] sle uuid add property fail, ret:0x%x\r\n", ret);
        osal_vfree(property.value);
        return ERRCODE_FAIL;
    }

    descriptor.permissions = SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE;
    descriptor.operate_indication = SSAP_OPERATE_INDICATION_BIT_READ | SSAP_OPERATE_INDICATION_BIT_WRITE;
    descriptor.type = SSAP_DESCRIPTOR_USER_DESCRIPTION;
    descriptor.value = ntf_value;
    descriptor.value_len = sizeof(ntf_value);

    if (descriptor.value == NULL)
    {
        PRINT("[SLE Server] sle descriptor mem fail\r\n");
        osal_vfree(property.value);
        return ERRCODE_MALLOC;
    }

    if (memcpy_s(descriptor.value, sizeof(ntf_value), ntf_value, sizeof(ntf_value)) != EOK)
    {
        PRINT("[SLE Server] sle descriptor mem cpy fail\r\n");
        osal_vfree(property.value);
        osal_vfree(descriptor.value);
        return ERRCODE_MEMCPY;
    }

    ret = ssaps_add_descriptor_sync(g_server_id, g_service_handle, g_property_handle, &descriptor);
    if (ret != ERRCODE_SUCC)
    {
        PRINT("[SLE Server] sle uuid add descriptor fail, ret:0x%x\r\n", ret);
        osal_vfree(property.value);
        osal_vfree(descriptor.value);
        return ERRCODE_FAIL;
    }

    osal_vfree(property.value);
    osal_vfree(descriptor.value);
    return ERRCODE_SUCC;
}

/**
 * 添加SLE服务器
 */
static errcode_t example_sle_server_add(void)
{
    errcode_t ret = ERRCODE_FAIL;
    sle_uuid_t app_uuid = {0};

    app_uuid.len = sizeof(g_sle_uuid_app_uuid);
    if (memcpy_s(app_uuid.uuid, app_uuid.len, g_sle_uuid_app_uuid, sizeof(g_sle_uuid_app_uuid)) != EOK)
    {
        return ERRCODE_MEMCPY;
    }

    ssaps_register_server(&app_uuid, &g_server_id);

    if (example_sle_server_service_add() != ERRCODE_SUCC)
    {
        ssaps_unregister_server(g_server_id);
        return ERRCODE_FAIL;
    }

    if (example_sle_server_property_add() != ERRCODE_SUCC)
    {
        ssaps_unregister_server(g_server_id);
        return ERRCODE_FAIL;
    }

    ret = ssaps_start_service(g_server_id, g_service_handle);
    if (ret != ERRCODE_SUCC)
    {
        PRINT("[SLE Server] sle uuid add service fail, ret:0x%x\r\n", ret);
        return ERRCODE_FAIL;
    }

    return ERRCODE_SUCC;
}

/**
 * 通过句柄发送通知
 */
static errcode_t example_sle_server_send_notify_by_handle(const uint8_t *data, uint8_t len)
{
    ssaps_ntf_ind_t param = {0};
    param.handle = g_property_handle;
    param.type = 0;

    param.value = osal_vmalloc(len);
    param.value_len = len;
    if (param.value == NULL)
    {
        PRINT("[SLE Server] send notify mem fail\r\n");
        return ERRCODE_MALLOC;
    }

    if (memcpy_s(param.value, param.value_len, data, len) != EOK)
    {
        PRINT("[SLE Server] send notify memcpy fail\r\n");
        osal_vfree(param.value);
        return ERRCODE_MEMCPY;
    }

    if (ssaps_notify_indicate(g_server_id, g_conn_id, &param) != ERRCODE_SUCC)
    {
        PRINT("[SLE Server] ssaps notify indicate fail\r\n");
        osal_vfree(param.value);
        return ERRCODE_FAIL;
    }

    osal_vfree(param.value);
    return ERRCODE_SUCC;
}

/**
 * 连接状态改变回调函数
 */
static void example_sle_connect_state_changed_cbk(uint16_t conn_id,
                                                  const sle_addr_t *addr,
                                                  sle_acb_state_t conn_state,
                                                  sle_pair_state_t pair_state,
                                                  sle_disc_reason_t disc_reason)
{
    PRINT("连接状态改变: conn_id:0x%02x, 状态:0x%x, 配对状态:0x%x, 断开原因:0x%x\r\n",
          conn_id, conn_state, pair_state, disc_reason);
    g_conn_id = conn_id;
}

/**
 * 配对完成回调函数
 */
static void example_sle_pair_complete_cbk(uint16_t conn_id, const sle_addr_t *addr, errcode_t status)
{
    PRINT("配对完成: conn_id:0x%02x, 状态:0x%x\r\n", conn_id, status);

    if (status == ERRCODE_SUCC)
    {
        example_led_control_entry(); // 配对成功后启动控制任务
    }
}

/**
 * 注册连接管理回调函数
 */
static errcode_t example_sle_conn_register_cbks(void)
{
    sle_connection_callbacks_t conn_cbks = {0};
    conn_cbks.connect_state_changed_cb = example_sle_connect_state_changed_cbk;
    conn_cbks.pair_complete_cb = example_sle_pair_complete_cbk;
    return sle_connection_register_callbacks(&conn_cbks);
}

/**
 * SLE服务器任务函数
 */
static int example_sle_led_server_task(const char *arg)
{
    unused(arg);
    osal_msleep(5000); // 等待SLE初始化

    PRINT("[SLE Server] 尝试启用星闪...\r\n");
    if (enable_sle() != ERRCODE_SUCC)
    {
        PRINT("[SLE Server] 星闪启用失败!\r\n");
        return -1;
    }

    if (example_sle_conn_register_cbks() != ERRCODE_SUCC)
    {
        PRINT("[SLE Server] 连接回调注册失败!\r\n");
        return -1;
    }

    if (example_sle_ssaps_register_cbks() != ERRCODE_SUCC)
    {
        PRINT("[SLE Server] SSAP回调注册失败!\r\n");
        return -1;
    }

    if (example_sle_server_add() != ERRCODE_SUCC)
    {
        PRINT("[SLE Server] 服务器添加失败!\r\n");
        return -1;
    }

    PRINT("[SLE Server] 初始化完成\r\n");
    return 0;
}

#define SLE_LED_SER_TASK_PRIO 24
#define SLE_LED_SER_STACK_SIZE 0x2000

/**
 * 创建SLE服务器任务
 */
static void example_sle_led_server_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)example_sle_led_server_task, 0, "SLELedServerTask",
                                      SLE_LED_SER_STACK_SIZE);
    if (task_handle != NULL)
    {
        osal_kthread_set_priority(task_handle, SLE_LED_SER_TASK_PRIO);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();
}

/* 运行SLE服务器入口函数 */
app_run(example_sle_led_server_entry);