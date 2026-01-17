#include "gt_common.h"
#include "sle_uart.h"
#include "l610_uart.h"
#include "sle_announce.h"
#include "sle_client.h"
#include "sle_component.h"

 
static void tasks_test_entry(void);
app_run(tasks_test_entry);
/******************全局变量*********************/
uint8_t g_oral_soft_version[50] = "酒店标签V1.0.0-update";
/*****************线程***********************/
static void init_thread(void);
static void uart_thread(void);

static void sle_announce_thread(void);
static void sle_client_thread(void);
static void uart_progress(void);
/****************************************/
#define NORMAL_STACK_SIZE 0x2000
#define NORMAL_PRIORITY 25

#define UART_THREAD_PRIORITY 20
static void tasks_test_entry(void)
{
    osal_kthread_lock();
    osal_task * uart_thread_handle = osal_kthread_create((osal_kthread_handler)uart_thread, NULL, "uart_thread", NORMAL_STACK_SIZE);
    if (uart_thread_handle!=NULL)
    {
        osal_kthread_set_priority(uart_thread_handle, UART_THREAD_PRIORITY);
        osal_kfree(uart_thread_handle);
    }    
    osal_task * init_task_handle = osal_kthread_create((osal_kthread_handler)init_thread, NULL, "init_thread", NORMAL_STACK_SIZE);
    if (init_task_handle!=NULL)
    {
        osal_kthread_set_priority(init_task_handle, NORMAL_PRIORITY);
        osal_kfree(init_task_handle);
    }
    osal_task * uart_progress_handle = osal_kthread_create((osal_kthread_handler)uart_progress, NULL, "uart_progress_thread", NORMAL_STACK_SIZE);
    if (uart_progress_handle!=NULL)
    {
        osal_kthread_set_priority(uart_progress_handle, NORMAL_PRIORITY);
        osal_kfree(uart_progress_handle);
    }
    osal_kthread_unlock();
}
static void init_thread(void)
{   

    /*初始化子设备mac收集队列*/
    gt_queue_initQueue(&gt_queue_device_mac);

    /*获取本网关mac地址*/
    get_dev_addr(g_mac_addr, SLE_ADDR_LEN, 2);

    l610_mipcall_init();
    
    uint8_t mqtt_ip[] = "www.aiotcomm.com.cn";
    uint8_t mqtt_port[] = "11883";
    uint8_t mqtt_userName[] = "luggage";
    uint8_t mqtt_clientId[] = "luggage";
    uint8_t mqtt_password[] = "luggage";
    
    get_gateway_authentication_nv(&gateway_authentication);
    if(gateway_authentication.save_flag == 0)
    {
        memcpy(gateway_authentication.mqtt_ip,mqtt_ip, strlen(mqtt_ip));
        memcpy(gateway_authentication.mqtt_port,mqtt_port, strlen(mqtt_port));
        memcpy(gateway_authentication.userName,mqtt_userName, strlen(mqtt_userName));
        memcpy(gateway_authentication.clientId,mqtt_clientId, strlen(mqtt_clientId));
        memcpy(gateway_authentication.password,mqtt_password, strlen(mqtt_password));
        gateway_authentication.save_flag = 1;
        gateway_authentication.Verison = 1;
        set_gateway_authentication_nv(&gateway_authentication);
        printf("first save\r\n");
    }

    printf("get save\r\n");

    printf("gateway_version:%d\r\n",gateway_authentication.Verison);
    l610_mqtt_init(&gateway_authentication);

    mqtt_pub_attributes_str("soft_version",g_oral_soft_version);

    g_gateway_status = GATEWAY_MQTT_READY;
    /*初始化星闪广播功能和广播队列*/
    sle_mesh_init();
    /*初始化星闪扫描功能和扫描队列*/
    sle_client_init();
    sle_print("*******************************\r\n");
    sle_print("**********星闪功能ready*********\r\n");
    sle_print("*******************************\r\n");
    
    mqtt_pub_attributes_str("gateway_status","GATEWAY_SLE_ENABLE");
    g_gateway_status = GATEWAY_SLE_CLIENT_ENABLE;
    /******************************星闪收发线程***********************************************/
    osal_kthread_lock();
    osal_task * sle_announce_thread_handle = osal_kthread_create((osal_kthread_handler)sle_announce_thread, NULL, "sle_announce_thread", NORMAL_STACK_SIZE);
    if (sle_announce_thread_handle!=NULL)
    {
        osal_kthread_set_priority(sle_announce_thread_handle, NORMAL_PRIORITY);
        osal_kfree(sle_announce_thread_handle);
    }    
    osal_task * sle_client_thread_handle = osal_kthread_create((osal_kthread_handler)sle_client_thread, NULL, "sle_client_thread", NORMAL_STACK_SIZE);
    if (sle_client_thread_handle!=NULL)
    {
        osal_kthread_set_priority(sle_client_thread_handle, NORMAL_PRIORITY);
        osal_kfree(sle_client_thread_handle);
    }
    osal_kthread_unlock();
}

