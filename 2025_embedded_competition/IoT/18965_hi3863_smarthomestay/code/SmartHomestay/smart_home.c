/*
 * Copyright (c) 2023 Beijing HuaQing YuanJian Education Technology Co., Ltd
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *    http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "stdio.h"
#include "string.h"
#include "soc_osal.h"
#include "securec.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "bsp/bsp_init.h"
#include "bsp/hal_bsp_nfc.h"
#include "bsp/hal_bsp_nfc_to_wifi.h"
#include "bsp/hal_bsp_ap3216.h"
#include "bsp/hal_bsp_bmps.h"
#include "bsp/wifi_connect.h"
#include "bsp/mqtt.h"
#include "bsp/hal_bsp_sht20.h"
#include "app_init.h"
#include "osal_task.h"
#include "watchdog.h"
#include "adc.h"
#include "adc_porting.h"
#include "bsp/hal_bsp_ssd1306.h"
  #include "pinctrl.h"
  #include "gpio.h"
  #include "hal_gpio.h"
  #include "systick.h"
  #include "bsp/hal_bsp_aw2013.h"
  #include "bsp/voice_module.h"
  // 在文件开头添加
void EngineTurnLeft(void);
void EngineTurnRight(void);

void S92RInit(void);
void SetAngle(unsigned int angle);
osThreadId_t Task1_ID;
osThreadId_t Task2_ID;
osThreadId_t Task3_ID;
osThreadId_t Task4_ID;
  #define COUNT 10
  #define BSP_SG92R 2
  #define FREQ_TIME 20000
// ADC气压检测相关定义
#define ADC_PRESSURE_CHANNEL 2  // 使用ADC通道2检测气压
#define ADC_PRESSURE_SAMPLE_INTERVAL 2000   // 气压采样间隔(ms)
#define ADC_PRESSURE_REF_VOLTAGE 3300       // ADC参考电压(mV)
#define ADC_PRESSURE_RESOLUTION 4096        // ADC分辨率(12位)

// 气压传感器相关变量
static uint32_t g_pressure_adc_value = 0;   // 存储ADC原始值
static bool g_pressure_data_ready = false;  // 气压数据就绪标志

char g_response_buf[] =
    "{\"result_code\": 0,\"response_name\": \"beep\",\"paras\": {\"result\": \"success\"}}"; // 响应json

char g_buffer[512] = {0}; // 发布数据缓冲区

uint8_t display_flag;

// 前向声明
void pressure_adc_callback(uint8_t ch, uint32_t *buffer, uint32_t length, bool *next);
float convert_adc_to_pressure(uint32_t adc_value);
errcode_t pressure_adc_init(void);

void lfan_control_init(void) {
    uapi_pin_set_mode(LFAN_GPIO_PIN, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(LFAN_GPIO_PIN, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(LFAN_GPIO_PIN, GPIO_LEVEL_LOW);
    printf("LFan control initialized on GPIO %d\n", LFAN_GPIO_PIN);
}void fan_control_init(void) {
    uapi_pin_set_mode(FAN_GPIO_PIN, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(FAN_GPIO_PIN, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(FAN_GPIO_PIN, GPIO_LEVEL_LOW);
    printf("Fan control initialized on GPIO %d\n", FAN_GPIO_PIN);
}
void servo_control_init(void) {
    uapi_pin_set_mode(BSP_SG92R, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(BSP_SG92R, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(BSP_SG92R, GPIO_LEVEL_LOW);
    printf("SERVO control initialized on GPIO %d\n", BSP_SG92R);
}
void autoMode_control_init(void) {
    uapi_pin_set_mode(AUTOMODE_GPIO_PIN, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(AUTOMODE_GPIO_PIN, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(AUTOMODE_GPIO_PIN, GPIO_LEVEL_LOW);
    printf("Fan control initialized on GPIO %d\n", AUTOMODE_GPIO_PIN);
}
void lamp_control_init(void) {
    uapi_pin_set_mode(LED_GPIO_PIN, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(LED_GPIO_PIN, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(LED_GPIO_PIN, GPIO_LEVEL_LOW);
    printf("Fan control initialized on GPIO %d\n", LED_GPIO_PIN);
}
void beep_control_init(void) {
    uapi_pin_set_mode(BEEP_GPIO_PIN, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(BEEP_GPIO_PIN, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(BEEP_GPIO_PIN, GPIO_LEVEL_LOW);
    printf("Beep control initialized on GPIO %d\n", BEEP_GPIO_PIN);
}
void set_lfan_status(uint8_t status) {
    uapi_gpio_set_val(LFAN_GPIO_PIN, status ? GPIO_LEVEL_HIGH : GPIO_LEVEL_LOW);
    printf("Fan status set to: %s\n", status ? "ON" : "OFF");
}
void set_fan_status(uint8_t status) {
    uapi_gpio_set_val(FAN_GPIO_PIN, status ? GPIO_LEVEL_HIGH : GPIO_LEVEL_LOW);
    printf("Fan status set to: %s\n", status ? "ON" : "OFF");
}
void set_lamp_state(uint8_t status) {
    uapi_gpio_set_val(LED_GPIO_PIN, status ? GPIO_LEVEL_HIGH : GPIO_LEVEL_LOW);
    printf("Lamp status set to: %s\n", status ? "ON" : "OFF");
}
void set_servo_status(uint8_t status) {
    uapi_gpio_set_val(BSP_SG92R, status ? GPIO_LEVEL_HIGH : GPIO_LEVEL_LOW);
    printf("Servo status set to: %s\n", status ? "ON" : "OFF");
}
void set_beep_status(uint8_t status) {
    uapi_gpio_set_val(BEEP_GPIO_PIN, status ? GPIO_LEVEL_HIGH : GPIO_LEVEL_LOW);
    printf("beep status set to: %s\n", status ? "ON" : "OFF");
}
void set_autoMode_status(uint8_t status) {
    uapi_gpio_set_val(AUTOMODE_GPIO_PIN, status ? GPIO_LEVEL_HIGH : GPIO_LEVEL_LOW);
    printf("autoMode status set to: %s\n", status ? "ON" : "OFF");
}

// 接受模组串口数据
void recv_task(void *argument)
{
    unused(argument);
    while (1) {
        if (uart2_recv.recv_flag) {
            recv_uart_hex();
        }
        osal_msleep(2);
    }
}



/**
 * @brief  传感器采集任务
 * @note
 * @retval None
 */
