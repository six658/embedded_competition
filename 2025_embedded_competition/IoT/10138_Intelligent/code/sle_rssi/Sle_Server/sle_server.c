#include "common_def.h"
#include "pinctrl.h"
#include "uart.h"
#include "soc_osal.h"
#include "app_init.h"
#include "securec.h"
#include "sle_errcode.h"
#include "sle_connection_manager.h"
#include "sle_device_discovery.h"
#include "sle_server_adv.h"
#include "sle_server.h"


#include "app_init.h"
#include "stdio.h"
#include "string.h"
#include "i2c.h"
#include "cmsis_os2.h"



#include "sle_common.h"
#include <math.h>
#include "OLED.h"


int num,distance_num;
float dis;



int Artificial_Correction_distance;   //人为校正距离
int Correct_distance;
int zxm_distance;
int tt_dist;


int MAX_WINDOW_SIZE = 15;       // 初始滑动窗口大小（动态调整范围5-20）
#define MIN_WINDOW_SIZE 5
#define CALIB_HISTORY_SIZE 20   // 校准历史数据量
#define RECV_PKT_CNT 10         // 距离计算采样次数
#define RSSI_MIN (-90)          // 室内最小合理RSSI（根据硬件调整）
#define RSSI_MAX (-25)          // 室内最大合理RSSI（根据硬件调整）
#define NEAR_DISTANCE_THRESH 3  // 近距离阈值（米）
#define UNLOCK_THRESH 1.0       // 解锁阈值（米）
#define LOCK_THRESH 3.0         // 上锁阈值（米）

/* 全局状态变量 */
int rssi_window[20];            // RSSI滑动窗口（足够大，支持动态窗口调整）
int window_index = 0;           // 窗口索引
int num = 0;                    // 距离采样计数
int rssi_sum = 0;               // RSSI累加和
float d = 0.0;                      // 最终距离（米）
int n = 2;                      // 路径损耗因子（初始值，室内典型值）
int A =58;                    // 1米处RSSI（初始值，室内典型值）
uint8_t LOCK_state = 0;         // 锁状态（0=未锁，1=已锁）


/* 滤波状态结构体 */
typedef struct {
    float prev_estimate;    // 上一次估计值
    float prev_error;       // 上一次估计误差
    float Q;                // 过程噪声协方差（动态调整）
    float R;                // 测量噪声协方差（动态调整）
} adaptive_kalman_t;


/* 校准历史数据 */
typedef struct {
    int rssi;               // 滤波后RSSI
    float dist;             // 真实距离（或假设的稳定距离）
} calib_data_t;

/* 全局校准数据 */
calib_data_t g_calib_history[CALIB_HISTORY_SIZE] = {0};
int g_calib_idx = 0;        // 校准历史索引

/* 滤波状态实例 */
/* 滤波状态实例 */
adaptive_kalman_t g_kalman = {
    .prev_estimate = -70.0f,   // 初始值设为典型RSSI
    .prev_error = 1.0f,
    .Q = 0.03f,
    .R = 0.3f
};                          // 自适应卡尔曼滤波状态
int g_rssi_filtered = 0;     // 最终滤波后RSSI
int rssi_filtered=0;         //用于手动校准路径损耗模型的滤波后RSSI




uint8_t buffer1[128] = {0x11};    // 解锁
uint8_t buffer2[128] = {0x12};    // 上锁

msg_data_t mag_Send_data1 = 
    {
    .value = buffer1,                // 指向预分配内存
    .value_len = sizeof(buffer1)     // 明确数据长度
    };

msg_data_t mag_Send_data2 = 
    {
    .value = buffer2,                // 指向预分配内存
    .value_len = sizeof(buffer2)     // 明确数据长度
    };


void uart2_read_handler(const void *buffer, uint16_t length, bool error);

#define OCTET_BIT_LEN 8
#define UUID_LEN_2 2

/* sle pair acb handle */
uint16_t g_sle_pair_hdl;



//unsigned long g_msg_queue = 0;
//unsigned int g_msg_rev_size = sizeof(msg_data_t);
/* 串口接收缓冲区大小 */
//#define UART_RX_MAX 512
//uint8_t g_uart_rx_buffer[UART_RX_MAX];

