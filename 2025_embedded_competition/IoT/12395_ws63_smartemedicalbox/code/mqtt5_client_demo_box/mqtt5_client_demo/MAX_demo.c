#include "pinctrl.h"
#include "soc_osal.h"
#include "i2c.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"

#include "MAX.h"
#include "algorithm.h"

#define I2C_MASTER_ADDR                   0x0
#define I2C_SET_BAUDRATE                  400000
#define I2C_MASTER_PIN_MODE               2

#define MAX_TASK_STACK_SIZE               0x20000
#define MAX_TASK_DURATION_MS              500
#define MAX_TASK_PRIO                     (osPriority_t)(17)


static void app_i2c_init_pin(void)
{
    /* I2C pinmux. */
    uapi_pin_set_mode(CONFIG_MAX_I2C_SCL_MASTER_PIN, I2C_MASTER_PIN_MODE);
    uapi_pin_set_mode(CONFIG_MAX_I2C_SDA_MASTER_PIN, I2C_MASTER_PIN_MODE);       
    uapi_pin_set_pull(CONFIG_MAX_I2C_SCL_MASTER_PIN, PIN_PULL_TYPE_UP);
    uapi_pin_set_pull(CONFIG_MAX_I2C_SDA_MASTER_PIN, PIN_PULL_TYPE_UP);
}

static void *MAX_master_task(const char *arg)
{
    unused(arg);

    uint32_t baudrate = I2C_SET_BAUDRATE;
    uint8_t hscode = I2C_MASTER_ADDR;

    /* I2C master init config. */

    app_i2c_init_pin();
    uapi_i2c_master_init(CONFIG_MAX_I2C_MASTER_BUS_ID, baudrate, hscode);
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