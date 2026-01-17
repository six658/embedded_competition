/*
# Copyright (C) 2024 HiHope Open Source Organization .
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
 */
#include "securec.h"
#include "errcode.h"
#include "osal_addr.h"
#include "sle_common.h"
#include "sle_errcode.h"
#include "sle_ssap_server.h"
#include "sle_connection_manager.h"
#include "sle_device_discovery.h"
#include "../inc/SLE_LED_Server_adv.h"
#include "../inc/SLE_LED_Server.h"

#include "cmsis_os2.h"
#include "debug_print.h"
#include "soc_osal.h"
#include "app_init.h"
#include "common_def.h"

//新任务的头文件
#include "pinctrl.h"
#include "i2c.h"
#include "osal_debug.h"
#include "ssd1306_fonts.h"
#include "ssd1306.h"
#include "adc.h"
#include "adc_porting.h"
#include "pwm.h"
#include "gpio.h"

#include "aht20.h"
#include "watchdog.h"
#include <string.h>
#include <stdio.h>

//新任务的定义
#define CONFIG_I2C_SCL_MASTER_PIN 15
#define CONFIG_I2C_SDA_MASTER_PIN 16
#define CONFIG_I2C_MASTER_PIN_MODE 2
#define I2C_MASTER_ADDR 0x0
#define I2C_SET_BANDRATE 400000

#define CONFIG_YELLOW_LED_PIN     10
#define CONFIG_PWM_PIN_MODE       1
//#define PWM_CHANNEL               5
#define PWM_GROUP_ID              1

#define ALARM_VOLTAGE_THRESHOLD   2500
#define ADC_STACK_SIZE            0x1000
#define OLED_STACK_SIZE           0x1000
#define BEEP_STACK_SIZE           0x1000
#define LED_STACK_SIZE            0x800
#define TASK_PRIORITY_BASE        20





#define I2C_SLAVE1_ADDR 0x38
#define I2C_TASK_STACK_SIZE 0x1000//I2C栈大小
#define I2C_TASK_PRIO 17

#define CONFIG_PWM_PIN           9//蜂鸣器gpio引脚
#define CONFIG_LOCK_PIN          2//门锁引脚
//#define CONFIG_PWM_PIN_MODE      1
#define PWM_CHANNEL              1//pwm通道
//#define PWM_GROUP_ID             1
//蜂鸣器报警延时
#define BEEP_DURATION_MS         200
#define BEEP_INTERVAL_MS         200

volatile bool g_beep_alarm = false;  // 蜂鸣器报警标志

const unsigned char headSize[] = {64, 64};

static volatile uint8_t sensor_flag_0 = 0, sensor_flag_1 = 0, sensor_flag_2 = 0, sensor_flag_3 = 0; //光敏传感器；人体红外传感器；可燃气体传感器;温度过高；
static volatile uint8_t temp_humi[64] = "";     //用于记录温度和湿度字符串并传递给client端
static osal_mutex g_mutex;