void sensor_collect_task(void *argument)
{
    unused(argument);
    adc_scan_config_t config = {
        .type = 0,
        .freq = 1,
    };

    // 记录上一次颜色，避免重复写
    static uint8_t lastR = 0, lastG = 0, lastB = 0;

    while (1) {
        if (ft6336_on_touch_count) {
            FT6336_scan();
            ft6336_on_touch_count = 0;
        }

        // 1. 读取传感器数据
        SHT20_ReadData(&sys_msg_data.temperature, &sys_msg_data.humidity);
        AP3216C_ReadData(&sys_msg_data.irData, &sys_msg_data.alsData, &sys_msg_data.psData);
        
        // 2. 持续更新人体检测状态
        uint8_t current_body_state = (sys_msg_data.psData > sys_msg_data.threshold_value.ps_threshold_value) ? 1 : 0;
        if (current_body_state != sys_msg_data.is_Body) {
            sys_msg_data.is_Body = current_body_state;
            printf("Body detection state changed to: %s\n", sys_msg_data.is_Body ? "Detected" : "Not detected");
        }

        // 3. 气压检测（保持原有逻辑）
        static uint32_t pressure_sample_count = 0;
        pressure_sample_count++;
        if (pressure_sample_count >= 20) {
            pressure_sample_count = 0;
            uapi_adc_auto_scan_ch_enable(ADC_PRESSURE_CHANNEL, config, pressure_adc_callback);
            osDelay(10);
            uapi_adc_auto_scan_ch_disable(ADC_PRESSURE_CHANNEL);

            if (g_pressure_data_ready) {
                sys_msg_data.pressure_raw = g_pressure_adc_value;
                sys_msg_data.pressure = convert_adc_to_pressure(g_pressure_adc_value);
                g_pressure_data_ready = false;
                printf("Pressure: %.1f hPa (ADC: %lu)\r\n", sys_msg_data.pressure, g_pressure_adc_value);

          if (sys_msg_data.autoMode_status && !sys_msg_data.manual_control_flag) {
    // 气压控制 - 只有在非手动控制模式下才执行
    if (sys_msg_data.pressure > 600.0f) {
        sys_msg_data.servo_status = 0; // 关窗
        EngineTurnLeft();
    } else {
        sys_msg_data.servo_status = 1; // 开窗 
        EngineTurnRight();
    }
}
            }
        }
        // 4. 智能控制逻辑（统一处理）
        if (sys_msg_data.autoMode_status ) {
            // 温度控制风扇
            sys_msg_data.fanStatus = (sys_msg_data.temperature > sys_msg_data.threshold_value.temp_threshold_value) ? 1 : 0;
            
            // 人体检测控制（覆盖温度控制）
            if (sys_msg_data.is_Body) {
                printf("is Body %d",sys_msg_data.is_Body);
                sys_msg_data.fanStatus = 1;
                sys_msg_data.lamp_state = 1;
                sys_msg_data.beep_status = 1;

            } else {
                sys_msg_data.lamp_state = (sys_msg_data.alsData < sys_msg_data.threshold_value.als_threshold_value) ? 0 : 1;
                sys_msg_data.beep_status = 0;
            }
            
            printf("Smart control - Fan:%s Lamp:%s Beep:%s\n AUTOMODE:%s\n",
                  sys_msg_data.fanStatus ? "ON" : "OFF",
                  sys_msg_data.lamp_state ? "ON" : "OFF",
                  sys_msg_data.beep_status ? "ON" : "OFF",
                 sys_msg_data.autoMode_status ? "ON" : "OFF"
);
        }

        // 5. RGB灯温度指示
        uint8_t targetR = 0, targetG = 0, targetB = 0;
        if (sys_msg_data.temperature > 30.0f) {
            targetR = 255; // 红色
            targetG = 0;
            targetB = 0;
            if (sys_msg_data.smartControl_flag) {
                sys_msg_data.beep_status = 1; // 高温报警
            }
        }

        // 6. 更新RGB灯状态
        if (targetR != lastR || targetG != lastG || targetB != lastB) {
            uint32_t ret = AW2013_Control_RGB(targetR, targetG, targetB);
            if (ret != ERRCODE_SUCC) {
                printf("Failed to set RGB color: 0x%x\n", ret);
            }
            lastR = targetR;
            lastG = targetG;
            lastB = targetB;
        }

        // 7. 应用设备状态
         set_lfan_status(sys_msg_data.lfanStatus);
        set_fan_status(sys_msg_data.fanStatus);
        set_lamp_state(sys_msg_data.lamp_state);
        set_beep_status(sys_msg_data.beep_status);
        set_autoMode_status(sys_msg_data.autoMode_status);
        set_servo_status(sys_msg_data.servo_status); 

        oled_show();

        osal_mdelay(100); // 保持适当的检测频率
    }
}

