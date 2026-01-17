#include "gt_common.h"
#include <stdlib.h>
#include <time.h>

uint32_t g_version = 0 ;
 
osal_event g_app_client_event = {0};


uint8_t mac_addr[SLE_ADDR_LEN] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06};
gateway_authentication_t gateway_authentication = {0};
server_info_t server_info = {0};
 

uint8_t L610_INIT_FLAG = 0;
gt_uart_receive_state_t gt_uart_receive_state = {0};


void set_sle_mac_nv(sle_mac_t *sle_mac_addr)
{
    
    errcode_t ret;
    ret = uapi_nv_write(NV_ID_SLE_MAC, (uint8_t *)sle_mac_addr , sizeof(gateway_authentication_t));
    if (ret != ERRCODE_SUCC)
    {
        printf("sle mac write error!!!\r\n");
    }

    
 
}

void get_sle_mac_nv(sle_mac_t *sle_mac_addr)
{ 
    static const uint8_t zero_mac[6] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    errcode_t ret; 
    uint16_t read_len;
    ret = uapi_nv_read(NV_ID_SLE_MAC, sizeof(sle_mac_t), &read_len, (uint8_t *)sle_mac_addr);
    if (ret != ERRCODE_SUCC)
    {
        printf("sle mac read error!!!\r\n");   
    }
    if(memcmp(sle_mac_addr->sle_mac, zero_mac, SLE_ADDR_LEN) == 0)
    {
        generate_random_mac(sle_mac_addr->sle_mac);
        printf("generate_random_mac:%02x%02x%02x%02x%02x%02x\r\n",  sle_mac_addr->sle_mac[0],sle_mac_addr->sle_mac[1]
                                                                 ,  sle_mac_addr->sle_mac[2],sle_mac_addr->sle_mac[3]
                                                                 ,  sle_mac_addr->sle_mac[4],sle_mac_addr->sle_mac[5]);
        memcpy(mac_addr, sle_mac_addr->sle_mac, SLE_ADDR_LEN);
        set_sle_mac_nv(sle_mac_addr);
    }
    else 
    {
        memcpy(mac_addr, sle_mac_addr->sle_mac, SLE_ADDR_LEN);
        printf("mac read from nv:%02x%02x%02x%02x%02x%02x\r\n",    mac_addr[0],mac_addr[1]
                                                                 , mac_addr[2],mac_addr[3]
                                                                 , mac_addr[4],mac_addr[5]);
    }
}

 
void generate_random_mac(uint8_t *mac_addr) {

    srand((unsigned int)time(NULL)); // 初始化随机数种子

    if (mac_addr == NULL) {
        return;
    }
 
    for (int i = 0; i < SLE_ADDR_LEN; ++i) {
        mac_addr[i] = rand() % 256;
    }
}


