#include "../inc/sle_client_haigui.h"
#include "adc.h"
#include "adc_porting.h"
#include "osal_debug.h"

size_t connected_devices = 0;
bool scan_attempted = false;
sle_addr_t non_expected_addrs[MAX_NON_EXPECTED_ADDRS];
size_t non_expected_addr_count = 0;

typedef struct
{
    uint8_t addr[SLE_ADDR_LEN];
    char name[SERVICE_NAME_LEN];
    uint16_t conn_id;
} sle_service_t;

static sle_service_t g_services[] = 
{
    {{0xe6, 0x8f, 0x92, 0xe5, 0xba, 0xa7}, "2号海龟", INVALID_CONN_ID},
    {{0xe7, 0xa9, 0xba, 0xe5, 0xbc, 0x80}, "1号海龟", INVALID_CONN_ID}
};

static sle_announce_seek_callbacks_t g_seek_cbk = {0};
static sle_connection_callbacks_t g_connect_cbk = {0};
static ssapc_callbacks_t g_ssapc_cbk = {0};
static sle_addr_t g_remote_addr = {0};
static uint16_t g_client_id = 0;
static ssapc_find_service_result_t g_find_service_result = {0};

static void example_sle_start_scan(void);

static void example_sle_enable_cbk(errcode_t status)
{
    if (status == ERRCODE_SUCC)
    {
        example_sle_start_scan();
    }
}

static void example_sle_seek_enable_cbk(errcode_t status)
{
    if (status == ERRCODE_SUCC)
    {
        return;
    }
}

static void example_sle_seek_disable_cbk(errcode_t status)
{
    if (status == ERRCODE_SUCC)
    {
        sle_connect_remote_device(&g_remote_addr);
    }
}

static errcode_t sle_client_send(uint16_t conn_id, uint8_t *data, uint16_t len)
{
    ssapc_write_param_t param = {0};
    param.handle = g_find_service_result.start_hdl;
    param.type = SSAP_PROPERTY_TYPE_VALUE;
    param.data_len = len;
    param.data = osal_vmalloc(param.data_len);
    if (param.data == NULL)
    {
        PRINT("[SLE 客户端] 写请求内存分配失败\r\n");
        return ERRCODE_FAIL;
    }
    if (memcpy_s(param.data, param.data_len, data, len) != EOK)
    {
        PRINT("[SLE 客户端] 写请求内存复制失败\r\n");
        osal_vfree(param.data);
        return ERRCODE_FAIL;
    }
    PRINT("g_client_id: %d, conn_id: %d\n", g_client_id, conn_id);
    errcode_t ret = ssapc_write_req(g_client_id, conn_id, &param);
    if (ret != ERRCODE_SUCC)
    {
        PRINT("[SLE 客户端] 写请求失败\r\n");
        osal_vfree(param.data);
        return ret;
    }
    PRINT("[SLE 客户端] 发送成功!\r\n");
    osal_vfree(param.data);
    return ERRCODE_SUCC;
}

void send_command_to_server(const char *command, const char *service_description, const char *service_name)
{
    uint16_t conn_id = INVALID_CONN_ID;
    for (size_t i = 0; i < sizeof(g_services) / sizeof(g_services[0]); ++i)
    {
        if (strcmp(g_services[i].name, service_name) == 0)
        {
            conn_id = g_services[i].conn_id;
            break;
        }
    }

    if (conn_id != INVALID_CONN_ID)
    {
        uint8_t len = strlen(command);
        PRINT("[SLE Client] 向服务端发送%s服务：%s\r\n", service_description, command);
        sle_client_send(conn_id, (uint8_t *)command, len);
    }
    else
    {
        PRINT("[SLE Client] 未找到服务端：%s\r\n", service_name);
    }
}

bool is_non_expected_addr(const sle_addr_t *addr)
{
    for (size_t i = 0; i < non_expected_addr_count; ++i)
    {
        if (memcmp(addr->addr, non_expected_addrs[i].addr, SLE_ADDR_LEN) == 0)
        {
            return true;
        }
    }
    return false;
}