#define SLE_MTU_SIZE_DEFAULT 512
#define DEFAULT_PAYLOAD_SIZE (SLE_MTU_SIZE_DEFAULT - 12) // 设置有效载荷，否则客户端接受会有问题
/* Service UUID */
#define SLE_UUID_SERVER_SERVICE 0xABCD
/* Property UUID */
#define SLE_UUID_SERVER_NTF_REPORT 0xBCDE
/* 广播ID */
#define SLE_ADV_HANDLE_DEFAULT 1
/* sle server app uuid for test */
static char g_sle_uuid_app_uuid[UUID_LEN_2] = {0x0, 0x0};
/* server notify property uuid for test */
static char g_sle_property_value[OCTET_BIT_LEN] = {0x0, 0x0, 0x0, 0x0, 0x0, 0x0};
/* sle connect acb handle */
static uint16_t g_sle_conn_hdl = 0;//连接句柄
/* sle server handle */
static uint8_t g_server_id = 0;//服务器实例句柄
/* sle service handle */
static uint16_t g_service_handle = 0;//服务句柄
/* sle ntf property handle */
static uint16_t g_property_handle = 0;//​属性句柄

#define UUID_16BIT_LEN 2
#define UUID_128BIT_LEN 16

static uint8_t g_sle_base[] = {0x73, 0x6C, 0x65, 0x5F, 0x74, 0x65, 0x73, 0x74};

uint16_t get_connect_id(void)
{
    return g_sle_conn_hdl;
}

uint16_t sle_uart_client_is_connected(void)
{
    return g_sle_pair_hdl;
}

/*函数的作用是 ​将一个16位无符号整数（uint16_t）以小端字节序（Little-Endian）编码到指定的内存地址*/
static void encode2byte_little(uint8_t *ptr, uint16_t data)
{
    *(uint8_t *)((ptr) + 1) = (uint8_t)((data) >> 0x8);
    *(uint8_t *)(ptr) = (uint8_t)(data);
}

/*调用 sle_uuid_set_base(out) 生成基础UUID模板*/
static void sle_uuid_set_base(sle_uuid_t *out)
{
    errcode_t ret;
    ret = memcpy_s(out->uuid, SLE_UUID_LEN, g_sle_base, SLE_UUID_LEN);//安全拷贝全局基础UUID g_sle_base 到 out->uuid，通过sle_uuid_t *out输出型指针结构体变量传递给外部UUID和Len
    if (ret != EOK) {
        printf("[%s] memcpy fail\n", __FUNCTION__);
        out->len = 0;
        return;
    }
    out->len = UUID_LEN_2;
}

/*函数的作用是 ​基于基础UUID模板生成特定类型的16位UUID变体*/
static void sle_uuid_setu2(uint16_t u2, sle_uuid_t *out)
{
    sle_uuid_set_base(out);//通过out去接收，因为同为sle_uuid_t *型，所以不用&符号
    out->len = UUID_LEN_2;
    encode2byte_little(&out->uuid[14], u2); /* 14: index */
}
static void sle_uuid_print(sle_uuid_t *uuid)
{
    printf("[%s] ", __FUNCTION__);
    if (uuid == NULL) {
        printf("uuid is null\r\n");
        return;
    }
    if (uuid->len == UUID_16BIT_LEN) {
        printf("uuid: %02x %02x.\n", uuid->uuid[14], uuid->uuid[15]); /* 14 15: 下标 */
    } else if (uuid->len == UUID_128BIT_LEN) {
        for (size_t i = 0; i < UUID_128BIT_LEN; i++) {
            /* code */
            printf("0x%02x ", uuid->uuid[i]);
        }
    }
}

static void ssaps_mtu_changed_cbk(uint8_t server_id, uint16_t conn_id, ssap_exchange_info_t *mtu_size, errcode_t status)
{
    printf("[%s] server_id:%d, conn_id:%d, mtu_size:%d, status:%d\r\n", __FUNCTION__, server_id, conn_id,
           mtu_size->mtu_size, status);

        if (g_sle_pair_hdl == 0) 
        {
            g_sle_pair_hdl = conn_id + 1;
        }
}

/*开启服务回调函数*/
static void ssaps_start_service_cbk(uint8_t server_id, uint16_t handle, errcode_t status)
{
    printf("[%s] server_id:%d, handle:%x, status:%x\r\n", __FUNCTION__, server_id, handle, status);
}
/*添加服务回调函数*/
static void ssaps_add_service_cbk(uint8_t server_id, sle_uuid_t *uuid, uint16_t handle, errcode_t status)
{
    printf("[%s] server_id:%x, handle:%x, status:%x\r\n", __FUNCTION__, server_id, handle, status);
    sle_uuid_print(uuid);
}

