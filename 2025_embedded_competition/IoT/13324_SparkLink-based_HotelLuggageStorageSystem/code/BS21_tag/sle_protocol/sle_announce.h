#ifndef SLE_ANNOUNCE_H
#define SLE_ANNOUNCE_H
  
#include "sle_common.h"
#include "app_init.h"
#include "systick.h"

#include "los_memory.h"
#include "securec.h"
#include "stdint.h"
#include "soc_osal.h"

#include "sle_device_discovery.h"
#include "sle_errcode.h"
#include "sle_connection_manager.h"
#include "timer.h"

 
#include "gt_common.h"

#include "main.h"


#define SLE_ADV_DATA_LEN_MAX 251
#define SLE_MESH_PAYLOAD_MAX_LEN 220
#define SLE_ADV_INTERVAL_MIN_DEFAULT 0xc8
#define SLE_ADV_INTERVAL_MAX_DEFAULT 0xc8
#define SLE_ADV_TX_POWER_DEFAULT 0x06
#define SLE_ADV_HANDLE_DEFAULT 0x01
#define SLE_ANNOUNCE_DATA_QUEUE_SIZE 20
#define SLE_ANNOUNCE_TIME_US_DEFAULT 2500000
#define SLE_ANNOUMCE_FREQUENCY_DEFAULT 10
#define SLE_ANNOUNCE_MIN_PRIORITY 4
#define SLE_TIMER2_HANDLE_MAX_NUM 4
#define SLE_SEEK_DATA_QUEUE_SIZE 20
#define SLE_SEEK_RESULT_DATA_LEN 18
#define SLE_INIT_WAIT_TIME 10000000

#define Company_ID_LEN 1
#define Device_type_LEN 1
#define TTL_LEN 1
#define Message_Flag_LEN 1
#define Version_LEN 4
#define Reset_time_LEN 2
 
 
/**
 * @if Eng
 * @brief Definitaion of BLE ADV Channel mapping.
 * @else
 * @brief SLE 广播信道映射。
 * @endif
 */
typedef enum
{
    SLE_ADV_CHANNEL_MAP_77 = 0x01,
    SLE_ADV_CHANNEL_MAP_78 = 0x02,
    SLE_ADV_CHANNEL_MAP_79 = 0x04,
    SLE_ADV_CHANNEL_MAP_DEFAULT = 0x07
} sle_adv_channel_map;

typedef struct
{
    uint8_t Company_ID[Company_ID_LEN];
    uint8_t Device_type[Device_type_LEN];
    uint8_t Source_address[SLE_ADDR_LEN];
    uint8_t Destination_address[SLE_ADDR_LEN];
    uint8_t TTL[TTL_LEN];
    uint8_t Message_Flag[Message_Flag_LEN];
    uint8_t Version[Version_LEN];
    uint8_t Reset_time[Reset_time_LEN];
} sle_mesh_comm_value_t;

typedef struct 
{
 
    uint8_t group_1[SLE_ADDR_LEN];
    uint8_t group_2[SLE_ADDR_LEN];
    uint8_t tx_power;
    uint8_t share_count;
}sle_meshing_payload_t;


typedef struct
{
    uint8_t Gateway_mac_addr[SLE_ADDR_LEN];
    uint8_t mesh_TTL;
} sle_meshing_reback_t;



typedef enum
{
    SLE_UART_MESH_COMPANY_ID_Default = 0x02   /* 默认公司ID*/
} sle_mesh_company_ID_t;

typedef enum
{
    SLE_UART_MESH_DEVICE_TYPE_Led = 0x01 /* LED灯 */
} sle_mesh_device_type_t;

typedef enum
{
    SLE_UART_MESH_MESSAGE_FLAG_default = 0x00,           /* 默认消息标志*/
    SLE_UART_MESH_MESSAGE_FLAG_LED_configuration = 0x01, /* 灯的配置信息 */
    SLE_UART_MESH_MESSAGE_FLAG_Power = 0x02,             /* 节能数据上报 */
    SLE_UART_MESH_MESSAGE_FLAG_INMESH_ASK = 0x79,        /* 入网请求 */
    SLE_UART_MESH_MESSAGE_FLAG_INMESH_RESPONSE = 0x81,   /* 入网反馈 */
 
 
} sle_mesh_message_flag_t;
typedef enum
{
    SLE_UART_MESH_TTL_1 = 0x01,
    SLE_UART_MESH_TTL_2 = 0x02,
    SLE_UART_MESH_TTL_3 = 0x03,
    SLE_UART_MESH_TTL_4 = 0x04,
    SLE_UART_MESH_TTL_5 = 0x05,
    SLE_UART_MESH_TTL_6 = 0x06,
    SLE_UART_MESH_TTL_127 = 127,

} sle_mesh_TTL_t;

typedef enum
{
    SLE_UART_MESH_VERSION_DEFAULT = 0X00
} sle_mesh_version_t;








errcode_t sle_mesh_set_broadcast_announce_param(uint8_t sle_adv_handle, uint32_t sle_adv_interval_min, uint32_t sle_adv_interval_max, int8_t sle_adv_tx_power);
errcode_t sle_mesh_set_unicast_announce_param(uint8_t sle_adv_handle, uint32_t sle_adv_interval_min, uint32_t sle_adv_interval_max, int8_t sle_adv_tx_power, uint8_t *sle_mesh_peer_addr);
errcode_t sle_mesh_set_announce_data(uint8_t sle_adv_handle, sle_mesh_comm_value_t *sle_mesh_comm_value, uint8_t *payload , uint8_t payload_len);
void sle_mesh_announce_default_data(uint8_t sle_adv_handle);
void sle_mesh_unicast_announce_start(uint8_t sle_adv_handle, uint8_t sle_adv_interval_time, uint8_t *sle_mesh_peer_addr, sle_mesh_comm_value_t *sle_mesh_comm_value, uint8_t *payload);
void sle_mesh_boardcast_announce_start(uint8_t sle_adv_handle, uint8_t sle_adv_interval_time, sle_mesh_comm_value_t *sle_mesh_comm_value, uint8_t *payload ,uint8_t payload_len);
void sle_mesh_stop_announce(uint8_t sle_adv_handle);
uint8_t sle_mesh_get_adv_interval_time(uint32_t time_us, uint8_t frequency);
 


#endif