void add_non_expected_addr(const sle_addr_t *addr)
{
    if (non_expected_addr_count < MAX_NON_EXPECTED_ADDRS)
    {
        memcpy(&non_expected_addrs[non_expected_addr_count], addr, sizeof(sle_addr_t));
        non_expected_addr_count++;
    }
}

void example_sle_seek_result_info_cbk(sle_seek_result_info_t *seek_result_data)
{
    if (seek_result_data == NULL)
    {
        PRINT("[SLE 客户端] 扫描结果数据为空\r\n");
        return;
    }

    if (is_non_expected_addr(&seek_result_data->addr))
    {
        PRINT("[SLE 客户端] 扫描到非预期地址，忽略\r\n");
        return;
    }

    bool found = false;
    const char *service_name = NULL;

    for (size_t i = 0; i < sizeof(g_services) / sizeof(g_services[0]); ++i)
    {
        if (memcmp(seek_result_data->addr.addr, g_services[i].addr, SLE_ADDR_LEN) == 0)
        {
            PRINT("[SLE 客户端] 已扫描到预期星闪服务端 地址:%02x:%02x:%02x:%02x:%02x:%02x\r\n",
                  seek_result_data->addr.addr[0], seek_result_data->addr.addr[1],
                  seek_result_data->addr.addr[2], seek_result_data->addr.addr[3],
                  seek_result_data->addr.addr[4], seek_result_data->addr.addr[5]);
            (void)memcpy_s(&g_remote_addr, sizeof(sle_addr_t), &seek_result_data->addr, sizeof(sle_addr_t));
            found = true;
            service_name = g_services[i].name;
            break;
        }
    }

    if (found)
    {
        connected_devices++;
        PRINT("[SLE 客户端] 将连接 %s (第 %zu 个设备)\r\n", service_name, connected_devices);
        sle_stop_seek();
    }
    else if (connected_devices < MAX_PAIRED_DEVICES)
    {
        PRINT("[SLE 客户端] 未找到匹配的服务端地址，重新启动扫描 (已连接设备数量: %zu)\r\n", connected_devices);
        sle_start_seek();
    }
    else
    {
        PRINT("[SLE 客户端] 已连接设备数量达到上限，停止扫描\r\n");
        sle_stop_seek();
    }
}

static void example_sle_seek_cbk_register(void)
{
    g_seek_cbk.sle_enable_cb = example_sle_enable_cbk;
    g_seek_cbk.seek_enable_cb = example_sle_seek_enable_cbk;
    g_seek_cbk.seek_disable_cb = example_sle_seek_disable_cbk;
    g_seek_cbk.seek_result_cb = example_sle_seek_result_info_cbk;
}

static void example_sle_connect_state_changed_cbk(uint16_t conn_id,
                                                  const sle_addr_t *addr,
                                                  sle_acb_state_t conn_state,
                                                  sle_pair_state_t pair_state,
                                                  sle_disc_reason_t disc_reason)
{
    PRINT("[SLE 客户端] 连接状态变化 conn_id:0x%x, 地址:%02x***%02x%02x\r\n",
          conn_id, addr->addr[0], addr->addr[4], addr->addr[5]);
    PRINT("[SLE 客户端] 连接状态变化 断开原因:0x%x\r\n", disc_reason);

    if (conn_state == SLE_ACB_STATE_CONNECTED)
    {
        if (pair_state == SLE_PAIR_NONE)
        {
            sle_pair_remote_device(&g_remote_addr);
        }
    }
    else if (conn_state == SLE_ACB_STATE_DISCONNECTED)
    {
        connected_devices--;
        errcode_t result = sle_remove_paired_remote_device(addr);
        if (result != ERRCODE_SUCC)
        {
            PRINT("[SLE 客户端] 删除配对设备失败，错误码：0x%02x\r\n", result);
        }
        else
        {
            PRINT("[SLE 客户端] 删除配对设备成功\r\n");
        }
        const char *service_name = "未知服务端";
        for (size_t i = 0; i < sizeof(g_services) / sizeof(g_services[0]); ++i)
        {
            if (memcmp(addr->addr, g_services[i].addr, SLE_ADDR_LEN) == 0)
            {
                service_name = g_services[i].name;
                g_services[i].conn_id = INVALID_CONN_ID;
                break;
            }
        }

        PRINT("[SLE 客户端] 断开连接，服务端: %s，客户端地址:%02x:%02x:%02x:%02x:%02x:%02x，已连接设备数量减少到 %zu\r\n",
              service_name, addr->addr[0], addr->addr[1], addr->addr[2], addr->addr[3], addr->addr[4], addr->addr[5], connected_devices);

        sle_start_seek();
    }
}


