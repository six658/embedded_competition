#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "MQTTClient.h"
#include "MQTTClientPersistence.h"
#include "osal_debug.h"
#include "MQTTClient.h"
#include "los_memory.h"
#include "los_task.h"
#include "soc_osal.h"
#include "app_init.h"
#include "common_def.h"
#include "watchdog.h"
#include "environment/ssd1306.h"
#include "environment/ssd1306_fonts.h"
#include "cjson/cjson_demo.h"
#include "environment/aht20_test.h"
#include "environment/aht20.h"
#include "beep/pwm_demo.h"
#include "mqtt_demo.h"
#include "wifi/wifi_connect.h"
#include "pinctrl.h"
#include "adc.h"
#include "adc_porting.h"
#include "securec.h"
#include "errcode.h"
#include "osal_addr.h"

#include "sle_common.h"
#include "sle_errcode.h"
#include "sle_ssap_server.h"
#include "sle_connection_manager.h"
#include "sle_device_discovery.h"

#include "inc/SLE_LED_Server_adv.h"
#include "inc/SLE_LED_Server.h"
#include "cmsis_os2.h"
#include "debug_print.h"
#include "soc_osal.h"
#include "app_init.h"
#include "common_def.h"

#include "pinctrl.h"


#include "timer.h"
#include "osal_debug.h"

#include "tcxo.h"
#include "chip_core_irq.h"

#define OCTET_BIT_LEN 8
#define UUID_LEN_2 2

#define ADDRESS "tcp://ac3019cf7b.st1.iotda-device.cn-north-4.myhuaweicloud.com"
#define CLIENTID "6831fe8984adf27cda5c0227_147852369_0_1_2025070816"
#define TOPIC "MQTT Examples"
#define PAYLOAD "Hello World!"
#define QOS 1

#define CONFIG_WIFI_SSID "H"
#define CONFIG_WIFI_PWD "12345678"
#define MQTT_STA_TASK_PRIO 24
#define MQTT_STA_TASK_STACK_SIZE 0x1000
#define TIMEOUT 10000L
#define MSG_MAX_LEN 40
#define MSG_QUEUE_SIZE 32
#define OSAL_WAIT_FOREVER 0xFFFFFFFF

// 声音检测配置 
#define SOUND_ADC_CHANNEL         3    // ADC通道3 (GPIO12)
#define SAMPLING_INTERVAL_MS      10   // 更快的采样间隔(ms)
#define SAMPLE_WINDOW_SIZE        200  // 采样窗口(约2秒数据)
#define DB_CALIBRATION_OFFSET     0    // 校准偏移(dB SPL)
#define SOUND_TASK_PRIO           25
#define SOUND_TASK_STACK_SIZE     0x1000
#define BACKGROUND_NOISE_DB      30    // 背景噪声基准值(分贝)
#define MAX_DB_VALUE             120   // 最大分贝值

static unsigned long g_msg_queue;
volatile MQTTClient_deliveryToken deliveredtoken;
char *g_username = "6831fe8984adf27cda5c0227_147852369";
char *g_password = "7e4ca753ee4a78b126e8e71db7cd29e8d64bdfea33173b30670a314d3a155ba7";
MQTTClient client;

/*作用：将16位数据以小端格式写入内存。*/
#define encode2byte_little(_ptr, data)                     \
    do {                                                   \
        *(uint8_t *)((_ptr) + 1) = (uint8_t)((data) >> 8); \
        *(uint8_t *)(_ptr) = (uint8_t)(data);              \
    } while (0)

/* sle server app uuid for sample */
static char g_sle_uuid_app_uuid[UUID_LEN_2] = {0x0, 0x0};
/* server property value for sample */
static char g_sle_property_value[OCTET_BIT_LEN] = {0x0, 0x0, 0x0, 0x0, 0x0, 0x0};
/* sle connect id */
static uint16_t g_conn_id = 0;
/* sle server id */
static uint8_t g_server_id = 0;
/* sle service handle */
static uint16_t g_service_handle = 0;
/* sle ntf property handle */
static uint16_t g_property_handle = 0;

/*作用：通过属性句柄向客户端发送通知(Notify)。*/
static errcode_t example_sle_server_send_notify_by_handle(const uint8_t *data, uint8_t len);

/**
 * @if Eng
 * @brief  LED Control type.
 * @else
 * @brief  LED控制类型。
 * @endif
 */
