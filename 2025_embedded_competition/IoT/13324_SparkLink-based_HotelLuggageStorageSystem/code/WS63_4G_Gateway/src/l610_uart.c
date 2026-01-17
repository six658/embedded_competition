#include "l610_uart.h"
#include "sle_announce.h"
#include "component.h"
#include "gt_common.h"
#include "OTA.h"
/**
 * @brief [发送某指令 -> 判断接受 -> 返回bool状态值]
 *
 * @param [send_cmd] [发送数据]
 * @param [expect] [期望返回]……
 *
 * @return [是否收到指定内容的bool状态值]
 */
bool uart_send(uint8_t *send_cmd, uint8_t *expect)
{
    uapi_uart_write(UART_BUS_1, send_cmd, strlen(send_cmd), 0);
    printf("send cmd: %s\r\n", send_cmd);
    osal_msleep(100);

    if (overtime_checker(&g_receive_over_flag, 0, 1000) == RECEIVE_SUCCESS)
    {
        printf("receive:%s\r\n", g_app_uart_int_rx_buff);
        // 无期望值 or 满足期望值
        if (!expect || strstr(g_app_uart_int_rx_buff, expect))
        {
            uart_buffer_clean();
            return EXPECRT;
        }
        else
        {
            uart_buffer_clean();
            return UNEXPECT;
        }
    }
    else // TIMEOVER
    {
        printf("receive timeout:%s", send_cmd);
        uart_buffer_clean();
        return UNEXPECT;
    }
}

/**
 * @brief [uart_send 的httpact=1特供版]
 *        [发送 httpact=1 -> 延时等待直到https -> 返回连接状态值]
 *
 * @param [参数1 timeout] [http最大超时时间]
 *
 * @return [返回post连接状态值]
 */
uint8_t uart_send_httpact(uint32_t timeout)
{
    uapi_uart_write(UART_BUS_1, "AT+HTTPACT=1,30\r\n", strlen("AT+HTTPACT=1,30\r\n"), 0);
    printf("send cmd: %s\r\n", "AT+HTTPACT=1,30\r\n");
    uint32_t start_time = uapi_tcxo_get_ms();

    while (!g_receive_over_flag || strstr(g_app_uart_int_rx_buff, "HTTPS") == NULL)
    {
        osal_msleep(5);
        uint32_t current_time = uapi_tcxo_get_ms(); // 获取当前时间戳
        if ((current_time - start_time) >= timeout)
        {
             
            uart_buffer_clean();
            return TIMEOVER;
        }
    }
    printf("receive:%s\r\n", g_app_uart_int_rx_buff);
     
    if (strstr(g_app_uart_int_rx_buff, "HTTPS: 1"))
    {
        uart_buffer_clean();
        return HTTPCONNECT_SUCCESS;
    }
    else
    {
        uart_buffer_clean();
        return HTTPCONNECT_FAIL;
    }
}

/**
 * @brief [用uart_send 执行httpact的所有参数设置]
 *        [设置api-> 设置data_len -> 设置data]
 *
 * @param [参数1] [http_addr]
 * @param [参数2] [http_data]
 *
 * @return [返回值的含义及可能的取值范围]
 */
void uart_send_http_ready(uint8_t *http_addr, uint8_t *http_data)
{
    printf("\r\n*****HTTP_POST*****:\r\n%s\r\n******************************\r\n", http_addr);
    uart_send(http_addr, "OK");
    uint8_t http_send_cmd_number[30] = {0};
    sprintf(http_send_cmd_number, "AT+HTTPDATA=%d\r\n", strlen(http_data));
    uart_send(http_send_cmd_number, ">");
    uart_send(http_data, "OK");
}

/**
 * @brief [执行 uart_send_http_ready 和 uart_send_httpact, 直到获取到 http post内容]
 *        [post连接成功后,将有效数据("{"代表json)复制到 result_data中]
 *
 * @param api API的URL路径
 * @param function 具体的功能路径
 * @param http_data 要发送的HTTP数据
 * @param result_data 用于存储接收到的响应数据的缓冲区
 * @param result_data_len 响应数据缓冲区的长度
 */
