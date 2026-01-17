
#ifndef SLE_SERVER_ADV_H
#define SLE_SERVER_ADV_H

//==============================================================================
// 宏定义
//==============================================================================
#define SLE_ADV_HANDLE_BUTTON           4               // 按钮广播句柄
#define SLE_ADV_HANDLE_LED              5               // LED广播句柄

//==============================================================================
// 类型定义
//==============================================================================
/**
 * @brief SLE广播通用值结构体
 */
typedef struct sle_adv_common_value {
    uint8_t type;                                       // 类型
    uint8_t length;                                     // 长度
    uint8_t value;                                      // 值
} le_adv_common_t;

/**
 * @brief SLE广播信道枚举
 */
typedef enum sle_adv_channel {
    SLE_ADV_CHANNEL_MAP_77          = 0x01,             // 广播信道77
    SLE_ADV_CHANNEL_MAP_78          = 0x02,             // 广播信道78
    SLE_ADV_CHANNEL_MAP_79          = 0x04,             // 广播信道79
    SLE_ADV_CHANNEL_MAP_DEFAULT     = 0x07              // 默认广播信道
} sle_adv_channel_map_t;

/**
 * @brief SLE广播数据类型枚举
 */
typedef enum sle_adv_data {
    SLE_ADV_DATA_TYPE_DISCOVERY_LEVEL                              = 0x01,   // 发现等级
    SLE_ADV_DATA_TYPE_ACCESS_MODE                                  = 0x02,   // 接入层能力
    SLE_ADV_DATA_TYPE_SERVICE_DATA_16BIT_UUID                      = 0x03,   // 标准服务数据信息
    SLE_ADV_DATA_TYPE_SERVICE_DATA_128BIT_UUID                     = 0x04,   // 自定义服务数据信息
    SLE_ADV_DATA_TYPE_COMPLETE_LIST_OF_16BIT_SERVICE_UUIDS         = 0x05,   // 完整标准服务标识列表
    SLE_ADV_DATA_TYPE_COMPLETE_LIST_OF_128BIT_SERVICE_UUIDS        = 0x06,   // 完整自定义服务标识列表
    SLE_ADV_DATA_TYPE_INCOMPLETE_LIST_OF_16BIT_SERVICE_UUIDS       = 0x07,   // 部分标准服务标识列表
    SLE_ADV_DATA_TYPE_INCOMPLETE_LIST_OF_128BIT_SERVICE_UUIDS      = 0x08,   // 部分自定义服务标识列表
    SLE_ADV_DATA_TYPE_SERVICE_STRUCTURE_HASH_VALUE                 = 0x09,   // 服务结构散列值
    SLE_ADV_DATA_TYPE_SHORTENED_LOCAL_NAME                         = 0x0A,   // 设备缩写本地名称
    SLE_ADV_DATA_TYPE_COMPLETE_LOCAL_NAME                          = 0x0B,   // 设备完整本地名称
    SLE_ADV_DATA_TYPE_TX_POWER_LEVEL                               = 0x0C,   // 广播发送功率
    SLE_ADV_DATA_TYPE_SLB_COMMUNICATION_DOMAIN                     = 0x0D,   // SLB通信域域名
    SLE_ADV_DATA_TYPE_SLB_MEDIA_ACCESS_LAYER_ID                    = 0x0E,   // SLB媒体接入层标识
    SLE_ADV_DATA_TYPE_EXTENDED                                     = 0xFE,   // 数据类型扩展
    SLE_ADV_DATA_TYPE_MANUFACTURER_SPECIFIC_DATA                   = 0xFF    // 厂商自定义信息
} sle_adv_data_type;

//==============================================================================
// 函数声明
//==============================================================================
/**
 * @brief 注册SLE设备管理回调函数
 * @return ERRCODE_SUCC 成功，其他值失败
 */
errcode_t sle_dev_register_cbks(void);

/**
 * @brief 初始化SLE UART服务器广播
 * @return ERRCODE_SUCC 成功，其他值失败
 */
errcode_t sle_uart_server_adv_init(void);

/**
 * @brief 注册SLE UART广播回调函数
 * @return ERRCODE_SUCC 成功，其他值失败
 */
errcode_t sle_uart_announce_register_cbks(void);

/**
 * @brief 设置按钮打开广播数据
 * @return 0 成功，其他值失败
 */
int sle_set_button_open_announce_data(void);

/**
 * @brief 设置按钮关闭广播数据
 * @return 0 成功，其他值失败
 */
int sle_set_button_close_announce_data(void);

/**
 * @brief 设置LED提升广播数据
 * @return 0 成功，其他值失败
 */
int sle_set_led_up_announce_data(void);

/**
 * @brief 设置LED降低广播数据
 * @return 0 成功，其他值失败
 */
int sle_set_led_down_announce_data(void);

#endif