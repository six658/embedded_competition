#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "gpio.h"
#include "hal_gpio.h"
#include "watchdog.h"
#include "app_init.h"
#include "i2c.h"
#include "osal_debug.h"
#include "../common/ssd1306_fonts.h"
#include "../common/ssd1306.h"
#include "../common/common.h"

#define BSP_LED 7      // RED
#define BUTTON_GPIO_houfang 2      // 后方测距 按键
#define BUTTON_GPIO_dengguang 3     // 语音播报 按键
#define BUTTON_GPIO_qianfang 6  // 前方测距 按键

#define BUTTON_TASK_STACK_SIZE 0x2000
#define BUTTON_TASK_PRIO 17

static char char_flag1[32] = { 0 };
static char char_flag2[32] = { 0 };
static char char_flag3[32] = { 0 };

int flag1 = 1;
int flag2 = 0;
int flag3 = 1;

void gpio_Init(void) {
    uapi_pin_set_mode(BUTTON_GPIO_houfang, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(BUTTON_GPIO_houfang, GPIO_DIRECTION_INPUT);
    gpio_select_core (BUTTON_GPIO_houfang, CORES_APPS_CORE);

    uapi_pin_set_mode(BUTTON_GPIO_dengguang, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(BUTTON_GPIO_dengguang, GPIO_DIRECTION_INPUT);
    gpio_select_core (BUTTON_GPIO_dengguang, CORES_APPS_CORE);

    uapi_pin_set_mode(BUTTON_GPIO_qianfang, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(BUTTON_GPIO_qianfang, GPIO_DIRECTION_INPUT);
    gpio_select_core (BUTTON_GPIO_qianfang, CORES_APPS_CORE);
}



int first_flag_button_task = 1;

static void* button_task(const char* arg) {
    if (first_flag_button_task == 1) {
        unused(arg);
        // OLED_init();
        gpio_Init();
        first_flag_button_task = 0;
    }

    while (1) {
            
        int current_state_1 = uapi_gpio_get_val(BUTTON_GPIO_houfang);
        int current_state_2 = uapi_gpio_get_val(BUTTON_GPIO_dengguang);
        int current_state_3 = uapi_gpio_get_val(BUTTON_GPIO_qianfang);

        if (current_state_1 == 1 && current_state_2 == 0 && current_state_3 == 0) 
        {
            osal_msleep(50);
            current_state_1 = uapi_gpio_get_val(BUTTON_GPIO_houfang);
            current_state_2 = uapi_gpio_get_val(BUTTON_GPIO_dengguang);
            current_state_3 = uapi_gpio_get_val(BUTTON_GPIO_qianfang);
            if (current_state_1 == 1 && current_state_2 == 0 && current_state_3 == 0) {
                flag1=!flag1;  

                while (current_state_1 == 1 && current_state_2 == 0 && current_state_3 == 0) {
                    osal_msleep(10);
                     current_state_1 = uapi_gpio_get_val(BUTTON_GPIO_houfang);
                     current_state_2 = uapi_gpio_get_val(BUTTON_GPIO_dengguang);
                     current_state_3 = uapi_gpio_get_val(BUTTON_GPIO_qianfang);
                }
            }
        }

        if (current_state_1 == 0 && current_state_2 == 1 && current_state_3 == 0) 
        {
            osal_msleep(50);
            current_state_1 = uapi_gpio_get_val(BUTTON_GPIO_houfang);
            current_state_2 = uapi_gpio_get_val(BUTTON_GPIO_dengguang);
            current_state_3 = uapi_gpio_get_val(BUTTON_GPIO_qianfang);
            if (current_state_1 == 0 && current_state_2 == 1 && current_state_3 == 0) {
                flag2=!flag2;  

                while (current_state_1 == 0 && current_state_2 == 1 && current_state_3 == 0) {
                    osal_msleep(10);
                     current_state_1 = uapi_gpio_get_val(BUTTON_GPIO_houfang);
                     current_state_2 = uapi_gpio_get_val(BUTTON_GPIO_dengguang);
                     current_state_3 = uapi_gpio_get_val(BUTTON_GPIO_qianfang);
                }
            }
        }

        if (current_state_1 == 0 && current_state_2 == 0 && current_state_3 == 1) 
        {
            osal_msleep(50);
            current_state_1 = uapi_gpio_get_val(BUTTON_GPIO_houfang);
            current_state_2 = uapi_gpio_get_val(BUTTON_GPIO_dengguang);
            current_state_3 = uapi_gpio_get_val(BUTTON_GPIO_qianfang);
            if (current_state_1 == 0 && current_state_2 == 0 && current_state_3 == 1) {
                flag3=!flag3;  

                while (current_state_1 == 0 && current_state_2 == 0 && current_state_3 == 1) {
                    osal_msleep(50);
                     current_state_1 = uapi_gpio_get_val(BUTTON_GPIO_houfang);
                     current_state_2 = uapi_gpio_get_val(BUTTON_GPIO_dengguang);
                     current_state_3 = uapi_gpio_get_val(BUTTON_GPIO_qianfang);
                }
            }
        }


        sprintf(char_flag1, "flag1: %d", flag1);
        sprintf(char_flag2, "flag2: %d", flag2);
        sprintf(char_flag3, "flag3: %d", flag3);  

        // ssd1306_SetCursor(0, 0);
        // ssd1306_DrawString(char_flag1, Font_7x10, White);
        // ssd1306_SetCursor(0, 20);
        // ssd1306_DrawString(char_flag2, Font_7x10, White);
        // ssd1306_SetCursor(0, 40);
        // ssd1306_DrawString(char_flag3, Font_7x10, White);
        
        // ssd1306_UpdateScreen();
        // osal_msleep(10);
    }

    return NULL;
}

static void button_entry(void) {
    uint32_t ret2;
    osal_task* taskid;
    osal_kthread_lock();
    taskid = osal_kthread_create((osal_kthread_handler)button_task, NULL, "button_task", BUTTON_TASK_STACK_SIZE);
    ret2 = osal_kthread_set_priority(taskid, BUTTON_TASK_PRIO);
    if (ret2 != OSAL_SUCCESS) {
        printf("create task1 failed .\n");
    }
    osal_kthread_unlock();
}

app_run(button_entry);