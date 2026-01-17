/**
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 *
 * Description: SLE UART Sample Source. \n
 *
 * History: \n
 * 2023-07-17, Create file. \n
 */
#include "common_def.h"
#include "soc_osal.h"
#include "app_init.h"
#include "pinctrl.h"
#include "uart.h"
#include "mconfig.h"
#include "app_init.h"
// #include "pm_clock.h"
#include "sle_low_latency.h"
#if defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_SERVER_1_VS_2)
#include "securec.h"
#include "sle_uart_server.h"
#include "sle_uart_server_adv.h"
#include "sle_device_discovery.h"
#include "sle_errcode.h"
#elif defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT_1_VS_2)
#define SLE_UART_TASK_STACK_SIZE            0x6000//增大过，原0x600
#include "sle_connection_manager.h"
#include "sle_ssap_client.h"
#include "sle_uart_client.h"

#endif  /* CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT_1_VS_2 */
#define UART0_ID                            0
#define SLE_UART_TASK_PRIO                  28
#define SLE_UART_TASK_DURATION_MS           2000
#define SLE_UART_BAUDRATE                   115200
#define SLE_UART_TRANSFER_SIZE              512
//#include "syn6288.h"
#include "gpio.h"
#include "pinctrl.h"
#include "platform_core_rom.h"
#include "getnet.h"
#include "model_weights.h"
volatile int record_enabled = 0;     // 录制开关
volatile int record_finished = 0;    // 录制是否完成
static int record_start_index = 0;   // 录制开始时的索引
int record_count = 20;         // 限制录制次数


static uint8_t g_app_uart_rx_buff[SLE_UART_TRANSFER_SIZE] = { 0 };


static uart_buffer_config_t g_app_uart_buffer_config = {
    .rx_buffer = g_app_uart_rx_buff,
    .rx_buffer_size = SLE_UART_TRANSFER_SIZE
};
//之前的uart_init_pin，由于宏写好了CONFIG_SLE_UART_BUS == 0，所以只能初始化一个uart串口
// static void uart_init_pin(void)
// {
//     if (CONFIG_SLE_UART_BUS == 0) {
//         uapi_pin_set_mode(CONFIG_UART_TXD_PIN, PIN_MODE_1);
//         uapi_pin_set_mode(CONFIG_UART_RXD_PIN, PIN_MODE_1);
//     }else if (CONFIG_SLE_UART_BUS == 1) {
//         uapi_pin_set_mode(CONFIG_UART_TXD_PIN, PIN_MODE_1);
//         uapi_pin_set_mode(CONFIG_UART_RXD_PIN, PIN_MODE_1);
//     }
// }
static void uart_init_pin(void)
{
    //UART0 pins
    uapi_pin_set_mode(CONFIG_UART_TXD_PIN, PIN_MODE_1);
    uapi_pin_set_mode(CONFIG_UART_RXD_PIN, PIN_MODE_1);
    //UART2 pins
    // uapi_pin_set_mode(UART2_TX_PIN, PIN_MODE_2);
    // uapi_pin_set_mode(UART2_RX_PIN, PIN_MODE_2);

}

// static void uart_init_config(void)
// {
    // uart_attr_t attr = {
    //     .baud_rate = SLE_UART_BAUDRATE,
//     }else if (CONFIG_SLE_UART_BUS == 1) {
//         uapi_pin_set_mode(CONFIG_UART_TXD_PIN, PIN_MODE_1);
//         uapi_pin_set_mode(CONFIG_UART_RXD_PIN, PIN_MODE_1);       
//     }
// }

