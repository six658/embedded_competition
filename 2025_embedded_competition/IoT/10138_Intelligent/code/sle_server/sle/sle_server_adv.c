
#include "securec.h"
#include "errcode.h"
#include "osal_addr.h"
#include "product.h"
#include "sle_common.h"
#include "sle_server.h"
#include "sle_device_discovery.h"
#include "sle_errcode.h"
#include "osal_debug.h"
#include "osal_task.h"
#include "string.h"
#include "sle_server_adv.h"

#include "app_init.h"

#include "cmsis_os2.h"


/* sle device name */
#define NAME_MAX_LENGTH 9
/* 连接调度间隔12.5ms，单位125us */
#define SLE_CONN_INTV_MIN_DEFAULT 0x32
/* 连接调度间隔12.5ms，单位125us */
#define SLE_CONN_INTV_MAX_DEFAULT 0x32
/* 连接调度间隔25ms，单位125us */
#define SLE_ADV_INTERVAL_MIN_DEFAULT 0xC8
/* 连接调度间隔25ms，单位125us */
#define SLE_ADV_INTERVAL_MAX_DEFAULT 0xC8
/* 超时时间5000ms，单位10ms */
#define SLE_CONN_SUPERVISION_TIMEOUT_DEFAULT 0x1F4
/* 超时时间4990ms，单位10ms */
#define SLE_CONN_MAX_LATENCY 0x1F3
/* 广播发送功率 */
#define SLE_ADV_TX_POWER 20
/* 广播ID */
#define SLE_ADV_HANDLE_DEFAULT 1
/* 最大广播数据长度 */
#define SLE_ADV_DATA_LEN_MAX 251
/* 广播名称 */
static uint8_t g_sle_local_name[NAME_MAX_LENGTH] = "sle_test";//如果需要星闪设备进行连接，需要将设备名称改位sle_test,只有和客户端的设置的相同才能进行星闪连接，如果只是广播数据可以设置成别的

uint8_t anounce_data_flag;    //用该标志位来选择广播的内容

static float g_longitude = 0.0;  // 经度
static float g_latitude = 0.0;   // 纬度


/*用来存储行车状态，如超车，变道，或者车辆事故时通过广播将行车状态广播给附近车辆的星闪设备，让他们提前知道道路上的交通状况*/


static uint8_t g_sle_car_data_right[4]={0xAA,0xA1,0xA2,0xA5};   //广播向右变道意图

static uint8_t g_sle_car_data_left[4]={0xAA,0xA1,0xA3,0xA5};   //广播向左变道意图

static uint8_t g_sle_car_data_overtake[4]={0xAA,0xA1,0xA4,0xA5};   //广播超车意图

static uint8_t g_sle_car_data_help[4]={0xAA,0xA1,0xA5,0xA5};       //广播车辆意外求助信息


static char g_emergency_phone[20] = "+8613189941518"; // 预设电话号码



void set_emergency_phone(const char* phone) {
    if (strlen(phone) >= sizeof(g_emergency_phone)) {
        printf("[ERROR] CALL TIME! 最大支持%d字符\n", sizeof(g_emergency_phone)-1);
        return;
    }
    strcpy(g_emergency_phone, phone);
    printf("[SUCCESS] CALL UPDATA: %s\n", phone);
}

void set_location(float longitude, float latitude) {
    g_longitude = longitude;
    g_latitude = latitude;
}

