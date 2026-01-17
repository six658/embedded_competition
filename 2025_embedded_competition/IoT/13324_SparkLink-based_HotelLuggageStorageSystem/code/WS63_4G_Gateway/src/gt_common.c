#include "gt_common.h"
 
/**************全局变量****************/
uint8_t g_mac_addr[SLE_ADDR_LEN] = {0};
gateway_authentication_t gateway_authentication = {0};
server_info_t server_info = {0};
soft_version_t soft_version = {0};
mqtt_info_t mqtt_info = {0};
Queue gt_queue_device_mac = {0}; 
uint32_t g_announce_version = 0;
g_uart_event_t g_uart_event = 0 ;
g_gateway_status_t g_gateway_status = 0;
g_ota_param_t g_ota_param = {0};
uint8_t overtime_checker(uint8_t * check_status,uint8_t normal_status,uint32_t timeout )
{
    uint32_t start_time = uapi_tcxo_get_ms();  // 获取当前时间戳
 
    while (*check_status==normal_status)
    {
        osal_msleep(5);
        uint32_t current_time = uapi_tcxo_get_ms(); // 获取当前时间戳
        if((current_time-start_time) >= timeout)
        {
            printf("overtime_checker timeout\n");
            return TIMEOVER;
        }
    }
    *check_status = normal_status ;
     
    return RECEIVE_SUCCESS;
}
































char middleware_ip[] = "https://sparklight.foreverlightech.com/api";
char organization_id_str[] = "3e7817b0-5e91-4033-bf18-a84a8d98965a";
char profileId_sub[] = "c7ab0fe0-168a-11f0-a95d-07b2a804c205";
char deviceProfileId_sub[] = "c7ab0fe0-168a-11f0-a95d-07b2a804c205"; 
char device_prefix_sub[] = "SZTU01k_";
char device_profile_id_GT[] = "ceba7730-168a-11f0-a95d-07b2a804c205";
char profile_id_GT[] = "ceba7730-168a-11f0-a95d-07b2a804c205";
 

// char organization_id_str[] = "0e84e445-1d6a-4a80-a1e6-f1143e60b7c1";
// uint8_t profileId_sub[] = "674b6f60-315a-11f0-978b-d1d11836057a";
// uint8_t deviceProfileId_sub[] = "674b6f60-315a-11f0-978b-d1d11836057a"; 
// uint8_t device_prefix_sub[] = "SZTU02_";
// char device_profile_id_GT[] = "5ae1cad0-315a-11f0-978b-d1d11836057a";
// char profile_id_GT[] = "5ae1cad0-315a-11f0-978b-d1d11836057a";

// char middleware_ip[] = "http://120.237.20.252:50060";
// char organization_id_str[] = "4170630d-03a5-43f3-8bf0-37107b665317";
// char profile_id_GT[] = "345eb370-33c9-11f0-8748-b389e07101e0";
// char device_profile_id_GT[] = "345eb370-33c9-11f0-8748-b389e07101e0";
// char profileId_sub[] = "3d2e4150-33c9-11f0-8748-b389e07101e0";
// char deviceProfileId_sub[] = "3d2e4150-33c9-11f0-8748-b389e07101e0"; 
// char device_prefix_sub[] = "SZTU02_";

// char organization_id_str[] = "c8482d41-1955-47aa-987d-4ea6d415d603";
// char profileId_sub[] =       "b54a5080-21bc-11f0-a95d-07b2a804c205";
// char deviceProfileId_sub[] = "b54a5080-21bc-11f0-a95d-07b2a804c205"; 
// char device_prefix_sub[] = "ZhongTie01k_";
// char device_profile_id_GT[] = "a63959b0-21bc-11f0-a95d-07b2a804c205";
// char profile_id_GT[] = "a63959b0-21bc-11f0-a95d-07b2a804c205";
 
