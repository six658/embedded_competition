/**
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2022. All rights reserved.
 *
 * Description: SLE private service register sample of client.
 */

#include "sle_client.h"
#include "Queue.h"
static int g_recv_pkt_num = 0;
static uint64_t g_count_before_get_us;
static uint64_t g_count_after_get_us;

static sle_announce_seek_callbacks_t g_seek_cbk = {0};
static sle_connection_callbacks_t g_connect_cbk = {0};
static ssapc_callbacks_t g_ssapc_cbk = {0};
static sle_addr_t g_remote_addr = {0};
static uint16_t g_conn_id = 0;
static ssapc_find_service_result_t g_find_service_result = {0};

sle_client_data_queue_t sle_client_data_queue = {0};

uint8_t sle_client_name[15] = "sle_client";



void sle_sample_sle_enable_cbk(errcode_t status)
{
    sle_print("sle_enable\r\n");
    return;
}

void sle_sample_seek_enable_cbk(errcode_t status)
{
    sle_print("seek enable\r\n");
    return;
}

void sle_sample_seek_disable_cbk(errcode_t status)
{
    sle_print("seek disable\r\n");
    sle_connect_remote_device(&g_remote_addr);
}

void sle_sample_seek_result_info_cbk(sle_seek_result_info_t *seek_result_data)
{
    #ifdef SECRET
    uint8_t seek_temp [SLE_ADV_DATA_LEN_MAX] = {0};
    uint8_t len = decrpty_data(seek_result_data , seek_temp);
    if (len == 0)
    {
        return;
    }
    memcpy_s(seek_result_data->data,seek_result_data->data_length,seek_temp,len);
    seek_result_data->data_length = len;
    #endif
    uint8_t Company_id = seek_result_data->data[SLE_COMPANY_ID_IDX];
    uint8_t Device_id = seek_result_data->data[SLE_DEVICE_TYPE_IDX];
    uint8_t Message_Flag = seek_result_data->data[SLE_MESSAGE_FLAG_IDX];
    uint8_t * Source_address = &seek_result_data->data[SLE_SOURCE_ADDR_IDX];
    uint8_t * Destination_address = &seek_result_data->data[SLE_DESTINATION_ADDR_IDX];
    uint8_t * Version = &seek_result_data->data[SLE_VERSION_IDX];
    uint8_t * Reset_time = &seek_result_data->data[SLE_RESET_TIME_IDX];
  
    if (Company_id == SLE_UART_MESH_COMPANY_ID_Default )
    {
        // if( (Device_id == DOWN_LIGHT_4_INCH ||  Device_id == DOWN_LIGHT_6_INCH ) || ( Device_id == CEILING_LIGHT ||  Device_id == PANEL_LIGHT ))
        // {
            if (Message_Flag == SLE_UART_MESH_MESSAGE_FLAG_INMESH_ASK  ||( (Message_Flag == SLE_UART_MESH_MESSAGE_FLAG_Power &&  memcmp(Destination_address, g_mac_addr, SLE_ADDR_LEN) == 0)))
            {
                sle_client_data_queueitem_t seek_item = {0};
    
                seek_item.rssi = seek_result_data->rssi;
                seek_item.data_length = seek_result_data->data_length;
        
                memcpy(seek_item.addr, seek_result_data->addr.addr, SLE_ADDR_LEN);

                memcpy(seek_item.direct_addr, seek_result_data->direct_addr.addr, SLE_ADDR_LEN);
                
                memcpy(seek_item.sle_mesh_comm_value.Company_ID, seek_result_data->data + SLE_COMPANY_ID_IDX, Company_ID_LEN);
            
                memcpy(seek_item.sle_mesh_comm_value.Device_type, seek_result_data->data + SLE_DEVICE_TYPE_IDX, Device_type_LEN);
            
                memcpy(seek_item.sle_mesh_comm_value.Source_address, seek_result_data->data + SLE_SOURCE_ADDR_IDX, SLE_ADDR_LEN);
                
                memcpy(seek_item.sle_mesh_comm_value.Destination_address, seek_result_data->data + SLE_DESTINATION_ADDR_IDX, SLE_ADDR_LEN);
                
                memcpy(seek_item.sle_mesh_comm_value.TTL, seek_result_data->data + SLE_TTL_IDX, TTL_LEN);
            
                memcpy(seek_item.sle_mesh_comm_value.Message_Flag, seek_result_data->data + SLE_MESSAGE_FLAG_IDX, Message_Flag_LEN);
                
                memcpy(seek_item.sle_mesh_comm_value.Version, seek_result_data->data + SLE_VERSION_IDX, Version_LEN);
            
                memcpy(seek_item.sle_mesh_comm_value.Reset_time, seek_result_data->data + SLE_RESET_TIME_IDX, Reset_time_LEN);

                memcpy(seek_item.payload, seek_result_data->data + SLE_PAYLOAD_IDX, seek_result_data->data_length - sizeof(sle_mesh_comm_value_t));
            
                sle_client_data_queue_enqueue(&sle_client_data_queue, &seek_item);
            
                }
        // }
        
    }
}
void sle_sample_seek_cbk_register(void)
{
    g_seek_cbk.sle_enable_cb = sle_sample_sle_enable_cbk;
    g_seek_cbk.seek_enable_cb = sle_sample_seek_enable_cbk;
    g_seek_cbk.seek_disable_cb = sle_sample_seek_disable_cbk;
    g_seek_cbk.seek_result_cb = sle_sample_seek_result_info_cbk;
}

