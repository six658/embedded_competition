#ifndef GT_COMMON_H
#define GT_COMMON_H
//-----------------------------公共头文件-------------------------------------------//
#include "app_init.h"   //app入口函数库
#include "common_def.h" //std_int
#include "soc_osal.h"   //osal 之类
#include "securec.h"    //memcpy_s 之类
#include <stdio.h>
#include "sle_uart.h"
#include "cJSON.h"
#include "sle_common.h"
#include "nv_data.h"
#include "Queue.h"
#include "component.h"
#include "OTA.h"

#define SECRET 1



/**************状态码******************/
typedef enum
{
    TIMEOVER = 0,
    RECEIVE_SUCCESS = 1,
    HTTPCONNECT_FAIL = 2,
    HTTPCONNECT_SUCCESS = 3
}overtime_checker_t;

typedef enum
{
    UNEXPECT = 0,
    EXPECRT = 1
}uart_send_return_t;

typedef struct 
{
    uint8_t mqtt_ip[50];
    uint8_t mqtt_port[10];
}mqtt_info_t;


#define OTA_PER_BAG_SIZE 1500
typedef struct 
{
    uint32_t fw_size;
    uint32_t fw_offset;
    uint8_t fw_version[20];
    uint16_t fw_chunk_num;
    uint16_t last_fw_chunk_num;
    uint8_t chunk_num_repeat_times;
    /* data */
}g_ota_param_t;


typedef enum
{
    UART_NO_ACT = 0,
    UART_LIGHT_CONTROL = 1,
    UART_SERVER_CHANGE = 2,
    UART_MQTT_BREAK = 3 ,
    UART_FW_INFO  = 4,
    UART_FW_DOWMLOAD = 5,
    UART_DEVICE_DELETE = 6,
}g_uart_event_t;

typedef enum
{
    GATEWAY_START = 0,
    GATEWAY_MQTT_READY = 1,
    GATEWAY_SLE_CLIENT_ENABLE = 2 
}g_gateway_status_t;



/*参数结构体*/

#define LIGHT_MODE_SIZE 1
#define SOMEBODY_BRIGHTNESS_SIZE 1
#define NOBODY_BRIGHTNESS_SIZE 1
#define LIGHT_OFF_BRIGHTNESS_SIZE 1

#define LIGHT_DELAY_TIME_SIZE 1
#define CHANGE_LIGHT_TIME_SIZE 2  
#define LIGHT_ON_TIME_SIZE 2  // 5~ 65535
#define LIGHT_OFF_TIME_SIZE 2 // 5~ 65535
#define FIXED_BRIGHTNESS_SIZE 1
typedef struct {
    uint8_t somebody_Brightness[SOMEBODY_BRIGHTNESS_SIZE];    //有人亮度
    uint8_t nobody_Brightness[NOBODY_BRIGHTNESS_SIZE];        //无人亮度
    uint8_t fixed_Brightness[FIXED_BRIGHTNESS_SIZE];          //固定亮度
    uint8_t light_off_Brightness[LIGHT_OFF_BRIGHTNESS_SIZE];  //关灯亮度
    uint8_t light_on_time[LIGHT_ON_TIME_SIZE];                //亮灯时延
    uint8_t light_off_time[LIGHT_OFF_TIME_SIZE];              //灭灯延时
    uint8_t change_light_time[CHANGE_LIGHT_TIME_SIZE];        //渐变时间
    uint8_t light_mode[LIGHT_MODE_SIZE];                       //灯模式
} gt_uart_light_param_t;

typedef struct {
    gt_uart_light_param_t light_param;
    uint8_t group_1[SLE_ADDR_LEN];
    uint8_t group_2[SLE_ADDR_LEN];
    uint8_t tx_power;
    uint8_t share_count;
    int8_t  floor_id;
    uint8_t energy[8];
    uint8_t oral_energy[8];
    uint8_t is_open_off_light_time;
    uint8_t is_share;
    uint8_t is_online;
    uint8_t realtime_Brightness;
    uint8_t light_soft_version[3];
} sle_meshing_msg_t;


typedef struct 
{
    gt_uart_light_param_t light_param;
    uint8_t lightMode[LIGHT_MODE_SIZE]; 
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

typedef struct {
    uint8_t control_id[SLE_ADDR_LEN];
    gt_uart_light_param_t light_param;
} gt_uart_light_control_t;




/**************全局变量****************/
extern uint8_t g_mac_addr[SLE_ADDR_LEN];

extern g_gateway_status_t g_gateway_status;
extern gateway_authentication_t gateway_authentication ;
extern server_info_t server_info ;
extern soft_version_t soft_version;
extern mqtt_info_t mqtt_info;
extern Queue gt_queue_device_mac ; 


extern uint32_t g_announce_version;
extern char middleware_ip[];
extern char organization_id_str[];
extern char profileId_sub[];
extern char deviceProfileId_sub[];
extern char device_prefix_sub[];
extern char device_profile_id_GT[];
extern char profile_id_GT[];

extern uint8_t mqtt_ip[50];
extern uint8_t mqtt_port[10];

extern g_ota_param_t g_ota_param;

//串口下发事件
extern g_uart_event_t g_uart_event;


uint8_t overtime_checker(uint8_t * check_status,uint8_t normal_status,uint32_t timeout );


#endif