void test_adc3_callback(uint8_t ch, uint32_t *buffer, uint32_t length, bool *next)
{
    UNUSED(next);
    static int current_state1 = 0;
    if (ch == 0 && length > 1)
    {
        if (buffer[1] < 1500)
        {
            if (current_state1 != 1)
            {
                LFRB();
                osal_printk("海龟左移\r\n");
                current_state1 = 1;
            }
        }
        else if (buffer[1] > 3000)
        {
            if (current_state1 != 2)
            {
                LBRF();
                osal_printk("海龟右移\r\n");
                current_state1 = 2;
            }
        }
        else
        {
            if (current_state1 != 0)
            {
                STOP();
                osal_printk("海龟编队停止！\r\n");
                current_state1 = 0;
            }
        }
    }
}



void *adc_task(const char *arg)
{
    UNUSED(arg);
    osal_printk("start adc sample test");
    uapi_adc_init(ADC_CLOCK_500KHZ);
    uapi_adc_power_en(AFE_SCAN_MODE_MAX_NUM, true);
    adc_scan_config_t config = 
    {
        .type = 0,
        .freq = 5,
    };
    while (1)
    {
        uapi_adc_auto_scan_ch_enable(1, config, test_adc1_callback);
        uapi_adc_auto_scan_ch_disable(1);
        uapi_adc_auto_scan_ch_enable(2, config, test_adc2_callback);

        osal_msleep(100);
    }
    return NULL;
}

void send_data_fouction(void)
{
    send_data_server();
}

static void sle_senddata_entry(void)
{
    osal_task *task_handle = NULL;
    osal_task *task_adc = NULL;

    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)send_data_fouction, 0, "send_data_server",
                                      SLE_PAIR_COMPLETE_STACK_SIZE);
    if (task_handle != NULL)
    {
        osal_kthread_set_priority(task_handle, SLE_PAIR_COMPLETE_TASK_PRIO);
        osal_kfree(task_handle);
    }

    task_adc = osal_kthread_create((osal_kthread_handler)adc_task, 0, "adc_task",
                                   SLE_PAIR_COMPLETE_STACK_SIZE);
    if (task_adc != NULL)
    {
        osal_kthread_set_priority(task_adc, 24);
        osal_kfree(task_adc);
    }
    osal_kthread_unlock();
}

