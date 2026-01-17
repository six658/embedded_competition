#include "app_init.h"
#include "devices/sle_client_init.h"
#include "common_def.h"
#include "soc_osal.h"
#include "securec.h"
#include "devices/hal_bsp_sc12b.h"
#include "devices/bsp_st7789_4line.h"
#include "sle_client.h"
#include "app_init.h"
#include "watchdog.h"
#include "stdio.h"
#include "string.h"


system_value_t systemValue = {0}; // 系统全局变量
ssapc_write_param_t *sle_uart_send_param = NULL;
uint8_t select_mode;
uint8_t last_value;
void user_key_init(void);
// 配置功能函数，根据接收到的命令字符串执行相应的配置操作
void config_func(char *buf)
{
    if ((strstr(buf, "WINDOW_ADD") != NULL) | (strstr(buf, "WINDOW_SUBT") != NULL) | (strstr(buf, "CAR_RETURN") != NULL) |
        (strstr(buf, "CAR_MENU") != NULL)) {
        // 若包含上述任意一个字符串，延时 300 毫秒
        osal_mdelay(300);
    } else {
        osal_mdelay(20);
    }
}
// 板级支持包初始化任务函数，负责初始化硬件和处理按键输入
void *bsp_init(const char *arg)
{
    unused(arg);
    uint16_t key_value = 0;
    char send_buf[100] = {0};
    msg_data_t msg_data = {0};
    sc12b_init();    // 初始化 SC12B 设备

    while (1) {
        SC12B_ReadRegByteData(OUTPUT1, &key_value); // 从 SC12B 设备的 OUTPUT1 寄存器读取一个字节的数据到 key_value 中
        memset(send_buf, 0, sizeof(send_buf)); // 清空发送缓冲区
        memcpy(send_buf, get_key_info(key_value), sizeof(send_buf));
        msg_data.value = (uint8_t *)send_buf;
        msg_data.value_len = strlen(send_buf);
        osal_msg_queue_write_copy(g_msg_queue, (void *)&msg_data, g_msg_rev_size,0); // 将消息数据结构体复制到消息队列中
        config_func(send_buf);  // 调用配置功能函数，根据发送缓冲区的内容进行配置操作
        last_value = key_value; // 更新上一次的按键值
    }
    return NULL;
}
// SLE 控制任务函数，负责处理从消息队列中读取的消息并发送到 SLE 设备
void *sle_control_task(const char *arg)
{
    unused(arg);
    sle_client_init();
    while (1) {
        msg_data_t msg_data = {0};
        // 从消息队列中读取消息并复制到 msg_data 中，等待时间为永久
        int msg_ret = osal_msg_queue_read_copy(g_msg_queue, &msg_data, &g_msg_rev_size, OSAL_WAIT_FOREVER);
        if (msg_ret != OSAL_SUCCESS) {
            printf("msg queue read copy fail.");
            if (msg_data.value != NULL) {
                osal_vfree(msg_data.value);
            }
        }
        // 如果消息数据结构体的 value 成员不为空
        if (msg_data.value != NULL) {
            ssapc_write_param_t *sle_uart_send_param = &g_sle_send_param;
            sle_uart_send_param->data_len = msg_data.value_len;
            sle_uart_send_param->data = msg_data.value;
            ssapc_write_cmd(0, 0, sle_uart_send_param); // 发送命令到从机
        }

           sle_read_remote_device_rssi(0); //执行完这段代码后，会伴随着sle_client_init.c里面的sle_sample_rssi_cbk（里面可处理rssi）执行。
           osal_mdelay(200);
           sle_read_remote_device_rssi(1); //执行完这段代码后，会伴随着sle_client_init.c里面的sle_sample_rssi_cbk（里面可处理rssi）执行。
           osal_mdelay(200);
    }
    return NULL;
}


//接收服务器小车速度等通知-->解析小车速度等数据-->ST7789显示内容
void *sle_display_task(const char *arg)          
{
    unused(arg);
    app_spi_init_pin();             //ST7789初始化有关
    app_spi_master_init_config();   //ST7789初始化有关
    ST7789_Init();                  //ST7789初始化有关
    while (1) {
        if (sle_recv_flag) {
            car_state_Parse(sle_recv);
            sle_recv_flag = 0;
        }
        remote_display();
        osal_mdelay(300);
    }
}
static void sle_client_entry(void)
{
    osal_task *task_handle = NULL;
    uapi_watchdog_disable(); // 关闭看门狗
    osal_kthread_lock();
    int ret = osal_msg_queue_create("sle_msg", g_msg_rev_size, &g_msg_queue, 0, g_msg_rev_size);
    if (ret != OSAL_SUCCESS) {
        printf("create queue failure!,error:%x\n", ret);
    }
    task_handle = osal_kthread_create((osal_kthread_handler)bsp_init, 0, "bsp_init", SLE_CLIENT_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, SLE_CLIENT_TASK_PRIO);
        osal_kfree(task_handle);
    }
    task_handle =
        osal_kthread_create((osal_kthread_handler)sle_control_task, 0, "sle_control_task", SLE_CLIENT_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, SLE_CLIENT_TASK_PRIO);
        osal_kfree(task_handle);
    }
    task_handle =
        osal_kthread_create((osal_kthread_handler)sle_display_task, 0, "sle_display_task", SLE_CLIENT_STACK_SIZE);/////////////////
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, SLE_CLIENT_TASK_PRIO);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();
}

/* Run the sle_uart_entry. */
app_run(sle_client_entry);






