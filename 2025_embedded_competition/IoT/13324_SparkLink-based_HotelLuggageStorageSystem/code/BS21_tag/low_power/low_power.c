#include "low_power.h"
#include "sle_client.h"
static int32_t pm_state_work_to_standby(uintptr_t arg)
{
    unused(arg);
    uint32_t irq_status = osal_irq_lock();
    // 连接态：增大连接间隔；广播态：暂不操作。
    // sle_client_param(200,100);
    g_pm_state = PM_STATE_STANDBY;
    // pm_gpio_slp_cfg();
    osal_irq_restore(irq_status);
    return 0;
}

static int32_t pm_state_standby_to_sleep(uintptr_t arg)
{
    unused(arg);
    uint32_t irq_status = osal_irq_lock();
    // 断开连接、关闭广播
    // sle_client_param(400,100);
    printf("enter sleep\r\n");
    g_pm_state = PM_STATE_SLEEP;
    osal_irq_restore(irq_status);
    return 0;
}

static int32_t pm_state_standby_to_work(uintptr_t arg)
{
    unused(arg);
    uint32_t irq_status = osal_irq_lock();
    // pm_gpio_wkup_cfg();
    // 连接态：减小连接间隔；广播态：不操作。
 
    g_pm_state = PM_STATE_WORK;
    osal_irq_restore(irq_status);
    return 0;
}

static int32_t pm_state_sleep_to_work(uintptr_t arg)
{
    unused(arg);
    uint32_t irq_status = osal_irq_lock();
    // pm_gpio_wkup_cfg(); //恢复外设
    // 打开广播、蓝牙回连
    // pm_ble_sleep_to_work();  //设备由星闪信号唤醒，这里不太一样
    g_pm_state = PM_STATE_WORK;
    osal_irq_restore(irq_status);
    return 0;
}

void pm_low_power_entry(void)
{
    pm_state_trans_handler_t handler = {
        .work_to_standby = pm_state_work_to_standby,
        .standby_to_sleep = pm_state_standby_to_sleep,
        .standby_to_work = pm_state_standby_to_work,
        .sleep_to_work = pm_state_sleep_to_work,
    };
    uapi_pm_state_trans_handler_register(&handler);

    uapi_pm_work_state_reset();
    uapi_pm_set_state_trans_duration(5000, 5000);
}
