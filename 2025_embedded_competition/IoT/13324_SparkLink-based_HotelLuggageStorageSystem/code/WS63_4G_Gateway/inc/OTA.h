#ifndef OTA_H
#define OTA_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "upg_common.h"
#include "gt_common.h" // sle_print
#include "cmsis_os2.h"
#include "app_init.h"
#include "soc_osal.h"
#include "sle_uart.h"


void Get_FirmwareData_Plus(uint8_t *rx_buff, uint16_t rx_length);
void OTA_init(uint32_t file_size);



#endif