typedef enum {
    EXAMPLE_CONTORL_LED_EXIT = 0x00,              /*!< @if Eng Exit LED Control Demo
                                                    @else   退出LED控制演示  */
    EXAMPLE_CONTORL_LED_MAINBOARD_LED_ON = 0x01,  /*!< @if Eng Turn on the LED on MainBoard
                                                    @else   打开主板上的LED @endif */
    EXAMPLE_CONTORL_LED_MAINBOARD_LED_OFF = 0x02, /*!< @if Eng Turn off the LED on MainBoard
                                                    @else   关闭主板上的LED @endif */
    EXAMPLE_CONTORL_LED_LEDBOARD_RLED_ON = 0x03,  /*!< @if Eng Turn on the RED LED on LED Board
                                                    @else   打开灯板上的红色LED @endif */
    EXAMPLE_CONTORL_LED_LEDBOARD_RLED_OFF = 0x04, /*!< @if Eng Turn off the RED LED on LED Board
                                                    @else   关闭灯板上的红色LED @endif */
    EXAMPLE_CONTORL_LED_LEDBOARD_YLED_ON = 0x05,  /*!< @if Eng Turn on the YELLOW LED on LED Board
                                                    @else   打开灯板上的黄色LED @endif */
    EXAMPLE_CONTORL_LED_LEDBOARD_YLED_OFF = 0x06, /*!< @if Eng Turn off the YELLOW LED on LED Board
                                                    @else   关闭灯板上的黄色LED @endif */
    EXAMPLE_CONTORL_LED_LEDBOARD_GLED_ON = 0x07,  /*!< @if Eng Turn on the GREEN LED on LED Board
                                                    @else   打开灯板上的绿色LED @endif */
    EXAMPLE_CONTORL_LED_LEDBOARD_GLED_OFF = 0x08, /*!< @if Eng Turn off the GREEN LED on LED Board
                                                    @else   关闭灯板上的绿色LED @endif */
} example_control_led_type_t;

#define LED_CONTROL_TASK_STACK_SIZE 0x1000
#define LED_CONTROL_TASK_PRIO (osPriority_t)(17)

#define BLINKY_TASK_STACK_SIZE 0x1000
#define BLINKY_TASK_PRIO 24
#define BSP_RED 7                  // RED
#define BSP_YELLOW 10   //YELLOW
#define BSP_GREEN 11     //GREEN
#define CONFIG_BLINKY_DURATION_50MS 50

#define TIMER_TASK_STACK_SIZE 0x1000
#define TIMER_TASK_PRIO 17 // 任务的优先级，数值越小优先级越高
#define TIMER_TIMERS_NUM 2
#define TIMER_INDEX 1
#define TIMER_PRIO 1
#define TIMER_DELAY_INT 5
#define TIMER1_DELAY_1S 1000000 // 延时1s
#define TIMER2_DELAY_2S 2000000 // 延时2s

uint32_t time=0;

timer_handle_t timer_index[TIMER_TIMERS_NUM] = {0};
typedef struct timer_info {
    uint32_t start_time;
    uint32_t end_time;
    uint32_t delay_time;
} timer_info_t;

static timer_info_t g_timers_info[TIMER_TIMERS_NUM] = {{0, 0, TIMER1_DELAY_1S}, {0, 0, TIMER1_DELAY_1S-5000}};

/**
 * @brief Callback for Timer1 triggering
 *
 */
void Timer1Callback(uintptr_t data)
{
    uint32_t timer = (uint32_t)data;
    g_timers_info[timer].end_time = uapi_tcxo_get_ms();
    osal_printk("This is Timer1Callback real time = %dms\r\n", // 单定时器
                (g_timers_info[0].end_time - g_timers_info[0].start_time));
}

/**
 * @brief Callback for Timer2 triggering
 *
 */
    void Timer2Callback(uintptr_t data)
    {
        uint32_t timer = (uint32_t)data;
        g_timers_info[timer].end_time = uapi_tcxo_get_ms();
        time++;
        time=time%15;
        uapi_tcxo_delay_us(5000); // 延时5ms
        osal_printk("This is Timer2Callback real time = %dms\r\n",
                    (g_timers_info[1].end_time - g_timers_info[1].start_time));
        g_timers_info[1].start_time = g_timers_info[1].end_time;
        uapi_timer_start(timer_index[1], g_timers_info[1].delay_time, Timer2Callback, 1); // 周期定时器
    }