/*添加特征回调函数*/
static void ssaps_add_property_cbk(uint8_t server_id,
                                   sle_uuid_t *uuid,
                                   uint16_t service_handle,
                                   uint16_t handle,
                                   errcode_t status)
{
    printf("[%s] server_id:%x, service_handle:%x,handle:%x, status:%x\r\n", __FUNCTION__, server_id, service_handle,
           handle, status);
    sle_uuid_print(uuid);
}
/*添加描述回调函数*/
static void ssaps_add_descriptor_cbk(uint8_t server_id,
                                     sle_uuid_t *uuid,
                                     uint16_t service_handle,
                                     uint16_t property_handle,
                                     errcode_t status)
{
    printf("[%s] server_id:%x, service_handle:%x, property_handle:%x,status:%x\r\n", __FUNCTION__, server_id,
           service_handle, property_handle, status);
    sle_uuid_print(uuid);
}

/*删除所有服务回调函数*/
static void ssaps_delete_all_service_cbk(uint8_t server_id, errcode_t status)
{
    printf("[%s] server_id:%x, status:%x\r\n", __FUNCTION__, server_id, status);
}

/*触发条件：当客户端（如手机、IoT设备等）向服务端发起读取属性值的操作时触发*/
static void ssaps_read_request_cbk(uint8_t server_id,
                                   uint16_t conn_id,
                                   ssaps_req_read_cb_t *read_cb_para,
                                   errcode_t status)
{
    printf("[%s] server_id:%x, conn_id:%x, handle:%x, status:%x\r\n", __FUNCTION__, server_id, conn_id,
           read_cb_para->handle, status);
}
/*触发条件：当客户端向服务端发起写入属性值的操作时触发。*/
static void ssaps_write_request_cbk(uint8_t server_id,
                                    uint16_t conn_id,
                                    ssaps_req_write_cb_t *write_cb_para,
                                    errcode_t status)
{
    unused(status);
    printf("[%s] server_id:%x, conn_id:%x, handle:%x\r\n", __FUNCTION__, server_id, conn_id, write_cb_para->handle);
    if ((write_cb_para->length > 0) && write_cb_para->value) {//当客户端向服务端写入数据时 ssaps_write_request_cbk 被调用，写入数据缓存在 write_cb_para->value 中
        printf("recv len:%d data: ", write_cb_para->length);
        for (uint16_t i = 0; i < write_cb_para->length; i++) {
            printf("%c", write_cb_para->value[i]);
        }
        printf("\r\n");
        
        uint8_t *recv_data = write_cb_para->value;
        uint16_t data_len = write_cb_para->length;
        
        // 转换为字符串（需确保数据以'\0'结尾）
        char str_buf[data_len + 1];//动态缓冲区大小 data_len + 1 防止溢出
        memcpy(str_buf, recv_data, data_len);//memcpy 将原始二进制数据复制到本地缓冲区 str_buf
        str_buf[data_len] = '\0'; // 添加终止符

        
        
    }
}

/*注册SSAP（SLE Service Access Protocol）服务端的回调函数*/
static errcode_t sle_ssaps_register_cbks(void)
{
    errcode_t ret;
    ssaps_callbacks_t ssaps_cbk = {0};
    ssaps_cbk.add_service_cb = ssaps_add_service_cbk;
    ssaps_cbk.add_property_cb = ssaps_add_property_cbk;
    ssaps_cbk.add_descriptor_cb = ssaps_add_descriptor_cbk;
    ssaps_cbk.start_service_cb = ssaps_start_service_cbk;
    ssaps_cbk.delete_all_service_cb = ssaps_delete_all_service_cbk;
    ssaps_cbk.mtu_changed_cb = ssaps_mtu_changed_cbk;
    ssaps_cbk.read_request_cb = ssaps_read_request_cbk;
    ssaps_cbk.write_request_cb = ssaps_write_request_cbk;
    ret = ssaps_register_callbacks(&ssaps_cbk);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] fail :%x\r\n", __FUNCTION__, ret);
        return ret;
    }
    return ERRCODE_SLE_SUCCESS;
}

