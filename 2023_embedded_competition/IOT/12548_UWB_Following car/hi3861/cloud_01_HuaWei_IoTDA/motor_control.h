// /*
//  * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
//  * Licensed under the Apache License, Version 2.0 (the "License");
//  * you may not use this file except in compliance with the License.
//  * You may obtain a copy of the License at
//  *
//  *     http://www.apache.org/licenses/LICENSE-2.0
//  *
//  * Unless required by applicable law or agreed to in writing, software
//  * distributed under the License is distributed on an "AS IS" BASIS,
//  * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
//  * See the License for the specific language governing permissions and
//  * limitations under the License.
//  */

// #ifndef MOTOR_CONTROL_H
// #define MOTOR_CONTROL_H


// #define  AIN1_SET    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_5,1)
// #define  AIN1_RESET  IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_5,0)

// #define  BIN1_SET    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_10,1)
// #define  BIN1_RESET  IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_10,0)

// void GA12N20Init(void);
// // void car_backward(uint32_t left_pwm_value, uint32_t right_pwm_value);
// // void car_forward(uint32_t left_pwm_value, uint32_t right_pwm_value);
// // void car_left(uint32_t right_pwm_value);
// // void car_right(uint32_t left_pwm_value);
// void car_stop(void);
// void Motor_Set(int Motor1,int Motor2);

// #endif  // AHT20_H

/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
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

#ifndef MOTOR_CONTROL_H
#define MOTOR_CONTROL_H

#define IOT_PWM_PORT_PWM0   0
#define IOT_PWM_PORT_PWM1   1
#define IOT_PWM_PORT_PWM2   2
#define IOT_PWM_PORT_PWM3   3
#define IOT_FREQ            65535

void GA12N20Init(void);
// void car_backward(uint32_t left_pwm_value, uint32_t right_pwm_value);
// void car_forward(uint32_t left_pwm_value, uint32_t right_pwm_value);
// void car_left(uint32_t right_pwm_value);
// void car_right(uint32_t left_pwm_value);
// void car_stop(void);
int ABS(int a);
void Motor_Set(int left_pwm_value, int right_pwm_value);
#endif  // AHT20_H