/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef AHT20_TEST_H
#define AHT20_TEST_H

/***************************************************\
* 环境监测数据
\***************************************************/
typedef struct {
    float temperature; // 温度
    float humidity;    // 湿度
} environment_msg;

/* 函数原型声明 */
/* 舵机控制函数 */
void SetAngle(unsigned int duty);
void RegressMiddle(void);
void EngineTurnUp(void);
void EngineTurnUp1(void);
void EngineTurnLeft(void);
void EngineTurnLeft1(void);
void S92RInit(void);

/* GPIO和I2C初始化函数 */
void GPIO_SetPin(void);
void app_i2c_init_pin(void);

/* 传感器读取和数据处理函数 */
void aht20_test_task(environment_msg *msg);

/* OLED显示函数 */
void DisplayTemperatureAndHumidity(float temperature, float humidity);

#endif // AHT20_H