static void uart_init_config(void)
{
    // uart_attr_t attr = {
    //     .baud_rate = SLE_UART_BAUDRATE,
    //     .data_bits = UART_DATA_BIT_8,
    //     .stop_bits = UART_STOP_BIT_1,
    //     .parity = UART_PARITY_NONE
    // };
    uart_attr_t attr_uart0 = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_BIT_8,
        .stop_bits = UART_STOP_BIT_1,
        .parity    = UART_PARITY_NONE
    };

    uart_attr_t attr_uart2 = {
        .baud_rate = 9600,  //语音模块用 9600
        .data_bits = UART_DATA_BIT_8,
        .stop_bits = UART_STOP_BIT_1,
        .parity    = UART_PARITY_NONE
    };

    uart_pin_config_t pin_config0 = {
        .tx_pin = CONFIG_UART_TXD_PIN,
        .rx_pin = CONFIG_UART_RXD_PIN,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE
    };
    
    uart_pin_config_t pin_config2 = {
    .tx_pin = 8,   // GPIO8
    .rx_pin = 7,   // GPIO7
    .cts_pin = PIN_NONE,
    .rts_pin = PIN_NONE,
    };
    //UART0: 用于 BLE 通信 / 数据接收
    //UART2: 用于 SYN6288 语音模块，波特率 9600
    uapi_uart_deinit(UART0_ID);
    uapi_uart_init(UART0_ID, &pin_config0, &attr_uart0, NULL, &g_app_uart_buffer_config);

    // uapi_uart_deinit(UART2_ID);
    // uapi_uart_init(UART2_ID, &pin_config2, &attr_uart2, NULL, NULL);

}

#if defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_SERVER_1_VS_2)
#define SLE_UART_SERVER_DELAY_COUNT         5

#define SLE_UART_TASK_STACK_SIZE            0x1200
#define SLE_ADV_HANDLE_DEFAULT              1
#define SLE_UART_SERVER_MSG_QUEUE_LEN       5
#define SLE_UART_SERVER_MSG_QUEUE_MAX_SIZE  32
#define SLE_UART_SERVER_QUEUE_DELAY         0xFFFFFFFF
#define SLE_UART_SERVER_BUFF_MAX_SIZE       800

unsigned long g_sle_uart_server_msgqueue_id;
#define SLE_UART_SERVER_LOG                 "[sle uart server]"
static void ssaps_server_read_request_cbk(uint8_t server_id, uint16_t conn_id, ssaps_req_read_cb_t *read_cb_para,
    errcode_t status)
{
    osal_printk("%s ssaps read request cbk callback server_id:%x, conn_id:%x, handle:%x, status:%x\r\n",
        SLE_UART_SERVER_LOG, server_id, conn_id, read_cb_para->handle, status);
}
static void ssaps_server_write_request_cbk(uint8_t server_id, uint16_t conn_id, ssaps_req_write_cb_t *write_cb_para,
    errcode_t status)
{
    osal_printk("%s ssaps write request callback cbk server_id:%x, conn_id:%x, handle:%x, status:%x\r\n",
        SLE_UART_SERVER_LOG, server_id, conn_id, write_cb_para->handle, status);
    if ((write_cb_para->length > 0) && write_cb_para->value) {
        osal_printk("\n sle uart recived data : %s\r\n", write_cb_para->value);
        uapi_uart_write(CONFIG_SLE_UART_BUS, (uint8_t *)write_cb_para->value, write_cb_para->length, 0);
    }
}

static void sle_uart_server_read_int_handler(const void *buffer, uint16_t length, bool error)
{
    unused(error);
    if (sle_uart_client_is_connected()) {
    sle_uart_server_send_report_by_handle(buffer, length);
    } else {
        osal_printk("%s sle client is not connected! \r\n", SLE_UART_SERVER_LOG);
    }
}


static void sle_uart_server_create_msgqueue(void)
{
    if (osal_msg_queue_create("sle_uart_server_msgqueue", SLE_UART_SERVER_MSG_QUEUE_LEN, \
        (unsigned long *)&g_sle_uart_server_msgqueue_id, 0, SLE_UART_SERVER_MSG_QUEUE_MAX_SIZE) != OSAL_SUCCESS) {
        osal_printk("^%s sle_uart_server_create_msgqueue message queue create failed!\n", SLE_UART_SERVER_LOG);
    }
}

static void sle_uart_server_delete_msgqueue(void)
{
    osal_msg_queue_delete(g_sle_uart_server_msgqueue_id);
}

static void sle_uart_server_write_msgqueue(uint8_t *buffer_addr, uint16_t buffer_size)
{
    osal_msg_queue_write_copy(g_sle_uart_server_msgqueue_id, (void *)buffer_addr, \
                              (uint32_t)buffer_size, 0);
}

