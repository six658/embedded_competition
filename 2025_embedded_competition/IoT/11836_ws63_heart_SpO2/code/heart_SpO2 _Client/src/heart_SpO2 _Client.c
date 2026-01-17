/*
# Copyright (C) 2024 HiHope Open Source Organization .
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
 */
#include "securec.h"
#include "sle_device_discovery.h"
#include "sle_connection_manager.h"
#include "sle_ssap_client.h"
#include "../inc/SLE_LED_Client.h"
#include "soc_osal.h"
#include "app_init.h"
#include "common_def.h"

#include "debug_print.h"
#include "pinctrl.h"
#include "gpio.h"

#include "../inc/aht20_test.h"

#include "pinctrl.h"
#include "uart.h"


#include "hal_gpio.h"


#define SLE_MTU_SIZE_DEFAULT 300
#define SLE_SEEK_INTERVAL_DEFAULT 100
#define SLE_SEEK_WINDOW_DEFAULT 100
#define UUID_16BIT_LEN 2
#define UUID_128BIT_LEN 16

#define MAX_CONNECTED_DEVICES 8 // 假设最多同时连接8个设备


#define UART_BAUDRATE 115200
#define UART_DATA_BITS 3
#define UART_STOP_BITS 1
#define UART_PARITY_BIT 0
#define UART_TRANSFER_SIZE 18
#define CONFIG_UART1_TXD_PIN 15
#define CONFIG_UART1_RXD_PIN 16

#define CONFIG_UART2_TXD_PIN 8
#define CONFIG_UART2_RXD_PIN 7

#define CONFIG_UART1_PIN_MODE 1
#define CONFIG_UART1_BUS_ID 1

#define CONFIG_UART2_BUS_ID 2

#define CONFIG_UART_INT_WAIT_MS 5

#define UART_TASK_STACK_SIZE 0x1000
#define UART_TASK_DURATION_MS 1000
#define UART_TASK_PRIO 17

#define BSP_LED 6                  
#define CONFIG_BLINKY_DURATION_50MS 50

void beep_open(void);

static uint8_t g_app_uart_rx_buff[UART_TRANSFER_SIZE] = {0};
#define CONFIG_UART_POLL_TRANSFER_MODE 1
#if defined(CONFIG_UART_POLL_TRANSFER_MODE)
// 轮询读取uart值
#endif
static uart_buffer_config_t g_app_uart_buffer_config = {.rx_buffer = g_app_uart_rx_buff,
                                                        .rx_buffer_size = UART_TRANSFER_SIZE};

static void app_uart_init_pin(void)
{


    uapi_pin_set_mode(CONFIG_UART2_TXD_PIN, CONFIG_UART1_PIN_MODE);
    uapi_pin_set_mode(CONFIG_UART2_RXD_PIN, CONFIG_UART1_PIN_MODE);
}

static void app_uart_init_config(void)
{
    uart_attr_t attr = {.baud_rate = UART_BAUDRATE,
                        .data_bits = UART_DATA_BITS,
                        .stop_bits = UART_STOP_BITS,
                        .parity = UART_PARITY_BIT};

    uart_pin_config_t pin_config = {.tx_pin = S_MGPIO0, .rx_pin = S_MGPIO1, .cts_pin = PIN_NONE, .rts_pin = PIN_NONE};
    uapi_uart_deinit(CONFIG_UART2_BUS_ID); // 重点，UART初始化之前需要去初始化，否则会报0x80001044
    int res = uapi_uart_init(CONFIG_UART2_BUS_ID, &pin_config, &attr, NULL, &g_app_uart_buffer_config);
    if (res != 0) {
        printf("uart init failed res = %02x\r\n", res);
    }
}






typedef struct
{
    sle_addr_t addr;
    uint16_t conn_id;
} connected_device_t;

connected_device_t g_connected_devices[MAX_CONNECTED_DEVICES];
uint8_t g_connected_device_count = 0;

