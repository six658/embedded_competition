#include "nv_data.h"

errcode_t set_gateway_authentication_nv(gateway_authentication_t *gateway_authentication)
{
    errcode_t ret;
    ret = uapi_nv_write(GATEWAY_INFO_KEY_ID, (uint8_t *)gateway_authentication, sizeof(gateway_authentication_t));
    if (ret != ERRCODE_SUCC)
    {
        return ret;
    }
    return ret;
}

errcode_t get_gateway_authentication_nv(gateway_authentication_t *gateway_authentication)
{
    errcode_t ret;
    if (gateway_authentication == NULL)
    {
        return ERRCODE_FAIL;
    }
    uint16_t read_len;
    ret = uapi_nv_read(GATEWAY_INFO_KEY_ID, sizeof(gateway_authentication_t), &read_len, (uint8_t *)gateway_authentication);
    if (ret != ERRCODE_SUCC)
    {
        return ret;
    }
    return ret;
}
void print_gateway_authentication_t(gateway_authentication_t *gateway_authentication)
{
    printf("usrname : %s\r\n",gateway_authentication->userName);
    printf("clientId : %s\r\n",gateway_authentication->clientId);
    printf("password : %s\r\n",gateway_authentication->password);
    printf("token : %s\r\n",gateway_authentication->token);
    printf("save_flag : %d\r\n",gateway_authentication->save_flag);
    printf("version : %d\r\n",gateway_authentication->Verison);    
}
void clean_server_info(server_info_t *server_info)
{
    memset(server_info->http_ip,0,sizeof(server_info->http_ip));
    memset(server_info->organ_id,0,sizeof(server_info->organ_id));
    memset(server_info->profile_id_gt,0,sizeof(server_info->profile_id_gt));
    memset(server_info->profile_id_sub,0,sizeof(server_info->profile_id_sub));
    memset(server_info->prefix_sub,0,sizeof(server_info->prefix_sub));
    memset(server_info->device_id_gt,0,sizeof(server_info->device_id_gt));
    memset(server_info->device_id_sub,0,sizeof(server_info->device_id_sub));
    printf("server_info clean success!!!\r\n");
}
errcode_t set_server_info_nv(server_info_t *server_info)
{
    errcode_t ret;
    ret = uapi_nv_write(SERVER_INFO_KEY_ID, (uint8_t *)server_info, sizeof(server_info_t));
    if (ret != ERRCODE_SUCC)
    {
        return ret;
    }
    return ret;
}

errcode_t get_server_info_nv(server_info_t *server_info)
{
    errcode_t ret;
    if (server_info == NULL)
    {
        return ERRCODE_FAIL;
    }
    uint16_t read_len;
    ret = uapi_nv_read(SERVER_INFO_KEY_ID, sizeof(server_info_t), &read_len, (uint8_t *)server_info);
    if (ret != ERRCODE_SUCC)
    {
        return ret;
    }
    return ret;

    print_server_info_t(server_info);
}
void print_server_info_t(server_info_t *server_info)
{
    printf("http_ip : %s\r\n",server_info->http_ip);
    printf("organ_id : %s\r\n",server_info->organ_id);
    printf("profile_id_gt : %s\r\n",server_info->profile_id_gt);
    printf("device_id_gt : %s\r\n",server_info->device_id_gt);
    printf("profile_id_sub : %s\r\n",server_info->profile_id_sub);
    printf("device_id_sub : %s\r\n",server_info->device_id_sub);
    printf("prefix_sub : %s\r\n",server_info->prefix_sub);
}


errcode_t set_soft_version_nv(soft_version_t *soft_version)
{
    errcode_t ret;
    ret = uapi_nv_write(SOFT_VERSION_KEY_ID, (uint8_t *)soft_version, sizeof(soft_version_t));
    if (ret != ERRCODE_SUCC)
    {
        return ret;
    }
    return ret;
}

errcode_t get_soft_version_nv(soft_version_t *soft_version)
{
    errcode_t ret;
    if (soft_version == NULL)
    {
        return ERRCODE_FAIL;
    }
    uint16_t read_len;
    ret = uapi_nv_read(SOFT_VERSION_KEY_ID, sizeof(soft_version_t), &read_len, (uint8_t *)soft_version);
    if (ret != ERRCODE_SUCC)
    {
        return ret;
    }
    return ret;
}



