#ifndef GT_COMMON_H
#define GT_COMMON_H
#include "nv.h"
#include "common.h" 
//-----------------------------公共头文件-------------------------------------------//
#include "app_init.h"   //app入口函数库
#include "common_def.h" //std_int
#include "soc_osal.h"   //osal 之类
#include "securec.h"    //memcpy_s 之类
#include <stdio.h>

//-----------------------------低功耗-------------------------------------------//
#include "pm_veto.h"
#include "pm_clock.h"
#include "pm_sleep.h"
//-------------------------------Macro---------------------------------------------//
 
#include "main.h"
#include "sle_common.h"
#include "tcxo.h"
#include <stdlib.h>
#include "upg_common.h"

#include "secret.h"

#define OTA_PER_BAG_SIZE 1500

#define SECRET 1
#define GATEWAY_USRNAME_LEN 13
#define GATEWAY_CLIENTID_LEN 13
#define GATEWAY_PWD_LEN 33
 
typedef struct 
{
    uint8_t userName[GATEWAY_USRNAME_LEN];
    uint8_t clientId[GATEWAY_CLIENTID_LEN];
    uint8_t password[GATEWAY_PWD_LEN];
    /* data */
}gateway_authentication_t;

typedef struct {
    uint8_t addr[6];
} sle_mac_addr_t;


typedef struct 
{
    uint8_t mqtt_ip[50];
    uint8_t mqtt_port[10];
    uint8_t http_ip[50];
}server_info_t;


typedef struct 
{
    uint8_t upg_flag ;
    char* file_size_pos ;
    uint32_t file_size;
    uint8_t OTA_write_in_flag;
}OTA_upg_flag_t;


typedef enum
{
    HTTP_GT_CREATE_OK = 0,
    HTTP_REFLASH_OK = 1,
    HTTP_VERSION = 2
}http_url_t;


typedef enum
{
    DOWN_LIGHT_4_INCH = 1 ,  // 4寸筒灯
    DOWN_LIGHT_6_INCH = 2 ,  // 6寸筒灯
    CEILING_LIGHT = 3 ,      // 吸顶灯
    PANEL_LIGHT   = 4        // 平板灯
}device_type_t;


typedef struct 
{
    int8_t gt_uart_control_group_state;
    int8_t gt_uart_http_post_state;
    uint8_t * gt_uart_json_str;
 
    int8_t gt_uart_finish_flag;
    int8_t gt_uart_SubDevice_Create_State;
    uint8_t gt_uart_http_belong_gateway[SLE_ADDR_LEN];
    uint8_t gt_uart_http_subdevice[SLE_ADDR_LEN];
    uint8_t gt_uart_subdevice[SLE_ADDR_LEN];
    uint8_t gt_mqtt_break;
    OTA_upg_flag_t OTA_upg_flag;
    uint32_t http_get_version;
    uint8_t uni_light_param_flag;
    uint8_t http_version_ready;

    uint8_t fisrt_create_device;

    uint8_t http_ready;

    uint8_t url_state;

    uint8_t gt_uart_gateway_create_finish;

    uint8_t gt_uart_token_reflesh_finish;

    uint8_t gt_uart_server_change;
    ////////////////////////////////////////////////////////
    uint32_t gt_uart_fw_size ;

    uint8_t gt_uart_fw_soft_verison[20];

    uint32_t update_offset;
    
    uint16_t chunk_num;
    
    uint8_t gt_uart_fw_upg_flag;

    int16_t get_chunk_num;

    int16_t last_chunk_num;
     

    uint8_t gt_uart_fw_upg_flag_ready;
    /* data */
}gt_uart_receive_state_t;

extern gateway_authentication_t gateway_authentication ;
extern server_info_t server_info ;
 
extern gt_uart_receive_state_t gt_uart_receive_state ;



extern uint8_t mac_addr[SLE_ADDR_LEN] ;

 

 
#define DEBUG_LOG 1

#define sle_print(fmt, args...)                 \
    do                                          \
    {                                           \
        if (DEBUG_LOG == 1)                     \
        {                                       \
        osal_printk(fmt, ##args);               \
        }                                       \
    } while (0)



#define CLIENT_EVENT_MASK 0x01
extern osal_event g_app_client_event;


void generate_random_mac(uint8_t *mac_addr);

void set_sle_mac_nv(sle_mac_t *sle_mac_addr);

void get_sle_mac_nv(sle_mac_t *sle_mac_addr);


extern uint8_t L610_INIT_FLAG;

extern uint8_t mac_addr[SLE_ADDR_LEN];

extern uint32_t g_version;
#endif