#ifndef NV_DATA_H
#define NV_DATA_H

#include "nv_common_cfg.h"
#include "common_def.h"
#include "nv.h"
#include "securec.h"   

 
errcode_t set_gateway_authentication_nv(gateway_authentication_t *gateway_authentication);
errcode_t get_gateway_authentication_nv(gateway_authentication_t *gateway_authentication);
void print_gateway_authentication_t(gateway_authentication_t *gateway_authentication);


errcode_t set_server_info_nv(server_info_t *server_info);
errcode_t get_server_info_nv(server_info_t *server_info);
void print_server_info_t(server_info_t *server_info);
void clean_server_info(server_info_t *server_info);


errcode_t set_soft_version_nv(soft_version_t *soft_version);
errcode_t get_soft_version_nv(soft_version_t *soft_version);


#endif