static void sle_announce_thread(void)
{
    while (1)
    {
        sle_announce_time_manager_start_announce(&sle_mesh_announce_timeManager);    
        osal_msleep(10);
    }
}
static void sle_client_thread(void)
{
    while (1)
    {
        if (g_gateway_status == GATEWAY_SLE_CLIENT_ENABLE)
        if (!sle_client_data_queue_is_empty(&sle_client_data_queue))
        {
            /*取出client队列变量*/
                sle_client_data_queueitem_t item = {0};
                sle_client_data_queue_dequeue(&sle_client_data_queue, &item);
            /*打印client item*/
                // sle_client_data_queueitem_print(&item);
                uint8_t flag = item.sle_mesh_comm_value.Message_Flag[0];
                sle_meshing_msg_t sle_meshing_msg;
                memcpy(&sle_meshing_msg, item.payload, sizeof(sle_meshing_msg));
                switch (flag)
                {
                    case 0x79:
                    {
                        /*队列中若已存在，说明已经创建，则广播反馈，去停止入网请求*/
                        if (gt_queue_isDeviceInQueue(&gt_queue_device_mac, item.sle_mesh_comm_value.Source_address) >= 0 )
                        {
                            /*标志位设为 广播回馈0x81*/
                            item.sle_mesh_comm_value.Message_Flag[0] = SLE_UART_MESH_MESSAGE_FLAG_INMESH_RESPONSE;
                            /*从DestinationAddr 设为 原来的SourceAddr*/
                            memcpy(item.sle_mesh_comm_value.Destination_address, item.sle_mesh_comm_value.Source_address, 6);
                            /*sourceaddr设为 网关mac*/
                            memcpy(item.sle_mesh_comm_value.Source_address, g_mac_addr, 6);
                            /*广播入队*/
                            sle_meshing_reback_t sle_meshing_reback = {0};
                            memcpy(sle_meshing_reback.Gateway_mac_addr, g_mac_addr, SLE_ADDR_LEN);
                            /*回馈TTL*/
                            sle_meshing_reback.mesh_TTL = SLE_UART_MESH_TTL_127 - item.sle_mesh_comm_value.TTL[0];
                             
                            mqtt_pub_attributes_num("Version",generate_version(item.sle_mesh_comm_value.Version));
                            sle_announce_data_queue_enqueue(&sle_announce_data_queue, item.addr, SLE_ANNOUNCE_TIME_US_DEFAULT, SLE_ANNOUMCE_FREQUENCY_DEFAULT, &sle_meshing_reback, sizeof(sle_meshing_reback_t), &item.sle_mesh_comm_value, 2);    
                        }
                        else
                        {   
                            int8_t subdevice_status = -2;
                            http_subdevice_search(item.sle_mesh_comm_value.Source_address,&subdevice_status);
                            
                            sle_print("subdevice_status:%d\r\n",subdevice_status);
                            if (subdevice_status == 1)
                            {
                                /*保存 子设备mac 进队*/
                                gt_queue_enqueue(&gt_queue_device_mac, item.sle_mesh_comm_value.Source_address , item.sle_mesh_comm_value.Version,item.sle_mesh_comm_value.Reset_time);
                                /* 上报子设备信息*/
                            
                                mqtt_pub_attributes_sub(item.sle_mesh_comm_value.Source_address, g_mac_addr, &sle_meshing_msg ,item.sle_mesh_comm_value.Device_type[0],item.sle_mesh_comm_value.Reset_time,127-item.sle_mesh_comm_value.TTL[0]);
                                item.sle_mesh_comm_value.Message_Flag[0] = SLE_UART_MESH_MESSAGE_FLAG_INMESH_RESPONSE;
                                /*设置地址*/
                                memcpy(item.sle_mesh_comm_value.Destination_address, item.sle_mesh_comm_value.Source_address, 6);
                                memcpy(item.sle_mesh_comm_value.Source_address, g_mac_addr, 6);
                                
                                sle_meshing_reback_t sle_meshing_reback = {0};
                                memcpy(sle_meshing_reback.Gateway_mac_addr, g_mac_addr, SLE_ADDR_LEN);
                                sle_meshing_reback.mesh_TTL = 127 - item.sle_mesh_comm_value.TTL[0];
                                sle_print("sle_meshing_reback.mesh_TTL = %d\r\n", sle_meshing_reback.mesh_TTL);
                                sle_print("item.sle_mesh_comm_value.TTL[0] = %d\r\n", item.sle_mesh_comm_value.TTL[0]);
                                
                                mqtt_pub_attributes_num("Version",generate_version(item.sle_mesh_comm_value.Version));
                                sle_announce_data_queue_enqueue(&sle_announce_data_queue, item.addr, SLE_ANNOUNCE_TIME_US_DEFAULT, SLE_ANNOUMCE_FREQUENCY_DEFAULT, &sle_meshing_reback, sizeof(sle_meshing_reback_t), &item.sle_mesh_comm_value, 2);
                            }
                        }
                    }
                    break;
                    case 0x02:
                    {

                        if(gt_queue_isDeviceInQueue(&gt_queue_device_mac, item.sle_mesh_comm_value.Source_address) >= 0)
                        {
                            if(gt_queue_enqueue(&gt_queue_device_mac, item.sle_mesh_comm_value.Source_address,item.sle_mesh_comm_value.Version,item.sle_mesh_comm_value.Reset_time))
                            {
                                mqtt_pub_attributes_sub(item.sle_mesh_comm_value.Source_address, g_mac_addr, &sle_meshing_msg ,item.sle_mesh_comm_value.Device_type[0],item.sle_mesh_comm_value.Reset_time,item.sle_mesh_comm_value.TTL[0]);
                            }
                        }
                        else
                        {
                            int8_t subdevice_status = -2;
                            http_subdevice_search(item.sle_mesh_comm_value.Source_address,&subdevice_status);
                            sle_print("subdevice_status:%d\r\n",subdevice_status);
                            if (subdevice_status == 1)
                            {
                                /*保存 子设备mac 进队*/
                                gt_queue_enqueue(&gt_queue_device_mac, item.sle_mesh_comm_value.Source_address , item.sle_mesh_comm_value.Version,item.sle_mesh_comm_value.Reset_time);
                                /* 上报子设备信息*/
                                mqtt_pub_attributes_sub(item.sle_mesh_comm_value.Source_address, g_mac_addr, &sle_meshing_msg ,item.sle_mesh_comm_value.Device_type[0],item.sle_mesh_comm_value.Reset_time,item.sle_mesh_comm_value.TTL[0]);
                                
                            }
                        }
                    }
                    break;
                }
        }
        osal_msleep(10);
    }
    
}



