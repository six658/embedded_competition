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

#include "sensor_collect_task.h"
#include "hal_bsp_sht20.h"
#include "hal_bsp_pcf8574.h"
#include "hal_bsp_ssd1306.h"
#include "hal_bsp_ssd1306_bmps.h"
#include "hal_bsp_key.h"
#include "hal_bsp_mqtt.h"
#include "oled_show_log.h"
#include "sys_config.h"
#include "hal_bsp_sensors.h"
#define V_REF 3.3f 
// 传感器能检测到的最大光照强度
#define L_MAX 1000.0f 
// 干燥环境下的电压值
#define V_DRY 3.3f 
// 湿润环境下的电压值
#define V_WET 1.2f 

// 定义土壤湿度阈值宏
#define SOIL_MOISTURE_LOWER 30.0f
#define SOIL_MOISTURE_UPPER 70.0f

// 定义光照阈值宏
#define LIGHT_LOWER 300.0f
#define LIGHT_UPPER 700.0f


msg_data_t sys_msg_data = {0}; // 传感器的数据
static uint8_t fan_gif_index = 0;
#define FAN_GIF_INDEX_MAX 3

margin_t bmp_number_1 = {
    .top = 16 + 8,
    .left = 8,
    .width = 16,
    .hight = 32,
}; // 数字-十位
margin_t bmp_number_2 = {
    .top = 16 + 8,
    .left = 24,
    .width = 16,
    .hight = 32,
};                                                   // 数字-个位
margin_t bmp_dian = {
    .top = 32 + 8,
    .left = 40,
    .width = 16,
    .hight = 16,
};     // 小数点
margin_t bmp_number_3 = {
    .top = 32 + 8,
    .left = 56,
    .width = 8,
    .hight = 16,
}; // 数字-小数
margin_t bmp_danwei = {
    .top = 16 + 8,
    .left = 52,
    .width = 16,
    .hight = 16,
};   // 单位
margin_t bmp_image = {
    .top = 16,
    .left = 72,
    .width = 48,
    .hight = 48,
}; // 图片

#define TASK_DELAY_TIME (100 * 1000) // us
#define COEFFICIENT_10 10
#define COEFFICIENT_100 100
#define COEFFICIENT_1000 1000

/**
 * @brief  显示湿度页面
 * @note
 * @param  val:
 * @retval None
 */
void show_humi_page(float val)
{
    SSD1306_ShowStr(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_0, " Smart Farm", TEXT_SIZE_16);

    int x = (val * COEFFICIENT_100) / COEFFICIENT_1000;
    SSD1306_DrawBMP(bmp_number_1.left, bmp_number_1.top,
                    bmp_number_1.width, bmp_number_1.hight, bmp_16X32_number[x]); // 显示数字的十位

    x = ((int)(val * COEFFICIENT_100)) / COEFFICIENT_100 % COEFFICIENT_10;
    SSD1306_DrawBMP(bmp_number_2.left, bmp_number_2.top,
                    bmp_number_1.width, bmp_number_1.hight, bmp_16X32_number[x]); // 显示数字的个位
    SSD1306_DrawBMP(bmp_dian.left, bmp_dian.top,
                    bmp_dian.width, bmp_dian.hight, bmp_16X16_dian);              // 显示小数点
    SSD1306_DrawBMP(bmp_danwei.left, bmp_danwei.top,
                    bmp_danwei.width, bmp_danwei.hight, bmp_16X16_baifenhao);     // 显示%符号

    x = ((int)(val * COEFFICIENT_100)) / COEFFICIENT_10 % COEFFICIENT_10;
    SSD1306_DrawBMP(bmp_number_3.left, bmp_number_3.top,
                    bmp_number_3.width, bmp_number_3.hight, bmp_8X16_number[x]); // 显示数字的小数位

    // 风扇动态显示
    if (sys_msg_data.fanStatus == 0) {
        SSD1306_DrawBMP(bmp_image.left, bmp_image.top,
                        bmp_image.width, bmp_image.hight, bmp_48X48_fan_gif[0]); // 静态显示
    } else {
        fan_gif_index++;
        if (fan_gif_index > FAN_GIF_INDEX_MAX)
            fan_gif_index = 0;
        SSD1306_DrawBMP(bmp_image.left, bmp_image.top,
                        bmp_image.width, bmp_image.hight, bmp_48X48_fan_gif[fan_gif_index]); // 动态显示
    }
}

/**
 * @brief  传感器采集任务
 * @note
 * @retval None
 */
void sensor_collect_task(void)
{
    float temperature = 0, humidity = 0;
    float light_voltage=0,soilMoisture_voltage=0,a=0;
    float light_intensity = 0, soil_moisture = 0;
    while (1) {
        // 采集传感器的值
        SHT20_ReadData(&temperature, &humidity);
        show_humi_page(humidity);

        MySensorRead(&light_voltage,&soilMoisture_voltage);
        // 转换为光照强度
        a=3.3-light_voltage;
        light_intensity = (a / V_REF) * L_MAX;

        // 转换为土壤湿度
        soil_moisture = ((V_DRY - soilMoisture_voltage) / (V_DRY - V_WET)) * 100;
        // 限制土壤湿度范围在 0 - 100 之间
        if (soil_moisture < 0) {
            soil_moisture = 0;
        } else if (soil_moisture > 100) {
            soil_moisture = 100;
        }

        sys_msg_data.light = (int)light_intensity;
        sys_msg_data.soilMoisture = (int)soil_moisture;

        sys_msg_data.temperature = (int)temperature;
        sys_msg_data.humidity = (int)humidity;

        // 水泵控制逻辑
        if (sys_msg_data.soilMoisture < SOIL_MOISTURE_LOWER) {
            Pump_ON(); // 土壤湿度低于下限，打开水泵
        } else if (sys_msg_data.soilMoisture > SOIL_MOISTURE_UPPER) {
            Pump_OFF(); // 土壤湿度高于上限，关闭水泵
        }

        //光照控制
        if (sys_msg_data.light < LIGHT_LOWER) {
            Light_ON(); // 光照强度低于下限，打开LED
        } else if (sys_msg_data.light > LIGHT_UPPER) {
            Light_OFF(); // 光照强度高于上限，关闭LED
        }


        if (sys_msg_data.fanStatus != 0) {
            set_fan(true); // 风扇打开
        } else {
            set_fan(false); // 风扇关闭
        }
        
        // 逻辑判断
        if (sys_msg_data.nvFlash.smartControl_flag != 0) {
        // 查看是否开启自动控制
            if (sys_msg_data.humidity >= sys_msg_data.nvFlash.humi_upper) {
                set_fan(true); // 风扇打开
                sys_msg_data.fanStatus = 1;
            } else if (sys_msg_data.humidity <= sys_msg_data.nvFlash.humi_lower) {
                set_fan(false); // 风扇关闭
                sys_msg_data.fanStatus = 0;
            } else {
                // 保持上一状态; 上一次状态是开，那就继续开; 反之，关
                set_fan(sys_msg_data.fanStatus);
            }
        } else {
            if (sys_msg_data.fanStatus != 0) {
                set_fan(true); // 风扇打开
            } else {
                set_fan(false); // 风扇关闭
            }
        }
        usleep(TASK_DELAY_TIME);
    }
}