static sle_announce_seek_callbacks_t g_seek_cbk = {0};
static sle_connection_callbacks_t g_connect_cbk = {0};
static ssapc_callbacks_t g_ssapc_cbk = {0};
static sle_addr_t g_remote_addr = {0};
#if 0
static uint16_t                      g_client_id = 0; /* 此处使用默认的client ID 0 */
#endif
static uint16_t g_conn_id = 0;
static ssapc_find_service_result_t g_find_service_result = {0};

static void example_sle_start_scan(void);



int biao = 0 ;

static void example_led_notification_cbk(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data)
{

    int x ;
    int y ;
    int q ;
    x = data->data[0];
    y = data->data[1];
    q = data->data[2];

    PRINT("[SLE Client] notification cbk client id:0x%x conn id:0x%x \r\n", client_id, conn_id);

    printf("===================%d====================\r\n",q);
    printf("heart==================================%d\r\n",x);
    printf("SpO2==================================%d\r\n",y);
    xianshi( x , y);


     
        
        uint8_t hex_data[] = {0xFF, 0xFF, 0xFF};

        
        // printf("%d\r\n",a);

        if(q==1)
        {
         char buffer0[30];
         sprintf(buffer0, "page1.n0.val=%d", x);
        
         if (uapi_uart_write(CONFIG_UART2_BUS_ID, (uint8_t*)buffer0, strlen(buffer0), 0) == 30) {
            osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART2_BUS_ID);
         }

         if (uapi_uart_write(CONFIG_UART2_BUS_ID, hex_data, sizeof(hex_data), 0) == 3) {
            osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART2_BUS_ID);
         }

         char buffer1[30];
         sprintf(buffer1, "page1.n2.val=%d", y);
        
         if (uapi_uart_write(CONFIG_UART2_BUS_ID, (uint8_t*)buffer1, strlen(buffer1), 0) == 30) {
            osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART2_BUS_ID);
         }

         if (uapi_uart_write(CONFIG_UART2_BUS_ID, hex_data, sizeof(hex_data), 0) == 3) {
            osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART2_BUS_ID);
         }

         if(x<60)
         {
            biao++;
          char bufferr[30];
          sprintf(bufferr, "page1.n0.pco=63488");
        
          if (uapi_uart_write(CONFIG_UART2_BUS_ID, (uint8_t*)bufferr, strlen(bufferr), 0) == 30) {
             osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART2_BUS_ID);
          }

          if (uapi_uart_write(CONFIG_UART2_BUS_ID, hex_data, sizeof(hex_data), 0) == 3) {
             osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART2_BUS_ID);
          }

        //   beep_open();  
         }else{
          char bufferw[30];
          sprintf(bufferw, "page1.n0.pco=2016");
        
          if (uapi_uart_write(CONFIG_UART2_BUS_ID, (uint8_t*)bufferw, strlen(bufferw), 0) == 30) {
             osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART2_BUS_ID);
          }

         if (uapi_uart_write(CONFIG_UART2_BUS_ID, hex_data, sizeof(hex_data), 0) == 3) {
            osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART2_BUS_ID);
         }  
         }

         if(y<95)
         {
            biao++;
          char bufferr[30];
          sprintf(bufferr, "page1.n2.pco=63488");
        
          if (uapi_uart_write(CONFIG_UART2_BUS_ID, (uint8_t*)bufferr, strlen(bufferr), 0) == 30) {
             osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART2_BUS_ID);
          }

          if (uapi_uart_write(CONFIG_UART2_BUS_ID, hex_data, sizeof(hex_data), 0) == 3) {
             osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART2_BUS_ID);
          }

        //   beep_open();  
         }else{
          char bufferw[30];
          sprintf(bufferw, "page1.n2.pco=2016");
        
          if (uapi_uart_write(CONFIG_UART2_BUS_ID, (uint8_t*)bufferw, strlen(bufferw), 0) == 30) {
             osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART2_BUS_ID);
          }

         if (uapi_uart_write(CONFIG_UART2_BUS_ID, hex_data, sizeof(hex_data), 0) == 3) {
            osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART2_BUS_ID);
         }  
         }
        //  if(biao>0)
        //  {
        //     beep_open();
        //     biao=0;
        //  }


        }

        if(q==2)
        {
         char buffer2[30];
         sprintf(buffer2, "page1.n1.val=%d", x);
        
         if (uapi_uart_write(CONFIG_UART2_BUS_ID, (uint8_t*)buffer2, strlen(buffer2), 0) == 30) {
            osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART2_BUS_ID);
         }

         if (uapi_uart_write(CONFIG_UART2_BUS_ID, hex_data, sizeof(hex_data), 0) == 3) {
            osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART2_BUS_ID);
         }

         char buffer3[30];
         sprintf(buffer3, "page1.n3.val=%d", y);
        
         if (uapi_uart_write(CONFIG_UART2_BUS_ID, (uint8_t*)buffer3, strlen(buffer3), 0) == 30) {
            osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART2_BUS_ID);
         }

         if (uapi_uart_write(CONFIG_UART2_BUS_ID, hex_data, sizeof(hex_data), 0) == 3) {
            osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART2_BUS_ID);
         }         

         if(x<60)
         {
            biao++;
          char bufferr[30];
          sprintf(bufferr, "page1.n1.pco=63488");
        
          if (uapi_uart_write(CONFIG_UART2_BUS_ID, (uint8_t*)bufferr, strlen(bufferr), 0) == 30) {
             osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART2_BUS_ID);
          }

          if (uapi_uart_write(CONFIG_UART2_BUS_ID, hex_data, sizeof(hex_data), 0) == 3) {
             osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART2_BUS_ID);
          }  
        //   beep_open();
         }else{
          char bufferw[30];
          sprintf(bufferw, "page1.n1.pco=2016");
        
          if (uapi_uart_write(CONFIG_UART2_BUS_ID, (uint8_t*)bufferw, strlen(bufferw), 0) == 30) {
             osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART2_BUS_ID);
          }

         if (uapi_uart_write(CONFIG_UART2_BUS_ID, hex_data, sizeof(hex_data), 0) == 3) {
            osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART2_BUS_ID);
         }  
         }
         if(y<95)
         {
            biao++;
          char bufferr[30];
          sprintf(bufferr, "page1.n3.pco=63488");
        
          if (uapi_uart_write(CONFIG_UART2_BUS_ID, (uint8_t*)bufferr, strlen(bufferr), 0) == 30) {
             osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART2_BUS_ID);
          }

          if (uapi_uart_write(CONFIG_UART2_BUS_ID, hex_data, sizeof(hex_data), 0) == 3) {
             osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART2_BUS_ID);
          }

        //   beep_open();  
         }else{
          char bufferw[30];
          sprintf(bufferw, "page1.n3.pco=2016");
        
          if (uapi_uart_write(CONFIG_UART2_BUS_ID, (uint8_t*)bufferw, strlen(bufferw), 0) == 30) {
             osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART2_BUS_ID);
          }

         if (uapi_uart_write(CONFIG_UART2_BUS_ID, hex_data, sizeof(hex_data), 0) == 3) {
            osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART2_BUS_ID);
         }  
         }
       
        }
         if(biao>0)
         {
            beep_open();
            biao=0;
         }  

    return;
}

