#include <stdio.h>
#include <unistd.h>
#include "aht20.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_watchdog.h"
#include "iot_pwm.h"
#include "hi_io.h"
#include "hi_adc.h"


#include "hi_gpio.h"
#include "hi_errno.h"

#define     STACK_SIZE             (1024)
#define     PWM_DUTY_50            (50)
#define     PWM_FREQ_4K            (4000)
#define     LIGHT_NUM              (3)
#define     DELAY_100MS            (100 * 1000)
#define     DELAY_200MS            (200 * 1000)
#define     DELAY_500MS            (500 * 1000)

#define     IOT_GPIO_IDX_5    2  // Red
#define     IOT_GPIO_IDX_6    6  // Green
#define     IOT_GPIO_IDX_7    7  // Yellow
#define     IOT_GPIO_IDX_10    10  // Yellow

#define     IOT_GPIO_IDX_7    7  // Red


#define     IOT_GPIO_IDX_10    10  // Red
#define     IOT_GPIO_IDX_11    11  // Green
#define     IOT_GPIO_IDX_12    12  // Yellow
#define     IOT_GPIO_IDX_8     8   // Switch
#define     IOT_GPIO_IDX_9     9   // Beep
#define     IOT_PWM_PORT_PWM0  0

void traffic_gpio_init();
void OnButtonPressed(void);
void TrafficLightTask(E53ST1Data* Data);