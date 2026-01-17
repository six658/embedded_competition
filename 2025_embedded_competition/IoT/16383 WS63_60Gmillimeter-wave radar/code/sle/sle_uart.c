#include "sle_uart.h"

uint8_t send_flag;
uint8_t receive_flag;

uint8_t g_app_uart_rx_buff[SLE_UART_TRANSFER_SIZE] = { 0 };


uart_buffer_config_t g_app_uart_buffer_config = {
    .rx_buffer = g_app_uart_rx_buff,
    .rx_buffer_size = SLE_UART_TRANSFER_SIZE
};

void uart_init_pin(void)
{
    if (CONFIG_SLE_UART_BUS == 0) {
        uapi_pin_set_mode(CONFIG_UART_TXD_PIN, PIN_MODE_1);
        uapi_pin_set_mode(CONFIG_UART_RXD_PIN, PIN_MODE_1);       
    }else if (CONFIG_SLE_UART_BUS == 1) {
        uapi_pin_set_mode(CONFIG_UART_TXD_PIN, PIN_MODE_1);
        uapi_pin_set_mode(CONFIG_UART_RXD_PIN, PIN_MODE_1);       
    }
}

void uart_init_config(void)
{
    uart_attr_t attr = {
        .baud_rate = CONFIG_UART_BAUDRATE,
        .data_bits = UART_DATA_BIT_8,
        .stop_bits = UART_STOP_BIT_1,
        .parity = UART_PARITY_NONE
    };

    uart_pin_config_t pin_config = {
        .tx_pin = CONFIG_UART_TXD_PIN,
        .rx_pin = CONFIG_UART_RXD_PIN,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE
    };
    uapi_uart_deinit(CONFIG_SLE_UART_BUS);
    uapi_uart_init(CONFIG_SLE_UART_BUS, &pin_config, &attr, NULL, &g_app_uart_buffer_config);

}

#if defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_SERVER_lzj)
// #if 1
#define SLE_UART_SERVER_DELAY_COUNT         5

#define SLE_UART_TASK_STACK_SIZE            0x1200
#define SLE_ADV_HANDLE_DEFAULT              1
#define SLE_UART_SERVER_MSG_QUEUE_LEN       5
#define SLE_UART_SERVER_MSG_QUEUE_MAX_SIZE  32
#define SLE_UART_SERVER_QUEUE_DELAY         0xFFFFFFFF
#define SLE_UART_SERVER_BUFF_MAX_SIZE       800

unsigned long g_sle_uart_server_msgqueue_id;
#define SLE_UART_SERVER_LOG                 "[sle uart server]"



void ssaps_server_read_request_cbk(uint8_t server_id,
                                          uint16_t conn_id,
                                          ssaps_req_read_cb_t *read_cb_para, errcode_t status)
{
    osal_printk("%s ssaps read request cbk callback server_id:%x, conn_id:%x, handle:%x, status:%x\r\n",         SLE_UART_SERVER_LOG, server_id, conn_id, read_cb_para->handle, status);
}

// SLE收到数据，产生写请求回调：
/**
 * @brief SSAPS 服务器写请求回调函数
 *
 * 当 SSAPS 服务器接收到写请求时调用此回调函数，用于处理接收到的数据并打印日志。
 *
 * @param server_id 服务器ID
 * @param conn_id 连接ID
 * @param write_cb_para 写请求回调参数，包含数据句柄、数据长度和数据值
 * @param status 操作状态码
 *
 * @note 当前实现仅打印接收到的数据，未实际通过UART发送数据
 */
void ssaps_server_write_request_cbk(uint8_t server_id, uint16_t conn_id, ssaps_req_write_cb_t *write_cb_para,
                                    errcode_t status)
{
    osal_printk("%s ssaps write request callback cbk server_id:%x, conn_id:%x, handle:%x, status:%x\r\n",
        SLE_UART_SERVER_LOG, server_id, conn_id, write_cb_para->handle, status);

    if ((write_cb_para->length > 0) && write_cb_para->value) {
        osal_printk("\nuart recived data : \n");
        
        #ifdef DEBUG
        // for(int i=0;i<write_cb_para->length;i++)
        // {
        //     osal_printk("%x ",write_cb_para->value[i]);
        // }
        #endif
        //接口
         LD6002_ParseData(write_cb_para->value, write_cb_para->length);
        
        //uapi_uart_write(CONFIG_SLE_UART_BUS, (uint8_t *)write_cb_para->value, write_cb_para->length, 0);
    }
}

