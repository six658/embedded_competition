//-----------------------------公共头文件-------------------------------------------//
#include "app_init.h"   //app入口函数库
#include "common_def.h" //std_int
#include "soc_osal.h"   //osal 之类
#include "securec.h"    //memcpy_s 之类
#include <stdio.h>

//-----------------------------低功耗-------------------------------------------//
#include "pm_veto.h"
#include "pm_clock.h"
#include "pm_sleep.h"
//-------------------------------Macro---------------------------------------------//

#define SLE_TASK_PRIO 25
#define UART_POLL_TASK_PRIO 24
#define UART_HANDLE_TASK_PRIO 23

#define SLE_STACK_SIZE 0x2000

//-----------------------------本地头文件-------------------------------------------//
#include "gt_common.h" // sle_print
 
 
#include "sle_announce.h"
#include "sle_component.h"
#include "sle_client.h"
#include "watchdog.h"
 
#include "test_gpio.h"
#include "pwm_demo.h"


#include "my_timer.h"
//-----------------------------task函数定义---------------------------------------//
void sle_announce();
void sle_client_progress();
void sle_uart_progress();
void GT_init();
void uart_poll_task();
static void tasks_test_entry(void);


//-----------------------------事件定义-------------------------------------------//


void app_client_event_init(void)
{
    if(osal_event_init(&g_app_client_event) != OSAL_SUCCESS)
    {
        osal_printk("uart event init failed\r\n");
    }
    else
    {
        osal_printk("uart event init success\r\n");
    }
}




void pm_sleep_status()
{
    uapi_pm_remove_sleep_veto(PM_VETO_ID_BTC);
    uapi_pm_remove_sleep_veto(PM_VETO_ID_SYS);
    // uapi_pm_enter_sleep();
}

/* Run the tasks_test_entry. */
app_run(tasks_test_entry);


static void tasks_test_entry(void)
{
    osal_kthread_lock();

    osal_task *GT_init_task_handle = NULL;
    
    // 运行GT_init()进行初始化
    GT_init_task_handle = osal_kthread_create((osal_kthread_handler)GT_init, 0, "GT_init_task", SLE_STACK_SIZE);
    if (GT_init_task_handle != NULL)
    {
        sle_print("GT_init_task_handle create success\r\n");
        osal_kthread_set_priority(GT_init_task_handle, UART_POLL_TASK_PRIO);
        osal_kfree(GT_init_task_handle);
    }
    osal_kthread_unlock();
     
}


void GT_init()
{
    //32M
    // uapi_clock_control(CLOCK_CONTROL_FREQ_LEVEL_CONFIG,  CLOCK_FREQ_LEVEL_LOW_POWER);

    sle_mac_t sle_mac_addr = {0};
    uapi_nv_init(); //初始化nv
    // gpio_init();
    // button_reboot();
    get_sle_mac_nv(&sle_mac_addr);
    pm_sleep_status();
   
    /*初始化星闪广播功能和广播队列*/
    sle_mesh_init();
    /*初始化星闪扫描功能和扫描队列*/
    sle_client_init();
    sle_start_scan();
    pwm_init();
    
    init_g_timer();
    pm_low_power_entry(); // 睡眠开关
    // /************************多任务***************************************/
    osal_kthread_lock();


    //扫描队列处理任务
    osal_task *sle_client_progress_task_handle = NULL;
    sle_client_progress_task_handle = osal_kthread_create((osal_kthread_handler)sle_client_progress, 0, "sle_client_progress_task", SLE_STACK_SIZE);
    if (sle_client_progress_task_handle != NULL)
    {
        osal_kthread_set_priority(sle_client_progress_task_handle, SLE_TASK_PRIO);
        osal_kfree(sle_client_progress_task_handle);
    }
    // osal_task *sle_announce_task_handle = NULL;
    // sle_announce_task_handle = osal_kthread_create((osal_kthread_handler)sle_announce, 0, "sle_client_progress_task", SLE_STACK_SIZE);
    // if (sle_announce_task_handle != NULL)
    // {
    //     osal_kthread_set_priority(sle_announce_task_handle, SLE_TASK_PRIO);
    //     osal_kfree(sle_announce_task_handle);
    // }

    osal_kthread_unlock();

    
    /************************多任务***************************************/
}


uint32_t convert4BToUint32(const uint8_t Bytes[4]) {
    uint32_t num_32 = 0;
    if(Bytes != NULL)
    {    num_32 = (Bytes[0] << 24) |
        (Bytes[1] << 16) |
        (Bytes[2] << 8)  |
        (Bytes[3] << 0);
    }
    return num_32;
}


/*星闪扫描处理任务*/
void sle_client_progress()
{
    
    while (1)
    {
        
        if (!sle_client_data_queue_is_empty(&sle_client_data_queue))
        {
            /*取出client队列变量*/
            sle_client_data_queueitem_t item = {0};

            sle_client_data_queue_dequeue(&sle_client_data_queue, &item);
            sle_client_data_queueitem_print(&item);
            uapi_pm_wkup_process(0);
            // 
            pwm_beep_start();
            osal_msleep(1000);
            pwm_beep_stop();
            osal_msleep(1000);
            pwm_beep_start();
            osal_msleep(1000);
            pwm_beep_stop();
            osal_msleep(1000);
            pwm_beep_start();
            osal_msleep(1000);
            pwm_beep_stop();
            
            /*打印client item*/   
        }
        // printf("sle_client_progress\r\n");
        osal_msleep(10);
         
    }
}
 
 
// void sle_announce()
// {
//     while (1)
//     {
        
//         sle_announce_time_manager_start_announce(&sle_mesh_announce_timeManager);
        
//         osal_msleep(10);
//     }
    
// }