static void example_sle_pair_complete_cbk(uint16_t conn_id, const sle_addr_t *addr, errcode_t status)
{
    static bool has_executed = false;
    PRINT("[SLE Client] 配对完成 conn_id:0x%x, status:0x%x, addr:%02x:%02x:%02x:%02x:%02x:%02x\r\n", conn_id, status,
          addr->addr[0], addr->addr[1], addr->addr[2], addr->addr[3], addr->addr[4], addr->addr[5]);

    uint16_t paired_devices_num = 0;
    errcode_t result = sle_get_paired_devices_num(&paired_devices_num);

    if (result != ERRCODE_SUCC)
    {
        PRINT("[SLE 客户端] 获取配对设备数量失败，错误码：0x%02x\r\n", result);
    }
    else
    {
        PRINT("[SLE 客户端] 当前配对设备数量：%d\r\n", paired_devices_num);
    }

    if (status == ERRCODE_SUCC)
    {
        ssap_exchange_info_t info = {0};
        info.mtu_size = SLE_MTU_SIZE_DEFAULT;
        info.version = 1;

        errcode_t ret = ssapc_exchange_info_req(0, conn_id, &info);
        if (ret != ERRCODE_SUCC)
        {
            PRINT("[SLE Client] 发送交换信息请求失败，错误码: 0x%x\r\n", ret);
        }

        for (size_t i = 0; i < sizeof(g_services) / sizeof(g_services[0]); ++i)
        {
            if (memcmp(addr->addr, g_services[i].addr, SLE_ADDR_LEN) == 0)
            {
                g_services[i].conn_id = conn_id;
                break;
            }
        }

        if (paired_devices_num >= MAX_PAIRED_DEVICES && !has_executed)
        {
            PRINT("[SLE Client] 配对数量已满足要求，开始执行\r\n");
            sle_senddata_entry();
        }
        else if (paired_devices_num >= MAX_PAIRED_DEVICES && has_executed)
        {
            PRINT("[SLE Client] 设备断链后已重连，操作已执行过\r\n");
        }
        else if (paired_devices_num < MAX_PAIRED_DEVICES)
        {
            PRINT("[SLE Client] 配对数量未满足要求，继续扫描\r\n");
            sle_start_seek();
        }
    }
    else
    {
        PRINT("[SLE Client] 配对失败，状态码: 0x%x\r\n", status);
    }
}

static void example_sle_connect_cbk_register(void)
{
    g_connect_cbk.connect_state_changed_cb = example_sle_connect_state_changed_cbk;
    g_connect_cbk.pair_complete_cb = example_sle_pair_complete_cbk;
}

static void example_sle_exchange_info_cbk(uint8_t client_id,
                                          uint16_t conn_id,
                                          ssap_exchange_info_t *param,
                                          errcode_t status)
{
    PRINT("[SLE 客户端] 配对完成 客户端ID:0x%x, 状态:0x%x\r\n", client_id, status);
    g_client_id = client_id;
    PRINT("[SLE 客户端] 交换MTU, MTU大小:0x%x, 版本:0x%x.\r\n", param->mtu_size, param->version);
    if (status == ERRCODE_SUCC)
    {
        ssapc_find_structure_param_t find_param = {0};
        find_param.type = SSAP_FIND_TYPE_PRIMARY_SERVICE;
        find_param.start_hdl = 1;
        find_param.end_hdl = 0xFFFF;
        ssapc_find_structure(1, conn_id, &find_param);
    }
}

static void example_sle_find_structure_cbk(uint8_t client_id,
                                           uint16_t conn_id,
                                           ssapc_find_service_result_t *service,
                                           errcode_t status)
{
    PRINT("[SLE 客户端] 查找结构回调 客户端ID:0x%x 连接ID:0x%x 状态:0x%x \r\n", client_id, conn_id, status);
    PRINT("[SLE 客户端] 查找结构 起始句柄:[0x%04x], 结束句柄:[0x%04x], UUID长度:0x%x\r\n", service->start_hdl,
          service->end_hdl, service->uuid.len);
    if (service->uuid.len == UUID_16BIT_LEN)
    {
        PRINT("[SLE 客户端] 结构UUID:[0x%02x][0x%02x]\r\n", service->uuid.uuid[14],
              service->uuid.uuid[15]);
    }
    else
    {
        char uuid_str[UUID_128BIT_LEN * 3 + 1];

        for (uint8_t idx = 0; idx < UUID_128BIT_LEN; idx++)
        {
            snprintf(&uuid_str[idx * 3], 4, "%02x ", service->uuid.uuid[idx]);
        }

        PRINT("[SLE 客户端] 结构UUID: %s\r\n", uuid_str);
    }

    if (status == ERRCODE_SUCC)
    {
        g_find_service_result.start_hdl = service->start_hdl;
        g_find_service_result.end_hdl = service->end_hdl;
        memcpy_s(&g_find_service_result.uuid, sizeof(sle_uuid_t), &service->uuid, sizeof(sle_uuid_t));
    }
}

