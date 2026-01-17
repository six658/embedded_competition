#include "common_def.h"
#include "soc_osal.h"
#include "app_init.h"
#include "pinctrl.h"
#include "uart.h"

// 自添加
#include "gpio.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "watchdog.h"
#include "tcxo.h"
// #include "con_state.h"
#include "adc.h"
#include "adc_porting.h"
#include <stdlib.h>
#include <stdio.h>
#include "hal_gpio.h"
#include "systick.h"

// #include "pm_clock.h"
#include "sle_low_latency.h"
#if defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_SERVER)
#include "securec.h"
#include "sle_uart_server.h"
#include "sle_uart_server_adv.h"
#include "sle_device_discovery.h"
#include "sle_errcode.h"
#elif defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT)
#define SLE_UART_TASK_STACK_SIZE            0x600
#include "sle_connection_manager.h"
#include "sle_ssap_client.h"
#include "sle_uart_client.h"
#endif  /* CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT */

/* SLE任务参数 */
#define SLE_UART_TASK_PRIO                  28
#define SLE_UART_TASK_DURATION_MS           2000
#define SLE_UART_BAUDRATE                   115200
#define SLE_UART_TRANSFER_SIZE              512

/* SK6812的任务参数 */
#define TRICOLORED_TASK_PRIO 11
#define TRICOLORED_TASK_STACK_SIZE 0x1000
#define BSP_LED_0 5
#define BSP_LED_MODE 4

/* ADC任务参数 */
#define ADC_TASK_STACK_SIZE 0x1000
#define ADC_TASK_PRIO (osPriority_t)(17)
#define ADC_AUTO_SAMPLE_TEST_TIMES 2000

// 获取的亮度状态
#define dark_sta 1
#define mid_sta 2
#define bright_sta 3

#define COUNT 10 // 通过计算舵机转到对应角度需要发送10个左右的波形
#define SG92R_TASK_STACK_SIZE 0x1000
#define SG92R_TASK_PRIO 18
#define BSP_SG92R 2
#define FREQ_TIME 20000

#define sk6812_num 10   //需要操控的总灯珠个数
// 24bit数据的高、中、低8位的数据
uint8_t color_high = 0, color_mid = 0, color_low = 0;
// 高、中、低8位各自的每一位的暂存
uint8_t color_bit = 0;
// 亮度参数
uint8_t color_w = 0;
// 暂存当前设置的颜色
uint32_t color_current = 0;
// 保存各状态标志位
uint8_t sk6812_on = 0, sk6812_off = 0, sk6812_bright = 0, sk6812_dark = 0, sk6812_warm = 0;
// 各状态字符长度
size_t sk6812_on_str = 0, sk6812_off_str = 0, sk6812_bright_str = 0, sk6812_dark_str = 0, sk6812_warm_str = 0;
// 各种色温
uint32_t warm_color[] = {0xFFC896, 0xFFD4B4, 0xF0E68C};
// 色温类型
uint8_t warm_color_num = 0;

/* 其它参数数据 */
char *TXstr;
pin_t pin0 = 0, pin1 = 1, pin2 = 3, pin3 = 4, pin4 = 5;
char *ret_sever = "client send data error, plz send agian";
pin_t connect_suc_tag_led = 2;
// uint8_t connect_suc_tag = 0, connect_fail_tag = 0;

float lst_light = 0;

// 全局状态参数
uint8_t status = 0;

static uint8_t g_app_uart_rx_buff[SLE_UART_TRANSFER_SIZE] = { 0 };

static uart_buffer_config_t g_app_uart_buffer_config = {
    .rx_buffer = g_app_uart_rx_buff,
    .rx_buffer_size = SLE_UART_TRANSFER_SIZE
};