static void example_sle_enable_cbk(errcode_t status)
{
    if (status == ERRCODE_SUCC) {
        example_sle_start_scan();
    }
}

static void example_sle_seek_enable_cbk(errcode_t status)
{
    if (status == ERRCODE_SUCC) {
        return;
    }
}

static void example_sle_seek_disable_cbk(errcode_t status)
{
    if (status == ERRCODE_SUCC) {
        sle_connect_remote_device(&g_remote_addr);
    }
}


static void example_sle_seek_result_info_cbk(sle_seek_result_info_t *seek_result_data)
{
    if (seek_result_data == NULL) {
        PRINT("[SLE Client] seek result seek_result_data is NULL\r\n");
        return;
    }


    if (seek_result_data != NULL)
    {
        (void)memcpy_s(&g_remote_addr, sizeof(sle_addr_t), &seek_result_data->addr, sizeof(sle_addr_t));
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
    PRINT("[SLE Client] conn state changed conn_id:0x%x, addr:%02x***%02x%02x\r\n", conn_id, addr->addr[0],
          addr->addr[4], addr->addr[5]); /* 0 4 5: addr index */
    PRINT("[SLE Client] conn state changed disc_reason:0x%x\r\n", disc_reason);



    if (conn_state == SLE_ACB_STATE_CONNECTED)
    {
        for (int i = 0; i < g_connected_device_count; i++)
        {
            if (memcmp(&g_connected_devices[i].addr, addr, sizeof(sle_addr_t)) == 0)
            {
                return; // 设备已在列表中
            }
        }
        if (g_connected_device_count < MAX_CONNECTED_DEVICES)
        {
            g_connected_devices[g_connected_device_count].addr = *addr;
            g_connected_devices[g_connected_device_count].conn_id = conn_id;
            g_connected_device_count++;
            // 启动查找操作
            sle_start_seek();
        }
    }
    else if (conn_state == SLE_ACB_STATE_DISCONNECTED)
    {
        for (int i = 0; i < g_connected_device_count; i++)
        {
            if (memcmp(&g_connected_devices[i].addr, addr, sizeof(sle_addr_t)) == 0)
            {
                for (int j = i; j < g_connected_device_count - 1; j++)
                {
                    g_connected_devices[j] = g_connected_devices[j + 1];
                }
                g_connected_device_count--;
                break;
            }
        }
    }

        if (pair_state == SLE_PAIR_NONE) {
            sle_pair_remote_device(&g_remote_addr);
        }
        g_conn_id = conn_id;    
}

static void example_sle_pair_complete_cbk(uint16_t conn_id, const sle_addr_t *addr, errcode_t status)
{
    PRINT("[SLE Client] pair complete conn_id:0x%x, status:0x%x, addr:%02x***%02x%02x\r\n", conn_id, status,
          addr->addr[0], addr->addr[4], addr->addr[5]); /* 0 4 5: addr index */
    if (status == ERRCODE_SUCC) {
        ssap_exchange_info_t info = {0};
        info.mtu_size = SLE_MTU_SIZE_DEFAULT;
        info.version = 1;
        ssapc_exchange_info_req(1, conn_id, &info); /* 此处没有使用默认的client ID 0 */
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
    PRINT("[SLE Client] pair complete client id:0x%x, status:0x%x\r\n", client_id, status);
    PRINT("[SLE Client] exchange mtu, mtu size:0x%x, version:0x%x.\r\n", param->mtu_size, param->version);
    if (status == ERRCODE_SUCC) {
        ssapc_find_structure_param_t find_param = {0};
        find_param.type = SSAP_FIND_TYPE_PRIMARY_SERVICE;
        find_param.start_hdl = 1;
        find_param.end_hdl = 0xFFFF;
        ssapc_find_structure(0, conn_id, &find_param); /* 此处使用默认的client ID 0 */
    }
}

static void example_sle_find_structure_cbk(uint8_t client_id,
                                           uint16_t conn_id,
                                           ssapc_find_service_result_t *service,
                                           errcode_t status)
{
    PRINT("[SLE Client] find structure cbk client:0x%x conn_id:0x%x status:0x%x \r\n", client_id, conn_id, status);
    PRINT("[SLE Client] find structure start_hdl:[0x%04x], end_hdl:[0x%04x], uuid len:0x%x\r\n", service->start_hdl,
          service->end_hdl, service->uuid.len);
    if (service->uuid.len == UUID_16BIT_LEN) {
        PRINT("[SLE Client] structure uuid:[0x%02x][0x%02x]\r\n", service->uuid.uuid[14],
              service->uuid.uuid[15]); /* 14 15: uuid index */
    } else {
        for (uint8_t idx = 0; idx < UUID_128BIT_LEN; idx++) {
            PRINT("[SLE Client] structure uuid[0x%x]:[0x%02x]\r\n", idx, service->uuid.uuid[idx]);
        }
    }

    if (status == ERRCODE_SUCC) {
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
    PRINT("[SLE Client] find structure cmp cbk client id:0x%x conn_id:0x%x status:0x%x type:%d uuid len:0x%x \r\n",
          client_id, conn_id, status, structure_result->type, structure_result->uuid.len);
    if (structure_result->uuid.len == UUID_16BIT_LEN) {
        PRINT("[SLE Client] find structure cmp cbk structure uuid:[0x%02x][0x%02x]\r\n",
              structure_result->uuid.uuid[14], structure_result->uuid.uuid[15]); /* 14 15: uuid index */
    } else {
        for (uint8_t idx = 0; idx < UUID_128BIT_LEN; idx++) {
            PRINT("[SLE Client] find structure cmp cbk structure uuid[0x%x]:[0x%02x]\r\n", idx,
                  structure_result->uuid.uuid[idx]);
        }
    }
}

static void example_sle_find_property_cbk(uint8_t client_id,
                                          uint16_t conn_id,
                                          ssapc_find_property_result_t *property,
                                          errcode_t status)
{
    PRINT(
        "[SLE Client] find property cbk, client id:0x%x, conn id:0x%x, operate ind:0x%x, handle:0x%x"
        "descriptors count:0x%x status:0x%x.\r\n",
        client_id, conn_id, property->operate_indication, property->handle, property->descriptors_count, status);
    for (uint16_t idx = 0; idx < property->descriptors_count; idx++) {
        PRINT("[SLE Client] find property cbk, descriptors type [0x%x]: 0x%02x.\r\n", idx,
              property->descriptors_type[idx]);
    }
    if (property->uuid.len == UUID_16BIT_LEN) {
        PRINT("[SLE Client] find property cbk, uuid: 0x%02x 0x%02x.\r\n", property->uuid.uuid[14],
              property->uuid.uuid[15]); /* 14 15: uuid index */
    } else if (property->uuid.len == UUID_128BIT_LEN) {
        for (uint16_t idx = 0; idx < UUID_128BIT_LEN; idx++) {
            PRINT("[SLE Client] find property cbk, uuid [0x%x]: 0x%02x.\r\n", idx, property->uuid.uuid[idx]);
        }
    }
}

static void example_sle_write_cfm_cbk(uint8_t client_id,
                                      uint16_t conn_id,
                                      ssapc_write_result_t *write_result,
                                      errcode_t status)
{
    PRINT("[SLE Client] write cfm cbk client id:0x%x conn_id:0x%x status:0x%x.\r\n", client_id, conn_id, status);
    PRINT("[SLE Client] write cfm cbk handle:0x%x, type:0x%x\r\n", write_result->handle, write_result->type);
}

static void example_sle_read_cfm_cbk(uint8_t client_id,
                                     uint16_t conn_id,
                                     ssapc_handle_value_t *read_data,
                                     errcode_t status)
{
    PRINT("[SLE Client] read cfm cbk client id:0x%x conn id:0x%x status:0x%x\r\n", client_id, conn_id, status);
    PRINT("[SLE Client] read cfm cbk handle:0x%x, type:0x%x, len:0x%x\r\n", read_data->handle, read_data->type,
          read_data->data_len);
    for (uint16_t idx = 0; idx < read_data->data_len; idx++) {
        PRINT("[SLE Client] read cfm cbk[0x%x] 0x%02x\r\n", idx, read_data->data[idx]);
    }
}

static void example_sle_notification_cbk(uint8_t client_id,
                                         uint16_t conn_id,
                                         ssapc_handle_value_t *data,
                                         errcode_t status)
{
    PRINT("[SLE Client] notification cbk client id:0x%x conn id:0x%x status:0x%x\r\n", client_id, conn_id, status);

    PRINT("[SLE Client] notification cbk handle:0x%x, type:0x%x data len:0x%x \r\n", data->handle, data->type,
          data->data_len);

    for (uint16_t idx = 0; idx < data->data_len; idx++) {
        PRINT("[SLE Client] notification cbk[0x%x] 0x%02x\r\n", idx, data->data[idx]);
    }

    if (status == ERRCODE_SUCC) {
        example_led_notification_cbk(client_id, conn_id, data);
    }
}

static void example_sle_indication_cbk(uint8_t client_id,
                                       uint16_t conn_id,
                                       ssapc_handle_value_t *data,
                                       errcode_t status)
{
    PRINT("[SLE Client] indication cbk client id:0x%x conn id:0x%x status:0x%x\r\n", client_id, conn_id, status);

    PRINT("[SLE Client] indication cbk handle:0x%x, type:0x%x data len:0x%x \r\n", data->handle, data->type,
          data->data_len);

    for (uint16_t idx = 0; idx < data->data_len; idx++) {
        PRINT("[SLE Client] indication cbk[0x%x] 0x%02x\r\n", idx, data->data[idx]);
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




static void led_task(void)
{
    uapi_pin_set_mode(BSP_LED, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(BSP_LED, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(BSP_LED, GPIO_LEVEL_LOW);

}

 void beep_open(void)
{
    uapi_gpio_set_val(BSP_LED, GPIO_LEVEL_HIGH);
    osal_msleep(500);
    uapi_gpio_set_val(BSP_LED, GPIO_LEVEL_LOW);
}


static int example_sle_led_client_task(const char *arg)
{
    unused(arg);

    Aht20TestTask();
    led_task();


    /* UART pinmux. */
    app_uart_init_pin();
    /* UART init config. */
    app_uart_init_config();

    (void)osal_msleep(5000); /* 延时5s，等待SLE初始化完毕 */

    PRINT("[SLE Client] try enable.\r\n");
    
    example_sle_seek_cbk_register();
    example_sle_connect_cbk_register();
    example_sle_ssapc_cbk_register();
    if (sle_announce_seek_register_callbacks(&g_seek_cbk) != ERRCODE_SUCC) {
        PRINT("[SLE Client] sle announce seek register callbacks fail !\r\n");
        return -1;
    }

    if (sle_connection_register_callbacks(&g_connect_cbk) != ERRCODE_SUCC) {
        PRINT("[SLE Client] sle connection register callbacks fail !\r\n");
        return -1;
    }

    if (ssapc_register_callbacks(&g_ssapc_cbk) != ERRCODE_SUCC) {
        PRINT("[SLE Client] sle ssapc register callbacks !\r\n");
        return -1;
    }

    if (enable_sle() != ERRCODE_SUCC) {
        PRINT("[SLE Client] sle enbale fail !\r\n");
        return -1;
    }
   
    return 0;
}

#define SLE_LED_CLI_TASK_PRIO 24
#define SLE_LED_CLI_STACK_SIZE 0x2000

static void example_sle_led_client_entry(void)
{
    osal_task *task_handle = NULL;

    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)example_sle_led_client_task, 0, "SLELedClientTask",
                                      SLE_LED_CLI_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, SLE_LED_CLI_TASK_PRIO);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();
}

/* Run the example_sle_led_client_entry. */
app_run(example_sle_led_client_entry);