static void uart_thread(void)
{
    init_uart(UART_BUS_1, UART1_TX_PIN, UART1_RX_PIN, BAUD_RATE, UART_DATA_BIT_8, UART_STOP_BIT_1, UART_PARITY_NONE);
   
    while (1)
    {
        if (osal_event_read(&g_app_uart_event, UART0_RX_EVENT_READ, OSAL_WAIT_FOREVER, OSAL_WAITMODE_AND) != OSAL_FAILURE)
        {
        loop:
            osal_msleep(5);
            if (osal_event_read(&g_app_uart_event, UART0_RX_EVENT_READ, OSAL_WAIT_CONDITION_TRUE, OSAL_WAITMODE_AND | OSAL_WAITMODE_CLR) != OSAL_FAILURE)
            {
                goto loop;
            }
            else
            {
                sle_print("uart_thread:(%ld)%s\r\n",g_app_uart_int_rx_buff_index,g_app_uart_int_rx_buff);
                g_receive_over_flag = 1;  
                if(strstr(g_app_uart_int_rx_buff, "+SIM READY") != NULL)
                {
                    uart_buffer_clean();
                    sle_print("*******************************\r\n");
                    sle_print("L610 ready\r\n");
                    sle_print("*******************************\r\n");
                    g_l610_ready = 1; 
                }
               
                // MQTT功能已启动状态   
                if ((g_gateway_status >= GATEWAY_MQTT_READY)&&(strstr(g_app_uart_int_rx_buff, "MQTTBREAK")||strstr(g_app_uart_int_rx_buff, "gateway_reboot")))
                {
                    g_gateway_status = GATEWAY_MQTT_READY ;
                    hal_reboot_chip();
                }

                if (strstr(g_app_uart_int_rx_buff, "asking_tag") != NULL)
                {
                    g_uart_event = UART_LIGHT_CONTROL ;
                }
                // if(strstr(g_app_uart_int_rx_buff, "+MQTTMSG: 1,1,\"v1/devices/me/attributes\",\"{\"deleted\":[\"fw_checksum_algorithm"))
                // {
                //     uart_buffer_clean();
                //     continue;
                // }
                if(strstr(g_app_uart_int_rx_buff, "{\"fw_title\""))
                {
                    sle_print("fw_title : %s\r\n",g_app_uart_int_rx_buff);
                    g_uart_event = UART_FW_INFO;
                }
                if(strstr(g_app_uart_int_rx_buff, "upg_flag"))
                {
                    uart_buffer_clean();
                    g_uart_event = UART_FW_DOWMLOAD;
                }                
                // if(strstr(g_app_uart_int_rx_buff, "gateway_device_deleted"))
                // {
                //     uart_buffer_clean();
                //     g_uart_event = UART_DEVICE_DELETE;
                // }
                
            }
        }
    }
}