void uart_send_httpact_stable(uint8_t *api, uint8_t *function, uint8_t *http_data, uint8_t *result_data, size_t result_data_len)
{
    uint8_t retry_time = 0;
    uint8_t max_retry_time = 10;
    // 网络问题会尝试重连 HTTPCONNECT_FAIL
    do
    {
        uint8_t httppost_gateway[200] = {0};
        sprintf(httppost_gateway, "AT+HTTPSET=\"URL\",\"%s/%s\"\r\n", api, function);
        uart_send_http_ready(httppost_gateway, http_data);
        osal_msleep(200);
        retry_time++;
        if (retry_time > max_retry_time)
            hal_reboot_chip();
    } while (uart_send_httpact(3000) == HTTPCONNECT_FAIL);

    uapi_uart_write(UART_BUS_1, "AT+HTTPREAD\r\n", strlen("AT+HTTPREAD\r\n"), 0);

    printf("send cmd: %s\r\n", "AT+HTTPREAD\r\n");

    if (overtime_checker(&g_receive_over_flag, 0, 2000) == RECEIVE_SUCCESS)
    {
        printf("receive:%s\r\n", g_app_uart_int_rx_buff);
        //("{"代表json)
        uint8_t *http_result_json_str = strstr(g_app_uart_int_rx_buff, "{");
        if (http_result_json_str)
            memcpy_s(result_data, result_data_len, g_app_uart_int_rx_buff, g_app_uart_int_rx_buff_index);
        else
        {
            result_data = NULL;
        }
        uart_buffer_clean();
    }
    else
    {
        printf("receive timeout:%s\r\n", function);
        result_data = NULL;
    }
}
/**
 * @brief [清空g_app_uart_int_rx_buff和index]
 */
void uart_buffer_clean()
{
    memset(g_app_uart_int_rx_buff, 0, BUFFER_SIZE);
    g_app_uart_int_rx_buff_index = 0;
    g_receive_over_flag = 0;  
}
/**
 * @brief [初始化L610]
 */
void l610_mipcall_init(void)
{
    uart_send("AT+CFUN=15\r\n", NULL);
    overtime_checker(&g_l610_ready, 0 , 10000);
    uart_send("AT\r\n", "OK");
    uart_send("ATE0\r\n", "OK");
    uart_send("AT+MIPCALL=0\r\n", NULL);
    uint8_t mipcall_time = 0;
    do
    {
        uart_send("AT+MIPCALL=1\r\n", "OK");
        mipcall_time++;
        if (mipcall_time > 10)
            hal_reboot_chip();
    } while (uart_send("AT+MIPCALL?\r\n", "+MIPCALL: 1") == UNEXPECT);
}

void l610_mqtt_init(gateway_authentication_t *gateway_authentication)
{

    uint8_t mqtt_login_cmd[200] = {0};
    sprintf(mqtt_login_cmd, "AT+MQTTUSER=1,\"%s\",\"%s\",\"%s\"\r\n", gateway_authentication->userName, gateway_authentication->password, gateway_authentication->clientId);
    uart_send(mqtt_login_cmd, "+MQTTOPEN");

    uint8_t mqtt_open_cmd[200] = {0};
    //+MQTTOPEN=<Clientid>,<Remote IP/URL>,<RemotePort>,<Cleansession flag>,<Keepalive time>[,<UseTls>] 
    sprintf(mqtt_open_cmd, "AT+MQTTOPEN=1,\"%s\",%s,0,60\r\n", gateway_authentication->mqtt_ip, gateway_authentication->mqtt_port);

    uint8_t mqtt_open_ask_cmd[] = "AT+MQTTCLOSE?\r\n";

    uint8_t mipcall_time = 0;
    do
    {
        uart_send(mqtt_open_cmd, "+MQTTOPEN");
        mipcall_time++;
        if (mipcall_time > 10)
            hal_reboot_chip();
    } while (uart_send(mqtt_open_ask_cmd, "+MQTTCLOSE: 1") == UNEXPECT);
    //+MQTTSUB=<Client id>,<Topic/Topic id>,<Qos> 
    uart_send("AT+MQTTSUB=1,\"v1/devices/me/rpc/request/+\",1\r\n", "+MQTTSUB");
    uart_send("AT+MQTTSUB=1,\"v1/devices/me/attributes/response/+\",1\r\n", "+MQTTSUB");
    uart_send("AT+MQTTSUB=1,\"v1/devices/me/attributes\",1\r\n", "+MQTTSUB");

    printf("*******************************************\r\n");
    printf("*******************************************\r\n");
    printf("Uart_MQTT_Test Init Success!\r\n");
    printf("*******************************************\r\n");
    printf("*******************************************\r\n");
}

