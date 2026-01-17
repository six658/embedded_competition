#include "pinctrl.h"
#include "common_def.h"
#include "uart.h"
#include "soc_osal.h"
#include "gpio.h"
#include "systick.h"
#include "i2c.h"
#include "osal_debug.h"
#include "watchdog.h"
#include "app_init.h"

// === 蓝牙模块宏定义 ===
#define BT_UART_STACK_SIZE          0x1000
#define BT_UART_PRIO                OSAL_TASK_PRIORITY_MIDDLE
#define BT_UART_DELAY_MS            100
#define BT_UART_SEND_INTERVAL_MS    1000  // 每秒发送一次
#define BT_UART_BUFFER_SIZE         128
#define BT_UART_TXD_PIN             GPIO_15
#define BT_UART_RXD_PIN             GPIO_16
#define BT_UART_PIN_MODE            PIN_MODE_1
#define BT_UART_BAUD_RATE           9600
#define BT_UART_BUS_ID              UART_BUS_1

// === RFID 模块宏定义 ===
#define RFID_UART_STACK_SIZE        0x1000
#define RFID_UART_PRIO              OSAL_TASK_PRIORITY_MIDDLE
#define RFID_UART_TASK_DELAY        500
#define RFID_UART_TXD_PIN           GPIO_08
#define RFID_UART_RXD_PIN           GPIO_07
#define RFID_UART_PIN_MODE          PIN_MODE_2
#define RFID_UART_BAUD_RATE         9600
#define RFID_UART_BUS_ID            UART_BUS_2
#define RFID_UART_BUFFER_SIZE       128

// === 超声波模块宏定义 ===
#define TRIG_PIN                    GPIO_00
#define ECHO_PIN                    GPIO_01
#define DELAY_US20                  20
#define MAX_DISTANCE                400  // 最大测距范围（单位：cm）
#define GPIO_HIGH 1
#define GPIO_LOW  0
#define GPIO_OUTPUT_MODE 1
#define GPIO_INPUT_MODE 0
#define DELAY_200MS 200
#define DELAY_100MS 100


// === 全局变量 ===
static uint8_t rfid_rx_buf[12];       // RFID 接收缓冲区（12 字节）
static uint8_t rfid_rx_index = 0;     // 接收索引

//=== 超声波全局变量 ===
uint64_t distance = 0;          //距离
uint64_t start_time = 0;         //上升沿时间
uint64_t time = 0;              //计算出来的时间
static uint8_t capture_state = 0;      //捕获的状态

// === UART 缓冲区 ===
static uint8_t bt_buffer[BT_UART_BUFFER_SIZE];
static uint8_t rfid_buffer[RFID_UART_BUFFER_SIZE];

// === UART 配置结构体 ===
static uart_buffer_config_t bt_uart_config = {
    .rx_buffer = bt_buffer,
    .rx_buffer_size = BT_UART_BUFFER_SIZE
};

static uart_buffer_config_t rfid_uart_config = {
    .rx_buffer = rfid_buffer,
    .rx_buffer_size = RFID_UART_BUFFER_SIZE
};

// === UART 发送完成回调 ===
static void app_uart_write_int_handler(const void *buffer, uint32_t length, const void *params)
{
    unused(buffer);
    unused(params);
    osal_printk("[UART] 发送完成: %d 字节\r\n", length);
}

// === 蓝牙 UART 接收回调 ===
static void bt_uart_read_int_handler(const void *buffer, uint16_t length, bool error)
{
    unused(error);
    if (buffer == NULL || length == 0) return;

    const uint8_t *data = (const uint8_t *)buffer;
    osal_printk("[蓝牙] 接收到数据: %s", data);  // 假设数据是字符串
}
// === RFID 校验和校验与卡号提取 ===
uint8_t RxCheckSum(uint8_t *ptr, uint8_t len)
{
    uint8_t checksum = 0;
    for (uint8_t i = 0; i < len - 1; i++) {
        checksum ^= ptr[i];
    }
    checksum = ~checksum;
    return (ptr[len - 1] == checksum) ? 1 : 0;
}