// char organization_id_str[] = "0fe16ac6-642b-410c-83f0-79ac530d0775";
// uint8_t profileId_sub[] = "c93d6b90-15cd-11f0-a95d-07b2a804c205";
// uint8_t deviceProfileId_sub[] = "c93d6b90-15cd-11f0-a95d-07b2a804c205"; 
// uint8_t device_prefix_sub[] = "BeiJing01_";
// char device_profile_id_GT[] = "dd76ba30-15cd-11f0-a95d-07b2a804c205";
// char profile_id_GT[] = "dd76ba30-15cd-11f0-a95d-07b2a804c205";
 

// char organization_id_str[] = "e4e6f61e-6cac-470a-80e2-2f63fce8593e";
// uint8_t profileId_sub[] = "a28be9d0-15ce-11f0-a95d-07b2a804c205";
// uint8_t deviceProfileId_sub[] = "a28be9d0-15ce-11f0-a95d-07b2a804c205"; 
// uint8_t device_prefix_sub[] = "BeiJing2_";
// char device_profile_id_GT[] = "928dd3e0-15ce-11f0-a95d-07b2a804c205";
// char profile_id_GT[] = "928dd3e0-15ce-11f0-a95d-07b2a804c205";


// char organization_id_str[] = "f24cdd76-7523-48a1-a1ce-c644d63bfc05";
// uint8_t profileId_sub[] = "8e4893a0-15cf-11f0-a95d-07b2a804c205";
// uint8_t deviceProfileId_sub[] = "8e4893a0-15cf-11f0-a95d-07b2a804c205"; 
// uint8_t device_prefix_sub[] = "HuBei1_";
// char device_profile_id_GT[] = "799cad10-15cf-11f0-a95d-07b2a804c205";
// char profile_id_GT[] = "799cad10-15cf-11f0-a95d-07b2a804c205";


// char organization_id_str[] = "adb87ef4-7a86-4101-901c-59f75a475496";
// uint8_t profileId_sub[] = "dd261740-15cf-11f0-a95d-07b2a804c205";
// uint8_t deviceProfileId_sub[] = "dd261740-15cf-11f0-a95d-07b2a804c205"; 
// uint8_t device_prefix_sub[] = "HeNan1_";
// char device_profile_id_GT[] = "e8cae530-15cf-11f0-a95d-07b2a804c205";
// char profile_id_GT[] = "e8cae530-15cf-11f0-a95d-07b2a804c205";




// char organization_id_str[] = "7eb94e91-9fbe-463c-8c29-3a0fe3afd023";
// uint8_t profileId_sub[] = "4506cda0-15d0-11f0-a95d-07b2a804c205";
// uint8_t deviceProfileId_sub[] = "4506cda0-15d0-11f0-a95d-07b2a804c205"; 
// uint8_t device_prefix_sub[] = "ShanDong1_";
// char device_profile_id_GT[] = "3ba44e90-15d0-11f0-a95d-07b2a804c205";
// char profile_id_GT[] = "3ba44e90-15d0-11f0-a95d-07b2a804c205";



// char organization_id_str[] = "f78052f6-d1c1-4eeb-b0f1-de67f1af0c24";
// uint8_t profileId_sub[] = "aebb59a0-15d0-11f0-a95d-07b2a804c205";
// uint8_t deviceProfileId_sub[] = "aebb59a0-15d0-11f0-a95d-07b2a804c205"; 
// uint8_t device_prefix_sub[] = "SiChuan1_";
// char device_profile_id_GT[] = "a66b8310-15d0-11f0-a95d-07b2a804c205";
// char profile_id_GT[] = "a66b8310-15d0-11f0-a95d-07b2a804c205";




// char organization_id_str[] = "77b99810-ad6f-4d83-8898-885f765007c7";
// uint8_t profileId_sub[] = "7e2e9bd0-15d0-11f0-a95d-07b2a804c205";
// uint8_t deviceProfileId_sub[] = "7e2e9bd0-15d0-11f0-a95d-07b2a804c205"; 
// uint8_t device_prefix_sub[] = "SiChuan2_";
// char device_profile_id_GT[] = "737c6b40-15d0-11f0-a95d-07b2a804c205";
// char profile_id_GT[] = "737c6b40-15d0-11f0-a95d-07b2a804c205";

