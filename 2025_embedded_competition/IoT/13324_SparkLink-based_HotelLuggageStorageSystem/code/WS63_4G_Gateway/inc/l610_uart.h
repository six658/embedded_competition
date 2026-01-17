#ifndef L610_UART_H
#define L610_UART_H
#include "gt_common.h"
#include "sle_announce.h"
bool uart_send(uint8_t * send_cmd , uint8_t * expect ) ;
void uart_send_http_ready(uint8_t *http_addr,uint8_t *http_data);
uint8_t uart_send_httpact(uint32_t timeout);
void uart_send_httpact_stable(uint8_t *api,uint8_t *function,uint8_t * http_data,uint8_t * result_data,size_t result_data_len);
void uart_buffer_clean();
void l610_mipcall_init(void);
void l610_mqtt_init(gateway_authentication_t * gateway_authentication);

void http_mqttdomain_ask();
void http_gateway_create();
void http_get_sublist_version();
void http_subdevice_search(uint8_t *sub_mac , uint8_t *search_result);

void mqtt_pub_attributes_str(uint8_t *name, uint8_t *value);
void mqtt_pub_attributes_num(uint8_t *name, uint32_t value);
void mqtt_pub_attributes_sub(uint8_t *sub_mac, uint8_t *gateway_mac, sle_meshing_msg_t *meshing_value, uint8_t light_type, uint8_t *reset_time ,uint8_t TTL);
void mqtt_pub_control_param(uint8_t *control_param);
void mqtt_pub_server_info(server_info_t * server_info);

void mqtt_ota();
#endif