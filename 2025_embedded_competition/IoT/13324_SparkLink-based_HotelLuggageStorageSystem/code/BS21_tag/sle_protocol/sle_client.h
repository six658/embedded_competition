/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2022. All rights reserved.
 *
 * Description: SLE private service register sample of client.
 */

/**
 * @defgroup SLE UUID CLIENT API
 * @ingroup
 * @{
 */

#ifndef SLE_CLIENT_H
#define SLE_CLIENT_H
#include "app_init.h"
#include "systick.h"
#include "tcxo.h"
#include "los_memory.h"
#include "securec.h"

#include "soc_osal.h"
#include "sle_device_discovery.h"
#include "sle_connection_manager.h"
#include "sle_ssap_client.h"
#include "sle_announce.h"
#include "sle_component.h"
#include "gt_common.h"

#include "main.h"

#undef THIS_FILE_ID
#define THIS_FILE_ID BTH_GLE_SAMPLE_UUID_CLIENT

#define SLE_MTU_SIZE_DEFAULT 512
#define SLE_SEEK_INTERVAL_DEFAULT 200
#define SLE_SEEK_WINDOW_DEFAULT 200
#define UUID_16BIT_LEN 2
#define UUID_128BIT_LEN 16
#define RECV_PKT_CNT 1000
#define SLE_SPEED_HUNDRED 100 /* 100  */
#define SPEED_DEFAULT_CONN_INTERVAL 0x09
#define SPEED_DEFAULT_TIMEOUT_MULTIPLIER 0x1f4
#define SPEED_DEFAULT_SCAN_INTERVAL 400
#define SPEED_DEFAULT_SCAN_WINDOW 20

#define SLE_CLIENT_DATA_QUEUE_SIZE 20



/**
 * @if Eng
 * @brief  sle start scan.
 * @attention  NULL
 * @retval ERRCODE_SLE_SUCCESS    Excute successfully
 * @retval ERRCODE_SLE_FAIL       Execute fail
 * @par Dependency:
 * @li NULL
 * @else
 * @brief  sle启动扫描。
 * @attention  NULL
 * @retval ERRCODE_SLE_SUCCESS    执行成功
 * @retval ERRCODE_SLE_FAIL       执行失败
 * @par 依赖:
 * @li NULL
 * @endif
 */
/***********************************************/
typedef enum 
{
    SLE_COMPANY_ID_IDX = 0,
    SLE_DEVICE_TYPE_IDX = 1,
    SLE_SOURCE_ADDR_IDX = 2,
    SLE_DESTINATION_ADDR_IDX = 8,
    SLE_TTL_IDX = 14,
    SLE_MESSAGE_FLAG_IDX = 15,
    SLE_VERSION_IDX = 16,
 
    SLE_PAYLOAD_IDX = 20,
    /* data */
}sle_message_struct_idx;



typedef struct
{
    uint8_t addr[SLE_ADDR_LEN];
    uint8_t direct_addr[SLE_ADDR_LEN];
    int8_t rssi;
    sle_mesh_comm_value_t sle_mesh_comm_value;
    uint8_t payload[SLE_MESH_PAYLOAD_MAX_LEN];
    uint8_t data_length;
} sle_client_data_queueitem_t;

typedef struct
{
    sle_client_data_queueitem_t items[SLE_CLIENT_DATA_QUEUE_SIZE];
    uint8_t head;
    uint8_t tail;
    uint8_t count;
} sle_client_data_queue_t;

void sle_client_data_queue_init(sle_client_data_queue_t *queue);
uint8_t sle_client_data_queue_is_empty(sle_client_data_queue_t *queue);
uint8_t sle_client_data_queue_is_full(sle_client_data_queue_t *queue);
uint8_t sle_client_data_queue_is_same(sle_client_data_queue_t *queue, sle_client_data_queueitem_t *item);

uint8_t sle_client_data_queue_enqueue(sle_client_data_queue_t *queue, sle_client_data_queueitem_t *item);
uint8_t sle_client_data_queue_dequeue(sle_client_data_queue_t *queue, sle_client_data_queueitem_t *item);
void sle_client_data_queue_print(sle_client_data_queue_t *queue);
void sle_client_data_queueitem_print(sle_client_data_queueitem_t *item);
extern sle_client_data_queue_t sle_client_data_queue;
 
static uint8_t sle_client_data_queueitem_is_equal(sle_client_data_queueitem_t *item1, sle_client_data_queueitem_t *item2);
void sle_sample_seek_result_info_cbk(sle_seek_result_info_t *seek_result_data);
void sle_start_scan();
void sle_client_param(uint16_t seek_interval, uint16_t seek_window);
void sle_client_init();
int sle_speed_init();
#endif