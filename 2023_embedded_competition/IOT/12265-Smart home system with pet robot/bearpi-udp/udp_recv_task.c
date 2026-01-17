#include "udp_recv_task.h"

#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "hi_uart.h"


#include "sys_config.h"
#include "wifiiot_uart.h"
#include "lwip/netifapi.h"
#include "lwip/sockets.h"
#include "lwip/api_shell.h"
#include "bluetooth.h"
#include "cJSON.h"

extern struct sockaddr_in client;
char blud_datas[6];
char udp_recvBuff[512] = {0};    // 数据缓冲区
char uart_sendBuff[128] = {0};    // 发送数据缓冲区
uint16_t L_PWM_Value = 350, R_PWM_Value = 350;    // 默认的PWM参数值
uint16_t base_pwm_speed_value = MOTOR_LOW_SPEED;    // 速度倍率
#define Circle_time 1000000
void uart_send_buff(char *str, hi_u16 len)
{
  hi_u32 ret = 0;
    // UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)datas, strlen(datas));
  ret = hi_uart_write(WIFI_IOT_UART_IDX_1, (uint8_t *)str, len);
  if(ret == HI_ERR_FAILURE)
    printf("uart send buff is failed.\n\r");
  else{
    printf("uart send buff is success.\n\r");
  }
}
 