/**
 * @brief [中间件获取 mqtt服务器域名和端口]
 */
void http_mqttdomain_ask()
{
    uint8_t attempts = 0;
    uint8_t max_attempts = 5;
    uint8_t http_result_str[BUFFER_SIZE] = {0};
    /**************************特定 http data************************************/
    uint8_t mqtt_domain_ask[] = "{\"Domain\":0}";
/**************************特定 http data************************************/
re_ask:
    memset(http_result_str, 0, sizeof(http_result_str));
    attempts++;
    if (attempts > max_attempts)
    {
        // 超过最大尝试次数，重启
        hal_reboot_chip();
    }
    do
    {
        uart_send_httpact_stable(server_info.http_ip, "gateway/mqttdomain", mqtt_domain_ask, http_result_str, sizeof(http_result_str));
    } while (!http_result_str); // 检查是否获取到有效数据
    uint8_t *http_result_json_str = strstr(http_result_str, "{");

    /***************************cJSON解析***********************************/
    cJSON *http_result_json = cJSON_Parse(http_result_json_str);
    if (!http_result_json)
    {
        // JSON 解析失败
        printf("Failed to parse JSON data.\r\n");
        goto re_ask;
    }

    /**************************自定义data区************************************/
    cJSON *mqtt_domain = cJSON_GetObjectItem(http_result_json, "Domain");
    cJSON *mqtt_port = cJSON_GetObjectItem(http_result_json, "Port");

    if (!mqtt_domain || !mqtt_port)
    {
        // 未找到 Domain 或 Port 字段
        printf("Domain or Port not found in JSON data.\r\n");
        cJSON_Delete(http_result_json);
        goto re_ask;
    }

    // 输出获取到的 MQTT 域名和端口
    printf("MQTT Domain: %s \r\n", mqtt_domain->valuestring);

    printf("MQTT Port: %d \r\n", mqtt_port->valueint);

    sprintf(gateway_authentication.mqtt_ip, "%s", mqtt_domain->valuestring);
    sprintf(gateway_authentication.mqtt_port, "%d", mqtt_port->valueint);

    set_gateway_authentication_nv(&gateway_authentication);

    cJSON_Delete(http_result_json);
}

/**
 * @brief [中间件获取 mqtt网关鉴权信息和后续消息token]
 */