static uint16_t sle_set_adv_car_state(uint8_t *adv_data, uint16_t max_len) {
    uint8_t index = 0;
    const uint8_t manufacturer_id[2] = {0x77, 0x02}; // 厂商ID
    const uint8_t base_data_len = 4;                 // 基础标识长度

    /* 1. 公共头部构造 */
    if ((max_len - index) < 7) { // 基础空间检查 (7B = 1B长度+1B类型+2B厂商ID+4B状态)
        printf("[%s] 空间不足! 需7字节, 剩余%d字节\n", __FUNCTION__, max_len-index);
        return 0;
    }
    adv_data[index++] = 7; // 后续数据总长度
    adv_data[index++] = SLE_ADV_DATA_TYPE_MANUFACTURER_SPECIFIC_DATA;
    memcpy(&adv_data[index], manufacturer_id, 2);
    index += 2;

    /* 2. 写入车辆状态 */
    switch(anounce_data_flag) {
        case 1: // 右转
            memcpy(&adv_data[index], g_sle_car_data_right, base_data_len);
            index += base_data_len;
            break;
        case 2: // 左转
            memcpy(&adv_data[index], g_sle_car_data_left, base_data_len);
            index += base_data_len;
            anounce_data_flag = 0;
            break;
        case 3: // 超车
            memcpy(&adv_data[index], g_sle_car_data_overtake, base_data_len);
            index += base_data_len;
            anounce_data_flag = 0;
            break;
         case 4: { // 求救（添加电话和定位信息）
        uint8_t phone_len = strlen(g_emergency_phone);
        uint8_t location_data[8]; // 存储经纬度(各4字节)
        
        // 将浮点数转换为字节数组
        memcpy(location_data, &g_longitude, 4);
        memcpy(location_data + 4, &g_latitude, 4);
        
        // 计算所需空间: 基础7B + 电话(2+phone_len) + 定位(2+8)
        uint16_t required_space = 7 + 2 + phone_len + 2 + 8;

        if ((max_len - index) < required_space) {
            printf("[WARN] Space insufficient! Required %dB, available %dB\n", 
                  required_space, max_len-index);
            // 仅广播基础求救标识
            memcpy(&adv_data[index], g_sle_car_data_help, base_data_len);
            index += base_data_len;
        } else {
            // 写入求救标识
            memcpy(&adv_data[index], g_sle_car_data_help, base_data_len);
            index += base_data_len;

            // 添加电话 (TLV格式)
            adv_data[index++] = 0x02;          // T: 电话类型
            adv_data[index++] = phone_len;      // L: 长度
            memcpy(&adv_data[index], g_emergency_phone, phone_len);
            index += phone_len;
            
            // 添加定位 (TLV格式)
            adv_data[index++] = 0x03;          // T: 定位类型
            adv_data[index++] = 8;             // L: 8字节(经度4+纬度4)
            memcpy(&adv_data[index], location_data, 8);
            index += 8;
            
            printf("Broadcast HELP with phone: %s, location: long=%.6f, lat=%.6f\n", 
                  g_emergency_phone, g_longitude, g_latitude);
        }
        break;
    }
        default: // 无状态
            break;
    }
    return index;
}





static uint16_t sle_set_adv_local_name(uint8_t *adv_data, uint16_t max_len)
{
    errno_t ret;
    uint8_t index = 0;

    uint8_t *local_name = g_sle_local_name;
    uint8_t local_name_len = sizeof(g_sle_local_name) - 1;
    printf("[%s] local_name_len = %d\r\n", __FUNCTION__, local_name_len);
    printf("[%s] local_name: ", __FUNCTION__);
    for (uint8_t i = 0; i < local_name_len; i++) {
        printf("0x%02x ", local_name[i]);
    }
    printf("\r\n");
    adv_data[index++] = local_name_len + 1;
    adv_data[index++] = SLE_ADV_DATA_TYPE_COMPLETE_LOCAL_NAME;
    ret = memcpy_s(&adv_data[index], max_len - index, local_name, local_name_len);
    if (ret != EOK) {
        printf("[%s] memcpy fail\r\n", __FUNCTION__);
        return 0;
    }
    return (uint16_t)index + local_name_len;
}

/*功能：设置广播核心数据（发现级别和访问模式）。*/
static uint16_t sle_set_adv_data(uint8_t *adv_data)
{
    size_t len = 0;
    uint16_t idx = 0;
    errno_t ret = 0;

    len = sizeof(struct sle_adv_common_value);
    struct sle_adv_common_value adv_disc_level = {
        .length = len - 1,
        .type = SLE_ADV_DATA_TYPE_DISCOVERY_LEVEL,
        .value = SLE_ANNOUNCE_LEVEL_NORMAL,
    };
    ret = memcpy_s(&adv_data[idx], SLE_ADV_DATA_LEN_MAX - idx, &adv_disc_level, len);
    if (ret != EOK) {
        printf("[%s] adv_disc_level memcpy fail\r\n", __FUNCTION__);
        return 0;
    }
    idx += len;

    len = sizeof(struct sle_adv_common_value);
    struct sle_adv_common_value adv_access_mode = {
        .length = len - 1,
        .type = SLE_ADV_DATA_TYPE_ACCESS_MODE,
        .value = 0,
    };
  
    ret = memcpy_s(&adv_data[idx], SLE_ADV_DATA_LEN_MAX - idx, &adv_access_mode, len);
    if (ret != EOK) {
        printf("[%s] adv_access_mode memcpy fail\r\n", __FUNCTION__);
        return 0;
    }
    idx += len;

    return idx;
}