static int32_t sle_uart_server_receive_msgqueue(uint8_t *buffer_addr, uint32_t *buffer_size)
{
    return osal_msg_queue_read_copy(g_sle_uart_server_msgqueue_id, (void *)buffer_addr, \
                                    buffer_size, SLE_UART_SERVER_QUEUE_DELAY);
}
static void sle_uart_server_rx_buf_init(uint8_t *buffer_addr, uint32_t *buffer_size)
{
    *buffer_size = SLE_UART_SERVER_MSG_QUEUE_MAX_SIZE;
    (void)memset_s(buffer_addr, *buffer_size, 0, *buffer_size);
}

static void *sle_uart_server_task(const char *arg)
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
        sle_uart_server_receive_msgqueue(rx_buf, &rx_length);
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
#elif defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT_1_VS_2)



#define MPU_NUM 6
#define MPU_PARAM_NUM 6
#define MAX_RECORDS 22
static float mpu_data_log[MAX_RECORDS][MPU_NUM][MPU_PARAM_NUM] = { 0 };
static int mpu_data_log_index = 0;
float mpu_data_buffer[MPU_NUM][MPU_PARAM_NUM] = {0};
int buffer_mpu_count = 0;
int buffer_stage = 0; // 0: 等待第一批, 1: 等待第二批


//数据保存在data_log中，索引为mpu_data_log_index
//每次接收到数据后，mpu_data_log_index递增，超过最大记录数后，重新从0开始记录
//数据格式为：int mpu_id + 6个float
//mpu_id范围为0到MPU_NUM-1
//每个MPU的6个参数依次为：acc_x, acc_y, acc_z, gyro_x, gyro_y, gyro_z
//数据长度应为 1个int + 6个float
//mpu_data_log[mpu_data_log_index][mpu_id][param] = params[param];
//mpu_data_log_index = (mpu_data_log_index + 1) % MAX_RECORDS;
void sle_uart_notification_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data, errcode_t status)
{
    unused(client_id);
    unused(conn_id);
    unused(status);
    if (!record_enabled) {
        //osal_printk("Stop Recording, ignoring notification.\r\n");
        return;
    }else{
        //osal_printk("Received %d bytes\r\n", data->data_len);
        //for (int i = 0; i < data->data_len; i++) {
        //    osal_printk("%02X ", data->data[i]);
        //    if ((i + 1) % 16 == 0) osal_printk("\r\n");
        //}
        //osal_printk("\r\n");

        // 用于记录当前轮次收到的 mpu_id
        int parsed_mpu_ids[3] = { -1, -1, -1 };
        int parsed_count = 0;

        char line[64] = {0};
        size_t line_pos = 0;

        char *ptr = (char *)data->data;
        char *end = (char *)data->data + data->data_len;

        while (ptr < end) {
            if (*ptr == '\n' || *ptr == '\r' || line_pos >= 63) {
                if (line_pos > 0 && line_pos < sizeof(line)) {
                    line[line_pos] = '\0';

                    int mpu_id;
                    float vals[6];
                    int matched = sscanf(line, "%d %f %f %f %f %f %f",
                                        &mpu_id, &vals[0], &vals[1], &vals[2],
                                        &vals[3], &vals[4], &vals[5]);

                    if (matched == 7 && mpu_id >= 0 && mpu_id < MPU_NUM) {
                        parsed_mpu_ids[parsed_count] = mpu_id;
                        for (int p = 0; p < MPU_PARAM_NUM; p++) {
                            mpu_data_buffer[mpu_id][p] = vals[p];
                        }

                        //osal_printk("MPU %d parsed: %.2f %.2f %.2f %.2f %.2f %.2f\r\n",
                        //            mpu_id, vals[0], vals[1], vals[2], vals[3], vals[4], vals[5]);

                        parsed_count++;
                    } else {
                        osal_printk("Failed to parse line: %s\r\n", line);
                    }
                }
                else{
                    // 超长行，丢弃或截断
                    line[sizeof(line)-1] = '\0';
                }
                line_pos = 0;
                // 跳过所有换行字符
                while (*ptr == '\r' || *ptr == '\n') ptr++;
            } else {
                line[line_pos++] = *ptr++;
            }
        }

        // 如果收到了 3 个有效 MPU
        if (parsed_count == 3) {
            if (buffer_stage == 0) {
                if (parsed_mpu_ids[0] <= 2 && parsed_mpu_ids[1] <= 2 && parsed_mpu_ids[2] <= 2) {
                    osal_printk("Received first half (MPU 0~2), waiting for 3~5...\r\n");
                    //osal_printk("收到MPU 0~2,等待3~5...\r\n");
                    buffer_stage = 1;
                } else {
                    osal_printk("Invalid first half, discarded.\r\n");
                }
            } else if (buffer_stage == 1) {
                if (parsed_mpu_ids[0] >= 3 && parsed_mpu_ids[1] >= 3 && parsed_mpu_ids[2] >= 3) {
                    for (int mpu_id = 0; mpu_id < MPU_NUM; mpu_id++) {
                        for (int p = 0; p < MPU_PARAM_NUM; p++) {
                            mpu_data_log[mpu_data_log_index][mpu_id][p] = mpu_data_buffer[mpu_id][p];
                        }
                    }
                    
                    osal_printk("Stored complete record at index %d\r\n", mpu_data_log_index);

                    
                
                    //打印本次完整的六组数据（暂时注释掉以方便集中收集数据）
                    
                    osal_printk("------ MPU DATA RECORD %d ------\r\n", mpu_data_log_index);
                    for (int mpu_id = 0; mpu_id < MPU_NUM; mpu_id++) {
                        osal_printk("MPU %d: ", mpu_id);
                        for (int p = 0; p < MPU_PARAM_NUM; p++) {
                            char buf[64];
                            snprintf(buf, sizeof(buf), "  Param[%d] = %.2f", p, mpu_data_log[mpu_data_log_index][mpu_id][p]);
                            osal_printk("%s\r\n", buf);
                            //osal_printk("%.2f ", mpu_data_log[print_index][mpu_id][p]);
                        }
                        osal_printk("\r\n");
                    }
                    
                    osal_printk("-------------------------------\r\n");
                    

                    mpu_data_log_index = (mpu_data_log_index + 1) % MAX_RECORDS;

                    if (mpu_data_log_index == record_count) {
                        record_enabled = 0;
                        record_finished = 1;
                        osal_printk("达到最大记录数%d,自动停止记录。\r\n", record_count);
                    }
                

                } else {
                    osal_printk("Second half invalid, discarding and resetting.\r\n");
                }

                buffer_stage = 0;

                
            }
        } else {
            osal_printk("Incomplete or invalid data, parsed count = %d\r\n", parsed_count);
        }
    }
}