/**
 * @brief 处理SLE UART服务器读取中断
 *
 * 当接收到UART数据时调用此函数。如果客户端已连接，则通过句柄发送报告；
 * 如果未连接，则打印未连接日志信息。
 *
 * @param buffer 接收到的数据缓冲区指针
 * @param length 接收到的数据长度
 * @param error 是否发生错误标志（未使用）
 */
void sle_uart_server_read_int_handler(const void *buffer, uint16_t length, bool error)
{
    unused(error);
    if (sle_uart_client_is_connected()) {
    sle_uart_server_send_report_by_handle(buffer, length);
    } else {
        osal_printk("%s sle client is not connected! \r\n", SLE_UART_SERVER_LOG);
    }
}

void sle_uart_server_create_msgqueue(void)
{
    if (osal_msg_queue_create("sle_uart_server_msgqueue", SLE_UART_SERVER_MSG_QUEUE_LEN, \
        (unsigned long *)&g_sle_uart_server_msgqueue_id, 0, SLE_UART_SERVER_MSG_QUEUE_MAX_SIZE) != OSAL_SUCCESS) {
        osal_printk("^%s sle_uart_server_create_msgqueue message queue create failed!\n", SLE_UART_SERVER_LOG);
    }
}

void sle_uart_server_delete_msgqueue(void)
{
    osal_msg_queue_delete(g_sle_uart_server_msgqueue_id);
}

/**
 * @brief 向SLE UART服务器的消息队列写入数据
 *
 * @param buffer_addr 要写入的数据缓冲区地址
 * @param buffer_size 要写入的数据大小
 */
void sle_uart_server_write_msgqueue(uint8_t *buffer_addr, uint16_t buffer_size)
{
    osal_msg_queue_write_copy(g_sle_uart_server_msgqueue_id, (void *)buffer_addr,
                              (uint32_t)buffer_size, 0);
}

/**
 * 从SLE UART服务器的消息队列中接收消息
 *
 * @param buffer_addr 指向接收缓冲区的指针
 * @param buffer_size 指向缓冲区大小的指针，调用后会更新为实际接收的数据大小
 * @return 执行结果状态码
 * @note 该函数会阻塞等待直到收到消息或超时(SLE_UART_SERVER_QUEUE_DELAY)
 */
int32_t sle_uart_server_receive_msgqueue(uint8_t *buffer_addr, uint32_t *buffer_size)
{
    osal_printk("[[[ msg queue read ....]]]\r\n");
    return osal_msg_queue_read_copy(g_sle_uart_server_msgqueue_id, (void *)buffer_addr, \
                                    buffer_size, SLE_UART_SERVER_QUEUE_DELAY);
}
 void sle_uart_server_rx_buf_init(uint8_t *buffer_addr, uint32_t *buffer_size)
{
    *buffer_size = SLE_UART_SERVER_MSG_QUEUE_MAX_SIZE;
    (void)memset_s(buffer_addr, *buffer_size, 0, *buffer_size);
}

/**
 * @brief SLE UART 服务器任务函数
 *
 * 该函数实现SLE UART服务器的核心功能，包括：
 * - 创建并初始化消息队列
 * - 注册UART回调函数
 * - 处理UART接收数据
 * - 监测客户端连接状态
 * - 在客户端断开时重新广播
 *
 * @param arg 未使用的参数
 * @return void* 总是返回NULL
 */
void *sle_uart_server_task(const char *arg)
{
    unused(arg);

    uint8_t rx_buf[SLE_UART_SERVER_MSG_QUEUE_MAX_SIZE] = {0};
    uint32_t rx_length = SLE_UART_SERVER_MSG_QUEUE_MAX_SIZE;
    uint8_t sle_connect_state[] = "sle_dis_connect";

    sle_uart_server_create_msgqueue();
    sle_uart_server_register_msg(sle_uart_server_write_msgqueue);
    sle_uart_server_init(ssaps_server_read_request_cbk, ssaps_server_write_request_cbk);

    /* UART pinmux. */
    uart_init_pin();

    /* UART init config. */
    uart_init_config();

    uapi_uart_unregister_rx_callback(CONFIG_SLE_UART_BUS);
    errcode_t ret = uapi_uart_register_rx_callback(CONFIG_SLE_UART_BUS,
                                                   UART_RX_CONDITION_FULL_OR_IDLE,
                                                   1, sle_uart_server_read_int_handler);
    if (ret != ERRCODE_SUCC) {
        osal_printk("%s Register uart callback fail.[%x]\r\n", SLE_UART_SERVER_LOG, ret);
        return NULL;
    }
    while (1) {
             
        sle_uart_server_rx_buf_init(rx_buf, &rx_length);
        //sle_uart_server_receive_msgqueue(rx_buf, &rx_length);
        Alarm();
        // 若发现有客户端断开连接，则重新设备公开
        if (strncmp((const char *)rx_buf, (const char *)sle_connect_state, sizeof(sle_connect_state)) == 0) {
            ret = sle_start_announce(SLE_ADV_HANDLE_DEFAULT);
            if (ret != ERRCODE_SLE_SUCCESS) {
                osal_printk("%s sle_connect_state_changed_cbk,sle_start_announce fail :%02x\r\n",
                    SLE_UART_SERVER_LOG, ret);
            }
        }
         osal_msleep(SLE_UART_TASK_DURATION_MS);
    }
    sle_uart_server_delete_msgqueue();
    return NULL;
}
#elif defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT_lzj)
// #elif 1


