/**
 * @brief 录音应用主头文件
 */
#ifndef MAIN_H
#define MAIN_H

#include "soc_osal.h"
#include "app_init.h"
#include "watchdog.h"
#include "tcxo.h"
#include "pinctrl.h"
#include "gpio.h"
#include "spi.h"
#include "dma.h"
#include "securec.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>

/**
 * @brief 录音任务配置
 */
#define SD_WRITE_TASK_STACK_SIZE   0x3000   /*!< SD卡写入任务栈大小 */
#define SD_WRITE_TASK_PRIO         20        /*!< SD卡写入任务优先级 */

#define I2S_RECORD_TASK_STACK_SIZE 0x2000   /*!< I2S录音任务栈大小 */
#define I2S_RECORD_TASK_PRIO       24        /*!< I2S录音任务优先级 */

#define SLE_UPLOAD_TASK_STACK_SIZE 0x2800   /*!< SLE上传任务栈大小 */
#define SLE_UPLOAD_TASK_PRIO       24        /*!< SLE上传任务优先级*/


#endif // MAIN_H