/*
作用：LED控制主循环，周期性切换LED状态并通知客户端。
*/
static int example_led_control_task(const char *arg)
{
    unused(arg);
    // errcode_t ret = 0;
    //example_control_led_type_t last_led_operation = EXAMPLE_CONTORL_LED_LEDBOARD_GLED_OFF;

    PRINT("[SLE Server] start led control task\r\n");

    uapi_timer_init();
    uapi_timer_adapter(TIMER_INDEX, TIMER_1_IRQN, TIMER_PRIO);
    // 创建单次软件定时，1s
    uapi_timer_create(TIMER_INDEX, &timer_index[0]);
    g_timers_info[0].start_time = uapi_tcxo_get_ms();
    uapi_timer_start(timer_index[0], g_timers_info[0].delay_time, Timer1Callback, 0); // 0代表定时器参数，用于传递给定时器回调函数
    // 创建周期性软件定时，2s
    uapi_timer_create(TIMER_INDEX, &timer_index[1]);
    g_timers_info[1].start_time = uapi_tcxo_get_ms();
    uapi_timer_start(timer_index[1], g_timers_info[1].delay_time, Timer2Callback, 1);
  while (1)
  {
    
    (void)osal_msleep(1000); 
    if (time<=3)
    {
        /* code */
        uint8_t write_req_data[] = {'A'};
        example_sle_server_send_notify_by_handle(write_req_data, sizeof(write_req_data));
        osal_printk("Road One Pass\r\n");
    }
    if (time>3 && time<=6)
    {
        /* code */
        uint8_t write_req_data[] = {'B'};
        example_sle_server_send_notify_by_handle(write_req_data, sizeof(write_req_data));
        osal_printk("Road Two Pass\r\n");
    }
    if (time>6 && time<=9)
    {
        /* code */
        uint8_t write_req_data[] = {'C'};
        example_sle_server_send_notify_by_handle(write_req_data, sizeof(write_req_data));
        osal_printk("Road Three Pass\r\n");
    }
    if (time>9 && time<=12)
    {
        /* code */
        uint8_t write_req_data[] = {'D'};
        example_sle_server_send_notify_by_handle(write_req_data, sizeof(write_req_data));
        osal_printk("Road Four Pass\r\n");
    }
    if (time>12)
    {
        /* code */
        uint8_t write_req_data[] = {'E'};
        example_sle_server_send_notify_by_handle(write_req_data, sizeof(write_req_data));
        osal_printk("Road Five Pass\r\n");
    }
  }
  


    return 0;
}

/*作用：创建LED控制任务线程。*/
static void example_led_control_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)example_led_control_task, 0, "LedControlTask",
                                      LED_CONTROL_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, LED_CONTROL_TASK_PRIO);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();
}

/*
作用：解析客户端写入的LED控制命令并打印状态。
识别命令：
"LED_ON" → 打印"client main board led is on"
"LED_OFF" → 打印"client main board led is off"
*/
static void example_print_led_state(ssaps_req_write_cb_t *write_cb_para)
{
    if (write_cb_para->length == strlen("LED_ON") && write_cb_para->value[0] == 'L' && write_cb_para->value[1] == 'E' &&
        write_cb_para->value[2] == 'D' && write_cb_para->value[3] == '_' && write_cb_para->value[4] == 'O' &&
        write_cb_para->value[5] == 'N') {
        PRINT("[SLE Server] client main board led is on.\r\n");
    }

    if (write_cb_para->length == strlen("LED_OFF") && write_cb_para->value[0] == 'L' &&
        write_cb_para->value[1] == 'E' && write_cb_para->value[2] == 'D' && write_cb_para->value[3] == '_' &&
        write_cb_para->value[4] == 'O' && write_cb_para->value[5] == 'F' && write_cb_para->value[6] == 'F') {
        PRINT("[SLE Server] client main board led is off.\r\n");
    }
}