/*添加服务的UUID*/
/*添加服务UUID完成后触发ssaps_add_service_cbk回调*/
static errcode_t sle_uuid_server_service_add(void)
{
    errcode_t ret;
    sle_uuid_t service_uuid = {0};
    sle_uuid_setu2(SLE_UUID_SERVER_SERVICE, &service_uuid);//调用 sle_uuid_setu2 时，首先通过 sle_uuid_set_base 将全局预设的128位基础UUID模板（如网页6中 g_sle_base 数组的 0x37BE...0000）复制到 service_uuid.uuid 字段。
    ret = ssaps_add_service_sync(g_server_id, &service_uuid, 1, &g_service_handle);//调用 ssaps_add_service_sync 将服务 UUID 绑定到服务器实例,同时生成句柄，将其存储在全局变量 g_service_handle中。以便后续调用
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] fail, ret:%x\r\n", __FUNCTION__, ret);
        return ERRCODE_SLE_FAIL;
    }
    return ERRCODE_SLE_SUCCESS;
}

/*属性(特征)注册*/
/*完成后触发ssaps_add_property_cbk回调*/
static errcode_t sle_uuid_server_property_add(void)
{
    errcode_t ret;
    ssaps_property_info_t property = {0};
    ssaps_desc_info_t descriptor = {0};
    uint8_t ntf_value[] = {0x01, 0x0};

    property.permissions = SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE;
    property.operate_indication = SSAP_OPERATE_INDICATION_BIT_READ | SSAP_OPERATE_INDICATION_BIT_NOTIFY;
    sle_uuid_setu2(SLE_UUID_SERVER_NTF_REPORT, &property.uuid);
    property.value = (uint8_t *)osal_vmalloc(sizeof(g_sle_property_value));
    if (property.value == NULL) {
        printf("[%s] property mem fail.\r\n", __FUNCTION__);
        return ERRCODE_SLE_FAIL;
    }
    if (memcpy_s(property.value, sizeof(g_sle_property_value), g_sle_property_value, sizeof(g_sle_property_value)) !=
        EOK) {
        printf("[%s] property mem cpy fail.\r\n", __FUNCTION__);
        osal_vfree(property.value);
        return ERRCODE_SLE_FAIL;
    }
    ret = ssaps_add_property_sync(g_server_id, g_service_handle, &property, &g_property_handle);//使用 ssaps_add_property_sync 接口注册属性时，协议栈会分配一个唯一句柄并返回，同时触发ssaps_add_property_cbk回调
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] fail, ret:%x\r\n", __FUNCTION__, ret);
        osal_vfree(property.value);
        return ERRCODE_SLE_FAIL;
    }
    descriptor.permissions = SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE;
    descriptor.type = SSAP_DESCRIPTOR_USER_DESCRIPTION;
    descriptor.operate_indication = SSAP_OPERATE_INDICATION_BIT_READ | SSAP_OPERATE_INDICATION_BIT_WRITE;
    descriptor.value = ntf_value;
    descriptor.value_len = sizeof(ntf_value);

    ret = ssaps_add_descriptor_sync(g_server_id, g_service_handle, g_property_handle, &descriptor);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] fail, ret:%x\r\n", __FUNCTION__, ret);
        osal_vfree(property.value);
        osal_vfree(descriptor.value);
        return ERRCODE_SLE_FAIL;
    }
    osal_vfree(property.value);
    return ERRCODE_SLE_SUCCESS;
}
/*添加服务回调函数*/
/*sle_uuid_server_service_add完成后触发ssaps_add_service_cbk回调*/
/*ssaps_start_service完成后触发ssaps_start_service_cbk回调*/
static errcode_t sle_server_add(void)
{
    errcode_t ret;
    sle_uuid_t app_uuid = {0};

    printf("[%s] in\r\n", __FUNCTION__);
    app_uuid.len = sizeof(g_sle_uuid_app_uuid);
    if (memcpy_s(app_uuid.uuid, app_uuid.len, g_sle_uuid_app_uuid, sizeof(g_sle_uuid_app_uuid)) != EOK) {
        return ERRCODE_SLE_FAIL;
    }
    ssaps_register_server(&app_uuid, &g_server_id);//注册SSAP的服务端,同时生成唯一的g_server_id

    if (sle_uuid_server_service_add() != ERRCODE_SLE_SUCCESS) {//注释：sle_uuid_server_service_add()是添加服务的UUID，完成后触发ssaps_add_service_cbk回调
        ssaps_unregister_server(g_server_id);
        return ERRCODE_SLE_FAIL;
    }
    if (sle_uuid_server_property_add() != ERRCODE_SLE_SUCCESS) {//注释：sle_uuid_server_property_add()是添加特征UUID
        ssaps_unregister_server(g_server_id);
        return ERRCODE_SLE_FAIL;
    }
    printf("[%s] server_id:%x, service_handle:%x, property_handle:%x\r\n", __FUNCTION__, g_server_id, g_service_handle,
           g_property_handle);
    ret = ssaps_start_service(g_server_id, g_service_handle);//注释：ssaps_start_service开启服务，触发ssaps_start_service_cbk回调
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] fail, ret:%x\r\n", __FUNCTION__, ret);
        return ERRCODE_SLE_FAIL;
    }
    printf("[%s] out\r\n", __FUNCTION__);
    return ERRCODE_SLE_SUCCESS;
}

