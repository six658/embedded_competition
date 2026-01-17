/*
 * Copyright (C) 2023 HiHope Open Source Organization .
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
 *
 * limitations under the License.
 */
#include <stdio.h>
#include <unistd.h>
#include "soc_osal.h"
#include "cmsis_os2.h"
#include "hal_gpio.h"
#include "i2c.h"
#include "gpio.h"
#include "pinctrl.h"
#include "common_def.h"
#include "osal_debug.h"
#include "app_init.h"
#include "nfc_config.h"
#include "watchdog.h"
extern unsigned char nfc_mode;
#define I2C_BUS_1 1
#define HI_I2C_IDX_BAUDRATE 400000 // 400k
/*i2c read*/
unsigned int write_read(unsigned char reg_high_8bit_cmd,
                        unsigned char reg_low_8bit_cmd,
                        unsigned char* recv_data,
                        unsigned char send_len,
                        unsigned char read_len)
{
    IotI2cIdx id = TOT_I2C_IDX_1;
    IotI2cData co8i_nfc_i2c_read_data ={0};
    IotI2cData c081nfc_i2c_write_cmd_addr ={0};

    unsigned char _send_user_cmd[2] = {reg_high_8bit_cmd, reg_low_8bit_cmd};

    memset(recv_data, 0x0, sizeof(recv_data));
    memset(&co8i_nfc_i2c_read_data, 0x0, sizeof(IotI2cData));

    c081nfc_i2c_write_cmd_addr.sendBuf = _send_user_cmd;
    c081nfc_i2c_write_cmd_addr.sendLen = send_len;

    co8i_nfc_i2c_read_data.receiveBuf = recv_data;
    co8i_nfc_i2c_read_data.receiveLen = read_len;

    IoTI2cWrite(id, C081_NFC_ADDR&0xFE, c081nfc_i2c_write_cmd_addr.sendBuf, c081nfc_i2c_write_cmd_addr.sendLen);
    IoTI2cRead(id, C081_NFC_ADDR|I2C_RD, co8i_nfc_i2c_read_data.receiveBuf, co8i_nfc_i2c_read_data.receiveLen);

    return 0;
}

void nfc_init(void)
{
    nfc_mode = 0;
 	Protocol_Config();
    FM11_Init();
}



static int I2C1Init(void)
{
    uapi_pin_init();
    uapi_gpio_init();
    uapi_pin_set_mode(GPIO_15, 2);
    uapi_pin_set_mode(GPIO_16, 2);

    return uapi_i2c_master_init(I2C_BUS_1, HI_I2C_IDX_BAUDRATE,0);
}
void NFCTask(void)
{
    printf("[NfcTask] NfcTask is running ...\n");
    nfc_init();
    while (1) {
        nfcread();
        osal_udelay(10000);
    }
}
#define NFC_TASK_PRIO 24
#define NFC_TASK_STACK_SIZE 0x1000
static void pwm_entry(void)
{
    uapi_watchdog_disable();
    errcode_t ret=I2C1Init();
    if(ret !=ERRCODE_SUCC)
    {
        osal_printk("%x\r\n",ret);
    }
    uapi_pin_set_mode(GPIO_09, 0);
    uapi_gpio_set_dir(GPIO_09, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(GPIO_09, 0);
    osal_udelay(250);
    uapi_pin_set_mode(GPIO_10, 0);
    uapi_gpio_set_dir(GPIO_10, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(GPIO_10, 1);

    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)NFCTask, 0, "PwmTask", NFC_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, NFC_TASK_PRIO);
    }
    osal_kthread_unlock();
}
app_run(pwm_entry);