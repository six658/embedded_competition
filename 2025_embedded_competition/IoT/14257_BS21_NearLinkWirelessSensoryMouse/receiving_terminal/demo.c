#include "demo.h"
#include "usb_init_app.h"
#include "usb_porting.h"
#include "sle_client.h"
#include "math.h"

/* USB HID鼠标报告ID（多报告设备时用于区分） */
#define USB_MOUSE_REPORT_ID             0x2

/* 任务配置参数 */
#define  MAIN_TASK_STACK_SIZE    0x2000  // 任务栈大小（8KB）
#define MAIN_TASK_PRIO         osPriorityHigh  // 任务优先级（高）
#define MAIN_DURATION_MS        10      // 任务循环周期（10ms）


/* USB HID设备句柄（初始化后由usb_init_app赋值） */
static int usb_mouse_hid_index = -1;

/* USB鼠标轮询率（基于SOF帧计数控制上报频率） */
static uint32_t usb_mouse_polling_rate = 1;

/**
 * @brief USB HID报告数据回调函数
 * @param data      [OUT] 填充要上报的数据指针
 * @param length    [OUT] 填充数据长度
 * @param device_index [OUT] 设备索引号
 * @note 由USB协议栈周期性调用（依赖SOF帧）
 */
static void mouse_cb(uint8_t **data, uint16_t *length, uint8_t *device_index)
{
    static uint32_t usb_sof_cnt = 0;// SOF帧计数器
    static usb_hid_mouse_report_t mouse_message = {.kind = USB_MOUSE_REPORT_ID, .x = 0, .y = 0, .wheel = 0, .key.d8 = 0};
    usb_sof_cnt = (usb_sof_cnt + 1) % usb_mouse_polling_rate;
    /* 控制上报频率：每g_usb_mouse_polling_rate次调用上报一次 */
    if (usb_sof_cnt != 0) {
        return;
    }
    
    if(g_sle_rx_data_valid)//同步SLE接收到的鼠标数据
    {
        g_sle_rx_data_valid=0;//加锁
        memcpy_s((uint8_t *)&mouse_message,sizeof(mouse_message),g_sle_rx_raw_data,sizeof(mouse_message));
        // osal_printk("USB:%d, %d,%d\n",
        //     mouse_message.x, mouse_message.y, mouse_message.key.d8);
  
    }
    else
    {
        return;
    }
    /***数据滤波***/
    static usb_hid_mouse_key_t last_key_state = {.d8=0}; // 上次按键状态
    static usb_hid_mouse_key_t hold_key_state = {.d8=0}; // 保持按键状态
    static int key_filter_cnt=0;
    /* 按键滤波*/
    if(mouse_message.key.d8 != last_key_state.d8 &&key_filter_cnt==0) {// 检测到按键状态变化
        key_filter_cnt = 10;//设置按键锁死时间
        hold_key_state.d8 = mouse_message.key.d8; // 记录当前按键状态
    }else{
    }
    if(key_filter_cnt > 0) {
        key_filter_cnt--;
        mouse_message.key.d8 = hold_key_state.d8; // 锁死时间内保持最新状态
    } else {
    }
    last_key_state.d8 = mouse_message.key.d8; // 更新上次按键状态
    // /*指针位移滤波*/
    // static int8_t last_x = 0, last_y = 0; // 上次位移
    // mouse_message.x = 0.7f * mouse_message.x + 0.3f * last_x; // 平滑处理X轴位移
    // mouse_message.y = 0.7f * mouse_message.y + 0.3f * last_y; // 平滑处理Y轴位移

    // last_x = mouse_message.x; // 记录当前X轴位移
    // last_y = mouse_message.y; // 记录当前Y轴位移
    /* 返回数据给USB协议栈 */
    *data = (uint8_t *)&mouse_message;
    *length = sizeof(usb_hid_mouse_report_t);
    *device_index = usb_mouse_hid_index;
}

/**
 * @brief USB鼠标模拟任务主函数
 * @param arg 未使用的参数
 * @return NULL（永不返回）
 * @note 初始化USB HID设备并注册回调函数
 */
static void *usb_mouse_task(const char *arg) {
    unused(arg);  // 显式标记未使用参数

    /* 初始化USB HID设备 */
    usb_mouse_hid_index = usb_init_app(DEV_HID);
    if (usb_mouse_hid_index < 0) {
        osal_printk("[ERROR] USB mouse init failed\n");
        return NULL;
    }

    /* 注册数据上报回调 */
    usb_register_callback(mouse_cb);

    /* 任务持续运行（无退出逻辑） */
    while (1) {
        osDelay(osWaitForever);  // 实际应由回调驱动，此处仅保活
    }
    return NULL;
}

/**
 * @brief 主任务入口函数
 * @note 创建USB鼠标模拟任务，配置RTOS任务属性
 */
static void main_task_entry(void) {
    osThreadAttr_t attr = {
        .name = "usbMouseTask",       // 任务名称（调试用）
        .attr_bits = 0U,              // 无特殊属性
        .cb_mem = NULL,               // 不使用静态内存
        .cb_size = 0U,                // 无回调内存
        .stack_mem = NULL,            // 不使用静态栈
        .stack_size = MAIN_TASK_STACK_SIZE,  // 栈大小8KB
        .priority = MAIN_TASK_PRIO           // 高优先级
    };

    if (osThreadNew((osThreadFunc_t)usb_mouse_task, NULL, &attr) == NULL) {
        osal_printk("[ERROR] Failed to create USB mouse task!\n");
    }
}

/* 应用入口宏（启动主任务） */
app_run(main_task_entry);  // 等效于RTOS的线程启动