/* device通过uuid向host发送数据：report */
errcode_t sle_server_send_report_by_uuid(msg_data_t msg_data)
{
    ssaps_ntf_ind_by_uuid_t param = {0};
    param.type = SSAP_PROPERTY_TYPE_VALUE;
    param.start_handle = g_service_handle;
    param.end_handle = g_property_handle;
    param.value_len = msg_data.value_len;
    param.value = msg_data.value;
    sle_uuid_setu2(SLE_UUID_SERVER_NTF_REPORT, &param.uuid);
    ssaps_notify_indicate_by_uuid(g_server_id, g_sle_conn_hdl, &param);
    return ERRCODE_SLE_SUCCESS;
}

/* device通过handle向host发送数据：report */
errcode_t sle_server_send_report_by_handle(msg_data_t msg_data)
{
    ssaps_ntf_ind_t param = {0};
    param.handle = g_property_handle;
    param.type = SSAP_PROPERTY_TYPE_VALUE;
    param.value = msg_data.value;
    param.value_len = msg_data.value_len;
    return ssaps_notify_indicate(g_server_id, g_sle_conn_hdl, &param);
}

/*客户端连接时触发sle_connect_state_changed_cbk，记录g_sle_conn_hdl连接句柄。
断开连接时重置句柄并重启广播。*/
static void sle_connect_state_changed_cbk(uint16_t conn_id,
                                          const sle_addr_t *addr,
                                          sle_acb_state_t conn_state,
                                          sle_pair_state_t pair_state,
                                          sle_disc_reason_t disc_reason)
{
    printf("[%s] conn_id:0x%02x, conn_state:0x%x, pair_state:0x%x, disc_reason:0x%x\r\n", __FUNCTION__, conn_id,
           conn_state, pair_state, disc_reason);
    printf("[%s] addr:%02x:**:**:**:%02x:%02x\r\n", __FUNCTION__, addr->addr[0], addr->addr[4]); /* 0 4: index */
    if (conn_state == SLE_ACB_STATE_CONNECTED) {
        g_sle_conn_hdl = conn_id;//记录当前活跃连接的句柄,此赋值操作仅在 ​连接成功建立​（conn_state == SLE_ACB_STATE_CONNECTED）时执行，确保只有有效连接才会更新全局句柄。
        sle_set_data_len(conn_id, DEFAULT_PAYLOAD_SIZE); // 设置有效载荷
    } else if (conn_state == SLE_ACB_STATE_DISCONNECTED) {
        g_sle_conn_hdl = 0;//当连接断开（conn_state == SLE_ACB_STATE_DISCONNECTED）时，将 g_sle_conn_hdl 重置为 0，并重新启动广播（sle_start_announce），使设备可被其他客户端发现。
        g_sle_pair_hdl = 0;
        sle_start_announce(SLE_ADV_HANDLE_DEFAULT);
    }
}

/*该回调函数属于星闪（SLE）协议栈中客户端侧的配对完成事件处理接口。当客户端与服务端完成配对流程（包括密钥交换、权限协商等）后，协议栈会调用此函数通知应用层配对结果*/
static void sle_pair_complete_cbk(uint16_t conn_id, const sle_addr_t *addr, errcode_t status)
{
    printf("[%s] conn_id:%02x, status:%x\r\n", __FUNCTION__, conn_id, status);
    printf("[%s] addr:%02x:**:**:**:%02x:%02x\r\n", __FUNCTION__, addr->addr[0], addr->addr[4]); /* 0 4: index */
    g_sle_pair_hdl = conn_id + 1;
    ssap_exchange_info_t parameter = { 0 };
    parameter.mtu_size = 520;
    parameter.version = 1;
    ssaps_set_info(g_server_id, &parameter);
}


static int limit_filter(int rssi) {
    if (rssi < RSSI_MIN) return RSSI_MIN;
    if (rssi > RSSI_MAX) return RSSI_MAX;
    return rssi;
}

/* 更新滑动窗口 */
void update_rssi_window(int new_rssi) {
    rssi_window[window_index] = new_rssi;
    window_index = (window_index + 1) % MAX_WINDOW_SIZE;
}


