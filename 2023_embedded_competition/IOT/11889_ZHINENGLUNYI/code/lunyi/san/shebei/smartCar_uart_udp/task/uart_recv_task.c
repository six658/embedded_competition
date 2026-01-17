#include "uart_recv_task.h"
#include "sys_config.h"

#include "hal_bsp_log.h"

#include "hi_uart.h"
#include "hi_io.h"
#include "hi_gpio.h"

#include <unistd.h>
#include <string.h>
#include <stdlib.h>

#include "cmsis_os2.h"
#include "cJSON.h"

hi_u8 recvBuff[200] = {0};
hi_u8 *pbuff = recvBuff;


/**
 * @brief  解析JSON数据包
 * @note   
 * @param  *pstr: 
 * @retval None
 */
void parse_json_data(uint8_t *pstr)
{
  if (pstr == NULL || (strlen((char *)pstr) <= 3))
    return ;
  
  cJSON *json_root = cJSON_Parse((const char *)pstr);
  if(json_root){

    cJSON *json_status = cJSON_GetObjectItem(json_root, "status");
    if(json_status){

      cJSON *json_distance = cJSON_GetObjectItem(json_status, "distance");
      if(json_distance){
        systemValue.distance = json_distance->valueint;
      } 
      json_distance = NULL;

      cJSON *json_carPower = cJSON_GetObjectItem(json_status, "carPower");
      if(json_carPower){
        systemValue.battery_voltage = json_carPower->valueint;
      } 
      json_carPower = NULL;

      cJSON *json_L_speed = cJSON_GetObjectItem(json_status, "L_speed");
      if(json_L_speed){
        systemValue.left_motor_speed = json_L_speed->valueint;
      } 
      json_L_speed = NULL;

      cJSON *json_R_speed = cJSON_GetObjectItem(json_status, "R_speed");
      if(json_R_speed){
        systemValue.right_motor_speed = json_R_speed->valueint;
      } 
      json_R_speed = NULL;
    }
    json_status = NULL;
  }

  cJSON_Delete(json_root);
  json_root = NULL;
}

void uart_recv_task(void)
{
  hi_u8 uart_buff[20] = {0};
  hi_u8 last_len = 0;
  while (1)
  {
    // 阻塞接收
    hi_u32 len = hi_uart_read(HI_UART_IDX_2, uart_buff, sizeof(uart_buff));
    if (len > 0)
    {
      // printf("uart_buff: %s\n", uart_buff);
      memcpy((char *)pbuff, (char *)uart_buff, len);
      pbuff += len;
      if(len < last_len){
        pbuff = recvBuff;   // 回到recvBuff的头位置
        printf("buff: %s\n", recvBuff);
        parse_json_data(recvBuff);
        memset((char *)recvBuff, 0, sizeof(recvBuff));
      }
      last_len = len;
      memset((char *)uart_buff, 0, sizeof(uart_buff));
    }
  }
}