// 收到-->> 通知（notification） <<--回调函数
void sle_uart_notification_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,
    errcode_t status)
{
    unused(client_id);
    unused(conn_id);
    unused(status);
    osal_printk("receive flag: %d\r\n", receive_flag=1);
    osal_printk("\n sle uart recived data[ >>> Notification <<<] : %s\r\n", data->data);
    uapi_uart_write(CONFIG_SLE_UART_BUS, (uint8_t *)(data->data), data->data_len, 0);
}

// 收到-->> 指示（indication） <<--回调函数
void sle_uart_indication_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,
    errcode_t status)
{
    unused(client_id);
    unused(conn_id);
    unused(status);
    osal_printk("\n sle uart recived data[ >>> Indication <<<] : %s\r\n", data->data);
    uapi_uart_write(CONFIG_SLE_UART_BUS, (uint8_t *)(data->data), data->data_len, 0);
}

// 收到串口消息  -->  给SLE对端发送“写请求”
 void sle_uart_client_read_int_handler(const void *buffer, uint16_t length, bool error)
{
    unused(error);
    // const uint8_t * data=(const uint8_t *)buffer;
    // for(int i=0;i<length;i++)
    // {
    //     osal_printk("%x ", *(data+i));
    // }


    // ssapc_write_param_t *sle_uart_send_param = get_g_sle_uart_send_param();
    // uint16_t g_sle_uart_conn_id = get_g_sle_uart_conn_id();
    // sle_uart_send_param->data_len = length;
    // sle_uart_send_param->data = (uint8_t *)buffer;
    // ssapc_write_req(0, g_sle_uart_conn_id, sle_uart_send_param);
}

 void *sle_uart_client_task(const char *arg)
{
    unused(arg);
    /* UART pinmux. */
    uart_init_pin();

    /* UART init config. */
    uart_init_config();

    uapi_uart_unregister_rx_callback(CONFIG_SLE_UART_BUS);
    errcode_t ret = uapi_uart_register_rx_callback(CONFIG_SLE_UART_BUS,
                                                   UART_RX_CONDITION_FULL_OR_IDLE,
                                                   1, sle_uart_client_read_int_handler);
    sle_uart_client_init(sle_uart_notification_cb, sle_uart_indication_cb);
    uint8_t flag=0;
#ifdef DEBUG
    while (1) {
        Sle_SendLDData();
        flag++;
        if(flag==1)osal_printk("Sle_SendLDData!!!!!!!!!!!\r\n");
        osal_msleep(SLE_UART_TASK_DURATION_MS);
    }
#endif // DEBUG
    
    if (ret != ERRCODE_SUCC) {
        osal_printk("Register uart callback fail.");
        return NULL;
    }

    return NULL;
}
#endif  /* CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT_lzj */
// static void sle_uart_entry(void)
// {
//     osal_task *task_handle = NULL;
//     osal_kthread_lock();
// #if defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_SERVER_lzj)
//     task_handle = osal_kthread_create((osal_kthread_handler)sle_uart_server_task, 0, "SLEUartServerTask",
//                                       SLE_UART_TASK_STACK_SIZE);
// #elif defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT_lzj)
//     task_handle = osal_kthread_create((osal_kthread_handler)sle_uart_client_task, 0, "SLEUartDongleTask",
//                                       SLE_UART_TASK_STACK_SIZE);
// #endif /* CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT_lzj */
//     if (task_handle != NULL) {
//         osal_kthread_set_priority(task_handle, SLE_UART_TASK_PRIO);
//     }
//     osal_kthread_unlock();
// }

// /* Run the sle_uart_entry. */
// app_run(sle_uart_entry);