void ReadTagId(uint8_t *buffer)
{

    osal_printk("[DEBUG] RFID Raw Data: ");
    for (int i = 0; i < 12; i++) {
    osal_printk("%02X ", buffer[i]);
    }
    osal_printk("\r\n");


    if (buffer[0] != 0x04 || !RxCheckSum(buffer, 12)) {
        osal_printk("[ERROR] RFID 数据包校验失败\r\n");
        return;
    }

    if (buffer[0] == 0x04 && buffer[1] == 0x0C && buffer[2] == 0x02 &&
        buffer[3] == 0x20 && buffer[4] == 0x00 && buffer[5] == 0x04 && buffer[6] == 0x00) {

        uint8_t card_id[4];
        for (int j = 0; j < 4; j++) {
            card_id[j] = buffer[7 + j];
        }

        osal_printk("[RFID] 卡号: %02X %02X %02X %02X\r\n",
                    card_id[0], card_id[1], card_id[2], card_id[3]);

        //uint8_t send_msg[5];
        //sprintf(send_msg, "%02X %02X %02X %02X\r\n",
        //        card_id[0], card_id[1], card_id[2], card_id[3]);
        uapi_uart_write_int(BT_UART_BUS_ID, card_id, 4, 0, app_uart_write_int_handler);
    } else {
        osal_printk("[ERROR] RFID 数据包格式错误\r\n");
    }
}

// === RFID 接收回调 ===
static void rfid_uart_read_int_handler(const void *buffer, uint16_t length, bool error)
{
    unused(error);
    if (buffer == NULL || length == 0) return;

    uint8_t *data = (uint8_t *)buffer;
    for (int i = 0; i < length; i++) {
        rfid_rx_buf[rfid_rx_index++] = data[i];
        if (rfid_rx_index == 12) {  // 接收完整数据包
            ReadTagId(rfid_rx_buf);  // 处理数据
            rfid_rx_index = 0;       // 重置缓冲区
        }
    }
}





// === 蓝牙 UART 初始化 ===
static errcode_t bt_uart_init(void)
{
    uapi_pin_set_mode(BT_UART_RXD_PIN, BT_UART_PIN_MODE);
    uapi_pin_set_mode(BT_UART_TXD_PIN, BT_UART_PIN_MODE);

    uart_pin_config_t pin_config = {
        .tx_pin = BT_UART_TXD_PIN,
        .rx_pin = BT_UART_RXD_PIN,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE
    };

    uart_attr_t attr = {
        .baud_rate = BT_UART_BAUD_RATE,
        .data_bits = UART_DATA_BIT_8,
        .stop_bits = UART_STOP_BIT_1,
        .parity = UART_PARITY_NONE,
        .flow_ctrl = UART_FLOW_CTRL_NONE,
    };

    uapi_uart_deinit(BT_UART_BUS_ID);
    return uapi_uart_init(BT_UART_BUS_ID, &pin_config, &attr, NULL, &bt_uart_config);
}

// === 蓝牙 UART 接收回调注册 ===

static void bt_uart_register_rx_callback(void)
{
    osal_printk("[UART] 注册蓝牙接收回调\r\n");
    if (uapi_uart_register_rx_callback(
            BT_UART_BUS_ID,                          // 使用蓝牙 UART 总线 ID
            UART_RX_CONDITION_FULL_OR_SUFFICIENT_DATA_OR_IDLE,  // 接收条件（需与 SDK 匹配）
            1,                                      // 最小数据量（例如 1 字节触发）
            bt_uart_read_int_handler) == ERRCODE_SUCC) {
        osal_printk("[UART] 蓝牙接收回调注册成功\r\n");
    } else {
        osal_printk("[UART] 蓝牙接收回调注册失败\r\n");
    }
}

// === RFID UART 初始化 ===
static errcode_t rfid_uart_init(void)
{
    uapi_pin_set_mode(RFID_UART_RXD_PIN, RFID_UART_PIN_MODE);
    uapi_pin_set_mode(RFID_UART_TXD_PIN, RFID_UART_PIN_MODE);

    uart_pin_config_t pin_config = {
        .tx_pin = RFID_UART_TXD_PIN,
        .rx_pin = RFID_UART_RXD_PIN,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE
    };

    uart_attr_t attr = {
        .baud_rate = RFID_UART_BAUD_RATE,
        .data_bits = UART_DATA_BIT_8,
        .stop_bits = UART_STOP_BIT_1,
        .parity = UART_PARITY_NONE,
        .flow_ctrl = UART_FLOW_CTRL_NONE,
    };

    uapi_uart_deinit(RFID_UART_BUS_ID);
    return uapi_uart_init(RFID_UART_BUS_ID, &pin_config, &attr, NULL, &rfid_uart_config);

   

    
}

// === RFID UART 接收回调注册 ===
static void rfid_uart_register_rx_callback(void)
{
    osal_printk("[UART] 注册 RFID 接收回调\r\n");
    if (uapi_uart_register_rx_callback(
            RFID_UART_BUS_ID,                       // 使用 RFID UART 总线 ID
            UART_RX_CONDITION_FULL_OR_SUFFICIENT_DATA_OR_IDLE,  // 接收条件（需与 SDK 匹配）
            1,                                      // 最小数据量（例如 1 字节触发）
            rfid_uart_read_int_handler) == ERRCODE_SUCC) {
        osal_printk("[UART] RFID 接收回调注册成功\r\n");
    } else {
        osal_printk("[UART] RFID 接收回调注册失败\r\n");
    }
}

