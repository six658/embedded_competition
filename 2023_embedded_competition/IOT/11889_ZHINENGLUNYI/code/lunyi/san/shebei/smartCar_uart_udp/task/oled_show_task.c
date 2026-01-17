#include "oled_show_task.h"

#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>

#include "hi_uart.h"
#include "hi_io.h"
#include "hi_gpio.h"

#include "ohos_init.h"
#include "cmsis_os2.h"

#include "hal_bsp_wifi.h"
#include "hal_bsp_log.h"
#include "hal_bsp_ssd1306.h"
#include "oled_show_log.h"
#include "sys_config.h"


extern void uart_send_buff(hi_u8 *str, hi_u16 len);
 
// 切换小车的工作状态
char *get_CurrentCarStatus(system_value_t sys)
{
  if (sys.car_status == CAR_STATUS_ON)
    return "on";
  else if (sys.car_status == CAR_STATUS_OFF)
    return "off";
  else if (sys.car_status == CAR_STATUS_RUN)
    return "run";
  else if (sys.car_status == CAR_STATUS_BACK)
    return "back";
  else if (sys.car_status == CAR_STATUS_LEFT)
    return "left";
  else if (sys.car_status == CAR_STATUS_RIGHT)
    return "right";
  else if (sys.car_status == CAR_STATUS_STOP)
    return "stop";
  else if (sys.car_status == CAR_STATUS_L_SPEED)
    return "low";
  else if (sys.car_status == CAR_STATUS_M_SPEED)
    return "middle";
  else if (sys.car_status == CAR_STATUS_H_SPEED)
    return "high";
  return "    ";
}
// OLED显示屏显示任务
uint8_t oledShowBuff[20] = {0};

void oled_show_task(void)
{ 
  // 在界面第一行显示 IP地址
  SSD1306_ShowStr(0, 0, (uint8_t *)WiFi_GetLocalIP(), 16);
  te_car_status_t last_car_status;
  uint8_t t_times = 0;
  uint8_t t_flag = 0;
  while(1)
  {
    /* 显示小车底盘的电量 */
    memset((char *)oledShowBuff, 0, sizeof(oledShowBuff));
    snprintf((char *)oledShowBuff, 16, "power: %02.01fV", (float)(systemValue.battery_voltage) / 1000.0);
    SSD1306_ShowStr(0, 1, oledShowBuff, 16);

    /* 显示小车当前的状态 */
    if(systemValue.car_status != last_car_status)
    {
      SSD1306_ShowStr(0, 2, "                ", 16);
      memset((char *)oledShowBuff, 0, sizeof(oledShowBuff));
      snprintf((char *)oledShowBuff, 16, "car: %s", get_CurrentCarStatus(systemValue));
      SSD1306_ShowStr(0, 2, oledShowBuff, 16);

      last_car_status = systemValue.car_status;
    }
    

    /* 显示小车当前的速度 */
    memset((char *)oledShowBuff, 0, sizeof(oledShowBuff));
    snprintf((char *)oledShowBuff, 16, "L: %04d R: %04d", systemValue.left_motor_speed, 
                                                  systemValue.right_motor_speed);
    SSD1306_ShowStr(0, 3, oledShowBuff, 16);


    /* 车的状态检测 电池电量小于10V时 */
    if(systemValue.battery_voltage <= 10000)  // 10V
    {
      if(!(t_times % 4))   // 200ms    蜂鸣器报警
      {
        /* 关闭电机指令 */
        systemValue.car_status = CAR_STATUS_OFF;
        uart_send_buff("{\"control\":{\"power\":\"off\"}}", strlen("{\"control\":{\"power\":\"off\"}}"));
        IO_BUZZER ^= 0x01;
      }
    }

    if((systemValue.auto_abstacle_flag) && (systemValue.distance <= 100)) // 10cm
    {
      /* 停车指令 */
      systemValue.car_status = CAR_STATUS_OFF;
      uart_send_buff("{\"control\":{\"turn\":\"stop\"}}", strlen("{\"control\":{\"turn\":\"stop\"}}"));
      IO_BUZZER ^= 0x01;    // 开启蜂鸣器
    }
    else
      IO_BUZZER = 1;    // 关闭蜂鸣器


    if(!(t_times % 5))   // 500ms    系统状态指示灯
    {
      IO_LED ^= 0x01;
    }
    PCF8574_Write(pcf8574_io.all);

    t_times++;

    usleep(50*1000);
  }
}