void http_gateway_create()
{
    uint8_t attempts = 0;
    uint8_t max_attempts = 5;
    uint8_t http_result_str[BUFFER_SIZE] = {0};
    /**************************特定 http data************************************/
    uint8_t http_gateway_create[1000] = {0};
    sprintf(http_gateway_create, "{\"Gateway\":{\"mac\":\"%02x%02x%02x%02x%02x%02x\",\
\"organization_id\":\"%s\",\"device_profile_id\":\"%s\",\"profile_id\":\"%s\"}}",
            g_mac_addr[0], g_mac_addr[1], g_mac_addr[2], g_mac_addr[3], g_mac_addr[4], g_mac_addr[5], server_info.organ_id, server_info.device_id_gt, server_info.profile_id_gt);
/**************************特定 http data************************************/
re_ask:
    memset(http_result_str, 0, sizeof(http_result_str));
    attempts++;
    if (attempts > max_attempts)
    {
        // 超过最大尝试次数，重启
        hal_reboot_chip();
    }
    do
    {
        uart_send_httpact_stable(server_info.http_ip, "gateway/create", http_gateway_create, http_result_str, sizeof(http_result_str));
    } while (!http_result_str); // 检查是否获取到有效数据
    uint8_t *http_result_json_str = strstr(http_result_str, "{");

    cJSON *http_result_json = cJSON_Parse(http_result_json_str);
    if (!http_result_json)
    {
        // JSON 解析失败
        printf("Failed to parse JSON data.\r\n");
        goto re_ask;
    }
    /**************************自定义data区************************************/
    cJSON *gateway_create_status = cJSON_GetObjectItem(http_result_json, "gateway_create_status");
    cJSON *gateway_create_result = cJSON_GetObjectItem(http_result_json, "gateway_create_result");
    cJSON *token = cJSON_GetObjectItem(http_result_json, "token");
    if (!gateway_create_status || !gateway_create_result || !token)
    {
        // 未找到 gateway_create_status 字段
        printf("gateway_create_status not found in JSON data.\r\n");
        cJSON_Delete(http_result_json);
        goto re_ask;
    }
    cJSON *clientId = cJSON_GetObjectItem(gateway_create_result, "clientId");
    cJSON *userName = cJSON_GetObjectItem(gateway_create_result, "userName");
    cJSON *password = cJSON_GetObjectItem(gateway_create_result, "password");
    if (!clientId || !userName || !password)
    {
        // 未找到 gateway_create_status 字段
        printf("clientId not found in JSON data.\r\n");
        cJSON_Delete(http_result_json);
        goto re_ask;
    }
    // 输出获取到的 MQTT 域名和端口
    printf("gateway_create_status: %d\r\n", gateway_create_status->valueint);

    if (gateway_create_status->valueint == 1)
    {
        printf("clientId: %s\r\n", clientId->valuestring);
        printf("userName: %s\r\n", userName->valuestring);
        printf("password: %s\r\n", password->valuestring);
        printf("token: %s\r\n", token->valuestring);
        memcpy(gateway_authentication.token, token->valuestring, strlen(token->valuestring));
        memcpy(gateway_authentication.clientId, clientId->valuestring, strlen(clientId->valuestring));
        memcpy(gateway_authentication.userName, userName->valuestring, strlen(userName->valuestring));
        memcpy(gateway_authentication.password, password->valuestring, strlen(password->valuestring));
        gateway_authentication.save_flag = 1;
        set_gateway_authentication_nv(&gateway_authentication);
    }
    else
    {
        cJSON_Delete(http_result_json);
        goto re_ask;
    }
    cJSON_Delete(http_result_json);
}


void http_get_sublist_version()
{
    uint8_t attempts = 0;
    uint8_t max_attempts = 5;
    uint8_t http_result_str[BUFFER_SIZE] = {0};
/**************************特定 http data************************************/
    uint8_t http_get_sublist_version[200] = {0};
    sprintf(http_get_sublist_version,"{\"token\":\"%s\"}",gateway_authentication.token);
/**************************特定 http data************************************/
re_ask:
    memset(http_result_str, 0, sizeof(http_result_str));
    attempts++;
    if (attempts > max_attempts)
    {
        // 超过最大尝试次数，重启
        hal_reboot_chip();
    }
    do
    {
        uart_send_httpact_stable(server_info.http_ip, "gateway/subdevice/version", http_get_sublist_version, http_result_str, sizeof(http_result_str));
    } while (!http_result_str); // 检查是否获取到有效数据
    uint8_t *http_result_json_str = strstr(http_result_str, "{");

    cJSON *http_result_json = cJSON_Parse(http_result_json_str);
    if (!http_result_json)
    {
        // JSON 解析失败
        printf("Failed to parse JSON data.\r\n");
        goto re_ask;
    }
    /**************************自定义data区************************************/
    cJSON *subdevice_macs = cJSON_GetObjectItem(http_result_json, "subdevice_macs");
    cJSON *version = cJSON_GetObjectItem(http_result_json, "version");
    if (!subdevice_macs || !version )
    {
        // 未找到 gateway_create_status 字段
        printf("subdevice_macs & version not found in JSON data.\r\n");
        cJSON_Delete(http_result_json);
        goto re_ask;
    }
    if(cJSON_IsNumber(version))
    {
        g_announce_version = version->valuedouble;
    }

    size_t array_size = cJSON_GetArraySize(subdevice_macs);
    if (array_size > 0)
    {
        for (size_t i = 0; i < array_size; i++)
        {
            cJSON *mac_item = cJSON_GetArrayItem(subdevice_macs, i);
            if (cJSON_IsString(mac_item))
            {
                uint8_t mac_bytes[SLE_ADDR_LEN] = {0};  
                hexstr_to_bytes(mac_item->valuestring, mac_bytes, SLE_ADDR_LEN);
                sle_print("mac_item->valuestring: %s\n",mac_item->valuestring);
                gt_queue_enqueue(&gt_queue_device_mac, mac_bytes,NULL,NULL);
            }
            
        }
    }
    else 
    {
        sle_print("subdevice_macs is empty\r\n");
    }
    
    cJSON_Delete(http_result_json);
}