static volatile uint8_t g_alarm_ch1 = 0; // 光敏传感器channel——1
static volatile uint8_t g_alarm_ch5 = 0; // 人体红外传感器channel——5
static volatile uint8_t g_alarm_ch4 = 0;//可燃气体传感器channel——4
static void app_i2c_init_pin(void)
{
    uapi_pin_set_mode(CONFIG_I2C_SCL_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    uapi_pin_set_mode(CONFIG_I2C_SDA_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
}


static void gpio_set_value(pin_t pin)
{
    uapi_pin_set_mode(pin, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(pin, GPIO_DIRECTION_OUTPUT);
}

static void radar_led_init(void)
{
    uapi_gpio_init();
    gpio_set_value(CONFIG_YELLOW_LED_PIN);
    uapi_gpio_set_val(CONFIG_YELLOW_LED_PIN, GPIO_LEVEL_HIGH);
}

static void radar_switch_YELLOW_on_off(bool onoff)
{
    uapi_gpio_set_val(CONFIG_YELLOW_LED_PIN, onoff ? GPIO_LEVEL_LOW : GPIO_LEVEL_HIGH);
}

static void *pwm_task(void *arg)
{
    (void)arg;
    uapi_pin_set_mode(CONFIG_PWM_PIN, CONFIG_PWM_PIN_MODE);
    uapi_pwm_init();

    pwm_config_t cfg = {20000, 10000, 0, 0, true};
    uapi_pwm_open(PWM_CHANNEL, &cfg);
    uapi_pwm_set_group(PWM_GROUP_ID, &(uint8_t){PWM_CHANNEL}, 1);
    uapi_pwm_stop_group(PWM_GROUP_ID);

    while (1) {
        osal_mutex_lock_timeout(&g_mutex, OSAL_WAIT_FOREVER);
        if (g_alarm_ch1 || g_alarm_ch5||g_alarm_ch4) {
             uapi_pwm_start_group(PWM_GROUP_ID);
            osal_printk("BEEP ON!\r\n");
            osal_msleep(BEEP_DURATION_MS);
            uapi_pwm_stop_group(PWM_GROUP_ID);
            osal_printk("BEEP OFF!\r\n");
            osal_msleep(BEEP_INTERVAL_MS);
        }
        osal_mutex_unlock(&g_mutex);
        osal_msleep(20);
    }
     return NULL;
}

static void *led_task(void *arg)
{
    (void)arg;
    while (1) {
        osal_mutex_lock_timeout(&g_mutex, OSAL_WAIT_FOREVER);
        if (g_alarm_ch1||g_alarm_ch5||g_alarm_ch4) {
            radar_switch_YELLOW_on_off(true);
            osal_msleep(200);
            radar_switch_YELLOW_on_off(false);
            osal_msleep(200);
        } else {
            radar_switch_YELLOW_on_off(false);
        }
        osal_mutex_unlock(&g_mutex);
        osal_msleep(100);
    }
     return NULL;
}

void adc_ch1_callback(uint8_t ch, uint32_t *buffer, uint32_t length, bool *next)
{
    UNUSED(next);
    for (uint32_t i = 0; i < length; i++) {
        printf("CH%d value (smoke): %d mV\n",ch, buffer[i]);
        if (buffer[i] > ALARM_VOLTAGE_THRESHOLD) {
            osal_mutex_lock_timeout(&g_mutex, OSAL_WAIT_FOREVER);
            g_alarm_ch1 = 1;
            sensor_flag_0 = 1;
            osal_mutex_unlock(&g_mutex);
            return;
        }else {sensor_flag_0 = 0;}
    }
    osal_mutex_lock_timeout(&g_mutex, OSAL_WAIT_FOREVER);
    g_alarm_ch1 = 0;
    osal_mutex_unlock(&g_mutex);
}

void adc_ch4_callback(uint8_t ch, uint32_t *buffer, uint32_t length, bool *next)
{
    UNUSED(next);
    for (uint32_t i = 0; i < length; i++) {
        printf("CH%d value (gas): %d mV\n",ch, buffer[i]);
        if (buffer[i] >500) {
            osal_mutex_lock_timeout(&g_mutex, OSAL_WAIT_FOREVER);
            g_alarm_ch4 = 1;
            sensor_flag_2 = 1;
            osal_mutex_unlock(&g_mutex);
            return;
        }else{sensor_flag_2 = 0;}
    }
    osal_mutex_lock_timeout(&g_mutex, OSAL_WAIT_FOREVER);
    g_alarm_ch4 = 0;
    osal_mutex_unlock(&g_mutex);
}

void adc_ch5_callback(uint8_t ch, uint32_t *buffer, uint32_t length, bool *next)
{
    UNUSED(next);
    for (uint32_t i = 0; i < length; i++) {
        printf("CH%d value (human): %d mV\n",ch, buffer[i]);
        if (buffer[i] > ALARM_VOLTAGE_THRESHOLD) {
            osal_mutex_lock_timeout(&g_mutex, OSAL_WAIT_FOREVER);
            g_alarm_ch5 = 1;
            sensor_flag_1 = 1;
            osal_mutex_unlock(&g_mutex);
            return;
        }else{sensor_flag_1 = 0;}
    }
    osal_mutex_lock_timeout(&g_mutex, OSAL_WAIT_FOREVER);
    g_alarm_ch5 = 0;
    osal_mutex_unlock(&g_mutex);
}


static void *adc_task(void *arg)
{
      UNUSED(arg);
      radar_led_init();
    uapi_adc_init(ADC_CLOCK_500KHZ);
    uapi_adc_power_en(AFE_SCAN_MODE_MAX_NUM, true);

    adc_scan_config_t config = {.type = 0, .freq = 1};

    while (1) {
        uapi_adc_auto_scan_ch_enable(ADC_CHANNEL_1, config, adc_ch1_callback);
        uapi_adc_auto_scan_ch_disable(ADC_CHANNEL_1);

        uapi_adc_auto_scan_ch_enable(ADC_CHANNEL_5, config, adc_ch5_callback);
        uapi_adc_auto_scan_ch_disable(ADC_CHANNEL_5);

        uapi_adc_auto_scan_ch_enable(ADC_CHANNEL_4, config, adc_ch4_callback);
        uapi_adc_auto_scan_ch_disable(ADC_CHANNEL_4);

        osal_msleep(100);
    }
    return NULL;
}

static void gpio_set_value2(pin_t pin)
{
    uapi_pin_set_mode(pin, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(pin, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(pin, GPIO_LEVEL_LOW);  // 默认输出低电平（锁定）
}

static void lock_init(void)
{
    uapi_gpio_init();
    gpio_set_value2(CONFIG_LOCK_PIN);  //初始化门锁引脚
}

static void radar_switch_on_off(bool onoff)
{
    if (onoff) {
        osal_printk("Unlocking door: GPIO%d -> LOW\n", CONFIG_LOCK_PIN);
        uapi_gpio_set_val(CONFIG_LOCK_PIN, GPIO_LEVEL_HIGH);
    } else {
        osal_printk("Locking door: GPIO%d -> HIGH\n", CONFIG_LOCK_PIN);
        uapi_gpio_set_val(CONFIG_LOCK_PIN, GPIO_LEVEL_LOW);
    }
}



static void *pwm_task2(void *arg)
{
    (void)arg;
    uapi_pin_set_mode(CONFIG_PWM_PIN, CONFIG_PWM_PIN_MODE);
    uapi_pwm_init();
    lock_init();

    pwm_config_t cfg = {20000, 10000, 0, 0, true};
    uapi_pwm_open(PWM_CHANNEL, &cfg);
    uapi_pwm_set_group(PWM_GROUP_ID, &(uint8_t){PWM_CHANNEL}, 1);
    uapi_pwm_stop_group(PWM_GROUP_ID);

    while (1) {
        radar_switch_on_off(g_beep_alarm);
        if (g_beep_alarm) {
            uapi_pwm_start_group(PWM_GROUP_ID);
            osal_printk("BEEP ON!\r\n");
            osal_msleep(BEEP_DURATION_MS);
            uapi_pwm_stop_group(PWM_GROUP_ID);
            osal_printk("BEEP OFF!\r\n");
            osal_msleep(BEEP_INTERVAL_MS);
        } else {
            osal_msleep(10);
        }
    }
    return NULL;
}

void Aht20TestTask(void)
{
    float temp = 0.0f, humi = 0.0f;
    static char templine[32] = {0};
    static char humiline[32] = {0};
    uint32_t baudrate = I2C_SET_BANDRATE;
    uint32_t hscode = I2C_MASTER_ADDR;

    // 创建蜂鸣器任务
    osal_task *beep_task = osal_kthread_create((osal_kthread_handler)pwm_task2, 0, "BeepTask", 1024);
    if (beep_task != NULL) {
        osal_kthread_set_priority(beep_task, I2C_TASK_PRIO);
    }

    app_i2c_init_pin();
    if (uapi_i2c_master_init(1, baudrate, hscode) != 0) {
        printf("i2c init failed\r\n");
    }


    while (AHT20_Calibrate() != 0) {
        printf("AHT20 sensor init failed!\r\n");
        osal_mdelay(100);
    }

  
    radar_switch_on_off(true);
    osal_mdelay(2000);  
    radar_switch_on_off(false);

    while (1) {

        AHT20_StartMeasure();
        AHT20_GetMeasureResult(&temp, &humi);


        sprintf(templine, ": %.2f", temp);

        for (int i = 0; i < 7; ++i) {  //temp_humi = templine;
            temp_humi[i] = templine[i];
        }


        sprintf(humiline, ": %.2f", humi);
        for (int i = 0; i < 7; ++i) {  //temp_humi = templine + humiline;
            temp_humi[i+7] = humiline[i];
        }
 
         

        if (temp >40.0f) {
            g_beep_alarm = true;
            sensor_flag_3 = 1;
            osal_mdelay(500);
            osal_mdelay(500);
        } else {
            g_beep_alarm = false;
            sensor_flag_3 = 0;
        }

        printf("temp = %s, humi = %s\r\n", templine, humiline);
        osal_mdelay(1000);
    }
}



//server端控制逻辑
#define OCTET_BIT_LEN 8
#define UUID_LEN_2 2



#define encode2byte_little(_ptr, data)                     \
    do {                                                   \
        *(uint8_t *)((_ptr) + 1) = (uint8_t)((data) >> 8); \
        *(uint8_t *)(_ptr) = (uint8_t)(data);              \
    } while (0)

/* sle server app uuid for sample */
static char g_sle_uuid_app_uuid[UUID_LEN_2] = {0x0, 0x0};
/* server property value for sample */
static char g_sle_property_value[OCTET_BIT_LEN] = {0x0, 0x0, 0x0, 0x0, 0x0, 0x0};
/* sle connect id */
static uint16_t g_conn_id = 0;
/* sle server id */
static uint8_t g_server_id = 0;
/* sle service handle */
static uint16_t g_service_handle = 0;
/* sle ntf property handle */
static uint16_t g_property_handle = 0;

static errcode_t example_sle_server_send_notify_by_handle(const uint8_t *data, uint8_t len);

/**
 * @if Eng
 * @brief  LED Control type.
 * @else
 * @brief  LED控制类型。
 * @endif
 */
typedef enum {
    EXAMPLE_CONTORL_LED_EXIT = 0x00,              /*!< @if Eng Exit LED Control Demo
                                                    @else   退出LED控制演示  */
    EXAMPLE_CONTORL_LED_MAINBOARD_LED_ON = 0x01,  /*!< @if Eng Turn on the LED on MainBoard
                                                    @else   打开主板上的LED @endif */
    EXAMPLE_CONTORL_LED_MAINBOARD_LED_OFF = 0x02, /*!< @if Eng Turn off the LED on MainBoard
                                                    @else   关闭主板上的LED @endif */
    EXAMPLE_CONTORL_LED_LEDBOARD_RLED_ON = 0x03,  /*!< @if Eng Turn on the RED LED on LED Board
                                                    @else   打开灯板上的红色LED @endif */
    EXAMPLE_CONTORL_LED_LEDBOARD_RLED_OFF = 0x04, /*!< @if Eng Turn off the RED LED on LED Board
                                                    @else   关闭灯板上的红色LED @endif */
    EXAMPLE_CONTORL_LED_LEDBOARD_YLED_ON = 0x05,  /*!< @if Eng Turn on the YELLOW LED on LED Board
                                                    @else   打开灯板上的黄色LED @endif */
    EXAMPLE_CONTORL_LED_LEDBOARD_YLED_OFF = 0x06, /*!< @if Eng Turn off the YELLOW LED on LED Board
                                                    @else   关闭灯板上的黄色LED @endif */
    EXAMPLE_CONTORL_LED_LEDBOARD_GLED_ON = 0x07,  /*!< @if Eng Turn on the GREEN LED on LED Board
                                                    @else   打开灯板上的绿色LED @endif */
    EXAMPLE_CONTORL_LED_LEDBOARD_GLED_OFF = 0x08, /*!< @if Eng Turn off the GREEN LED on LED Board
                                                    @else   关闭灯板上的绿色LED @endif */
} example_control_led_type_t;

#define LED_CONTROL_TASK_STACK_SIZE 0x1000
#define LED_CONTROL_TASK_PRIO (osPriority_t)(17)

static int example_led_control_task(const char *arg)
{
    unused(arg);
    PRINT("[SLE Server] start led control task\r\n");


  while (1)
  {
     (void)osal_msleep(200); 
     if (sensor_flag_0 == 1) {
        uint8_t write_req_data[] = {'R', 'L', 'E', 'D', '_', 'O', 'N'};
        example_sle_server_send_notify_by_handle(write_req_data, sizeof(write_req_data));
        printf("sensor_flag = %d",sensor_flag_0);
    } 
     else if (sensor_flag_1 == 1) {
        uint8_t write_req_data[] = {'R', 'L', 'E', 'D', '_', 'O', 'F', 'F'};
         example_sle_server_send_notify_by_handle(write_req_data, sizeof(write_req_data));
        printf("sensor_flag = %d",sensor_flag_1);
    } 
     else if (sensor_flag_2 == 1) {
        uint8_t write_req_data[] = {'Y', 'L', 'E', 'D', '_', 'O', 'N'};
         example_sle_server_send_notify_by_handle(write_req_data, sizeof(write_req_data));
        printf("sensor_flag = %d",sensor_flag_2);
    }
     else if (sensor_flag_3 == 1) {
        uint8_t write_req_data[] = {'Y', 'L', 'E', 'D', '_', 'O', 'F', 'F'};
         example_sle_server_send_notify_by_handle(write_req_data, sizeof(write_req_data));
        printf("sensor_flag = %d",sensor_flag_3);
    } 
     else if (sensor_flag_0 == 0 &&sensor_flag_1 == 0 &&sensor_flag_2 == 0 &&sensor_flag_3 == 0 ) {
        uint8_t write_req_data[] ={'1' ,(uint8_t)temp_humi[0], (uint8_t)temp_humi[1], (uint8_t)temp_humi[2], (uint8_t)temp_humi[3],(uint8_t)temp_humi[4],
                                        (uint8_t)temp_humi[5], (uint8_t)temp_humi[6], (uint8_t)temp_humi[7], (uint8_t)temp_humi[8], (uint8_t)temp_humi[9],(uint8_t)temp_humi[10],(uint8_t)temp_humi[11], (uint8_t)temp_humi[12], (uint8_t)temp_humi[13]};
         example_sle_server_send_notify_by_handle(write_req_data, sizeof(write_req_data));
        osal_msleep(100);
        printf("sensor_flag = %d",sensor_flag_0);
    } 
    
  }
  


    return 0;
}

static void example_led_control_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)example_led_control_task, 0, "LedControlTask",
                                      LED_CONTROL_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, LED_CONTROL_TASK_PRIO);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();
}

static void example_print_led_state(ssaps_req_write_cb_t *write_cb_para)
{
    if (write_cb_para->length == strlen("LED_ON") && write_cb_para->value[0] == 'L' && write_cb_para->value[1] == 'E' &&
        write_cb_para->value[2] == 'D' && write_cb_para->value[3] == '_' && write_cb_para->value[4] == 'O' &&
        write_cb_para->value[5] == 'N') {
        PRINT("[SLE Server] client main board led is on.\r\n");
    }

    if (write_cb_para->length == strlen("LED_OFF") && write_cb_para->value[0] == 'L' &&
        write_cb_para->value[1] == 'E' && write_cb_para->value[2] == 'D' && write_cb_para->value[3] == '_' &&
        write_cb_para->value[4] == 'O' && write_cb_para->value[5] == 'F' && write_cb_para->value[6] == 'F') {
        PRINT("[SLE Server] client main board led is off.\r\n");
    }
}

static uint8_t sle_uuid_base[] = {0x37, 0xBE, 0xA8, 0x80, 0xFC, 0x70, 0x11, 0xEA,
                                  0xB7, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

static void example_sle_uuid_set_base(sle_uuid_t *out)
{
    (void)memcpy_s(out->uuid, SLE_UUID_LEN, sle_uuid_base, SLE_UUID_LEN);
    out->len = UUID_LEN_2;
}

static void example_sle_uuid_setu2(uint16_t u2, sle_uuid_t *out)
{
    example_sle_uuid_set_base(out);
    out->len = UUID_LEN_2;
    encode2byte_little(&out->uuid[14], u2);
}

static void example_ssaps_read_request_cbk(uint8_t server_id,
                                           uint16_t conn_id,
                                           ssaps_req_read_cb_t *read_cb_para,
                                           errcode_t status)
{
    PRINT("[SLE Server] ssaps read request cbk server_id:0x%x, conn_id:0x%x, handle:0x%x, type:0x%x, status:0x%x\r\n",
          server_id, conn_id, read_cb_para->handle, read_cb_para->type, status);
}

static void example_ssaps_write_request_cbk(uint8_t server_id,
                                            uint16_t conn_id,
                                            ssaps_req_write_cb_t *write_cb_para,
                                            errcode_t status)
{
    PRINT("[SLE Server] ssaps write request cbk server_id:0x%x, conn_id:0x%x, handle:0x%x, status:0x%x\r\n", server_id,
          conn_id, write_cb_para->handle, status);

    for (uint16_t idx = 0; idx < write_cb_para->length; idx++) {
        PRINT("[SLE Server] write request cbk[0x%x] 0x%02x\r\n", idx, write_cb_para->value[idx]);
    }

    if (status == ERRCODE_SUCC) {
        example_print_led_state(write_cb_para);
    }
}

static void example_ssaps_mtu_changed_cbk(uint8_t server_id,
                                          uint16_t conn_id,
                                          ssap_exchange_info_t *mtu_size,
                                          errcode_t status)
{
    PRINT("[SLE Server] ssaps mtu changed cbk server_id:0x%x, conn_id:0x%x, mtu_size:0x%x, status:0x%x\r\n", server_id,
          conn_id, mtu_size->mtu_size, status);
}

static void example_ssaps_start_service_cbk(uint8_t server_id, uint16_t handle, errcode_t status)
{
    PRINT("[SLE Server] start service cbk server_id:0x%x, handle:0x%x, status:0x%x\r\n", server_id, handle, status);
}

static errcode_t example_sle_ssaps_register_cbks(void)
{
    ssaps_callbacks_t ssaps_cbk = {0};
    ssaps_cbk.start_service_cb = example_ssaps_start_service_cbk;
    ssaps_cbk.mtu_changed_cb = example_ssaps_mtu_changed_cbk;
    ssaps_cbk.read_request_cb = example_ssaps_read_request_cbk;
    ssaps_cbk.write_request_cb = example_ssaps_write_request_cbk;
    return ssaps_register_callbacks(&ssaps_cbk);
}

static errcode_t example_sle_server_service_add(void)
{
    errcode_t ret = ERRCODE_FAIL;
    sle_uuid_t service_uuid = {0};
    example_sle_uuid_setu2(SLE_UUID_SERVER_SERVICE, &service_uuid);
    ret = ssaps_add_service_sync(g_server_id, &service_uuid, true, &g_service_handle);
    if (ret != ERRCODE_SUCC) {
        PRINT("[SLE Server] sle uuid add service fail, ret:0x%x\r\n", ret);
        return ERRCODE_FAIL;
    }

    PRINT("[SLE Server] sle uuid add service service_handle: %u\r\n", g_service_handle);

    return ERRCODE_SUCC;
}

static errcode_t example_sle_server_property_add(void)
{
    errcode_t ret = ERRCODE_FAIL;
    ssaps_property_info_t property = {0};
    ssaps_desc_info_t descriptor = {0};
    uint8_t ntf_value[] = {0x01, 0x0};

    property.permissions = SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE;
    example_sle_uuid_setu2(SLE_UUID_SERVER_PROPERTY, &property.uuid);
    property.value = osal_vmalloc(sizeof(g_sle_property_value));
    if (property.value == NULL) {
        PRINT("[SLE Server] sle property mem fail\r\n");
        return ERRCODE_MALLOC;
    }

    if (memcpy_s(property.value, sizeof(g_sle_property_value), g_sle_property_value, sizeof(g_sle_property_value)) !=
        EOK) {
        osal_vfree(property.value);
        PRINT("[SLE Server] sle property mem cpy fail\r\n");
        return ERRCODE_MEMCPY;
    }
    ret = ssaps_add_property_sync(g_server_id, g_service_handle, &property, &g_property_handle);
    if (ret != ERRCODE_SUCC) {
        PRINT("[SLE Server] sle uuid add property fail, ret:0x%x\r\n", ret);
        osal_vfree(property.value);
        return ERRCODE_FAIL;
    }

    PRINT("[SLE Server] sle uuid add property property_handle: %u\r\n", g_property_handle);

    descriptor.permissions = SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE;
    descriptor.operate_indication = SSAP_OPERATE_INDICATION_BIT_READ | SSAP_OPERATE_INDICATION_BIT_WRITE;
    descriptor.type = SSAP_DESCRIPTOR_USER_DESCRIPTION;
    descriptor.value = ntf_value;
    descriptor.value_len = sizeof(ntf_value);
    
    if (descriptor.value == NULL) {
        PRINT("[SLE Server] sle descriptor mem fail\r\n");
        osal_vfree(property.value);
        return ERRCODE_MALLOC;
    }
    if (memcpy_s(descriptor.value, sizeof(ntf_value), ntf_value, sizeof(ntf_value)) != EOK) {
        PRINT("[SLE Server] sle descriptor mem cpy fail\r\n");
        osal_vfree(property.value);
        osal_vfree(descriptor.value);
        return ERRCODE_MEMCPY;
    }
    ret = ssaps_add_descriptor_sync(g_server_id, g_service_handle, g_property_handle, &descriptor);
    if (ret != ERRCODE_SUCC) {
        PRINT("[SLE Server] sle uuid add descriptor fail, ret:0x%x\r\n", ret);
        osal_vfree(property.value);
        osal_vfree(descriptor.value);
        return ERRCODE_FAIL;
    }
    osal_vfree(property.value);
    osal_vfree(descriptor.value);
    return ERRCODE_SUCC;
}

static errcode_t example_sle_server_add(void)
{
    errcode_t ret = ERRCODE_FAIL;
    sle_uuid_t app_uuid = {0};

    PRINT("[SLE Server] sle uuid add service in\r\n");
    app_uuid.len = sizeof(g_sle_uuid_app_uuid);
    if (memcpy_s(app_uuid.uuid, app_uuid.len, g_sle_uuid_app_uuid, sizeof(g_sle_uuid_app_uuid)) != EOK) {
        return ERRCODE_MEMCPY;
    }
    ssaps_register_server(&app_uuid, &g_server_id);

    if (example_sle_server_service_add() != ERRCODE_SUCC) {
        ssaps_unregister_server(g_server_id);
        return ERRCODE_FAIL;
    }

    if (example_sle_server_property_add() != ERRCODE_SUCC) {
        ssaps_unregister_server(g_server_id);
        return ERRCODE_FAIL;
    }
    PRINT("[SLE Server] sle uuid add service, server_id:0x%x, service_handle:0x%x, property_handle:0x%x\r\n",
          g_server_id, g_service_handle, g_property_handle);
    ret = ssaps_start_service(g_server_id, g_service_handle);
    if (ret != ERRCODE_SUCC) {
        PRINT("[SLE Server] sle uuid add service fail, ret:0x%x\r\n", ret);
        return ERRCODE_FAIL;
    }
    PRINT("[SLE Server] sle uuid add service out\r\n");
    return ERRCODE_SUCC;
}

/* server通过handle向client发送数据：notify */
static errcode_t example_sle_server_send_notify_by_handle(const uint8_t *data, uint8_t len)
{
    ssaps_ntf_ind_t param = {0};

    param.handle = g_property_handle;
    param.type = 0;

    param.value = osal_vmalloc(len);
    param.value_len = len;
    if (param.value == NULL) {
        PRINT("[SLE Server] send notify mem fail\r\n");
        return ERRCODE_MALLOC;
    }

    if (memcpy_s(param.value, param.value_len, data, len) != EOK) {
        PRINT("[SLE Server] send notify memcpy fail\r\n");
        osal_vfree(param.value);
        return ERRCODE_MEMCPY;
    }

    if (ssaps_notify_indicate(g_server_id, g_conn_id, &param) != ERRCODE_SUCC) {
        PRINT("[SLE Server] ssaps notify indicate fail\r\n");
        osal_vfree(param.value);
        return ERRCODE_FAIL;
    }
    osal_vfree(param.value);
    return ERRCODE_SUCC;
}

static void example_sle_connect_state_changed_cbk(uint16_t conn_id,
                                                  const sle_addr_t *addr,
                                                  sle_acb_state_t conn_state,
                                                  sle_pair_state_t pair_state,
                                                  sle_disc_reason_t disc_reason)
{
    PRINT(
        "[SLE Server] connect state changed conn_id:0x%02x, conn_state:0x%x, pair_state:0x%x, \
        disc_reason:0x%x\r\n",
        conn_id, conn_state, pair_state, disc_reason);
    PRINT("[SLE Server] connect state changed addr:%02x:**:**:**:%02x:%02x\r\n", addr->addr[0], addr->addr[4],
          addr->addr[5]);
    g_conn_id = conn_id;
}

static void example_sle_pair_complete_cbk(uint16_t conn_id, const sle_addr_t *addr, errcode_t status)
{
    PRINT("[SLE Server] pair complete conn_id:0x%02x, status:0x%x\r\n", conn_id, status);
    PRINT("[SLE Server] pair complete addr:%02x:**:**:**:%02x:%02x\r\n", addr->addr[0], addr->addr[4], addr->addr[5]);

    if (status == ERRCODE_SUCC) {
        example_led_control_entry();
    }
}

static errcode_t example_sle_conn_register_cbks(void)
{
    sle_connection_callbacks_t conn_cbks = {0};
    conn_cbks.connect_state_changed_cb = example_sle_connect_state_changed_cbk;
    conn_cbks.pair_complete_cb = example_sle_pair_complete_cbk;
    return sle_connection_register_callbacks(&conn_cbks);
}

static int example_sle_led_server_task(const char *arg)
{
    unused(arg);

    (void)osal_msleep(5000); /* 延时5s，等待SLE初始化完毕 */

    PRINT("[SLE Server] try enable.\r\n");
    /* 使能SLE */
    if (enable_sle() != ERRCODE_SUCC) {
        PRINT("[SLE Server] sle enbale fail !\r\n");
        return -1;
    }

    /* 注册连接管理回调函数 */
    if (example_sle_conn_register_cbks() != ERRCODE_SUCC) {
        PRINT("[SLE Server] sle conn register cbks fail !\r\n");
        return -1;
    }

    /* 注册 SSAP server 回调函数 */
    if (example_sle_ssaps_register_cbks() != ERRCODE_SUCC) {
        PRINT("[SLE Server] sle ssaps register cbks fail !\r\n");
        return -1;
    }

    /* 注册Server, 添加Service和property, 启动Service */
    if (example_sle_server_add() != ERRCODE_SUCC) {
        PRINT("[SLE Server] sle server add fail !\r\n");
        return -1;
    }

    /* 设置设备公开，并公开设备 */
    if (example_sle_server_adv_init() != ERRCODE_SUCC) {
        PRINT("[SLE Server] sle server adv fail !\r\n");
        return -1;
    }

    PRINT("[SLE Server] init ok\r\n");

    return 0;
}

#define SLE_LED_SER_TASK_PRIO 24
#define SLE_LED_SER_STACK_SIZE 0x2000

static void example_sle_led_server_entry(void)
{

//创建新任务的线程

        radar_led_init();
    osal_mutex_init(&g_mutex);

    osal_kthread_lock();

    osal_task *task;

    task = osal_kthread_create((osal_kthread_handler)adc_task, NULL, "ADC", ADC_STACK_SIZE);
    osal_kthread_set_priority(task, TASK_PRIORITY_BASE + 2);

    task = osal_kthread_create((osal_kthread_handler)pwm_task, NULL, "BEEP", BEEP_STACK_SIZE);
    osal_kthread_set_priority(task, TASK_PRIORITY_BASE + 3);

    task = osal_kthread_create((osal_kthread_handler)led_task, NULL, "LED", LED_STACK_SIZE);
    osal_kthread_set_priority(task, TASK_PRIORITY_BASE + 4);

/*    task = osal_kthread_create((osal_kthread_handler)oled_task, NULL, "OLED", OLED_STACK_SIZE);
    osal_kthread_set_priority(task, TASK_PRIORITY_BASE + 1);
*/
    osal_task *task_handle1 = NULL;

    task_handle1 = osal_kthread_create((osal_kthread_handler)Aht20TestTask, 0, "PwmTask", I2C_TASK_STACK_SIZE);
    if (task_handle1 != NULL) {
        osal_kthread_set_priority(task_handle1, 11);
        osal_kfree(task_handle1);
    }
    
    
    osal_task *task_handle = NULL;

    task_handle = osal_kthread_create((osal_kthread_handler)example_sle_led_server_task, 0, "SLELedServerTask",
                                      SLE_LED_SER_STACK_SIZE);

        osal_kthread_set_priority(task_handle, TASK_PRIORITY_BASE + 0);
        
    
    osal_kthread_unlock();
}

/* Run the example_sle_led_server_entry. */
 app_run(example_sle_led_server_entry);