void sle_client_init()
{
    sle_client_data_queue_init(&sle_client_data_queue);
    sle_addr_t local_address = {0};
    local_address.type = 0;
    
    get_dev_addr(local_address.addr,SLE_ADDR_LEN , 2);
 
    sle_sample_seek_cbk_register();
    errcode_t ret = sle_announce_seek_register_callbacks(&g_seek_cbk);
    if (ret != ERRCODE_SUCC)
    {
        sle_print("sle_announce_seek_register_callbacks failed\n");
    }
    printf("local_addr: %02x%02x%02x%02x%02x%02x\n", local_address.addr[0], local_address.addr[1], local_address.addr[2], local_address.addr[3], local_address.addr[4], local_address.addr[5]);
    ret = sle_set_local_addr(&local_address);
    if (ret != ERRCODE_SUCC)
    {
        sle_print("sle_set_local_addr failed\n");
    }
    sle_set_local_name(&sle_client_name, 15);
    sle_start_scan();
}

void sle_start_scan()
{
    sle_seek_param_t param = {0};
    param.own_addr_type = 0;
    param.filter_duplicates = 1;
    param.seek_filter_policy = SLE_SEEK_FILTER_ALLOW_ALL;
    param.seek_phys = SLE_SEEK_PHY_1M;
    param.seek_type[0] = SLE_SEEK_ACTIVE;
    param.seek_interval[0] = SLE_SEEK_INTERVAL_DEFAULT;
    param.seek_window[0] = SLE_SEEK_WINDOW_DEFAULT;
    sle_set_seek_param(&param);
    sle_start_seek();
}

int sle_speed_init()
{
    osal_msleep(1000); /* sleep 1000ms */
    sle_client_init();
    return 0;
}

/***************************************扫描队列***********************************************/
UINT32 sle_client_data_queue_mux_id;
void sle_client_data_queue_init(sle_client_data_queue_t *queue)
{
    queue->head = 0;
    queue->tail = 0;
    queue->count = 0;
}
uint8_t sle_client_data_queue_is_empty(sle_client_data_queue_t *queue)
{
    return queue->count == 0;
}
uint8_t sle_client_data_queue_is_full(sle_client_data_queue_t *queue)
{
    return queue->count == SLE_CLIENT_DATA_QUEUE_SIZE;
}
uint8_t sle_client_data_queue_is_same(sle_client_data_queue_t *queue, sle_client_data_queueitem_t *item)
{
    if (sle_client_data_queue_is_empty(queue))
    {
        return QUEUE_ERROR_EMPTY;
    }
    LOS_MuxPend(sle_client_data_queue_mux_id, LOS_WAIT_FOREVER);
    uint8_t new_head = queue->head;
    for (size_t i = 0; i < queue->count; i++)
    {
        sle_client_data_queueitem_t queue_item = queue->items[new_head];

        if (sle_client_data_queueitem_is_equal(&queue_item, item))
        {
            LOS_MuxPost(sle_client_data_queue_mux_id);
            return QUEUE_ERROR_repeat;
        }
        new_head = (new_head + 1) % SLE_CLIENT_DATA_QUEUE_SIZE; // Assuming queue->capacity is the size of the queue
    }
    LOS_MuxPost(sle_client_data_queue_mux_id);
    return QUEUE_SUCCESS;
}
uint8_t sle_client_data_queue_enqueue(sle_client_data_queue_t *queue, sle_client_data_queueitem_t *item)
{
    if (sle_client_data_queue_is_full(queue))
    {
        return QUEUE_ERROR_FULL;
    }
    if (sle_client_data_queue_is_same(queue, item) == QUEUE_ERROR_repeat)
    {
        return QUEUE_ERROR_repeat;
    }
    LOS_MuxPend(sle_client_data_queue_mux_id, LOS_WAIT_FOREVER);

    queue->items[queue->tail] = *item;
    queue->tail = (queue->tail + 1) % SLE_CLIENT_DATA_QUEUE_SIZE;
    queue->count++;


    LOS_MuxPost(sle_client_data_queue_mux_id);

    return QUEUE_SUCCESS;
}
uint8_t sle_client_data_queue_dequeue(sle_client_data_queue_t *queue, sle_client_data_queueitem_t *item)
{
    if (sle_client_data_queue_is_empty(queue))
    {
        return QUEUE_ERROR_EMPTY;
    }
    LOS_MuxPend(sle_client_data_queue_mux_id, LOS_WAIT_FOREVER);
    *item = queue->items[queue->head];
    queue->head = (queue->head + 1) % SLE_CLIENT_DATA_QUEUE_SIZE;
    queue->count--;
    LOS_MuxPost(sle_client_data_queue_mux_id);
    return QUEUE_SUCCESS;
}