static uint8_t sle_uuid_base[] = {0x37, 0xBE, 0xA8, 0x80, 0xFC, 0x70, 0x11, 0xEA,
                                  0xB7, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

/*作用：设置基础UUID值。*/
static void example_sle_uuid_set_base(sle_uuid_t *out)
{
    (void)memcpy_s(out->uuid, SLE_UUID_LEN, sle_uuid_base, SLE_UUID_LEN);
    out->len = UUID_LEN_2;
}

/*作用：生成16位短UUID。*/
static void example_sle_uuid_setu2(uint16_t u2, sle_uuid_t *out)
{
    example_sle_uuid_set_base(out);
    out->len = UUID_LEN_2;
    encode2byte_little(&out->uuid[14], u2);
}

/*下面几个都是回调函数组，
共同作用：处理SSAP协议层事件
*/
static void example_ssaps_read_request_cbk(uint8_t server_id,
                                           uint16_t conn_id,
                                           ssaps_req_read_cb_t *read_cb_para,
                                           errcode_t status)
{
    PRINT("[SLE Server] ssaps read request cbk server_id:0x%x, conn_id:0x%x, handle:0x%x, type:0x%x, status:0x%x\r\n",
          server_id, conn_id, read_cb_para->handle, read_cb_para->type, status);
}

static void example_ssaps_write_request_cbk(uint8_t server_id,
                                            uint16_t conn_id,
                                            ssaps_req_write_cb_t *write_cb_para,
                                            errcode_t status)
{
    PRINT("[SLE Server] ssaps write request cbk server_id:0x%x, conn_id:0x%x, handle:0x%x, status:0x%x\r\n", server_id,
          conn_id, write_cb_para->handle, status);

    for (uint16_t idx = 0; idx < write_cb_para->length; idx++) {
        PRINT("[SLE Server] write request cbk[0x%x] 0x%02x\r\n", idx, write_cb_para->value[idx]);
    }

    if (status == ERRCODE_SUCC) {
        example_print_led_state(write_cb_para);
    }
}

static void example_ssaps_mtu_changed_cbk(uint8_t server_id,
                                          uint16_t conn_id,
                                          ssap_exchange_info_t *mtu_size,
                                          errcode_t status)
{
    PRINT("[SLE Server] ssaps mtu changed cbk server_id:0x%x, conn_id:0x%x, mtu_size:0x%x, status:0x%x\r\n", server_id,
          conn_id, mtu_size->mtu_size, status);
}

static void example_ssaps_start_service_cbk(uint8_t server_id, uint16_t handle, errcode_t status)
{
    PRINT("[SLE Server] start service cbk server_id:0x%x, handle:0x%x, status:0x%x\r\n", server_id, handle, status);
}

/*
作用：注册SSAP协议回调函数到协议栈。
注册回调：读/写请求、MTU变更、服务启动
*/
static errcode_t example_sle_ssaps_register_cbks(void)
{
    ssaps_callbacks_t ssaps_cbk = {0};
    ssaps_cbk.start_service_cb = example_ssaps_start_service_cbk;
    ssaps_cbk.mtu_changed_cb = example_ssaps_mtu_changed_cbk;
    ssaps_cbk.read_request_cb = example_ssaps_read_request_cbk;
    ssaps_cbk.write_request_cb = example_ssaps_write_request_cbk;
    return ssaps_register_callbacks(&ssaps_cbk);
}

/*
作用：添加SLE服务。
流程：
生成服务UUID（SLE_UUID_SERVER_SERVICE）
同步调用 ssaps_add_service_sync() 添加服务
保存服务句柄到 g_service_handle
*/
static errcode_t example_sle_server_service_add(void)
{
    errcode_t ret = ERRCODE_FAIL;
    sle_uuid_t service_uuid = {0};
    example_sle_uuid_setu2(SLE_UUID_SERVER_SERVICE, &service_uuid);
    ret = ssaps_add_service_sync(g_server_id, &service_uuid, true, &g_service_handle);
    if (ret != ERRCODE_SUCC) {
        PRINT("[SLE Server] sle uuid add service fail, ret:0x%x\r\n", ret);
        return ERRCODE_FAIL;
    }

    PRINT("[SLE Server] sle uuid add service service_handle: %u\r\n", g_service_handle);

    return ERRCODE_SUCC;
}

/*作用：为服务添加属性和描述符。*/
static errcode_t example_sle_server_property_add(void)
{
    errcode_t ret = ERRCODE_FAIL;
    ssaps_property_info_t property = {0};
    ssaps_desc_info_t descriptor = {0};
    uint8_t ntf_value[] = {0x01, 0x0};

    property.permissions = SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE;
    example_sle_uuid_setu2(SLE_UUID_SERVER_PROPERTY, &property.uuid);
    property.value = osal_vmalloc(sizeof(g_sle_property_value));
    if (property.value == NULL) {
        PRINT("[SLE Server] sle property mem fail\r\n");
        return ERRCODE_MALLOC;
    }

    if (memcpy_s(property.value, sizeof(g_sle_property_value), g_sle_property_value, sizeof(g_sle_property_value)) !=
        EOK) {
        osal_vfree(property.value);
        PRINT("[SLE Server] sle property mem cpy fail\r\n");
        return ERRCODE_MEMCPY;
    }
    ret = ssaps_add_property_sync(g_server_id, g_service_handle, &property, &g_property_handle);
    if (ret != ERRCODE_SUCC) {
        PRINT("[SLE Server] sle uuid add property fail, ret:0x%x\r\n", ret);
        osal_vfree(property.value);
        return ERRCODE_FAIL;
    }

    PRINT("[SLE Server] sle uuid add property property_handle: %u\r\n", g_property_handle);

    descriptor.permissions = SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE;
    descriptor.operate_indication = SSAP_OPERATE_INDICATION_BIT_READ | SSAP_OPERATE_INDICATION_BIT_WRITE;
    descriptor.type = SSAP_DESCRIPTOR_USER_DESCRIPTION;
    descriptor.value = ntf_value;
    descriptor.value_len = sizeof(ntf_value);
    
    if (descriptor.value == NULL) {
        PRINT("[SLE Server] sle descriptor mem fail\r\n");
        osal_vfree(property.value);
        return ERRCODE_MALLOC;
    }
    if (memcpy_s(descriptor.value, sizeof(ntf_value), ntf_value, sizeof(ntf_value)) != EOK) {
        PRINT("[SLE Server] sle descriptor mem cpy fail\r\n");
        osal_vfree(property.value);
        osal_vfree(descriptor.value);
        return ERRCODE_MEMCPY;
    }
    ret = ssaps_add_descriptor_sync(g_server_id, g_service_handle, g_property_handle, &descriptor);
    if (ret != ERRCODE_SUCC) {
        PRINT("[SLE Server] sle uuid add descriptor fail, ret:0x%x\r\n", ret);
        osal_vfree(property.value);
        osal_vfree(descriptor.value);
        return ERRCODE_FAIL;
    }
    osal_vfree(property.value);
    osal_vfree(descriptor.value);
    return ERRCODE_SUCC;
}

/*作用：服务注册主流程。*/
static errcode_t example_sle_server_add(void)
{
    errcode_t ret = ERRCODE_FAIL;
    sle_uuid_t app_uuid = {0};

    PRINT("[SLE Server] sle uuid add service in\r\n");
    app_uuid.len = sizeof(g_sle_uuid_app_uuid);
    if (memcpy_s(app_uuid.uuid, app_uuid.len, g_sle_uuid_app_uuid, sizeof(g_sle_uuid_app_uuid)) != EOK) {
        return ERRCODE_MEMCPY;
    }
    ssaps_register_server(&app_uuid, &g_server_id);

    if (example_sle_server_service_add() != ERRCODE_SUCC) {
        ssaps_unregister_server(g_server_id);
        return ERRCODE_FAIL;
    }

    if (example_sle_server_property_add() != ERRCODE_SUCC) {
        ssaps_unregister_server(g_server_id);
        return ERRCODE_FAIL;
    }
    PRINT("[SLE Server] sle uuid add service, server_id:0x%x, service_handle:0x%x, property_handle:0x%x\r\n",
          g_server_id, g_service_handle, g_property_handle);
    ret = ssaps_start_service(g_server_id, g_service_handle);
    if (ret != ERRCODE_SUCC) {
        PRINT("[SLE Server] sle uuid add service fail, ret:0x%x\r\n", ret);
        return ERRCODE_FAIL;
    }
    PRINT("[SLE Server] sle uuid add service out\r\n");
    return ERRCODE_SUCC;
}

/* server通过handle向client发送数据：notify */
static errcode_t example_sle_server_send_notify_by_handle(const uint8_t *data, uint8_t len)
{
    ssaps_ntf_ind_t param = {0};

    param.handle = g_property_handle;
    param.type = 0;

    param.value = osal_vmalloc(len);
    param.value_len = len;
    if (param.value == NULL) {
        PRINT("[SLE Server] send notify mem fail\r\n");
        return ERRCODE_MALLOC;
    }

    if (memcpy_s(param.value, param.value_len, data, len) != EOK) {
        PRINT("[SLE Server] send notify memcpy fail\r\n");
        osal_vfree(param.value);
        return ERRCODE_MEMCPY;
    }

    if (ssaps_notify_indicate(g_server_id, g_conn_id, &param) != ERRCODE_SUCC) {
        PRINT("[SLE Server] ssaps notify indicate fail\r\n");
        osal_vfree(param.value);
        return ERRCODE_FAIL;
    }
    osal_vfree(param.value);
    return ERRCODE_SUCC;
}

/*下面两个是连接回调管理
作用：
状态变更回调：打印连接信息，更新全局连接ID g_conn_id
配对完成回调：配对成功后启动LED控制任务
*/
static void example_sle_connect_state_changed_cbk(uint16_t conn_id,
                                                  const sle_addr_t *addr,
                                                  sle_acb_state_t conn_state,
                                                  sle_pair_state_t pair_state,
                                                  sle_disc_reason_t disc_reason)
{
    PRINT(
        "[SLE Server] connect state changed conn_id:0x%02x, conn_state:0x%x, pair_state:0x%x, \
        disc_reason:0x%x\r\n",
        conn_id, conn_state, pair_state, disc_reason);
    PRINT("[SLE Server] connect state changed addr:%02x:**:**:**:%02x:%02x\r\n", addr->addr[0], addr->addr[4],
          addr->addr[5]);
    g_conn_id = conn_id;
}

static void example_sle_pair_complete_cbk(uint16_t conn_id, const sle_addr_t *addr, errcode_t status)
{
    PRINT("[SLE Server] pair complete conn_id:0x%02x, status:0x%x\r\n", conn_id, status);
    PRINT("[SLE Server] pair complete addr:%02x:**:**:**:%02x:%02x\r\n", addr->addr[0], addr->addr[4], addr->addr[5]);

    if (status == ERRCODE_SUCC) {
        example_led_control_entry();
    }
}

/*作用：注册连接管理回调到协议栈*/
static errcode_t example_sle_conn_register_cbks(void)
{
    sle_connection_callbacks_t conn_cbks = {0};
    conn_cbks.connect_state_changed_cb = example_sle_connect_state_changed_cbk;
    conn_cbks.pair_complete_cb = example_sle_pair_complete_cbk;
    return sle_connection_register_callbacks(&conn_cbks);
}

/*作用：SLE服务器主任务，初始化整个服务*/
static int example_sle_led_server_task(const char *arg)
{
    unused(arg);

    (void)osal_msleep(5000); /* 延时5s，等待SLE初始化完毕 */


    PRINT("[SLE Server] try enable.\r\n");
    /* 使能SLE */
    if (enable_sle() != ERRCODE_SUCC) {
        PRINT("[SLE Server] sle enbale fail !\r\n");
        return -1;
    }

    /* 注册连接管理回调函数 */
    if (example_sle_conn_register_cbks() != ERRCODE_SUCC) {
        PRINT("[SLE Server] sle conn register cbks fail !\r\n");
        return -1;
    }

    /* 注册 SSAP server 回调函数 */
    if (example_sle_ssaps_register_cbks() != ERRCODE_SUCC) {
        PRINT("[SLE Server] sle ssaps register cbks fail !\r\n");
        return -1;
    }

    /* 注册Server, 添加Service和property, 启动Service */
    if (example_sle_server_add() != ERRCODE_SUCC) {
        PRINT("[SLE Server] sle server add fail !\r\n");
        return -1;
    }

    /* 设置设备公开，并公开设备 */
    if (example_sle_server_adv_init() != ERRCODE_SUCC) {
        PRINT("[SLE Server] sle server adv fail !\r\n");
        return -1;
    }

    PRINT("[SLE Server] init ok\r\n");

    return 0;
}

#define SLE_LED_SER_TASK_PRIO 24
#define SLE_LED_SER_STACK_SIZE 0x2000

extern int MQTTClient_init(void);

void delivered(void *context, MQTTClient_deliveryToken dt)
{
    unused(context);
    printf("Message with token value %d delivery confirmed\r\n", dt);
    deliveredtoken = dt;
}

int msgArrved(void *context, char *topic_name, int topic_len, MQTTClient_message *message)
{
    unused(context);
    unused(topic_len);
    MQTT_msg *receive_msg = osal_kmalloc(sizeof(MQTT_msg), 0);
    printf("mqtt_message_arrive() success, the topic is %s, the payload is %s \n", topic_name, message->payload);
    receive_msg->msg_type = EN_MSG_PARS;
    receive_msg->receive_payload = message->payload;
    uint32_t ret = osal_msg_queue_write_copy(g_msg_queue, receive_msg, sizeof(MQTT_msg), OSAL_WAIT_FOREVER);
    if (ret != 0) {
        printf("ret = %#x\r\n", ret);
        osal_kfree(receive_msg);
        return -1;
    }
    return 1;
}

void connlost(void *context, char *cause)
{
    unused(context);
    printf("mqtt_connection_lost() error, cause: %s\n", cause);
}

int mqtt_subscribe(const char *topic)
{
    printf("subscribe start\r\n");
    MQTTClient_subscribe(client, topic, QOS);
    return 0;
}

int mqtt_publish(const char *topic, MQTT_msg *report_msg)
{
    MQTTClient_message pubmsg = MQTTClient_message_initializer;
    MQTTClient_deliveryToken token;
    int rc = 0;
    char *msg = make_json("environment",report_msg->temp, report_msg->humi,report_msg->sound);

    pubmsg.payload = msg;
    pubmsg.payloadlen = (int)strlen(msg);
    pubmsg.qos = QOS;
    pubmsg.retained = 0;
    
    rc = MQTTClient_publishMessage(client, topic, &pubmsg, &token);
    if (rc != MQTTCLIENT_SUCCESS) {
        printf("mqtt_publish failed\r\n");
    }
    printf("mqtt_publish(), the payload is %s, the topic is %s\r\n", msg, topic);
    osal_kfree(msg);
    msg = NULL;
    return rc;
}

int mqtt_connect(void)
{
    MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer;
    int rc;
    printf("start mqtt sync subscribe...\r\n");
    MQTTClient_init();
    MQTTClient_create(&client, ADDRESS, CLIENTID, MQTTCLIENT_PERSISTENCE_NONE, NULL);
    conn_opts.keepAliveInterval = 120;
    conn_opts.cleansession = 1;
    if (g_username != NULL) {
        conn_opts.username = g_username;
        conn_opts.password = g_password;
    }
    MQTTClient_setCallbacks(client, NULL, connlost, msgArrved, delivered);
    if ((rc = MQTTClient_connect(client, &conn_opts)) != MQTTCLIENT_SUCCESS) {
        printf("Failed to connect, return code %d\n", rc);
        return -1;
    }
    printf("connect success\r\n");
    return rc;
}

void environment_task_entry(void)
{
    MQTT_msg *mqtt_msg = osal_kmalloc(sizeof(MQTT_msg), 0);
    environment_msg aht_msg = {0}; // 初始化为0
    
    if (mqtt_msg == NULL) {
        printf("Memory allocation failed\r\n");
        return;
    }
    
    aht20_init();
    pwm_init();
    
    // 初始化ADC
    uapi_adc_init(ADC_CLOCK_NONE);
    uint16_t sound_samples[SAMPLE_WINDOW_SIZE] = {0};
    uint16_t sample_index = 0;
    uint32_t last_sample_time = osal_get_jiffies();
    
    // 背景噪声校准
    float background_rms = 0;
    const uint32_t CALIBRATION_DURATION = 5000; // 5秒校准
    uint32_t calibration_start = osal_get_jiffies();
    float background_sum = 0;
    float background_sum_squares = 0;
    int calibration_samples = 0;
    
    while (1) {
        uint32_t current_time = osal_get_jiffies();
        
        // 声音采样
        if (current_time - last_sample_time >= SAMPLING_INTERVAL_MS) {
            last_sample_time = current_time;
            
            uint16_t raw_value;
            adc_port_read(SOUND_ADC_CHANNEL, &raw_value);
            sound_samples[sample_index] = raw_value;
            sample_index = (sample_index + 1) % SAMPLE_WINDOW_SIZE;
            
            // 背景噪声校准
            if (current_time - calibration_start < CALIBRATION_DURATION) {
                background_sum += raw_value;
                background_sum_squares += (float)raw_value * (float)raw_value;
                calibration_samples++;
            }
        }
        
        // 完成背景校准
        if ((background_rms == 0) && (current_time - calibration_start >= CALIBRATION_DURATION) && 
            calibration_samples > 0) {
            float background_mean = background_sum / calibration_samples;
            background_rms = sqrtf(background_sum_squares / calibration_samples - 
                                  background_mean * background_mean);
            printf("Background noise calibrated: RMS=%.2f\n", background_rms);
        }
        
        // 每秒处理一次
        static uint32_t last_report_time = 0;
        if (current_time - last_report_time >= 1000) {
            last_report_time = current_time;
            
            // 计算当前窗口RMS
            float window_sum = 0;
            float window_sum_squares = 0;
            
            for (int i = 0; i < SAMPLE_WINDOW_SIZE; i++) {
                window_sum += sound_samples[i];
            }
            float window_mean = window_sum / SAMPLE_WINDOW_SIZE;
            
            for (int i = 0; i < SAMPLE_WINDOW_SIZE; i++) {
                float ac_value = sound_samples[i] - window_mean;
                window_sum_squares += ac_value * ac_value;
            }
            float current_rms = sqrtf(window_sum_squares / SAMPLE_WINDOW_SIZE);
            
            // 计算分贝值
            float db_level = BACKGROUND_NOISE_DB;
            if (background_rms > 0 && current_rms > 0) {
                db_level = 20 * log10f(current_rms / background_rms) + BACKGROUND_NOISE_DB;
            }
            
            // 限制范围
            if (db_level < 0) db_level = 0;
            if (db_level > MAX_DB_VALUE) db_level = MAX_DB_VALUE;
            
            // 更新声音值
            aht_msg.sound = db_level;
            
            // 准备MQTT消息
            mqtt_msg->msg_type = EN_MSG_REPORT;
            sprintf(mqtt_msg->temp, "%.2f", aht_msg.temperature);
            sprintf(mqtt_msg->humi, "%.2f", aht_msg.humidity);
            sprintf(mqtt_msg->sound, "%.1f", db_level);
            
            printf("Temp: %sC, Humi: %s%%, Sound: %sdB\n", 
                  mqtt_msg->temp, mqtt_msg->humi, mqtt_msg->sound);
            
            // 发送到消息队列
            uint32_t ret = osal_msg_queue_write_copy(g_msg_queue, mqtt_msg, sizeof(MQTT_msg), OSAL_WAIT_FOREVER);
            if (ret != 0) {
                printf("Queue write error: %#x\r\n", ret);
            }
            
            // 更新OLED显示
            aht20_test_task(&aht_msg);
        }
        
        osal_msleep(1000); // 1000ms读取数据
    }
    
    osal_kfree(mqtt_msg);
}

int mqtt_task(void)
{
    MQTT_msg *report_msg = osal_kmalloc(sizeof(MQTT_msg), 0);
    int ret = 0;
    uint32_t resize = sizeof(MQTT_msg);
    char *beep_status = NULL;
    
    wifi_connect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD);
    ret = mqtt_connect();
    if (ret != 0) {
        printf("connect failed, result %d\n", ret);
    }
    osal_msleep(1000);
    
    char *cmd_topic = combine_strings(3, "$oc/devices/", g_username, "/sys/commands/#");
    ret = mqtt_subscribe(cmd_topic);
    if (ret < 0) {
        printf("subscribe topic error, result %d\n", ret);
    }
    
    char *report_topic = combine_strings(3, "$oc/devices/", g_username, "/sys/properties/report");
    
    while (1) {
        ret = osal_msg_queue_read_copy(g_msg_queue, report_msg, &resize, OSAL_WAIT_FOREVER);
        if (ret != 0) {
            printf("queue_read ret = %#x\r\n", ret);
            break;
        }
        
        if (report_msg != NULL) {
            printf("Received msg type: %d\n", report_msg->msg_type);
            
            switch (report_msg->msg_type) {
                case EN_MSG_PARS:
                    beep_status = parse_json(report_msg->receive_payload);
                    pwm_task(beep_status);
                    break;
                    
                case EN_MSG_REPORT:
                    mqtt_publish(report_topic, report_msg);
                    break;
                    
                default:
                    printf("Unknown message type\n");
                    break;
            }
            
            
        }
        osal_msleep(100);
    }
    
    osal_kfree(report_msg);
    return ret;
}