/*功能：生成扫描响应数据（当其他设备主动扫描时返回）。*/
/*
广播数据包结构：
星闪的扫描响应数据由多个 ​AD Structure（广播数据单元）​ 组成，每个单元包含
| Length (1B) | Type (1B) | Value (N B) |
*/
static uint16_t sle_set_scan_response_data(uint8_t *scan_rsp_data)
{

    /*1号注释
         can_rsp_data_len** 是结构体 sle_adv_common_value 的总大小（包括 Length、Type、Value）。假设结构体大小为 3 字节（Length 1字节 + Type 1字节 + Value 1字节），则：
        .length = 3 - 1 = 2，表示后续 Type 和 Value 字段的总字节数为 2（Type 占 1 字节，Value 占 1 字节）。
        这种设计确保接收方能正确解析：Length 字段告诉解析器“后续还有多少字节数据需读取”。
        如果不减 1，Length 字段会错误地包含自身，导致数据包格式错误或解析失败。
    */


   /*2号注释
       索引更新原理
         ​**idx += scan_rsp_data_len：
           scan_rsp_data_len 表示已写入数据的长度**​（例如发射功率结构体 tx_power_level 的长度）。
           通过累加 idx，将缓冲区指针移动到当前数据的末尾，为后续数据追加预留空间。
           示例：若前一步写入 tx_power_level 占 3 字节（Length 1字节 + Type 1字节 + Value 1字节），则 idx 增加 3。
   */



    uint16_t idx = 0;
    errno_t ret;
    size_t scan_rsp_data_len = sizeof(struct sle_adv_common_value);

    printf("app sle_set_scan_response_data\r\n");


    struct sle_adv_common_value tx_power_level = {
        .length = scan_rsp_data_len - 1,                 //见上面1号注释
        .type = SLE_ADV_DATA_TYPE_TX_POWER_LEVEL,       //标识数据类型（如设备名称、发射功率等）。
        .value = SLE_ADV_TX_POWER,                      //具体的数据内容。
    };
    ret = memcpy_s(scan_rsp_data, SLE_ADV_DATA_LEN_MAX, &tx_power_level, scan_rsp_data_len);//作用是 ​安全地将发射功率数据（tx_power_level）复制到扫描响应数据缓冲区（scan_rsp_data）中
    if (ret != EOK) {
        printf("[%s] scan response data memcpy fail\r\n", __FUNCTION__);
        return 0;
    }
    idx += scan_rsp_data_len;                             //见上面2号注释

    /* set local name */
    idx += sle_set_adv_local_name(&scan_rsp_data[idx], SLE_ADV_DATA_LEN_MAX - idx);   //该函数将设备名称（如 g_sle_local_name = "sle_test"）按协议格式写入缓冲区,将设备名称的长度累加到总索引 idx，使 idx 指向整个扫描响应数据的末尾。
    idx += sle_set_adv_car_state(&scan_rsp_data[idx], SLE_ADV_DATA_LEN_MAX - idx);   //该函数将设备名称（如 g_sle_local_name = "sle_test"）按协议格式写入缓冲区,将设备名称的长度累加到总索引 idx，使 idx 指向整个扫描响应数据的末尾。

    return idx;                                             //返回实际写入的数据长度
}

static int sle_set_default_announce_param(void)
{
    errno_t ret;
    sle_announce_param_t param = {0};
    uint8_t index;
    unsigned char local_addr[SLE_ADDR_LEN] = {0x01, 0x05, 0x07, 0x04, 0x08, 0x06};
    param.announce_mode = SLE_ANNOUNCE_MODE_CONNECTABLE_SCANABLE;
    param.announce_handle = SLE_ADV_HANDLE_DEFAULT;
    param.announce_gt_role = SLE_ANNOUNCE_ROLE_T_CAN_NEGO;
    param.announce_level = SLE_ANNOUNCE_LEVEL_NORMAL;
    param.announce_channel_map = SLE_ADV_CHANNEL_MAP_DEFAULT;
    param.announce_interval_min = SLE_ADV_INTERVAL_MIN_DEFAULT;
    param.announce_interval_max = SLE_ADV_INTERVAL_MAX_DEFAULT;
    param.conn_interval_min = SLE_CONN_INTV_MIN_DEFAULT;
    param.conn_interval_max = SLE_CONN_INTV_MAX_DEFAULT;
    param.conn_max_latency = SLE_CONN_MAX_LATENCY;
    param.conn_supervision_timeout = SLE_CONN_SUPERVISION_TIMEOUT_DEFAULT;
    param.announce_tx_power = SLE_ADV_TX_POWER;
    param.own_addr.type = 0;
   
    ret = memcpy_s(param.own_addr.addr, SLE_ADDR_LEN, local_addr, SLE_ADDR_LEN);
    if (ret != EOK) {
        printf("[%s] data memcpy fail\r\n", __FUNCTION__);
        return 0;
    }
    printf("[%s] sle_local addr: ", __FUNCTION__);
    for (index = 0; index < SLE_ADDR_LEN; index++) {
        printf("0x%02x ", param.own_addr.addr[index]);
    }
    printf("\r\n");
    return sle_set_announce_param(param.announce_handle, &param);
}