/* 中值滤波（使用全局滑动窗口） */
static void median_filter(int *result) {
    // 复制当前窗口数据（注意：只复制有效部分）
    int temp_window[MAX_WINDOW_SIZE];
    memcpy(temp_window, rssi_window, MAX_WINDOW_SIZE * sizeof(int));

    // 冒泡排序（简化实现）
    for (int i = 0; i < MAX_WINDOW_SIZE-1; i++) {
        for (int j = 0; j < MAX_WINDOW_SIZE-i-1; j++) {
            if (temp_window[j] > temp_window[j+1]) {
                int temp = temp_window[j];
                temp_window[j] = temp_window[j+1];
                temp_window[j+1] = temp;
            }
        }
    }
    *result = temp_window[MAX_WINDOW_SIZE/2];
}



/* 自适应卡尔曼滤波更新 */
static float adaptive_kalman_update(adaptive_kalman_t *kalman, float new_value) {
    // 动态调整过程噪声Q（根据RSSI变化率）
    float delta = fabs(new_value - kalman->prev_estimate);
    kalman->Q = 0.01 + delta * 0.005;  // 变化越大，Q越大
    
    // 动态调整测量噪声R（根据历史误差）
    kalman->R = 0.5 + kalman->prev_error * 0.1;
    
    // 卡尔曼增益计算
    float K = kalman->prev_error / (kalman->prev_error + kalman->R);
    // 当前估计值
    float current_estimate = kalman->prev_estimate + K * (new_value - kalman->prev_estimate);
    // 当前估计误差
    float current_error = (1 - K) * kalman->prev_error + kalman->Q;
    
    // 更新状态
    kalman->prev_estimate = current_estimate;
    kalman->prev_error = current_error;

    
    
    return current_estimate;
}

/* 调整滑动窗口大小（根据信号稳定性） */
static void adjust_window_size(float delta) {
    static float last_rssi = 0;
    static int stable_count = 0;
    unused(last_rssi);
    // 计算RSSI变化率
    float delta_abs = fabs(delta);
    last_rssi = g_rssi_filtered; // 更新最后RSSI值
    
    if (delta_abs < 2.0) {  // 信号稳定（变化<2dBm）
        stable_count++;
        if (stable_count > 5 && MAX_WINDOW_SIZE < 20) {  // 连续5次稳定，增大窗口
            MAX_WINDOW_SIZE++;
            printf("Window size increased to %d\r\n", MAX_WINDOW_SIZE);
        }
    } else {  // 信号波动大
        stable_count = 0;
        if (MAX_WINDOW_SIZE > MIN_WINDOW_SIZE) {  // 连续波动，减小窗口
            MAX_WINDOW_SIZE--;
            printf("Window size decreased to %d\r\n", MAX_WINDOW_SIZE);
        }
    }
}


/* 在线校准路径损耗模型（最小二乘法）*/
void calibrate_path_loss_model(void) 
{
    float sum_x = 0, sum_y = 0, sum_xy = 0, sum_x2 = 0;
    int valid_count = 0;
    
    for (int i = 0; i < CALIB_HISTORY_SIZE; i++) {
        // 强化筛选条件：距离1-8米 + RSSI在合理范围
        if (g_calib_history[i].dist < 1.0f || g_calib_history[i].dist > 8.0f || 
            g_calib_history[i].rssi > RSSI_MAX || g_calib_history[i].rssi < RSSI_MIN) 
            continue;
        
        // 加权：近端数据权重更高（因近端测距更准）
        float weight = 1.0 / g_calib_history[i].dist; 
        float x = log10f(g_calib_history[i].dist);
        float y = -g_calib_history[i].rssi; // RSSI绝对值
        
        sum_x += weight * x;
        sum_y += weight * y;
        sum_xy += weight * x * y;
        sum_x2 += weight * x * x;
        valid_count++;
    }
    
    // 需至少10个高置信度数据点
    if (valid_count < 10) return;
    
    // 最小二乘拟合
    float slope = (valid_count * sum_xy - sum_x * sum_y) / (valid_count * sum_x2 - sum_x * sum_x);
    float intercept = (sum_y - slope * sum_x) / valid_count;
    
    // 约束参数范围（物理合理性）
    n = fmax(1.9, fmin(5, slope / 10.0)); // n ∈ [2.5, 5]
    A = fmax(50, fmin(70, intercept));       // A ∈ [50, 70]
    printf("zxm wudi\r\n");
}