void main_task(void *argument)
{
    unused(argument);

    user_beep_init();
    app_spi_init_pin();
    app_spi_master_init_config();
    ili9341_init();
    osDelay(50);
    FT6336_init();
    AP3216C_Init();
    AW2013_Init();
    S92RInit();
    // 初始化风扇控制
    fan_control_init();
lamp_control_init();
beep_control_init();
autoMode_control_init();
servo_control_init();
    lfan_control_init();


    // uint32_t ret = AW2013_Init();
    // if (ret != ERRCODE_SUCC) {
    //     printf("AW2013_Init failed: 0x%x\n", ret);
    // } else {
    //     printf("AW2013_Init success\n");
    // }
    voice_module_init();

    if (pressure_adc_init() != ERRCODE_SUCC) {
        printf("Pressure ADC init failed!\r\n");
    } else {
        printf("Pressure ADC init success!\r\n");
    }

    nfc_connect_wifi_init();
    osal_mdelay(100);
    mqtt_connect();


}

void mqtt_report_task(void *argument)
{
    unused(argument);
    while (1) {
        if (g_cmdFlag) {
            char response_topic[256] = {0};
            snprintf(response_topic, sizeof(response_topic), 
                    MQTT_CLIENT_RESPONSE, 
                    g_response_id);
            
            // 使用标准化的响应格式
            char response_payload[128] = {0};
            snprintf(response_payload, sizeof(response_payload),
                   "{\"result_code\":0,\"response_name\":\"COMMAND_RESPONSE\",\"paras\":{\"result\":\"success\"}}");
            
            printf("Sending response to topic: %s\n", response_topic);
            printf("Response payload: %s\n", response_payload);
            
            int ret = mqtt_publish(response_topic, response_payload);
            if (ret != MQTTCLIENT_SUCCESS) {
                printf("Failed to send response, rc=%d\n", ret);
            }
            
            g_cmdFlag = 0;
            memset(g_response_id, 0, sizeof(g_response_id));
        }
        
        // 定期上报设备状态
        static uint32_t report_count = 0;
        report_count++;
        if (report_count >= 50) {  // 每5秒上报一次
            report_count = 0;
            
            snprintf(g_buffer, sizeof(g_buffer), MQTT_DATA_SEND,
                sys_msg_data.humidity,
                sys_msg_data.temperature,
                sys_msg_data.pressure,
                sys_msg_data.fanStatus ? "ON" : "OFF",
                sys_msg_data.smartControl_flag ? "ON" : "OFF",
                sys_msg_data.alsData,
                sys_msg_data.is_Body ? "ON" : "OFF",
                sys_msg_data.lamp_state ? "ON" : "OFF",
                sys_msg_data.threshold_value.temp_threshold_value,
                sys_msg_data.threshold_value.ps_threshold_value,
                sys_msg_data.beep_status ? "ON" : "OFF",
                sys_msg_data.servo_status  ? "ON" : "OFF",
                sys_msg_data.lfanStatus  ? "ON" : "OFF"
                );

            
            mqtt_publish(MQTT_DATATOPIC_PUB, g_buffer);
            printf("Reporting device status: %s\n", g_buffer);
        }
        
        osDelay(20);
    }
}

