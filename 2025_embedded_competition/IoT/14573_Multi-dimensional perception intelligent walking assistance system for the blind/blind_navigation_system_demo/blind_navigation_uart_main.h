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

#ifndef BLIND_NAVIGATION_UART_MAIN
#define BLIND_NAVIGATION_UART_MAIN
static errcode_t rfid_uart_init(void);
static errcode_t bt_uart_init(void);
uint8_t RxCheckSum(uint8_t *ptr, uint8_t len);
void ReadTagId(uint8_t *buffer);
static errcode_t rfid_uart_init(void);
static void app_uart_write_int_handler(const void *buffer, uint32_t length, const void *params);
static void bt_uart_read_int_handler(const void *buffer, uint16_t length, bool error);
static void rfid_uart_read_int_handler(const void *buffer, uint16_t length, bool error);
static void bt_uart_register_rx_callback(void);
static void rfid_uart_register_rx_callback(void);
static void gpio_callback_func(pin_t pin, uintptr_t param);
void Hcsr04Init(void);
void send_data_to_bluetooth(void);
void measure_distance();
static int MainTask(void *data);
void SystemEntry(void);
#endif // AHT20_H