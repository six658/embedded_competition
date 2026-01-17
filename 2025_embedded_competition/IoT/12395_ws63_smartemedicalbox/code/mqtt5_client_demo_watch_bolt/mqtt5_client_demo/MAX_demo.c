#include "pinctrl.h"
#include "soc_osal.h"
#include "i2c.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"

#include "MAX.h"
#include "algorithm.h"
#include "gpio.h"

#define I2C_MASTER_ADDR                   0x0
#define I2C_SET_BAUDRATE                  400000
#define I2C_MASTER_PIN_MODE               2

#define MAX_TASK_STACK_SIZE               0x20000
#define MAX_TASK_DURATION_MS              500
#define MAX_TASK_PRIO                     (osPriority_t)(17)


//12SDA,10SCL

static void app_max_init_pin(void)
{
    uapi_gpio_init();
    uapi_pin_set_mode(GPIO_12, HAL_PIO_FUNC_GPIO); 
    uapi_pin_set_mode(GPIO_10, HAL_PIO_FUNC_GPIO); 
    uapi_gpio_set_dir(GPIO_12,GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(GPIO_10,GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(GPIO_12,GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(GPIO_10,GPIO_LEVEL_HIGH);

}

static void *MAX_master_task(const char *arg)
{
    unused(arg);
    
    app_max_init_pin();
    MAX_Init();
    
    while (1) {
        osal_msleep(MAX_TASK_DURATION_MS);
    }
    return NULL;
}

static void max_master_entry(void)
{
    osThreadAttr_t attr;

    attr.name = "MAXTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = MAX_TASK_STACK_SIZE;
    attr.priority = MAX_TASK_PRIO;

    if (osThreadNew((osThreadFunc_t)MAX_master_task, NULL, &attr) == NULL) {
        /* Create task fail. */
    }
}

/* Run the i2c_master_entry. */
app_run(max_master_entry);