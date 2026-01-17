
#include "app_init.h"
#include "cmsis_os2.h"
#include "common_def.h"

#include "devices/sle_init.h"
#include "devices/hal_bsp_ssd1306.h"


void *sle_server_task(const char *arg)
{
    unused(arg);

    SSD1306_Init();
    sle_server_init();
    osal_msleep(500); 
    app_uart_init_config();

    SSD1306_CLS();

    while (1) {

        msg_data_t msg_data = {0};
        int msg_ret = osal_msg_queue_read_copy(g_msg_queue, &msg_data, &g_msg_rev_size, OSAL_WAIT_FOREVER);
        if (msg_ret != OSAL_SUCCESS) {
            printf("msg queue read copy fail.");
            if (msg_data.value != NULL) {
                osal_vfree(msg_data.value);
            }
        }
        if (msg_data.value != NULL) {
            sle_server_send_report_by_handle(msg_data);
        }

    }
    return NULL;
}


void main_task(void)
{
    //创建sle任务
    osal_task *task_handle_sle = NULL;
    osal_kthread_lock();
    int ret_sle = osal_msg_queue_create("sle_msg", g_msg_rev_size, &g_msg_queue, 0, g_msg_rev_size);
    if (ret_sle != OSAL_SUCCESS) {
        printf("create queue failure!,error:%x\n", ret_sle);
    }
    task_handle_sle =
        osal_kthread_create((osal_kthread_handler)sle_server_task, 0, "sle_server_task", 0x2000);
    if (task_handle_sle != NULL) {
        osal_kthread_set_priority(task_handle_sle, 24);
        osal_kfree(task_handle_sle);
    }
     osal_kthread_unlock();
}

app_run(main_task);