void http_subdevice_search(uint8_t *sub_mac, uint8_t *search_result)
{
    uint8_t attempts = 0;
    uint8_t max_attempts = 5;
    uint8_t http_result_str[BUFFER_SIZE] = {0};
    /**************************特定 http data************************************/
    uint8_t mac_addr_str[13] = {0};
    uint8_t sub_mac_addr_str[13] = {0};

    mac_to_str_a(mac_addr_str, g_mac_addr, sizeof(mac_addr_str));
    mac_to_str_a(sub_mac_addr_str, sub_mac, sizeof(sub_mac_addr_str));

    char subDevice_ask_state_json[600] = {0};

    sprintf(subDevice_ask_state_json, "{\"SubDevice\":{\"gateway\": \"%s\",\"mac\": \"%s\",\
\"profile_id\":\"%s\",\"device_profile_id\":\"%s\",\"organization_id\":\"%s\",\"device_prefix\":\"%s\"},\"token\":\"%s\"}",
            mac_addr_str, sub_mac_addr_str,
            server_info.profile_id_sub, server_info.device_id_sub, server_info.organ_id, server_info.prefix_sub, gateway_authentication.token);

    printf("subDevice_ask_state_json:%s\n", subDevice_ask_state_json);
/**************************特定 http data************************************/
re_ask:
    memset(http_result_str, 0, sizeof(http_result_str));
    attempts++;
    if (attempts > max_attempts)
    {
        // 超过最大尝试次数，重启
        hal_reboot_chip();
    }
    do
    {
        uart_send_httpact_stable(server_info.http_ip, "gateway/subdevice", subDevice_ask_state_json, http_result_str, sizeof(http_result_str));
    } while (!http_result_str); // 检查是否获取到有效数据
    uint8_t *http_result_json_str = strstr(http_result_str, "{");

    /***************************cJSON解析***********************************/
    cJSON *http_result_json = cJSON_Parse(http_result_json_str);
    if (!http_result_json)
    {
        // JSON 解析失败
        printf("Failed to parse JSON data.\r\n");
        goto re_ask;
    }

    /**************************自定义data区************************************/
    cJSON *subdevice_create_state = cJSON_GetObjectItem(http_result_json, "subdevice_create_state");
    
    if (!subdevice_create_state )
    {
        printf("subdevice_create_state  not found in JSON data.\r\n");
        cJSON_Delete(http_result_json);
        goto re_ask;
    }
    printf("subdevice_create_state: %d\r\n", subdevice_create_state->valueint);
    switch (subdevice_create_state->valueint)
    {
    case 1:
    {
        printf("subdevice_create_first_build\r\n");
    }
    break;
    case -1:
    {
        cJSON *gateway = cJSON_GetObjectItem(http_result_json, "gateway");
        if (strlen(gateway->valuestring) > 0)
        {
            printf("subdevice_create_has existed\r\n");
            uint8_t belong_gateway_mac[SLE_ADDR_LEN] = {0};
            hexstr_to_bytes(gateway->valuestring, belong_gateway_mac, SLE_ADDR_LEN);
            if (memcmp(belong_gateway_mac, g_mac_addr, SLE_ADDR_LEN) == 0)
            {
                printf("subdevice_create_has existed and belong to this gateway\r\n");
                subdevice_create_state->valueint = 1;
            }else 
            {
                printf("subdevice_create_has existed but not belong to this gateway\r\n");
            }
        }
    }
    break;
    case 0:
    default:
    {
        printf("unknow error\r\n");
        cJSON_Delete(http_result_json);
        goto re_ask;
    }
    }
    *search_result = subdevice_create_state->valueint;
    cJSON_Delete(http_result_json);
}