/* 精确距离计算 */
static int calculate_distance(int filtered_rssi) {
    // 确保参数有效
    if (n < 1.0f) n = 3.0f; // 防止除零错误
    
    int rssi_abs = -filtered_rssi;  // 获取RSSI绝对值
    
    // 物理模型：d = 10^((rssi_abs - A)/(10*n))
    float exponent = (rssi_abs - A) / (10.0f * n);
    
    // 异常值保护
    exponent = (exponent < -2.0f) ? -2.0f : (exponent > 2.0f) ? 2.0f : exponent;
    
    float distance = (float)powf(10.0f, exponent);
    
    // 附加条件过滤异常值
    if (distance < 0.1f) distance = 0.1f;
    if (distance > 50.0f) distance = 50.0f;
    
    return distance*100;
}



/*信号衰减遵循对数距离路径损耗模型*/
    /*
     RSSI(d)=P_r(d_0)−10n*lg(d/d0)+X0

     RSSI(d)：距离 d 处的信号强度（dBm），​负值**​（如-70dBm表示信号较弱）
     P_r(d_0)**：参考距离 d_0（通常取1米）处的信号强度（dBm）
     n：路径损耗指数，​取决于环境**​（自由空间≈2，办公室≈3-4，复杂室内≈4-6）
     X_\sigma**：高斯随机噪声（均值为0，标准差σ），反映多径效应、障碍物干扰

     关键公式变形（距离计算）公式为​：
     d=10^((abs(RSSI)-A)/(10*n))
    */

/*用户调用 sle_read_remote_device_rssi(conn_id) 发起 RSSI 读取请求时，触发读取sle_read_sle_rssi_callback回调函数*/
void sle_read_sle_rssi_callback(uint16_t conn_id,int8_t rssi,errcode_t status)
{
    unused(conn_id);
    unused(status);

    
    
    osal_printk("rssi  =%d dbm\r\n",rssi);
    double b = (abs((int8_t)rssi) - 60) / (10.0 * 2); // 浮点除法
    int direct_distance = (int)pow(10.0, b);                    // 幂运算,没有经过滤波后直接得出的距离
     osal_printk("direct_distance=%d\r\n",direct_distance);

    unused(conn_id);
    unused(status);
    
    osal_printk("Raw RSSI = %d dBm\r\n", rssi);

    // 限幅滤波（剔除异常值）
    int rssi_clamped = limit_filter(rssi);
    
    // 更新滑动窗口
    update_rssi_window(rssi_clamped);
    
    // 中值滤波（窗口大小动态调整）
    int rssi_median = 0;
    median_filter(&rssi_median);
    
     // 自适应卡尔曼滤波（动态调整Q/R参数）
    g_rssi_filtered = (int)adaptive_kalman_update(&g_kalman, (float)rssi_median);
    // 确保在合理范围内
    if (g_rssi_filtered > 0) g_rssi_filtered = -g_rssi_filtered; // 确保为负值
    if (g_rssi_filtered > RSSI_MAX) g_rssi_filtered = RSSI_MAX;
    if (g_rssi_filtered < RSSI_MIN) g_rssi_filtered = RSSI_MIN;


    printf("g_rssi_filtered=%d\r\n",g_rssi_filtered);
    rssi_filtered=g_rssi_filtered;

    /*以下是我暴力划分RSSI值的方法，如果不成功请将下方代码删去免得影响滤波系统*/
    
     if((rssi_filtered>=-58)&&(rssi_filtered<=-52))//1m
    {
        rssi_filtered=-60;
    }

    else if((rssi_filtered>=-64)&&(rssi_filtered<=-59))//2m
    {
        rssi_filtered=-68;
    }

    else if((rssi_filtered>=-67)&&(rssi_filtered<=-65))//3m
    {
        rssi_filtered=-70;
    }

     else if((rssi_filtered>=-76)&&(rssi_filtered<=-68))//4m
    {
        rssi_filtered=-73;
    }

   

    else if((rssi_filtered>-85)&&(rssi_filtered<=-77))//5
    {
        rssi_filtered=-75;
    }

   

    
    
    printf("zxm rssi_filtered=%d\r\n",rssi_filtered);

     float d_m;
     double a = (abs((int8_t)rssi_filtered) - 60) / (10.0 * 2); // 浮点除法
      d_m = pow(10.0, a);                    // 幂运算
       int dd;
     dd=d_m*100;
                   

    printf("d_m =%d\r\n",(int)d_m);

     

       
    d = calculate_distance(g_rssi_filtered);
    


    
     // 仅记录合理数据用于校准 (1m-10m)
    if (d > 100 && d < 1000) {
        g_calib_history[g_calib_idx].rssi = g_rssi_filtered;
        g_calib_history[g_calib_idx].dist = d;
        g_calib_idx = (g_calib_idx + 1) % CALIB_HISTORY_SIZE;
    
    }

    printf("CalcParams: rssi=%d, rssi_abs=%d, A=%d, n=%.2f, dist=%dm\n", 
           g_rssi_filtered, -g_rssi_filtered, A, (float)n, d);
    
    // 累积数据用于动态校准和阈值调整
    
    
    g_calib_history[g_calib_idx].rssi = g_rssi_filtered;
    g_calib_history[g_calib_idx].dist = d;
    g_calib_idx = (g_calib_idx + 1) % CALIB_HISTORY_SIZE;

    // 打印调试信息
    printf("Raw RSSI: %d _ Clamped: %d _ Median: %d _ Kalman: %d _ Distance: %d m\r\n",
           rssi, rssi_clamped, rssi_median, g_rssi_filtered, d);

    // 动态调整窗口大小（根据RSSI变化率）
    static float last_rssi = 0;
    float delta = fabs((float)g_rssi_filtered - last_rssi);
    adjust_window_size(delta);
    last_rssi = g_rssi_filtered;

   
    calibrate_path_loss_model();
    Correct_distance=calculate_distance(g_rssi_filtered);
    
    printf("Correct_distance: %d cm (n=%d, A=%d)\r\n", Correct_distance, n, A);

    

     Artificial_Correction_distance=(dd+Correct_distance)/2;
     printf("Artificial_Correction_distance=%d cm\r\n",Artificial_Correction_distance);
     if(((int)d_m==0)&&(Correct_distance>20))
     {
        Correct_distance=Artificial_Correction_distance-20;
     }

     
     

    
     




       if((Correct_distance>=200)&&(Correct_distance<=250)&&(LOCK_state==0))          
          {
            OLED_ClearArea(45,10,10,10);
            sle_server_send_report_by_handle(mag_Send_data1);//向客户端发送解锁指令
            printf("NO LOCK\r");
             OLED_ShowString(30,10,"NO LOCK",OLED_8X16);
             OLED_Update();
            LOCK_state=1;
            
          
          }
        else if((Correct_distance>=400)&&(Correct_distance<=450)&&(LOCK_state==1))
          {
            OLED_ClearArea(1,10,100,20);
            sle_server_send_report_by_handle(mag_Send_data2);//向客户端发送上锁指令
            printf("LOCK\r");
            OLED_ShowString(50,10,"LOCK",OLED_8X16);
             OLED_Update();
            LOCK_state=0;
            
           
          }
        
}