static void uart_progress()
{
    while (1)
    {
        switch (g_uart_event)
        {
            case UART_LIGHT_CONTROL:
            {
                    /*下发配置的数据结构(控制)*/

                    uint8_t peer_addr[SLE_ADDR_LEN] = {0};
                    uint8_t control_group_json_str[BUFFER_SIZE] = {0};
                    uint8_t * control_group_json_str_pointer = strstr(g_app_uart_int_rx_buff,"{\"asking_tag");
                    memcpy(control_group_json_str, control_group_json_str_pointer, strlen(control_group_json_str_pointer));
                    sle_print("control_group_json_str = %s\r\n", control_group_json_str);
                    uart_buffer_clean();
                      
                    cJSON *control_group_json = cJSON_Parse(control_group_json_str);
                    if(!control_group_json)
                    {
                        sle_print ("接收失败\r\n");
                        continue;
                    }
                    else
                    {
                        cJSON *control_group = cJSON_GetObjectItem(control_group_json, "asking_tag");
                        if(!control_group)
                        {
                            cJSON_Delete(control_group_json);
                            continue;
                        }
                        else
                        {
                           
                            hexstr_to_bytes(control_group->valuestring, peer_addr, SLE_ADDR_LEN);
                            
                            sle_mesh_comm_value_t light_control_common_value =
                            {
                                .Company_ID[0] = SLE_UART_MESH_COMPANY_ID_Default,
                                .Device_type[0] = SLE_UART_MESH_DEVICE_TYPE_Led,
                                .TTL[0] = SLE_UART_MESH_TTL_127,
                                .Message_Flag[0] = SLE_UART_MESH_MESSAGE_FLAG_LED_configuration,
                            };
                            memcpy(light_control_common_value.Source_address, g_mac_addr, SLE_ADDR_LEN);
                            memcpy(light_control_common_value.Destination_address, peer_addr, SLE_ADDR_LEN);

                            /*****************************Version 设置***********************************************/
                            mqtt_pub_attributes_num("Version",generate_version(light_control_common_value.Version));
                            /*****************************sle广播***********************************************/
                            sle_announce_data_queue_enqueue(&sle_announce_data_queue, g_mac_addr, SLE_ANNOUNCE_TIME_US_DEFAULT, SLE_ANNOUMCE_FREQUENCY_DEFAULT, control_group->valuestring, strlen(control_group->valuestring), &light_control_common_value, 1);
                            /*****************************上报参数到下发窗口***********************************************/
                            mqtt_pub_attributes_str("asking_tag",control_group->valuestring);
                            /*****************************上报参数到下发窗口***********************************************/
                            cJSON_Delete(control_group_json);
                            
                        }
                    }
            }
            break;
            case UART_SERVER_CHANGE:
            {
                    uint8_t * server_change_str = strstr(g_app_uart_int_rx_buff, "{");
                    cJSON * server_change_json = cJSON_Parse(server_change_str);
                    if(!server_change_json)
                    {
                        uart_buffer_clean();
                         
                        continue;
                    }
                    else
                    {
                        cJSON *server_change = cJSON_GetObjectItem(server_change_json, "server_change");
                        if(!server_change)
                        {
                            cJSON_Delete(server_change_json);
                            uart_buffer_clean();
                            
                            continue;
                        }
                        else
                        {
                            // 获取 HTTP 配置
                            cJSON *http_ip = cJSON_GetObjectItem(server_change, "http_ip");
                            // 获取 MQTT 配置
                            cJSON *organ_id = cJSON_GetObjectItem(server_change, "organ_id");
                            cJSON *profile_id_GT = cJSON_GetObjectItem(server_change, "profile_id_GT");
                            cJSON *device_id_GT = cJSON_GetObjectItem(server_change, "device_id_GT");
                            cJSON *profile_id_sub = cJSON_GetObjectItem(server_change, "profile_id_sub");
                            cJSON *device_id_sub = cJSON_GetObjectItem(server_change, "device_id_sub");
                            cJSON *device_prefix = cJSON_GetObjectItem(server_change, "device_prefix");
                            get_server_info_nv(&server_info);
                            if(!http_ip && !organ_id && !profile_id_GT && !device_id_GT && !profile_id_sub && !device_id_sub && !device_prefix)
                            {
                                cJSON_Delete(server_change_json);
                                uart_buffer_clean();
                                
                                continue;
                            }
                            else
                            {
                                if (cJSON_IsString(http_ip) && (http_ip->valuestring != NULL)) {
                                    sle_print("HTTP IP: %s\n", http_ip->valuestring);
                                    memset(server_info.http_ip, 0, sizeof(server_info.http_ip));
                                    memcpy(server_info.http_ip, http_ip->valuestring, strlen(http_ip->valuestring));
                                }
                                if (cJSON_IsString(organ_id) && (organ_id->valuestring != NULL)) {
                                    sle_print("profile_id_GT: %s\n", organ_id->valuestring);
                                    memset(server_info.organ_id, 0, sizeof(server_info.organ_id));
                                    memcpy(server_info.organ_id, organ_id->valuestring, strlen(organ_id->valuestring));
                                }
                                if (cJSON_IsString(profile_id_GT) && (profile_id_GT->valuestring != NULL)) {
                                    sle_print("profile_id_GT: %s\n", profile_id_GT->valuestring);
                                    memset(server_info.profile_id_gt, 0, sizeof(server_info.profile_id_gt));
                                    memcpy(server_info.profile_id_gt, profile_id_GT->valuestring, strlen(profile_id_GT->valuestring));
                                }
                                if (cJSON_IsString(device_id_GT) && (device_id_GT->valuestring != NULL)) {
                                    sle_print("device_id_GT : %s\n", device_id_GT->valuestring);
                                    memset(server_info.device_id_gt, 0, sizeof(server_info.device_id_gt));
                                    memcpy(server_info.device_id_gt, device_id_GT->valuestring, strlen(device_id_GT->valuestring));
                                }
                                if (cJSON_IsString(profile_id_sub) && (profile_id_sub->valuestring != NULL)) {
                                    sle_print("profile_id_sub: %s\n", profile_id_sub->valuestring);
                                    memset(server_info.profile_id_sub, 0, sizeof(server_info.profile_id_sub));
                                    memcpy(server_info.profile_id_sub, profile_id_sub->valuestring, strlen(profile_id_sub->valuestring));
                                }
                                if (cJSON_IsString(device_id_sub) && (device_id_sub->valuestring != NULL)) {
                                    sle_print("device_id_sub: %s\n", device_id_sub->valuestring);
                                    memset(server_info.device_id_sub, 0, sizeof(server_info.device_id_sub));
                                    memcpy(server_info.device_id_sub, device_id_sub->valuestring, strlen(device_id_sub->valuestring));
                                }
                                if (cJSON_IsString(device_prefix) && (device_prefix->valuestring != NULL)) {
                                    sle_print("device_prefix: %s\n", device_prefix->valuestring);
                                    memset(server_info.prefix_sub, 0, sizeof(server_info.http_ip));
                                    memcpy(server_info.prefix_sub, device_prefix->valuestring, strlen(device_prefix->valuestring));
                                }
                                cJSON_Delete(server_change_json);
                                uart_buffer_clean();
                                set_server_info_nv(&server_info);
                                get_server_info_nv(&server_info);
                                mqtt_pub_server_info(&server_info);
                                sle_print("*******************************\r\n");
                                sle_print("!!GET NEW SERVER!!\r\n");
                                sle_print("*******************************\r\n");
                            }
                        }
                    }

            }
            break;
            case UART_FW_INFO:
            {
                 
                uint8_t * fw_info_str = strstr(g_app_uart_int_rx_buff, "{\"fw_title\"");
                sle_print("fw_info_str:%s\r\n",fw_info_str);
                uint8_t * fw_info_json = cJSON_Parse(fw_info_str);
                if (!fw_info_json)
                {
                    sle_print("Parse Error");
                    uart_buffer_clean();
                    continue;
                }
                cJSON *fw_size = cJSON_GetObjectItem(fw_info_json, "fw_size");
                cJSON *fw_version = cJSON_GetObjectItem(fw_info_json, "fw_version");
                if(!fw_size || !fw_version)
                {
                    sle_print("not fw_size or fw_version");
                    cJSON_Delete(fw_info_json);
                    uart_buffer_clean();
                    continue;
                }
                g_ota_param.fw_size = fw_size->valuedouble;
                memcpy(g_ota_param.fw_version, fw_version->valuestring, strlen(fw_version->valuestring));
                sle_print("fw_size:%u\r\n",g_ota_param.fw_size);
                
                OTA_init(g_ota_param.fw_size);
                uart_buffer_clean();
                mqtt_pub_attributes_str("upg_flag",fw_version->valuestring);
            }
            break;
            case UART_FW_DOWMLOAD:
            {
                if(g_ota_param.fw_size > 0)
                {
                     
                    mqtt_ota();
                    
                }
            }
            break;
            case UART_DEVICE_DELETE:
            {
                g_gateway_status = GATEWAY_MQTT_READY ;
                gt_queue_clearQueue(&gt_queue_device_mac);
                http_get_sublist_version();
                uart_buffer_clean();
                g_gateway_status = GATEWAY_SLE_CLIENT_ENABLE ;  
            }
            break;
        }
        g_uart_event = UART_NO_ACT;
        osal_msleep(10);
    }
    
}