/* 外设初始化 */
void my_peripheral_init(void)
{
    KEY_Init();
    SSD1306_Init(); // OLED 显示屏初始化
    SSD1306_CLS();  // 清屏
    sys_msg_data.threshold_value.als_threshold_value = 300;
    sys_msg_data.threshold_value.ps_threshold_value = 200;
    sys_msg_data.threshold_value.temp_threshold_value = 30;  // 修改为整数
    
    // 初始化气压相关参数
    sys_msg_data.pressure = 1013.25f;  // 标准大气压
    sys_msg_data.pressure_raw = 0;
    sys_msg_data.pressure_threshold_value = 1000; // 气压阈值
    // 初始化手动控制标志
    sys_msg_data.manual_control_flag = 0;
    
    uapi_watchdog_disable();
}

static void smart_farm_demo(void)
{
    printf("Enter smart_farm_demo()!\r\n");
    my_peripheral_init();
    osThreadAttr_t attr;
    attr.name = "Task1";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 0x1000;
    attr.priority = osPriorityNormal;

    Task1_ID = osThreadNew((osThreadFunc_t)main_task, NULL, &attr);
    if (Task1_ID != NULL) {
        printf("ID = %d, Create Task1_ID is OK!\r\n", Task1_ID);
    }
    Task2_ID = osThreadNew((osThreadFunc_t)sensor_collect_task, NULL, &attr);
    if (Task2_ID != NULL) {
        printf("ID = %d, Create Task2_ID is OK!\r\n", Task2_ID);
    }
    Task3_ID = osThreadNew((osThreadFunc_t)mqtt_report_task, NULL, &attr);
    if (Task3_ID != NULL) {
        printf("ID = %d, Create Task3_ID is OK!\r\n", Task3_ID);
    }
    Task4_ID = osThreadNew((osThreadFunc_t)recv_task, NULL, &attr);
    if (Task4_ID != NULL) {
        printf("ID = %d, Create Task4_ID is OK!\r\n", Task4_ID);
    }
}