static void uart_init_pin(void)
{
    if (CONFIG_SLE_UART_BUS == 0) {
        uapi_pin_set_mode(CONFIG_UART_TXD_PIN, PIN_MODE_1);
        uapi_pin_set_mode(CONFIG_UART_RXD_PIN, PIN_MODE_1);       
    }else if (CONFIG_SLE_UART_BUS == 1) {
        uapi_pin_set_mode(CONFIG_UART_TXD_PIN, PIN_MODE_1);
        uapi_pin_set_mode(CONFIG_UART_RXD_PIN, PIN_MODE_1);       
    }
}

static void uart_init_config(void)
{
    uart_attr_t attr = {
        .baud_rate = SLE_UART_BAUDRATE,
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

/* 代替 strncmp */
int custom_strncmp(const char *a, const char *b, size_t n) {
    for (size_t i = 0; i < n; i++) {
        if (a[i] != b[i]) {
            return a[i] - b[i];
        }
    }
    return 0;
}

/* ============================================================== SERVER =============================================================== */
// SERVER端定义段
#if defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_SERVER)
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
        /* 更改 */
        if (write_cb_para->length == strlen("turnon") && memcmp(write_cb_para->value, "turnon", write_cb_para->length) == 0)
        {
            uapi_uart_write(CONFIG_SLE_UART_BUS, (uint8_t *)write_cb_para->value, write_cb_para->length, 0);
            sk6812_on = 1;
        }
        else if (write_cb_para->length == strlen("turnoff") && memcmp(write_cb_para->value, "turnoff", write_cb_para->length) == 0)
        {
            uapi_uart_write(CONFIG_SLE_UART_BUS, (uint8_t *)write_cb_para->value, write_cb_para->length, 0);
            sk6812_off = 1;
        }
        else if (write_cb_para->length == strlen("bright") && memcmp(write_cb_para->value, "bright", write_cb_para->length) == 0)
        {
            uapi_uart_write(CONFIG_SLE_UART_BUS, (uint8_t *)write_cb_para->value, write_cb_para->length, 0);
            sk6812_bright = 1;
        }
        else if (write_cb_para->length == strlen("dark") && memcmp(write_cb_para->value, "dark", write_cb_para->length) == 0)
        {
            uapi_uart_write(CONFIG_SLE_UART_BUS, (uint8_t *)write_cb_para->value, write_cb_para->length, 0);
            sk6812_dark = 1;
        }
        else if (write_cb_para->length == strlen("warm") && memcmp(write_cb_para->value, "warm", write_cb_para->length) == 0)
        {
            uapi_uart_write(CONFIG_SLE_UART_BUS, (uint8_t *)write_cb_para->value, write_cb_para->length, 0);
            sk6812_warm = 1;
        }
        else
        {
            uint32_t ret_sever_len = strlen(ret_sever);
            uapi_uart_write(CONFIG_SLE_UART_BUS, (uint8_t *)ret_sever, ret_sever_len, 0);
        }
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

    TXstr = (char *)buffer;
    if (custom_strncmp(TXstr, "turnon", strlen("turnon")) == 0)
    {
        sk6812_on = 1;
        sk6812_on_str = strlen("turnon");
    }
    else if (custom_strncmp(TXstr, "turnoff", strlen("turnoff")) == 0)
    {
        sk6812_off = 1;
        sk6812_off_str = strlen("turnoff");
    }
    else if (custom_strncmp(TXstr, "bright", strlen("bright")) == 0)
    {
        sk6812_bright = 1;
        sk6812_bright_str = strlen("bright");
    }
    else if (custom_strncmp(TXstr, "dark", strlen("dark")) == 0)
    {
        sk6812_dark = 1;
        sk6812_dark_str = strlen("dark");
    }
    else if (custom_strncmp(TXstr, "warm", strlen("warm")) == 0)
    {
        sk6812_warm = 1;
        sk6812_warm_str = strlen("warm");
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

/* ========================================================= CLIENT ==================================================================== */
// CLIENT端定义段
#elif defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT)

void sle_uart_notification_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,
    errcode_t status)
{
    unused(client_id);
    unused(conn_id);
    unused(status);
    osal_printk("\n sle uart recived data : %s\r\n", data->data);
    uapi_uart_write(CONFIG_SLE_UART_BUS, (uint8_t *)(data->data), data->data_len, 0);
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
    ssapc_write_param_t *sle_uart_send_param = get_g_sle_uart_send_param();
    uint16_t g_sle_uart_conn_id = get_g_sle_uart_conn_id();
    sle_uart_send_param->data_len = length;
    sle_uart_send_param->data = (uint8_t *)buffer;
    ssapc_write_req(0, g_sle_uart_conn_id, sle_uart_send_param);
}

static void app_uart_write_int_handler_pin0(const void *buffer, uint32_t length, const void *params)
{
    unused(params);

    ssapc_write_param_t *sle_uart_send_param = get_g_sle_uart_send_param();
    uint16_t g_sle_uart_conn_id = get_g_sle_uart_conn_id();
    sle_uart_send_param->data_len = length;
    sle_uart_send_param->data = (uint8_t *)buffer;
    ssapc_write_req(0, g_sle_uart_conn_id, sle_uart_send_param);
}

static void app_uart_write_int_handler_pin1(const void *buffer, uint32_t length, const void *params)
{
    unused(params);

    ssapc_write_param_t *sle_uart_send_param = get_g_sle_uart_send_param();
    uint16_t g_sle_uart_conn_id = get_g_sle_uart_conn_id();
    sle_uart_send_param->data_len = length;
    sle_uart_send_param->data = (uint8_t *)buffer;
    ssapc_write_req(0, g_sle_uart_conn_id, sle_uart_send_param);
}

static void app_uart_write_int_handler_pin2(const void *buffer, uint32_t length, const void *params)
{
    unused(params);

    ssapc_write_param_t *sle_uart_send_param = get_g_sle_uart_send_param();
    uint16_t g_sle_uart_conn_id = get_g_sle_uart_conn_id();
    sle_uart_send_param->data_len = length;
    sle_uart_send_param->data = (uint8_t *)buffer;
    ssapc_write_req(0, g_sle_uart_conn_id, sle_uart_send_param);
}

static void app_uart_write_int_handler_pin3(const void *buffer, uint32_t length, const void *params)
{
    unused(params);

    ssapc_write_param_t *sle_uart_send_param = get_g_sle_uart_send_param();
    uint16_t g_sle_uart_conn_id = get_g_sle_uart_conn_id();
    sle_uart_send_param->data_len = length;
    sle_uart_send_param->data = (uint8_t *)buffer;
    ssapc_write_req(0, g_sle_uart_conn_id, sle_uart_send_param);
}

static void app_uart_write_int_handler_pin4(const void *buffer, uint32_t length, const void *params)
{
    unused(params);

    ssapc_write_param_t *sle_uart_send_param = get_g_sle_uart_send_param();
    uint16_t g_sle_uart_conn_id = get_g_sle_uart_conn_id();
    sle_uart_send_param->data_len = length;
    sle_uart_send_param->data = (uint8_t *)buffer;
    ssapc_write_req(0, g_sle_uart_conn_id, sle_uart_send_param);
}

static void gpio_callback_func_pin0(pin_t pin, uintptr_t param)
{
    UNUSED(pin);
    UNUSED(param);

    char *sk6812_on_str = "turnon";
    uint32_t sk6812_on_str_len = strlen(sk6812_on_str);

    uapi_uart_write_int(CONFIG_SLE_UART_BUS, (uint8_t *)sk6812_on_str, sk6812_on_str_len, 0, app_uart_write_int_handler_pin0);
}

static void gpio_callback_func_pin1(pin_t pin, uintptr_t param)
{
    UNUSED(pin);
    UNUSED(param);

    char *sk6812_off_str = "turnoff";
    uint32_t sk6812_off_str_len = strlen(sk6812_off_str);

    uapi_uart_write_int(CONFIG_SLE_UART_BUS, (uint8_t *)sk6812_off_str, sk6812_off_str_len, 0, app_uart_write_int_handler_pin1);
}

static void gpio_callback_func_pin2(pin_t pin, uintptr_t param)
{
    UNUSED(pin);
    UNUSED(param);

    char *sk6812_bright_str = "bright";
    uint32_t sk6812_bright_str_len = strlen(sk6812_bright_str);

    uapi_uart_write_int(CONFIG_SLE_UART_BUS, (uint8_t *)sk6812_bright_str, sk6812_bright_str_len, 0, app_uart_write_int_handler_pin2);
}

static void gpio_callback_func_pin3(pin_t pin, uintptr_t param)
{
    UNUSED(pin);
    UNUSED(param);

    char *sk6812_dark_str = "dark";
    uint32_t sk6812_dark_str_len = strlen(sk6812_dark_str);

    uapi_uart_write_int(CONFIG_SLE_UART_BUS, (uint8_t *)sk6812_dark_str, sk6812_dark_str_len, 0, app_uart_write_int_handler_pin3);
}

static void gpio_callback_func_pin4(pin_t pin, uintptr_t param)
{
    UNUSED(pin);
    UNUSED(param);

    char *sk6812_warm_str = "warm";
    uint32_t sk6812_warm_str_len = strlen(sk6812_warm_str);

    uapi_uart_write_int(CONFIG_SLE_UART_BUS, (uint8_t *)sk6812_warm_str, sk6812_warm_str_len, 0, app_uart_write_int_handler_pin4);
}

static void *sle_uart_client_task(const char *arg)
{
    unused(arg);
    /* UART pinmux. */
    uart_init_pin();

    /* UART init config. */
    uart_init_config();

    uapi_pin_set_mode(pin0, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_mode(pin1, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_mode(pin2, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_mode(pin3, 2);
    uapi_pin_set_mode(pin4, 4);

    uapi_pin_set_pull(pin0, PIN_PULL_TYPE_UP);
    uapi_pin_set_pull(pin1, PIN_PULL_TYPE_UP);
    uapi_pin_set_pull(pin2, PIN_PULL_TYPE_UP);
    uapi_pin_set_pull(pin3, PIN_PULL_TYPE_UP);
    uapi_pin_set_pull(pin4, PIN_PULL_TYPE_UP);

    uapi_gpio_set_dir(pin0, GPIO_DIRECTION_INPUT);
    uapi_gpio_set_dir(pin1, GPIO_DIRECTION_INPUT);
    uapi_gpio_set_dir(pin2, GPIO_DIRECTION_INPUT);
    uapi_gpio_set_dir(pin3, GPIO_DIRECTION_INPUT);
    uapi_gpio_set_dir(pin4, GPIO_DIRECTION_INPUT);

    uapi_gpio_register_isr_func(pin0, GPIO_INTERRUPT_FALLING_EDGE, gpio_callback_func_pin0);
    uapi_gpio_register_isr_func(pin1, GPIO_INTERRUPT_FALLING_EDGE, gpio_callback_func_pin1);
    uapi_gpio_register_isr_func(pin2, GPIO_INTERRUPT_FALLING_EDGE, gpio_callback_func_pin2);
    uapi_gpio_register_isr_func(pin3, GPIO_INTERRUPT_FALLING_EDGE, gpio_callback_func_pin3);
    uapi_gpio_register_isr_func(pin4, GPIO_INTERRUPT_FALLING_EDGE, gpio_callback_func_pin4);

    uapi_pin_set_mode(2, 0);
    uapi_gpio_set_dir(2, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(2, GPIO_LEVEL_LOW);

    uapi_uart_unregister_rx_callback(CONFIG_SLE_UART_BUS);
    errcode_t ret = uapi_uart_register_rx_callback(CONFIG_SLE_UART_BUS,
                                                   UART_RX_CONDITION_FULL_OR_IDLE,
                                                   1, sle_uart_client_read_int_handler);
    sle_uart_client_init(sle_uart_notification_cb, sle_uart_indication_cb);
    
    if (ret != ERRCODE_SUCC) {
        osal_printk("Register uart callback fail.");
        return NULL;
    }

    while (1)
    {
        if (connect_suc_tag == 1)
        {
            uapi_gpio_set_val(2, GPIO_LEVEL_HIGH);
            // uapi_gpio_toggle(2);
            connect_suc_tag = 0;
        }
        else if (connect_fail_tag == 1)
        {
            uapi_gpio_set_val(2, GPIO_LEVEL_LOW);
            connect_fail_tag = 0;
        }
        osDelay(100);
    }

    return NULL;
}
#endif  /* CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT */

#if defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_SERVER)

/* ============================================================ SK6812 ================================================================= */

/* 一码 */
void one_num(void)
{
    uint32_t preg = 0;
    preg = preg;
    uapi_reg_setbit(0x44028030, 5); // 0x44028030代表GPIO电平拉高寄存器，5代表GPIO5，将gpio5拉高,可以参考platform_core.h
    for (int i = 0; i < 12; i++) {
        uapi_reg_read32(0x44028030, preg);
    }
    uapi_reg_setbit(0x44028034, 5); // 0x44028034代表GPIO电平拉低寄存器，5代表GPIO5，将gpio5拉低,可以参考platform_core.h
    for (int i = 0; i < 12; i++) {
        uapi_reg_read32(0x44028030, preg);
    }
}

/* 零码 */
void zero_num(void)
{
    uint32_t preg = 0;
    preg = preg;
    uapi_reg_setbit(0x44028030, 5);
    for (int i = 0; i < 7; i++) {
        // 由于uapi_tcxo_delay_us在低于1us以后，延时不准确，通过测试发现读一次寄存器大概50ns
        uapi_reg_read32(0x44028030, preg);
    }
    uapi_reg_setbit(0x44028034, 5);
    for (int i = 0; i < 18; i++) {
        uapi_reg_read32(0x44028030, preg);
    }
}

/* 
将24bit的颜色数据分成高、中、低8位数据，分别对应g、r、b
color：对应颜色的对应24bit数据
 */
void color_to_rgb(uint32_t color)
{
    /* 提取高、中、低8位 */
    color_high = (color >> 16) & 0xFF;
    color_mid = (color >> 8) & 0xFF;
    color_low = color & 0xFF;
}

/* 
将8位中的其中第 bit_num 位提取出来 
color_8bit：24bit颜色数据中的高、中或低8位
bit_num：第 bit_num 位
*/
uint8_t bit_one_ornot(uint8_t color_8bit, int bit_num)
{
    color_bit = (color_8bit >> bit_num) & 0x01;
    return color_bit;
}

/* 
设置需要发送的24bit的数据构成
g：高8位
r：中8位
b：低8位
 */
void sk6812_set_grb(uint8_t g, uint8_t r, uint8_t b)
{
    /* 设置 g 位数据 */
    for (int i = 8; i > 0; i--) {
        bit_one_ornot(g, i - 1);
        if (color_bit == 1)
        {
            one_num();
        }
        else
        {
            zero_num();
        }
    }
    /* 设置 r 位数据 */
    for (int i = 8; i > 0; i--) {
        bit_one_ornot(r, i - 1);
        if (color_bit == 1)
        {
            one_num();
        }
        else
        {
            zero_num();
        }
    }
    /* 设置 b 位数据 */
    for (int i = 8; i > 0; i--) {
        bit_one_ornot(b, i - 1);
        if (color_bit == 1)
        {
            one_num();
        }
        else
        {
            zero_num();
        }
    }
    // for (int i = 8; i > 0; i--) {
    //     uint8_t color_bit_temp = bit_one_ornot(color_w, i - 1);
    //     if (color_bit_temp == 1)
    //     {
    //         one_num();
    //     }
    //     else
    //     {
    //         zero_num();
    //     }
    // }
    for (int i = 8; i > 0; i--) {
        zero_num();
    }
}

/* 设置想要显示的颜色 */
void sk6812_set_color(uint32_t color)
{
    color_current = color;
}

/* 
将指定数目的灯珠点亮为指定颜色
color：需要点亮的颜色的24bit数据
 */
void sk6812_set_all(void)
{
    color_to_rgb(color_current);

    for (int i = 0; i < sk6812_num; i++)
    {
        sk6812_set_grb(color_high, color_mid, color_low);
    }
}

/* 
重新将高、中、低8位（grb值）组合起来，为24bit的颜色数据
 */
uint32_t rgb_to_color(uint8_t g, uint8_t r, uint8_t b)
{
    return (g << 16) | (r << 8) | b;
}

/* 
每执行一次，对应的rgb值将会减1，实现亮度减小
 */
void sk6812_set_darkness(void)
{
    color_to_rgb(color_current);
    if (color_high != 0 && color_mid != 0 && color_low != 0)
    {
        color_high = (color_high == 0) ? 0 : color_high - 1;
        color_mid = (color_mid == 0) ? 0 : color_mid - 1;
        color_low = (color_low == 0) ? 0 : color_low - 1;
    }
    color_current = rgb_to_color(color_high, color_mid, color_low);
    sk6812_set_color(color_current);
    for (int i = 0; i < 2; i++)
    {
        sk6812_set_all();
        uapi_tcxo_delay_us(100);
    }
}

/* 
每执行一次，对应的rgb值将会加1，实现亮度增加
 */
void sk6812_set_brightness(void)
{
    color_to_rgb(color_current);
    if (color_high != 255 && color_mid != 255 && color_low != 255)
    {
        color_high = (color_high < 255) ? (color_high + 1) : 255;
        color_mid = (color_mid < 255) ? (color_mid + 1) : 255;
        color_low = (color_low < 255) ? (color_low + 1) : 255;
    }
    color_current = rgb_to_color(color_high, color_mid, color_low);
    sk6812_set_color(color_current);
    for (int i = 0; i < 2; i++)
    {
        sk6812_set_all();
        uapi_tcxo_delay_us(100);
    }
}

static void app_uart_read_int_handler(const void *buffer, uint16_t length, bool error)
{
    unused(error);
    if (buffer == NULL || length == 0) {
        osal_printk("uart%d int mode transfer illegal data!\r\n", CONFIG_SLE_UART_BUS);
        return;
    }

    // uint8_t *buff = (uint8_t *)buffer;
    // if (memcpy_s(g_app_uart_rx_buff, length, buff, length) != EOK) {
    //     osal_printk("uart%d int mode data copy fail!\r\n", CONFIG_SLE_UART_BUS);
    //     return;
    // }
    // g_app_uart_int_rx_flag = 1;

    // char *buff = (char *)buffer;
    TXstr = (char *)buffer;
    if (custom_strncmp(TXstr, "turnon", strlen("turnon")) == 0)
    {
        sk6812_on = 1;
        sk6812_on_str = strlen("turnon");
    }
    else if (custom_strncmp(TXstr, "turnoff", strlen("turnoff")) == 0)
    {
        sk6812_off = 1;
        sk6812_off_str = strlen("turnoff");
    }
    else if (custom_strncmp(TXstr, "bright", strlen("bright")) == 0)
    {
        sk6812_bright = 1;
        sk6812_bright_str = strlen("bright");
    }
    else if (custom_strncmp(TXstr, "dark", strlen("dark")) == 0)
    {
        sk6812_dark = 1;
        sk6812_dark_str = strlen("dark");
    }
}

static void app_uart_write_int_handler(const void *buffer, uint32_t length, const void *params)
{
    unused(params);
    uint8_t *buff = (void *)buffer;
    for (uint32_t i = 0; i < length; i++) {
        osal_printk("uart%d write data[%d] = %d\r\n", CONFIG_SLE_UART_BUS, i, buff[i]);
    }  
}

/* SK6812任务 */
static int tricolored_task(const char *arg)
{
    UNUSED(arg);
    uapi_pin_set_mode(BSP_LED_0, BSP_LED_MODE);
    uapi_gpio_set_dir(BSP_LED_0, GPIO_DIRECTION_OUTPUT);
    uart_init_pin();
    uart_init_config();

    // uapi_uart_register_rx_callback(CONFIG_SLE_UART_BUS, UART_RX_CONDITION_FULL_OR_IDLE, 1, app_uart_read_int_handler);

    while(1)
    {
        if (sk6812_on == 1)
        {
            uapi_uart_write_int(CONFIG_SLE_UART_BUS, (uint8_t *)TXstr, sk6812_on_str, 0, app_uart_write_int_handler);
            sk6812_set_color(0xFFFFFF);
            for (int i = 0; i < 2; i++)
            {
                sk6812_set_all();
                uapi_tcxo_delay_us(100);
            }
            sk6812_on = 0;
        }
        else if (sk6812_off == 1)
        {
            uapi_uart_write_int(CONFIG_SLE_UART_BUS, (uint8_t *)TXstr, sk6812_off_str, 0, app_uart_write_int_handler);
            sk6812_set_color(0x000000);
            for (int i = 0; i < 2; i++)
            {
                sk6812_set_all();
                uapi_tcxo_delay_us(100);
            }
            sk6812_off = 0;
        }
        else if (sk6812_bright == 1)
        {
            uapi_uart_write_int(CONFIG_SLE_UART_BUS, (uint8_t *)TXstr, sk6812_bright_str, 0, app_uart_write_int_handler);
            for (int i = 0; i < 5; i++)
            {
                sk6812_set_brightness();
            }
            sk6812_bright = 0;
        }
        else if (sk6812_dark == 1)
        {
            uapi_uart_write_int(CONFIG_SLE_UART_BUS, (uint8_t *)TXstr, sk6812_dark_str, 0, app_uart_write_int_handler);
            for (int i = 0; i < 5; i++)
            {
                sk6812_set_darkness();
            }
            sk6812_dark = 0;
        }
        else if (sk6812_warm == 1)
        {
            if (warm_color_num < 2)
            {
                warm_color_num ++;
            }
            else
            {
                warm_color_num = 0;
            }
            uint32_t color_warm_temp = warm_color[warm_color_num];
            sk6812_set_color(color_warm_temp);
            for (int i = 0; i < 2; i++)
            {
                sk6812_set_all();
                uapi_tcxo_delay_us(100);
            }
            sk6812_warm = 0;
        }

        osDelay(100);
    }

    return 0;
}

/* ============================================================== SG90 ==================================================================== */

void SetAngle(unsigned int duty)
{
    unsigned int time = FREQ_TIME;

    uapi_gpio_set_val(BSP_SG92R, GPIO_LEVEL_HIGH);
    uapi_systick_delay_us(duty);
    uapi_gpio_set_val(BSP_SG92R, GPIO_LEVEL_LOW);
    uapi_systick_delay_us(time - duty);
}

// 灯头朝下
static void TurnDown(void)
{
    uint16_t angle = 1500;
    for (uint8_t loop = 0; loop < COUNT; loop++) {
        SetAngle(angle);
    }
}

// 灯头居中
static void TurnMiddle(void)
{
    uint16_t angle = 1200;
    for (uint8_t loop = 0; loop < COUNT; loop++) {
        SetAngle(angle);
    }
}

// 灯头抬起
static void TurnUp(void)
{
    uint16_t angle = 850;
    for (uint8_t loop = 0; loop < COUNT; loop++) {
        SetAngle(angle);
    }
}

// 舵机引脚初始化
void S92RInit(void)
{
    uapi_pin_set_mode(BSP_SG92R, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(BSP_SG92R, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(BSP_SG92R, GPIO_LEVEL_LOW);
}

// 舵机任务
static void *servo_task(void)
{
    uint8_t time = 200;
    S92RInit();

    while(1){
        uapi_watchdog_kick();
        
        switch (status)
        {
        case dark_sta:
            TurnDown();
            break;
        case mid_sta:
            TurnMiddle();
            break;
        case bright_sta:
            TurnUp();
            break;
        }

        osDelay(100);
    }

    return NULL;
}

/* ================================================================== ADC =================================================================== */

void test_adc_callback(uint8_t ch, uint32_t *buffer, uint32_t length, bool *next)
{
    UNUSED(next);
    float light = 0;
    char str[50];
    float light_data[length];
    // 转化并打印光照强度
    for (uint32_t i = 0; i < length; i++) {
        printf("channel: %d, voltage: %dmv\r\n", ch, buffer[i]);
        light = (100 - ((float)buffer[i] / 3300) * 100);
        sprintf(str, "%f", light);
        osal_printk("%s\r\n", str);
    }

    // 根据光照强度设置状态
    if (light < 30) {
        status = dark_sta;
    } else if (light >= 30 && light <= 70) {
        status = mid_sta;
    } else {
        status = bright_sta;
    }
}

// adc任务
static void *adc_task(const char *arg)
{
    UNUSED(arg);
    osal_printk("start adc sample test");
    uapi_adc_init(ADC_CLOCK_500KHZ);
    uapi_adc_power_en(AFE_SCAN_MODE_MAX_NUM, true);
    adc_scan_config_t config = {
        .type = 0,
        .freq = 1,
    };

    while (1) {
        uapi_watchdog_kick();
        uapi_adc_auto_scan_ch_enable(ADC_CHANNEL_0, config, test_adc_callback);
        uapi_adc_auto_scan_ch_disable(ADC_CHANNEL_0);
        // osal_msleep(ADC_AUTO_SAMPLE_TEST_TIMES);
        osDelay(100);
    }

    return NULL;
}

#endif

static void sle_uart_entry(void)
{

#if defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_SERVER)

    osThreadAttr_t attr;

    attr.name = "ADCTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = ADC_TASK_STACK_SIZE;
    attr.priority = ADC_TASK_PRIO;
#endif

    osal_task *task_handle = NULL, *task_handle_sk6812 = NULL, *task_handle_sg90 = NULL, *task_handle_adc = NULL;
    osal_kthread_lock();
#if defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_SERVER)
    task_handle = osal_kthread_create((osal_kthread_handler)sle_uart_server_task, 0, "SLEUartServerTask",
                                      SLE_UART_TASK_STACK_SIZE);
    task_handle_sk6812 = osal_kthread_create((osal_kthread_handler)tricolored_task, 0, "TricoloredTask", TRICOLORED_TASK_STACK_SIZE);
    task_handle_sg90 = osal_kthread_create((osal_kthread_handler)servo_task, 0, "ServoTask", SG92R_TASK_STACK_SIZE);
    if (osThreadNew((osThreadFunc_t)adc_task, NULL, &attr) == NULL) {
        /* Create task fail. */
        osal_printk("create adc_task fail!\r\n");
    }
#elif defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT)
    task_handle = osal_kthread_create((osal_kthread_handler)sle_uart_client_task, 0, "SLEUartDongleTask",
                                      SLE_UART_TASK_STACK_SIZE);
#endif /* CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT */
    if (task_handle != NULL && task_handle_sk6812 != NULL && task_handle_sg90 != NULL) {
        osal_kthread_set_priority(task_handle, SLE_UART_TASK_PRIO);
        osal_kthread_set_priority(task_handle_sk6812, SLE_UART_TASK_PRIO);
        osal_kthread_set_priority(task_handle_sg90, SG92R_TASK_STACK_SIZE);
    }
    osal_kthread_unlock();
}

/* Run the sle_uart_entry. */
app_run(sle_uart_entry);