// 将 float 转换为字符串（保留两位小数）
void float_to_str(char *buf, size_t buf_size, float val)
{
    snprintf(buf, buf_size, "%.2f", val);
}

//输出记录
void print_all_records(void)
{
    int count = record_count;
    int start = 0;
    //int overflow = 0;
    /*
    if (count > MAX_RECORDS) {
        overflow = 1;
        count = MAX_RECORDS;
        // 只打印最近MAX_RECORDS条
        start = (record_start_index + record_count - MAX_RECORDS) % MAX_RECORDS;
    }
    */
    osal_printk("------ 打印记录的MPU数据,共%d条 ------\r\n", record_count);
    for (int i = 0; i < count; i++)
    {
        int idx = (start + i) % MAX_RECORDS;
        //osal_printk("------ MPU DATA RECORD %d ------\r\n", idx);

        for (int mpu_id = 0; mpu_id < MPU_NUM; mpu_id++)
        {
            osal_printk("MPU %d: ", mpu_id);
            for (int p = 0; p < MPU_PARAM_NUM; p++)
            {
                char float_buf[16];  // 足够存下 float 转换的字符串
                float_to_str(float_buf, sizeof(float_buf), mpu_data_log[idx][mpu_id][p]);
                osal_printk("%s ", float_buf);
            }
            osal_printk("\r\n");
        }
        //osal_printk("-------------------------------\r\n");
    }
    /*
    if (overflow) {
        osal_printk("记录已超出MAX_RECORDS,只显示最近%d条数据！\r\n", MAX_RECORDS);
    } else {
        osal_printk("记录未超出MAX_RECORDS。\r\n");
    }
    */

    float log_cut[20][6][6] = {0}; // 用于存储最近20条记录的log_cut
    for (int i = 0; i < 20; i++) {
        for (int j = 0; j < 6; j++) {
            for (int k = 0; k < 6; k++) {
                log_cut[i][j][k] = mpu_data_log[i][j][k];
            }
        }
    }

    // int output = lstm_inference(log_cut);
    // osal_printk("Inference result: %d\r\n", output);
    switch(lstm_inference(log_cut)) {
    case 0:
        osal_printk("Inference result: 无意义\r\n");
        break;
    case 1:
        osal_printk("Inference result: 你\r\n");
        break;
    case 2:
        osal_printk("Inference result: 好\r\n");
        break;
    case 3:
        osal_printk("Inference result: 是\r\n");
        break;
    case 4:
        osal_printk("Inference result: 不是\r\n");
        break;
    case 5:
        osal_printk("Inference result: 谢谢\r\n");
        break;
    default:
        osal_printk("Inference result: unknown\r\n");
        break;
    }
    
    //播放语音提示
    // uint8_t finish_text[] = {
    //     0xB2, 0xE2, 0xCA, 0xD4, 0xB3, 0xAC, 0xCA, 0xB1, 0xB9, 0xA4, 0xD7, 0xF7  // “测试超时工作”
    // }; //必须是GB2312编码
    //SYN6288_Say("你好");
}