/*注册设备连接回调函数*/
static errcode_t sle_conn_register_cbks(void)
{
    errcode_t ret;
    sle_connection_callbacks_t conn_cbks = {0};
    conn_cbks.connect_state_changed_cb = sle_connect_state_changed_cbk;
    conn_cbks.pair_complete_cb = sle_pair_complete_cbk;
    conn_cbks.read_rssi_cb=sle_read_sle_rssi_callback;
    ret = sle_connection_register_callbacks(&conn_cbks);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] fail :%x\r\n", __FUNCTION__, ret);
        return ret;
    }
    return ERRCODE_SLE_SUCCESS;
}



/* 初始化uuid server */
errcode_t sle_server_init(void)
{
    errcode_t ret;

    /* 使能SLE */
    if (enable_sle() != ERRCODE_SUCC) {
        printf("sle enbale fail !\r\n");
        return ERRCODE_FAIL;
    }

    ret = sle_announce_register_cbks();
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] sle_announce_register_cbks fail :%x\r\n", __FUNCTION__, ret);
        return ret;
    }
    ret = sle_conn_register_cbks();
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] sle_conn_register_cbks fail :%x\r\n", __FUNCTION__, ret);
        return ret;
    }
    ret = sle_ssaps_register_cbks();
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] sle_ssaps_register_cbks fail :%x\r\n", __FUNCTION__, ret);
        return ret;
    }
    ret = sle_server_add();
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] sle_server_add fail :%x\r\n", __FUNCTION__, ret);
        return ret;
    }
    
    
    ret = sle_server_adv_init();//设置广播数据
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] sle_server_adv_init fail :%x\r\n", __FUNCTION__, ret);
        return ret;
    }
    printf("[%s] init ok\r\n", __FUNCTION__);
    return ERRCODE_SLE_SUCCESS;
}