void udp_recv_task(void)
{
  socklen_t len = sizeof(client);
  osStatus_t msgStatus;

  while(1)
  {
    ssize_t client_data = recvfrom(systemValue.udp_socket_fd, udp_recvBuff, sizeof(udp_recvBuff)-1, 0, (struct sockaddr*)&client,&len); 
    if( client_data > 0 )//读成功
    {
      printf("udp recv data is \" %s \".", udp_recvBuff);
#if 1
      /* 解析JSON数据 */
   /****************机器人***************************/ 
      cJSON *root = cJSON_Parse(udp_recvBuff);
      if(root)
      { 
    
        cJSON *json_carSpeed = cJSON_GetObjectItem(root, "carSpeed");
        if(json_carSpeed != NULL)
        {
          printf("carSpeed: %s\n", json_carSpeed->valuestring);
          if(!strcmp(json_carSpeed->valuestring, "low"))
          {
            systemValue.car_status = CAR_STATUS_L_SPEED;
            base_pwm_speed_value = MOTOR_LOW_SPEED;
          }
          else if (!strcmp(json_carSpeed->valuestring, "middle"))
          {
            systemValue.car_status = CAR_STATUS_M_SPEED;
            base_pwm_speed_value = MOTOR_MIDDLE_SPEED;
          }
          else if (!strcmp(json_carSpeed->valuestring, "high"))
          {
            systemValue.car_status = CAR_STATUS_H_SPEED;
            base_pwm_speed_value = MOTOR_HIGH_SPEED;
          }
          json_carSpeed = NULL;
        }
        
        cJSON *json_autoMode = cJSON_GetObjectItem(root, "autoMode");
        if(json_autoMode != NULL)
        {
          if(json_autoMode->valueint == 0)
            systemValue.auto_abstacle_flag = 0;  
          else
            systemValue.auto_abstacle_flag = 1;
        }

        cJSON *json_carStatus = cJSON_GetObjectItem(root, "carStatus");
        if(json_carStatus != NULL)
        {
          printf("carStatus: %s\n", json_carStatus->valuestring);
          if(!strcmp(json_carStatus->valuestring, "on"))
          {
            systemValue.car_status = CAR_STATUS_ON;
            
            memset(uart_sendBuff, 0, sizeof(uart_sendBuff));
            sprintf(uart_sendBuff, "{\"control\":{\"power\":\"on\"}}");
        
          //  uart_send_buff(uart_sendBuff, strlen(uart_sendBuff));
          }
          else if (!strcmp(json_carStatus->valuestring, "off"))
          {
            systemValue.car_status = CAR_STATUS_OFF;

            memset(uart_sendBuff, 0, sizeof(uart_sendBuff));
            sprintf(uart_sendBuff, "{\"control\":{\"power\":\"off\"}}");
          //  uart_send_buff(uart_sendBuff, strlen(uart_sendBuff));
          }
          else if (!strcmp(json_carStatus->valuestring, "run"))
          {
            systemValue.car_status = CAR_STATUS_RUN;
            printf("过来\r\n");
            Forward(Circle_time);
          
            // memset(uart_sendBuff, 0, sizeof(uart_sendBuff));
            // sprintf(uart_sendBuff, "{\"control\":{\"turn\":\"run\",\"pwm\":{\"L_Motor\":%d,\"R_Motor\":%d}}}", 
            //   base_pwm_speed_value + L_PWM_Value, 
            //   base_pwm_speed_value + R_PWM_Value);
           // uart_send_buff(uart_sendBuff, strlen(uart_sendBuff));
          }
          else if (!strcmp(json_carStatus->valuestring, "back"))
          {
            systemValue.car_status = CAR_STATUS_BACK;
            printf("退下\r\n");
            Backward(Circle_time);
          
            // memset(uart_sendBuff, 0, sizeof(uart_sendBuff));
            // sprintf(uart_sendBuff, "{\"control\":{\"turn\":\"back\",\"pwm\":{\"L_Motor\":%d,\"R_Motor\":%d}}}", 
            //   base_pwm_speed_value + L_PWM_Value, 
            //   base_pwm_speed_value + R_PWM_Value);
      //      uart_send_buff(uart_sendBuff, strlen(uart_sendBuff));
          }
          else if (!strcmp(json_carStatus->valuestring, "left"))
          {
            systemValue.car_status = CAR_STATUS_LEFT;
            printf("左转\r\n");
            Turn_left(Circle_time);
          
            // memset(uart_sendBuff, 0, sizeof(uart_sendBuff));
            // sprintf(uart_sendBuff, "{\"control\":{\"turn\":\"left\",\"pwm\":{\"L_Motor\":%d,\"R_Motor\":%d}}}", 
            //   350, 
            //   350);
            //uart_send_buff(uart_sendBuff, strlen(uart_sendBuff));
          }
          else if (!strcmp(json_carStatus->valuestring, "right"))
          {
            systemValue.car_status = CAR_STATUS_RIGHT;
              printf("右转\r\n");
             Turn_right(Circle_time);
            
            // memset(uart_sendBuff, 0, sizeof(uart_sendBuff));
            // sprintf(uart_sendBuff, "{\"control\":{\"turn\":\"right\",\"pwm\":{\"L_Motor\":%d,\"R_Motor\":%d}}}", 
            //   350, 
            //   350);
            
         //   uart_send_buff(uart_sendBuff, strlen(uart_sendBuff));
          }
          else if (!strcmp(json_carStatus->valuestring, "stop"))
          {
            systemValue.car_status = CAR_STATUS_STOP;
          
            // memset(uart_sendBuff, 0, sizeof(uart_sendBuff));
            // sprintf(uart_sendBuff, "{\"control\":{\"turn\":\"stop\"}}");
              printf("停止\r\n");
              Stop_motor();
       //     uart_send_buff(uart_sendBuff, strlen(uart_sendBuff));
          }
          json_carStatus = NULL;
        }
     
     /*********************智能家居*******************************/

        cJSON *json_LightStatus = cJSON_GetObjectItem(root,"LightStatus");
        if(json_LightStatus != NULL)
        {
          printf("LightStatus: %s\n", json_LightStatus->valuestring);
          if(!strcmp(json_LightStatus->valuestring, "on"))
          {
          systemValue.Light_status = Light_STATUS_ON;
            
      //     memset(uart_sendBuff, 0, sizeof(uart_sendBuff));
      //     sprintf(uart_sendBuff, "{\"control\":{\"Light\":\"on\"}}"); 
      //    // uart_send_buff(uart_sendBuff, strlen(uart_sendBuff));  
      //  //   blud_datas[1] = 61;

      //     uart_send_buff(blud_datas, strlen(blud_datas));  
          memset(blud_datas, 0, sizeof(blud_datas));
          sprintf(blud_datas, "1"); 
          uart_send_buff(blud_datas, strlen(blud_datas));
          //uart_send_buff(uart_sendBuff, strlen(uart_sendBuff));
          }
          else if (!strcmp(json_LightStatus->valuestring, "off"))
          {
            systemValue.Light_status = Light_STATUS_OFF;
          
            // memset(uart_sendBuff, 0, sizeof(uart_sendBuff));
            // sprintf(uart_sendBuff, "{\"control\":{\"Light\":\"off\"}}");
            // uart_send_buff(uart_sendBuff, strlen(uart_sendBuff));
            memset(blud_datas, 0, sizeof(blud_datas));
          sprintf(blud_datas, "2"); 
          uart_send_buff(blud_datas, strlen(blud_datas));
          }
          json_LightStatus = NULL;
        }
          /*风扇*/
         cJSON *json_FanStatus= cJSON_GetObjectItem(root,"FanStatus");
        if(json_FanStatus != NULL)
        {
          printf("FanStatus: %s\n", json_FanStatus->valuestring);
          if(!strcmp(json_FanStatus->valuestring, "on"))
          {
            systemValue.Fan_status = Fan_STATUS_ON;
            
            // memset(uart_sendBuff, 0, sizeof(uart_sendBuff));
            // sprintf(uart_sendBuff, "{\"control\":{\"fan\":\"on\"}}");
            // uart_send_buff(uart_sendBuff, strlen(uart_sendBuff));
          memset(blud_datas, 0, sizeof(blud_datas));
          sprintf(blud_datas, "6"); 
          uart_send_buff(blud_datas, strlen(blud_datas));
          }
          else if (!strcmp(json_FanStatus->valuestring, "off"))
          {
            systemValue.Fan_status = Fan_STATUS_OFF;

          //   memset(uart_sendBuff, 0, sizeof(uart_sendBuff));
          //   sprintf(uart_sendBuff, "{\"control\":{\"fan\":\"off\"}}");
          //  uart_send_buff(uart_sendBuff, strlen(uart_sendBuff));
            memset(blud_datas, 0, sizeof(blud_datas));
          sprintf(blud_datas, "7"); 
          uart_send_buff(blud_datas, strlen(blud_datas));
          }
         json_FanStatus = NULL;
        }
          /*加湿器*/    
         cJSON *json_HumiStatus = cJSON_GetObjectItem(root, "HumiStatus");
        if(json_HumiStatus != NULL)
        {
          printf("HumiStatus: %s\n", json_HumiStatus->valuestring);
          if(!strcmp(json_HumiStatus->valuestring, "on"))
          {
            systemValue.Humi_status = Humi_STATUS_ON;
            
            // memset(uart_sendBuff, 0, sizeof(uart_sendBuff));
            // sprintf(uart_sendBuff, "{\"control\":{\"humi\":\"on\"}}");
            // uart_send_buff(uart_sendBuff, strlen(uart_sendBuff));

          memset(blud_datas, 0, sizeof(blud_datas));
          sprintf(blud_datas, "10"); 
          uart_send_buff(blud_datas, strlen(blud_datas));
          }
          else if (!strcmp(json_HumiStatus->valuestring, "off"))
          {
            systemValue.Humi_status = Humi_STATUS_OFF;
          //   memset(uart_sendBuff, 0, sizeof(uart_sendBuff));
          //   sprintf(uart_sendBuff, "{\"control\":{\"humi\":\"off\"}}");
          //  uart_send_buff(uart_sendBuff, strlen(uart_sendBuff));
          memset(blud_datas, 0, sizeof(blud_datas));
          sprintf(blud_datas, "11"); 
          uart_send_buff(blud_datas, strlen(blud_datas));
          }
          json_HumiStatus = NULL;
      }
         /*三色灯*/
        cJSON *json_LightMode = cJSON_GetObjectItem(root, "Light_Mode");
        if(json_LightMode != NULL)
        {
           printf("LightStatus: %s\n", json_LightMode->valuestring);
          if(json_LightMode->valueint == 0){
            systemValue.auto_abstacle_flag = 0;
        //  blud_datas[1] = "19";//关灯
          memset(blud_datas, 0, sizeof(blud_datas));
          sprintf(blud_datas, "5"); 
          uart_send_buff(blud_datas, strlen(blud_datas));
           }   
          else if(json_LightMode->valueint == 1){
            systemValue.auto_abstacle_flag = 1;
           // blud_datas[1] = "20";//睡眠
          memset(uart_sendBuff, 0, sizeof(uart_sendBuff));
          sprintf(blud_datas, "3"); 
          uart_send_buff(blud_datas, strlen(blud_datas));
           }
          else if(json_LightMode->valueint == 2){
            systemValue.auto_abstacle_flag = 1;
           memset(uart_sendBuff, 0, sizeof(uart_sendBuff));
           sprintf(blud_datas, "4"); 
           uart_send_buff(blud_datas, strlen(blud_datas));
           }
          else if(json_LightMode->valueint == 3){
            systemValue.auto_abstacle_flag = 1;
           memset(uart_sendBuff, 0, sizeof(uart_sendBuff));
           sprintf(blud_datas, "8"); 
           uart_send_buff(blud_datas, strlen(blud_datas));
           }
          else if(json_LightMode->valueint == 4){
            systemValue.auto_abstacle_flag = 1;
           memset(uart_sendBuff, 0, sizeof(uart_sendBuff));
           sprintf(blud_datas, "9"); 
           uart_send_buff(blud_datas, strlen(blud_datas));
           }
 
        }

        
      }
      cJSON_Delete(root);
      root = NULL;
      memset(udp_recvBuff, 0, sizeof(udp_recvBuff));
#endif
    }
  }
  closesocket(systemValue.udp_socket_fd);
}
