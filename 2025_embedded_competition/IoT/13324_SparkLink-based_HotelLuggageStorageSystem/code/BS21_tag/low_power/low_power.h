#ifndef LOW_POWER_H
#define LOW_POWER_H 

#include "app_init.h"
#include "hal_reboot.h"
#include "pinctrl.h"
#include "gpio.h"
#include "preserve.h"
#include "cmsis_os2.h"
#include "watchdog.h"
#include "soc_osal.h"

 
#include "ulp_gpio.h"
#include "pm_sys.h"

#define PM_STATE_WORK      0
#define PM_STATE_STANDBY   1
#define PM_STATE_SLEEP     2


uint8_t g_pm_state = PM_STATE_WORK;

void pm_low_power_entry(void);


#endif