void mqtt_pub_attributes_str(uint8_t *name, uint8_t *value)
{
    //+MQTTPUB=<Client id>,<Topic/Topic id>,<Qos>,<Retain flag>,<Payload/Datasize>
    uint8_t mqtt_pub_attributes[200] = {0};
    sprintf(mqtt_pub_attributes, "AT+MQTTPUB=1,\"v1/devices/me/telemetry\",1,0,\"{\\22%s\\22:\\22%s\\22}\"\r\n", name, value);
    uart_send(mqtt_pub_attributes, NULL);
}

void mqtt_pub_attributes_num(uint8_t *name, uint32_t value)
{
    uint8_t mqtt_pub_attributes[200] = {0};
    sprintf(mqtt_pub_attributes, "AT+MQTTPUB=1,\"v1/devices/me/telemetry\",1,0,\"{\\22%s\\22:%d}\"\r\n", name,value);
    uart_send(mqtt_pub_attributes, NULL);
}

void mqtt_pub_attributes_sub(uint8_t *sub_mac, uint8_t *gateway_mac, sle_meshing_msg_t *meshing_value, uint8_t light_type, uint8_t *reset_time ,uint8_t TTL)
{
    uint8_t create_device[1000] = {0};

    /*额定功率设置*/
    uint8_t rated_power = 12;
    if (light_type == 1)
        rated_power = 12;
    else if (light_type == 2)
        rated_power = 18;
    else if (light_type == 3)
        rated_power = 18;
    else if (light_type == 4)
        rated_power = 36;
    /*子设备mac*/
    uint8_t sub_mac_str[13] = {0};
    mac_to_str_a(sub_mac_str, sub_mac, sizeof(sub_mac_str));
    /*网关mac*/
    uint8_t gateway_mac_str[13] = {0};
    mac_to_str_A(gateway_mac_str, gateway_mac, sizeof(gateway_mac_str));
    /*休眠时延*/
    uint16_t light_on_time = convert2BToUint16(meshing_value->light_param.light_on_time);
    /*关灯时延*/
    uint16_t light_off_time = convert2BToUint16(meshing_value->light_param.light_off_time);
    /*渐变时延*/
    uint16_t change_light_time = convert2BToUint16(meshing_value->light_param.change_light_time);
    /*启动次数*/
    uint16_t reset_time_num = convert2BToUint16(reset_time);
    /*实际能耗*/
    uint64_t energy = convert8BToUint64(meshing_value->energy);
    double energy_double = (double)(energy / 1000000.0);
    /*原始能耗*/
    uint64_t oral_energy = convert8BToUint64(meshing_value->oral_energy);
    double oral_energy_double = (double)(oral_energy / 1000000.0);
    /*第一组号*/
    uint32_t group_1 = bytes_to_num(meshing_value->group_1, SLE_ADDR_LEN);
    /*第二组号*/
    uint32_t group_2 = bytes_to_num(meshing_value->group_2, SLE_ADDR_LEN);
    /*发射功率*/
    int8_t tx_power = meshing_value->tx_power;

    sprintf(create_device, "AT+MQTTPUB=1,\"v1/gateway/telemetry\",1,0,\"{\\22%s\\22:[{\
\\22light_mode\\22:%d,\
\\22light_off_Brightness\\22:%d,\
\\22nobody_Brightness\\22:%d,\
\\22somebody_Brightness\\22:%d,\
\\22fixed_Brightness\\22:%d,\
\\22realtime_Brightness\\22:%d,\
\\22light_on_time\\22:%d,\
\\22light_off_time\\22:%d,\
\\22change_light_time\\22:%d,\
\\22is_open_off_light_time\\22:%d,\
\\22group_id_1\\22:\\22%d\\22,\
\\22group_id_2\\22:\\22%d\\22,\
\\22tx_power\\22:%d,\
\\22energy\\22:%.2f,\
\\22oral_energy\\22:%.2f,\
\\22light_type\\22:%d,\
\\22reset_time\\22:%d,\
\\22is_online\\22:%d,\
\\22rated_power\\22:%d,\
\\22light_soft_version\\22:\\22V%d.%d.%d\\22,\
\\22TTL\\22:%d,\    
\\22floor_id\\22:%d}]}\"\r\n",
    sub_mac_str,
    meshing_value->light_param.light_mode[0],
    meshing_value->light_param.light_off_Brightness[0],
    meshing_value->light_param.nobody_Brightness[0],
    meshing_value->light_param.somebody_Brightness[0],
    meshing_value->light_param.fixed_Brightness[0],
    meshing_value->realtime_Brightness,
    light_on_time,
    light_off_time,
    change_light_time,
    meshing_value->is_open_off_light_time,
    group_1, group_2,
    tx_power,
    energy_double,
    oral_energy_double,
    light_type,
    reset_time_num,
    meshing_value->is_online,
    rated_power,
    meshing_value->light_soft_version[0],
    meshing_value->light_soft_version[1],
    meshing_value->light_soft_version[2],
    TTL,
    meshing_value->floor_id);


    if(!uart_send(create_device, "OK"))
    {
        hal_reboot_chip();
    };
}


