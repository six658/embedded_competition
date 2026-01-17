/***ABO***/
#include "common_def.h"               // 公共定义
#include "soc_osal.h"                 // 操作系统抽象层
#include "cmsis_os2.h"
#include "app_init.h"                // 应用初始化接口
#include "pinctrl.h"
#include "gpio.h"
#include "uart.h"                    // UART 接口
#include "pm_clock.h"                // 电源管理时钟控制
#include "sle_low_latency.h"         // SLE 低延迟支持

#define SLE_TASK_STACK_SIZE 0x2000  // UART任务栈大小

#include "sle_connection_manager.h" // SLE连接管理
#include "sle_ssap_client.h"        // SSAP客户端接口
#include "sle_client.h"             // SLE客户端核心接口

#define SLE_UART_TASK_PRIO              osPriorityNormal      // 任务优先级

static osThreadId_t sleThreadHandle; //SLE线程句柄


//客户端主任务函数
static void *sle_client_task(const char *arg)
{
    unused(arg);

    while(1)
    {
        if(g_sle_con_state == 0) // 如果未连接，闪烁LED
        {
            uapi_gpio_toggle(31);

        }
         osDelay(500); // 延时等待     
    }
    return NULL;
}


// SLE UART 示例入口
static void sle_task_entry(void)
{
    osThreadAttr_t thread_attr;

    // 配置系统主频为高性能模式
    if (uapi_clock_control(CLOCK_CONTROL_FREQ_LEVEL_CONFIG, CLOCK_FREQ_LEVEL_HIGH) == ERRCODE_SUCC) {
        osal_printk("Clock config succ.\r\n");
    } else {
        osal_printk("Clock config fail.\r\n");
    }

    osal_kthread_lock();  // 锁线程调度器（防止资源竞争）

    sle_uart_client_sample_dev_cbk_register(); // 注册SLE相关回调

    // 创建UART任务线程
    thread_attr.name = "SLETask";
    thread_attr.attr_bits = 0U;
    thread_attr.cb_mem = NULL;
    thread_attr.cb_size = 0U;
    thread_attr.stack_mem = NULL;
    thread_attr.stack_size = SLE_TASK_STACK_SIZE;
    thread_attr.priority = SLE_UART_TASK_PRIO;

    sleThreadHandle = osThreadNew((osThreadFunc_t)sle_client_task, NULL, &thread_attr);
    if (sleThreadHandle == NULL) {
        /* Create task fail. */
    }

    osal_kthread_unlock();  // 解锁线程调度器
}


/* Run the sle_task_entry. */
app_run(sle_task_entry);