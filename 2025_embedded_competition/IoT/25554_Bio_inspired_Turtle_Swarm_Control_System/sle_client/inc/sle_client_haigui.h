#ifndef SLE_CLIENT_HAIGUI_H
#define SLE_CLIENT_HAIGUI_H

#include "securec.h"               
#include "sle_device_discovery.h"  
#include "sle_connection_manager.h" 
#include "sle_ssap_client.h"    
#include "soc_osal.h"    
#include "app_init.h"   
#include "common_def.h" 
#include "debug_print.h" 
#include "pinctrl.h"     
#include "gpio.h"       
#include "systick.h"
#include "tcxo.h"
#include "los_memory.h"
#include "../inc/command.h"
#include "../inc/button.h"

#define SLE_ADDR_LEN 6
#define SERVICE_NAME_LEN 32
#define INVALID_CONN_ID UINT16_MAX
#define MAX_PAIRED_DEVICES 2

#define MAX_NON_EXPECTED_ADDRS 10                     



#define SLE_MTU_SIZE_DEFAULT 300     
#define SLE_SEEK_INTERVAL_DEFAULT 100 
#define SLE_SEEK_WINDOW_DEFAULT 100  
#define UUID_16BIT_LEN 2    
#define UUID_128BIT_LEN 16 

#define SLE_PAIR_COMPLETE_TASK_PRIO 25
#define SLE_PAIR_COMPLETE_STACK_SIZE 0x2000

void send_command_to_server(const char *command, const char *service_description, const char *service_name);

#endif