void mqtt_pub_server_info(server_info_t * server_info)
{
    uint8_t mqtt_pub_attributes[1000] = {0};
    sprintf(mqtt_pub_attributes,"AT+MQTTPUB=1,\"v1/devices/me/telemetry\",0,0,\
\"{\\22server_change\\22:{\
\\22http_ip\\22:\\22%s\\22,\
\\22organ_id\\22:\\22%s\\22,\
\\22profile_id_GT\\22:\\22%s\\22,\
\\22device_id_GT\\22:\\22%s\\22,\
\\22profile_id_sub\\22:\\22%s\\22,\
\\22device_id_sub\\22:\\22%s\\22,\
\\22device_prefix\\22:\\22%s\\22\
}}\"\r\n"
,server_info->http_ip
,server_info->organ_id
,server_info->profile_id_gt
,server_info->device_id_gt
,server_info->profile_id_sub
,server_info->device_id_sub
,server_info->prefix_sub);
    
 
    uart_send(mqtt_pub_attributes, NULL);
}



 /**
 * @brief [uart_send 的mqtt_ota特供版]
 *        [发送 mqtt_pub请求升级数据  -> 取得相关缓冲区 -> Get_FirmwareData_Plus函数解析载入flash]
 *
 */
void mqtt_ota()
{
    
    do
    {
        if(g_ota_param.fw_chunk_num == g_ota_param.last_fw_chunk_num)
        {
            g_ota_param.chunk_num_repeat_times++;
            if(g_ota_param.chunk_num_repeat_times > 10)
            {
                mqtt_pub_attributes_str("upg_flag","升级意外暂停，设备自动重启");
                hal_reboot_chip();
            }
        }
        g_ota_param.last_fw_chunk_num = g_ota_param.fw_chunk_num;
        uint8_t mqtt_cmd[100] = {0};
        snprintf(mqtt_cmd, sizeof(mqtt_cmd), "AT+MQTTPUB=1,\"v2/fw/request/1/chunk/%d\",1,0,\"%d\"\r\n", g_ota_param.fw_chunk_num, OTA_PER_BAG_SIZE);
        uapi_uart_write(UART_BUS_1,mqtt_cmd, strlen(mqtt_cmd),0);
        osal_msleep(300);
        printf("mqtt_cmd :%s\r\n",mqtt_cmd);
        
        if (overtime_checker(&g_receive_over_flag, 0, 1000) == RECEIVE_SUCCESS)
        {
            Get_FirmwareData_Plus(g_app_uart_int_rx_buff,g_app_uart_int_rx_buff_index); 
            uart_buffer_clean();
        }else
        {
            uart_buffer_clean();
        }
        
    } while (g_ota_param.fw_offset < g_ota_param.fw_size);
    osal_printk("offset = %d, fw_size = %d\r\n", g_ota_param.fw_offset, g_ota_param.fw_size);

    errcode_t ret = uapi_upg_request_upgrade(false);
    if (ret != ERRCODE_SUCC)
    {
        osal_printk("uapi_upg_request_upgrade error = 0x%x\r\n", ret);
        return ;
    }
    mqtt_pub_attributes_str("upg_flag","校验完成，重启升级");
    upg_reboot();
}