void sle_uart_indication_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,
    errcode_t status)
{
    unused(client_id);
    unused(conn_id);
    unused(status);
    osal_printk("\n sle uart recived data : %s\r\n", data->data);
    uapi_uart_write(CONFIG_SLE_UART_BUS, (uint8_t *)(data->data), data->data_len, 0);
}

static void sle_uart_client_read_int_handler(const void *buffer, uint16_t length, bool error)
{
    unused(error);

    uint8_t *buff = (uint8_t *)buffer;
    char num_str[2] = {buff[0], '\0'};                                  //把第一个字符当作conn_id
    ssapc_write_param_t *sle_uart_send_param = get_g_sle_uart_send_param();
    uint16_t g_sle_uart_conn_id = atoi(num_str);                            

    osal_printk("\n sle_uart_client_read_int_handler: %d\r\n", g_sle_uart_conn_id);
    sle_uart_send_param->data_len = length - 1;
    sle_uart_send_param->data = (uint8_t *)buffer+1;                    // 调整数据指针，指向 buffer 的第二个字节
    ssapc_write_req(0, g_sle_uart_conn_id, sle_uart_send_param);
}


void gpio_button_init(void)
{
   
    uapi_pin_set_mode(12, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(12, GPIO_DIRECTION_INPUT);

}    

//client主循环
static void *sle_uart_client_task(const char *arg)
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
    
    
    gpio_button_init();

    if (ret != ERRCODE_SUCC) {
        osal_printk("Register uart callback fail.");
        return NULL;
    }
// 后台轮询，检测record_finished
    int last_gpio_val = 1; // 默认按键未按下

    while (1) {
        int curr_gpio_val = uapi_gpio_get_val(12);


        if (last_gpio_val == 1 && curr_gpio_val == 0) {
            if (!record_enabled && !record_finished) {
                record_enabled = 1;
                buffer_stage = 0;
                mpu_data_log_index = 0;
                osal_printk("按下按钮，开始记录。\r\n");
            }
        }

        if (record_finished) {
            print_all_records();
            record_finished = 0;
            osal_printk("记录完成，等待下一次按钮按下。\r\n");
        }

        last_gpio_val = curr_gpio_val;
        osal_msleep(50); // 更短一点的轮询，响应快一点
    }


    return NULL;
}
#endif  /* CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT_1_VS_2 */

static void sle_uart_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
#if defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_SERVER_1_VS_2)
    task_handle = osal_kthread_create((osal_kthread_handler)sle_uart_server_task, 0, "SLEUartServerTask",
                                      SLE_UART_TASK_STACK_SIZE);
#elif defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT_1_VS_2)
    task_handle = osal_kthread_create((osal_kthread_handler)sle_uart_client_task, 0, "SLEUartDongleTask",
                                      SLE_UART_TASK_STACK_SIZE);
#endif /* CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT_1_VS_2 */
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, SLE_UART_TASK_PRIO);
    }
    osal_kthread_unlock();
}

/* Run the sle_uart_entry. */
app_run(sle_uart_entry);