static void example_sle_find_structure_cmp_cbk(uint8_t client_id,
                                               uint16_t conn_id,
                                               ssapc_find_structure_result_t *structure_result,
                                               errcode_t status)
{
    PRINT("[SLE Client] 查找结构完成回调 client id:0x%x conn_id:0x%x status:0x%x type:%d uuid长度:0x%x \r\n",
          client_id, conn_id, status, structure_result->type, structure_result->uuid.len);
    if (structure_result->uuid.len == UUID_16BIT_LEN)
    {
        PRINT("[SLE Client] 查找结构完成回调 结构UUID:[0x%02x][0x%02x]\r\n",
              structure_result->uuid.uuid[14], structure_result->uuid.uuid[15]);
    }
    else
    {
    }
    if (status == ERRCODE_SUCC)
    {
    }
}

static void example_sle_find_property_cbk(uint8_t client_id,
                                          uint16_t conn_id,
                                          ssapc_find_property_result_t *property,
                                          errcode_t status)
{
    PRINT(
        "[SLE 客户端] 查找属性回调，客户端ID:0x%x, 连接ID:0x%x, 操作指示:0x%x, 句柄:0x%x, 描述符数量:0x%x, 状态:0x%x.\r\n",
        client_id, conn_id, property->operate_indication, property->handle, property->descriptors_count, status);
    for (uint16_t idx = 0; idx < property->descriptors_count; idx++)
    {
        PRINT("[SLE 客户端] 查找属性回调，描述符类型 [0x%x]: 0x%02x.\r\n", idx,
              property->descriptors_type[idx]);
    }
    if (property->uuid.len == UUID_16BIT_LEN)
    {
        PRINT("[SLE 客户端] 查找属性回调，UUID: 0x%02x 0x%02x.\r\n", property->uuid.uuid[14],
              property->uuid.uuid[15]);
    }
    else if (property->uuid.len == UUID_128BIT_LEN)
    {
        char uuid_str[UUID_128BIT_LEN * 3 + 1];

        for (uint16_t idx = 0; idx < UUID_128BIT_LEN; idx++)
        {
            snprintf(&uuid_str[idx * 3], 4, "%02x ", property->uuid.uuid[idx]);
        }

        PRINT("[SLE 客户端] 查找属性回调，UUID: %s\r\n", uuid_str);
    }
}

static void example_sle_write_cfm_cbk(uint8_t client_id,
                                      uint16_t conn_id,
                                      ssapc_write_result_t *write_result,
                                      errcode_t status)
{
    PRINT("[SLE 客户端] 写确认回调函数 客户端ID:0x%x 连接ID:0x%x 状态:0x%x.\r\n", client_id, conn_id, status);
    PRINT("[SLE 客户端] 写确认回调函数 句柄:类型:0x%x\r\n", write_result->handle, write_result->type);
}

static void example_sle_read_cfm_cbk(uint8_t client_id,
                                     uint16_t conn_id,
                                     ssapc_handle_value_t *read_data,
                                     errcode_t status)
{
    PRINT("[SLE 客户端] 读确认回调 客户端ID:0x%x 连接ID:0x%x 状态:0x%x\r\n", client_id, conn_id, status);
    PRINT("[SLE 客户端] 读确认回调 句柄:0x%x, 类型:0x%x, 长度:0x%x\r\n", read_data->handle, read_data->type,
          read_data->data_len);
    for (uint16_t idx = 0; idx < read_data->data_len; idx++)
    {
        PRINT("[SLE 客户端] 读确认回调 数据[0x%x]: 0x%02x\r\n", idx, read_data->data[idx]);
    }
}