/*星闪（SLE）设备广播功能的核心实现，主要广播两类数据：​广播数据（Advertising Data）​ 和 ​扫描响应数据（Scan Response Data）​。*/
static int sle_set_default_announce_data(void)
{
    errcode_t ret;
    uint8_t announce_data_len = 0;
    uint8_t seek_data_len = 0;
    sle_announce_data_t data = {0};
    uint8_t adv_handle = SLE_ADV_HANDLE_DEFAULT;
    uint8_t announce_data[SLE_ADV_DATA_LEN_MAX] = {0};
    uint8_t seek_rsp_data[SLE_ADV_DATA_LEN_MAX] = {0};
    uint8_t data_index = 0;

    announce_data_len = sle_set_adv_data(announce_data);       //通过 sle_set_adv_data() 函数生成广播数据
    data.announce_data = announce_data;
    data.announce_data_len = announce_data_len;

    printf("[%s] data.announce_data_len = %d\r\n", __FUNCTION__, data.announce_data_len);
    printf("[%s] data.announce_data: ", __FUNCTION__);
    for (data_index = 0; data_index < data.announce_data_len; data_index++) {
        printf("0x%02x ", data.announce_data[data_index]);
    }
    printf("\r\n");

    seek_data_len = sle_set_scan_response_data(seek_rsp_data);   //通过 sle_set_scan_response_data() 函数生成扫描响应数据
    data.seek_rsp_data = seek_rsp_data;
    data.seek_rsp_data_len = seek_data_len;

    printf("[%s] data.seek_rsp_data_len = %d\r\n", __FUNCTION__, data.seek_rsp_data_len);
    printf("[%s] data.seek_rsp_data: ", __FUNCTION__);
    for (data_index = 0; data_index < data.seek_rsp_data_len; data_index++) {
        printf("0x%02x ", data.seek_rsp_data[data_index]);
    }
    printf("\r\n");
    printf("sle_set_default_announce_data\r\n");

    ret = sle_set_announce_data(adv_handle, &data);
    if (ret == ERRCODE_SLE_SUCCESS) {
        printf("[%s] set announce data success.\r\n", __FUNCTION__);
    } else {
        printf("[%s] set adv param fail.\r\n", __FUNCTION__);
    }
    return ERRCODE_SLE_SUCCESS;
}

static void sle_announce_enable_cbk(uint32_t announce_id, errcode_t status)
{
    printf("[%s]  id:%02x, state:%x\r\n", __FUNCTION__, announce_id, status);
    //osDelay(50);
   //sle_stop_announce(1);
   printf("sle_announce_enable_cbk\r\n");
   
}

static void sle_announce_disable_cbk(uint32_t announce_id, errcode_t status)
{
    printf("[%s] id:%02x, state:%x\r\n", __FUNCTION__, announce_id, status);
}

static void sle_announce_terminal_cbk(uint32_t announce_id)
{
    printf("[%s] id:%02x\r\n", __FUNCTION__, announce_id);
}




/*注册设备公开回调函数。*/
errcode_t sle_announce_register_cbks(void)
{
    errcode_t ret = 0;
    sle_announce_seek_callbacks_t seek_cbks = {0};
    seek_cbks.announce_enable_cb = sle_announce_enable_cbk;
    seek_cbks.announce_disable_cb = sle_announce_disable_cbk;
    seek_cbks.announce_terminal_cb = sle_announce_terminal_cbk;
    ret = sle_announce_seek_register_callbacks(&seek_cbks);//注册设备公开回调函数。
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] fail :%x\r\n", __FUNCTION__, ret);
        return ret;
    }
    return ERRCODE_SLE_SUCCESS;
}

void sle_anounce_star(void)
{
    errcode_t ret;
    ret = sle_start_announce(1);
        if (ret != ERRCODE_SLE_SUCCESS) 
        printf("[%s] 1fail :%x\r\n", __FUNCTION__, ret);
}


errcode_t sle_server_adv_init(void)
{
    errcode_t ret;
    sle_set_default_announce_param();                      //设置默认参数
    sle_set_default_announce_data();                       //设置广播数据
    printf("chaojizhuxiaoming\r\n");


    ret = sle_start_announce(SLE_ADV_HANDLE_DEFAULT);
        if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] fail :%x\r\n", __FUNCTION__, ret);
       
      
        return ret;
        }

    
    return ERRCODE_SLE_SUCCESS;
}






errcode_t update_adv_data(uint8_t car_state_flag) {
    // 1. 设置新状态标志
    anounce_data_flag = car_state_flag;
    printf("anounce_data_flag=%d/r/n",anounce_data_flag);
    sle_set_default_announce_param();                      //设置默认参数
    sle_set_default_announce_data();                       //设置广播数据
    printf("update_adv_data\r\n");
   
    return ERRCODE_SLE_SUCCESS;
}