static void mqtt_sample_entry(void)
{
    uint32_t ret;
    uapi_watchdog_disable();

    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)example_sle_led_server_task, 0, "SLELedServerTask",
                                      SLE_LED_SER_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, SLE_LED_SER_TASK_PRIO);
        osal_kfree(task_handle);
    }
    
    // 创建消息队列
    ret = osal_msg_queue_create("mqtt_queue", MSG_QUEUE_SIZE, &g_msg_queue, 0, MSG_MAX_LEN);
    if (ret != OSAL_SUCCESS) {
        printf("create queue failure!, error:%x\n", ret);
    }
    printf("Message queue created! ID: %lu\n", g_msg_queue);
    
    osal_kthread_lock();
    
    // 创建MQTT任务
    osal_task *mqtt_task_handle = osal_kthread_create(
        (osal_kthread_handler)mqtt_task, 
        0, 
        "MqttTask", 
        MQTT_STA_TASK_STACK_SIZE
    );
    if (mqtt_task_handle != NULL) {
        osal_kthread_set_priority(mqtt_task_handle, MQTT_STA_TASK_PRIO);
        osal_kfree(mqtt_task_handle);
    }
    
    // 创建环境检测任务
    osal_task *env_task_handle = osal_kthread_create(
        (osal_kthread_handler)environment_task_entry, 
        0, 
        "EnvTask", 
        MQTT_STA_TASK_STACK_SIZE
    );
    if (env_task_handle != NULL) {
        osal_kthread_set_priority(env_task_handle, SOUND_TASK_PRIO);
        osal_kfree(env_task_handle);
    }
    
    

    osal_kthread_unlock();
}

/* Run the MQTT sample */
app_run(mqtt_sample_entry);