static void example_sle_notification_cbk(uint8_t client_id,
                                         uint16_t conn_id,
                                         ssapc_handle_value_t *data,
                                         errcode_t status)
{
    PRINT("[SLE 客户端] 收到服务端通知 - 客户端ID:0x%x 连接ID:0x%x 状态:0x%x\r\n", client_id, conn_id, status);
    PRINT("[SLE 客户端] 通知详情 - 句柄:0x%x 类型:0x%x 数据长度:%d\r\n", data->handle, data->type, data->data_len);
    if (status == ERRCODE_SUCC)
    {
        char ascii_data[data->data_len + 1];
        memcpy(ascii_data, data->data, data->data_len);
        ascii_data[data->data_len] = '\0';
        PRINT("[SLE 客户端] 服务端发送的数据：%s\r\n", ascii_data);
    }
}

static void example_sle_indication_cbk(uint8_t client_id,
                                       uint16_t conn_id,
                                       ssapc_handle_value_t *data,
                                       errcode_t status)
{
    PRINT("[SLE 客户端] 指示回调 客户端ID:0x%x 连接ID:0x%x 状态:0x%x\r\n", client_id, conn_id, status);
    PRINT("[SLE 客户端] 指示回调 句柄:0x%x, 类型:0x%x, 数据长度:0x%x\r\n", data->handle, data->type, data->data_len);
    for (uint16_t idx = 0; idx < data->data_len; idx++)
    {
        PRINT("[SLE 客户端] 指示回调 数据[0x%x]: 0x%02x\r\n", idx, data->data[idx]);
    }
}

static void example_sle_ssapc_cbk_register(void)
{
    g_ssapc_cbk.exchange_info_cb = example_sle_exchange_info_cbk;
    g_ssapc_cbk.find_structure_cb = example_sle_find_structure_cbk;
    g_ssapc_cbk.find_structure_cmp_cb = example_sle_find_structure_cmp_cbk;
    g_ssapc_cbk.ssapc_find_property_cbk = example_sle_find_property_cbk;
    g_ssapc_cbk.write_cfm_cb = example_sle_write_cfm_cbk;
    g_ssapc_cbk.read_cfm_cb = example_sle_read_cfm_cbk;
    g_ssapc_cbk.notification_cb = example_sle_notification_cbk;
    g_ssapc_cbk.indication_cb = example_sle_indication_cbk;
}

static void example_sle_start_scan(void)
{
    sle_seek_param_t param = {0};
    param.own_addr_type = 0;
    param.filter_duplicates = 0;
    param.seek_filter_policy = 0;
    param.seek_phys = 1;
    param.seek_type[0] = 0;
    param.seek_interval[0] = SLE_SEEK_INTERVAL_DEFAULT;
    param.seek_window[0] = SLE_SEEK_WINDOW_DEFAULT;
    sle_set_seek_param(&param);
    sle_start_seek();
}

static int sle_client_jngj_task(const char *arg)
{
    unused(arg);
    (void)osal_msleep(5000);
    uint8_t local_addr[SLE_ADDR_LEN] = {0xe5, 0x86, 0xb3, 0xe7, 0xad, 0x96};
    sle_addr_t local_address;
    local_address.type = 0;
    (void)memcpy_s(local_address.addr, SLE_ADDR_LEN, local_addr, SLE_ADDR_LEN);
    sle_set_local_addr(&local_address);

    example_sle_seek_cbk_register();
    example_sle_connect_cbk_register();
    example_sle_ssapc_cbk_register();

    sle_announce_seek_register_callbacks(&g_seek_cbk);
    sle_connection_register_callbacks(&g_connect_cbk);
    ssapc_register_callbacks(&g_ssapc_cbk);
    enable_sle();

    return 0;
}

#define SLE_CLI_JNGJ_TASK_PRIO 24
#define SLE_CLI_JNGJ_STACK_SIZE 0x2000

static void sle_client_jngj_entry(void)
{
    osal_task *task_handle = NULL;

    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)sle_client_jngj_task, 0, "SLEClientJngjTask",
                                      SLE_CLI_JNGJ_STACK_SIZE);
    if (task_handle != NULL)
    {
        osal_kthread_set_priority(task_handle, SLE_CLI_JNGJ_TASK_PRIO);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();
}

app_run(sle_client_jngj_entry);