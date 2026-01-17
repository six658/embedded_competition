#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>

#include "ohos_init.h"
#include "cmsis_os2.h"

#include "hal_bsp_ap3216c.h"
#include "hal_bsp_aw2013.h"
#include "hal_bsp_pcf8574.h"
#include "hal_bsp_sht20.h"
#include "hal_bsp_ssd1306.h"
#include "hal_bsp_structAll.h"

#include "hal_bsp_log.h"

typedef struct message_sensorData
{
  uint8_t led; // LED灯当前的状态
  uint8_t fan; // 风扇当前的状态
  uint8_t buzzer;  // 蜂鸣器当前的状态
  uint16_t light; // 光照强度
  uint16_t proximity; // 接近传感器的数值
  uint16_t infrared;  // 人体红外传感器的数值
  float temperature;  // 当前的温度值
  float humidity; // 当前的湿度值
}msg_sensorData_t;
msg_sensorData_t sensorData = {0};    // 传感器的数据

tn_pcf8574_io_t pcf8574_io;
#define IO_FAN      pcf8574_io.bit.p0
#define IO_BUZZER   pcf8574_io.bit.p1
#define IO_LED      pcf8574_io.bit.p2

osThreadId_t task01_id; // mqtt 发布数据任务ID

/**
 * @brief MQTT  发布消息任务
 */
void task01(void *argument)
{
  uint8_t displayBuffer[50] = {0};
  while(1)
  {
    sensorData.led = IO_LED;
    sensorData.fan = IO_FAN;
    sensorData.buzzer = IO_BUZZER;
    SHT20_ReadData(&sensorData.temperature, &sensorData.humidity);
    AP3216C_ReadData(&sensorData.infrared, &sensorData.proximity, &sensorData.light);

    memset(displayBuffer, 0, sizeof(displayBuffer));
    sprintf((char *)displayBuffer, "T:%.1fC H:%.1f%%", sensorData.temperature, sensorData.humidity);
    SSD1306_ShowStr(0, 0, displayBuffer, 16);

    memset(displayBuffer, 0, sizeof(displayBuffer));
    sprintf((char *)displayBuffer, "ir:%04d", sensorData.infrared);
    SSD1306_ShowStr(0, 1, displayBuffer, 16);

    memset(displayBuffer, 0, sizeof(displayBuffer));
    sprintf((char *)displayBuffer, "ps:%04d", sensorData.proximity);
    SSD1306_ShowStr(0, 2, displayBuffer, 16);

    memset(displayBuffer, 0, sizeof(displayBuffer));
    sprintf((char *)displayBuffer, "Lux:%04d", sensorData.light);
    SSD1306_ShowStr(0, 3, displayBuffer, 16);
    
    console_log_info("led:%d fan:%d buzzer:%d light:%d proximity:%d infrared:%d temperature:%.1f humidity:%.1f", 
      sensorData.led, 
      sensorData.fan, 
      sensorData.buzzer,
      sensorData.light, 
      sensorData.proximity, 
      sensorData.infrared,
      sensorData.temperature, 
      sensorData.humidity
    );
    
    IO_LED ^= 1;
    IO_BUZZER ^= 1;
    IO_FAN ^= 1;
    
    PCF8574_Write(pcf8574_io.all);
    sleep(1);
  }
}

static void test_board_example(void)
{
  console_log_info("Enter test_board_example()!");

  // 外设的初始化
  PCF8574_Init();
  IO_LED = 1;   
  IO_BUZZER = 1;
  PCF8574_Write(pcf8574_io.all);
  AW2013_Init();    // 三色LED灯的初始化
  AW2013_Control_Red(255);
  AW2013_Control_Green(255);
  AW2013_Control_Blue(255);
  SHT20_Init(); // SHT20初始化
  AP3216C_Init();   // 三合一传感器初始化
  SSD1306_Init(); // OLED 显示屏初始化
  SSD1306_CLS(); // 清屏


  //  创建线程
  osThreadAttr_t options;
  options.name = "task01";
  options.attr_bits = 0;
  options.cb_mem = NULL;
  options.cb_size = 0;
  options.stack_mem = NULL;
  options.stack_size = 1024*10;
  options.priority = osPriorityNormal;
  task01_id = osThreadNew((osThreadFunc_t)task01, NULL, &options);
  if (task01_id != NULL)
  {
    console_log_info("ID = %d, Create task01_id is OK!", task01_id);
  }
}
SYS_RUN(test_board_example);