static uint8_t sle_client_data_queueitem_is_equal(sle_client_data_queueitem_t *item1, sle_client_data_queueitem_t *item2)
{
    return (memcmp(item1->sle_mesh_comm_value.Company_ID, item2->sle_mesh_comm_value.Company_ID, Company_ID_LEN) == 0 &&
            memcmp(item1->sle_mesh_comm_value.Device_type, item2->sle_mesh_comm_value.Device_type, Device_type_LEN) == 0 &&
            memcmp(item1->sle_mesh_comm_value.Source_address, item2->sle_mesh_comm_value.Source_address, SLE_ADDR_LEN) == 0 &&
            memcmp(item1->sle_mesh_comm_value.Destination_address, item2->sle_mesh_comm_value.Destination_address, SLE_ADDR_LEN) == 0 &&
            // memcmp(item1->sle_mesh_comm_value.TTL, item2->sle_mesh_comm_value.TTL, TTL_LEN) == 0 &&
            memcmp(item1->sle_mesh_comm_value.Message_Flag, item2->sle_mesh_comm_value.Message_Flag, Message_Flag_LEN) == 0 &&
            memcmp(item1->sle_mesh_comm_value.Version, item2->sle_mesh_comm_value.Version, Version_LEN) == 0 &&
            item1->data_length == item2->data_length &&
            // memcmp(item1->addr, item2->addr, SLE_ADDR_LEN) == 0 &&
            // memcmp(item1->direct_addr, item2->direct_addr, SLE_ADDR_LEN) == 0 &&
            // item1->rssi == item2->rssi &&
            memcmp(item1->payload, item2->payload, item1->data_length-sizeof(sle_mesh_comm_value_t)) == 0);
}


void sle_client_data_queueitem_print(sle_client_data_queueitem_t *item)
{
    if (item == NULL)
    {
        sle_print("Item is NULL\r\n");
        return;
    }
    
    sle_print("addr: ");
    
    for (uint8_t j = 0; j < SLE_ADDR_LEN; j++)
    {
        sle_print("%02X", item->addr[j]);
    }
    sle_print("\r\n");
    sle_print("data :");
  
    for (uint8_t j = 0; j < Company_ID_LEN; j++)
    {
        sle_print("%02X", item->sle_mesh_comm_value.Company_ID[j]);
    }
    sle_print(" ");
 
    for (uint8_t j = 0; j < Device_type_LEN; j++)
    {
        sle_print("%02X", item->sle_mesh_comm_value.Device_type[j]);
    }
    sle_print(" ");
    for (uint8_t j = 0; j < SLE_ADDR_LEN; j++)
    {
        sle_print("%02X", item->sle_mesh_comm_value.Source_address[j]);
    }
    sle_print(" ");
    for (uint8_t j = 0; j < SLE_ADDR_LEN; j++)
    {
        sle_print("%02X", item->sle_mesh_comm_value.Destination_address[j]);
    }
    sle_print(" ");
    for (uint8_t j = 0; j < TTL_LEN; j++)
    {
        sle_print("%02X", item->sle_mesh_comm_value.TTL[j]);
    }
    sle_print(" |");
    for (uint8_t j = 0; j < Message_Flag_LEN; j++)
    {
        sle_print("%02X", item->sle_mesh_comm_value.Message_Flag[j]);
    }
    sle_print("| ");
    for (uint8_t j = 0; j < Version_LEN; j++)
    {
        sle_print("%02X", item->sle_mesh_comm_value.Version[j]);
    }
    sle_print(" ");

    for (size_t j = 0; j < Reset_time_LEN; j++)
    {
        /* code */
        sle_print("%02X", item->sle_mesh_comm_value.Reset_time[j]);
    }
    sle_print(" ");
    for (uint8_t j = 0; j < item->data_length - sizeof(sle_mesh_comm_value_t); j++)
    {
        sle_print("%02X", item->payload[j]);
    }

    sle_print("\r\n");
}
 

