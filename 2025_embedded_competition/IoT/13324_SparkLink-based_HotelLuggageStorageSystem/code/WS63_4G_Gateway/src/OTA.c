#include "OTA.h"



void OTA_init(uint32_t file_size)
{
        /* OTA参数 */
        uint32_t max_len = 0;

        /* 1. 初始化update模块 */
        errcode_t ret = uapi_partition_init(); /* 该接口可以重复调用 */
        if (ret != ERRCODE_SUCC)
        {
            osal_printk("uapi_partition_init error. ret = 0x%08x\r\n", ret);
        }
        osal_printk("uapi_partition_init success\r\n");
    
        /* 2. 获取APP升级文件大小上限. */
        max_len = uapi_upg_get_storage_size();
        if (file_size > max_len)
        {
            osal_printk("file_size > max_size, max_len = %u\r\n", max_len);
            return ERRCODE_FAIL;
        }
        osal_printk("max_len = %u\r\n", max_len);
    
        /* 3. 将升级文件的大小，传给uapi_upg_prepare函数，执行升级准备工作 */
        upg_prepare_info_t prepare_info;
        prepare_info.package_len = file_size;
        ret = uapi_upg_prepare(&prepare_info);
        if (ret != ERRCODE_SUCC)
        {
            osal_printk("uapi_upg_prepare error = 0x%x\r\n", ret);
        }
        osal_printk("uapi_upg_prepare success\r\n\r\n");
        osal_printk("file_size: %d\r\n", file_size);
    
        return 0;
}

void extract_firmware_data(uint8_t *rx_buff, uint16_t rx_buff_len , uint8_t *firmware ,uint16_t * firmware_buff_len) {
    uint8_t * mqmsg_start = strstr(rx_buff, "+MQTTMSG: 1,1,\"v2/fw/response/1/chunk/");
    uint8_t * fw_start_pos = strstr(rx_buff, "\",\"");
    printf("extract_firmware_data\r\n");
    if(mqmsg_start && fw_start_pos)
    {
        for (size_t i = 0; i < fw_start_pos - mqmsg_start; i++)
        {
            printf("%c",mqmsg_start[i]);
            /* code */
        }
        printf("\r\n");
        
        mqmsg_start += strlen("+MQTTMSG: 1,1,\"v2/fw/response/1/chunk/");
        uint16_t chunk_num = atoi(mqmsg_start);
        printf("chunk_num = %d\r\n",chunk_num);
        
      
        fw_start_pos+= strlen("\",\"");
        uint16_t mqmsg_start_len = fw_start_pos - rx_buff;
        
        *firmware_buff_len = rx_buff_len - mqmsg_start_len - 3; // 
        printf("firmware_buff_len = %ld\r\n",*firmware_buff_len);

        printf("\r\n");
        for (size_t i = 0; i < *firmware_buff_len; i++)
        {
            // printf("%02x",fw_start_pos[i]);
            firmware[i] =  fw_start_pos[i];
        }
        printf("\r\n");
         
    }

}



// 接收到的 rx_buff 直接放在这里面进行写入
void Get_FirmwareData_Plus(uint8_t *rx_buff, uint16_t rx_length) {
    uint8_t firmware_buff[2500] = {0};
    uint16_t firmware_buff_len = 0;
    printf("Get_FirmwareData_Plus\r\n");

    extract_firmware_data(rx_buff , rx_length , firmware_buff ,&firmware_buff_len);

    
    if (firmware_buff_len > 0) {
        errcode_t ret = uapi_upg_write_package_sync(g_ota_param.fw_offset, firmware_buff, firmware_buff_len);
        if(ret != ERRCODE_SUCC) {
            sle_print("uapi_upg_write_package_sync error = 0x%x\r\n", ret);
        };
        g_ota_param.fw_offset += firmware_buff_len ;
        g_ota_param.fw_chunk_num ++ ;

        uint8_t percent[10] = {0};
        double percent_double =  (double)g_ota_param.fw_offset*100.0/g_ota_param.fw_size;
        sprintf(percent, "%.4f%%", percent_double);
        printf ("percent_double :%s\r\n",percent);
        mqtt_pub_attributes_str("upg_flag", percent);
    }
    
    return ;
}
 