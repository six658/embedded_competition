#ifndef SECRET_H
#define SECRET_H
#include "securec.h"
#include "osal_task.h"
#include "osal_event.h"
#include "osal_debug.h"
#include "app_init.h"
#include "soc_osal.h"
#include "osal_semaphore.h"
#include <errcode.h>
#include "watchdog.h"
#include "watchdog_porting.h"
#include "common_def.h"
#include "upg_porting.h"
#include "systick.h"
#include "nv.h"
#include "nv_common_cfg.h"
#include "sle_device_discovery.h"
#include "sm4.h"


uint8_t encrypt_data(uint8_t length, uint8_t *in, uint8_t *out);

uint8_t decrpty_data(sle_seek_result_info_t *seek_result_data, uint8_t *data);


#endif // SECRET_H