//===超声波中断回调函数===
static void gpio_callback_func(pin_t pin, uintptr_t param)
{
    UNUSED(pin);
    UNUSED(param);
    if(capture_state == 0){
        start_time = uapi_systick_get_us();
        capture_state = 1;
    }
    else if (capture_state == 1)
    {
        time = uapi_systick_get_us() - start_time;
        distance = time * 34 / 2000;
        capture_state = 0;
    }   
}

// === 超声波测距函数 ===
void Hcsr04_Init(void)
{
    // 设置 TRIG 引脚为 GPIO 输出模式，并初始化为低电平
    uapi_pin_set_mode(TRIG_PIN, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(TRIG_PIN, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(TRIG_PIN, GPIO_LEVEL_LOW);

    // 设置 ECHO 引脚为 GPIO 输入模式
    uapi_pin_set_mode(ECHO_PIN, HAL_PIO_FUNC_GPIO);
    gpio_select_core(ECHO_PIN, CORES_APPS_CORE);
    uapi_gpio_set_dir(ECHO_PIN, GPIO_DIRECTION_INPUT);
    errcode_t ret = uapi_gpio_register_isr_func(ECHO_PIN, GPIO_INTERRUPT_DEDGE, gpio_callback_func);
    if (ret != 0) {
        uapi_gpio_unregister_isr_func(ECHO_PIN);
    }
}


void send_data_to_bluetooth(void)
{
    uapi_uart_write_int(BT_UART_BUS_ID, bt_buffer, strlen((char *)bt_buffer), 0, app_uart_write_int_handler);
}

void measure_distance(void)
{
    uint64_t Avgdistance = 0;
    uint64_t Sumdistance = 0;
    /*设置GPIO0输出低电平,给trig发送至少10us-20us的高电平脉冲，以触发传感器测距*/
    for(int i = 0;i < 3;i++){
        osal_mdelay(DELAY_200MS);
        uapi_gpio_set_val(TRIG_PIN, GPIO_LEVEL_HIGH);
        uapi_systick_delay_us(DELAY_US20);
        uapi_gpio_set_val(TRIG_PIN, GPIO_LEVEL_LOW);
        capture_state = 0;
        osal_mdelay(DELAY_200MS);
        Sumdistance += distance;
        capture_state = 0;
        start_time = 0;
        time = 0;
        distance = 0;
    }
    Avgdistance = Sumdistance / 3;
    osal_printk("平均距离%d\r\n", Avgdistance);
    for(int j=3;j>0;j--)//写入uart数组
    {
        bt_buffer[j-1] = Avgdistance%10 + '0';
        Avgdistance = Avgdistance / 10;
    }

}

// === 主任务线程 ===
static int MainTask(void *data)
{
    unused(data);

    osal_msleep(1000);
    osal_printk("[系统] 初始化开始\r\n");

    // === 初始化 UART ===
    errcode_t ret = bt_uart_init();
    if (ret != ERRCODE_SUCC) {
        osal_printk("[ERROR] 蓝牙 UART 初始化失败\r\n");
        return OSAL_FAILURE;
    }

    ret = rfid_uart_init();
    if (ret != ERRCODE_SUCC) {
        osal_printk("[ERROR] RFID UART 初始化失败\r\n");
        return OSAL_FAILURE;
    }
    Hcsr04_Init();
    bt_uart_register_rx_callback();
    rfid_uart_register_rx_callback();

    // === 初始发送欢迎信息 ===
    char welcome_msg[] = "盲道导航系统已启动！\r\n";
    uapi_uart_write_int(BT_UART_BUS_ID, (uint8_t *)welcome_msg, strlen(welcome_msg), 0, app_uart_write_int_handler);

    // === 主循环 ===
    while (1) {
        measure_distance();
        send_data_to_bluetooth();
        osal_msleep(BT_UART_SEND_INTERVAL_MS);  // 使用用户定义的蓝牙发送间隔
        uapi_watchdog_kick();
    }

    return OSAL_SUCCESS;
}

// === 启动主任务 ===
void SystemEntry(void)
{
    osal_kthread_lock();
    osal_task *task = osal_kthread_create(MainTask, NULL, "MainTask", BT_UART_STACK_SIZE);
    if (task != NULL) {
        osal_kthread_set_priority(task, BT_UART_PRIO);
    } else {
        osal_printk("创建主任务失败\r\n");
    }
    osal_kthread_unlock();
}

// === 入口函数 ===
app_run(SystemEntry);