app_run(smart_farm_demo);
/**
 * @brief ADC气压检测回调函数
 * @param ch ADC通道
 * @param buffer ADC数据缓冲区
 * @param length 数据长度
 * @param next 是否继续采样
 */
void pressure_adc_callback(uint8_t ch, uint32_t *buffer, uint32_t length, bool *next) 
{ 
    UNUSED(next);
    if (ch == ADC_PRESSURE_CHANNEL && length > 0) {
        // 取平均值以提高精度
        uint32_t sum = 0;
        for (uint32_t i = 0; i < length; i++) {
            sum += buffer[i];
        }
        g_pressure_adc_value = sum / length;
        g_pressure_data_ready = true;
        
        printf("Pressure ADC channel: %d, voltage: %dmv\r\n", ch, g_pressure_adc_value);
    }
}

/**
 * @brief 将ADC值转换为气压值
 * @param adc_value ADC原始值
 * @return 气压值(hPa)
 */
float convert_adc_to_pressure(uint32_t adc_value)
{
    // 将ADC值转换为电压值(mV)
    float voltage_mv = (float)adc_value * ADC_PRESSURE_REF_VOLTAGE / ADC_PRESSURE_RESOLUTION;
    
    // 根据气压传感器特性曲线转换为气压值
    // 这里使用简化的线性转换，实际应用中需要根据具体传感器校准
    // 假设气压传感器输出电压范围：0.5V-4.5V对应气压范围：300hPa-1100hPa
    float pressure = 300.0f + (voltage_mv - 500.0f) * (1100.0f - 300.0f) / (4500.0f - 500.0f);
    
    // 限制气压值在合理范围内
    if (pressure < 300.0f) pressure = 300.0f;
    if (pressure > 1100.0f) pressure = 1100.0f;
    
    return pressure;
}

/**
 * @brief 初始化气压检测ADC
 * @return ERRCODE_SUCC成功，其他失败
 */
errcode_t pressure_adc_init(void)
{
    errcode_t ret;
    
    // 初始化ADC
    ret = uapi_adc_init(ADC_CLOCK_500KHZ);
    if (ret != ERRCODE_SUCC) {
        printf("ADC init failed: %d\r\n", ret);
        return ret;
    }
    
    // 使能ADC电源
    uapi_adc_power_en(AFE_SCAN_MODE_MAX_NUM, true);
    
    printf("Pressure ADC init success\r\n");
    return ERRCODE_SUCC;
}

void SetAngle(unsigned int duty)
{
    unsigned int time = FREQ_TIME;

    uapi_gpio_set_val(BSP_SG92R, GPIO_LEVEL_HIGH);
    uapi_systick_delay_us(duty);
    uapi_gpio_set_val(BSP_SG92R, GPIO_LEVEL_LOW);
    uapi_systick_delay_us(time - duty);
}

void EngineTurnLeft(void)
{
    unsigned int angle = 2500;
    for (int i = 0; i < COUNT; i++) {
        SetAngle(angle);
    }
    
}


void S92RInit(void)
{
    uapi_pin_set_mode(BSP_SG92R, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(BSP_SG92R, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(BSP_SG92R, GPIO_LEVEL_LOW);
}
void EngineTurnRight(void)
{
    unsigned int angle = 500; // 右转角度
    for (int i = 0; i < COUNT; i++) {
        SetAngle(angle);
    }
}