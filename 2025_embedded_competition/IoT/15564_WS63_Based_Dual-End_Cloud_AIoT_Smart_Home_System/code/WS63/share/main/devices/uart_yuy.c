#include "uart_yuy.h"
#include "pinctrl.h"
#include "uart.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "string.h"
#include "soc_osal.h"

// 回答列表
static uint8_t answer_list[MAX_ANSWERS];
static uint8_t answer_index = 0;

// UART接收缓冲区
uint8_t uart_rx_buffer[UART_RX_BUFFER_SIZE];
static uint16_t rx_index = 0;
static bool frame_received = false;

// UART属性配置
static uart_attr_t uart_attr = {
    .baud_rate = UART_BAUDRATE,
    .data_bits = UART_DATA_BIT_8,
    .stop_bits = UART_STOP_BIT_1,
    .parity = UART_PARITY_NONE
};

// UART引脚配置
static uart_pin_config_t pin_config = {
    .tx_pin = S_MGPIO8,  // GPIO8 - UART2_TX
    .rx_pin = S_MGPIO7,  // GPIO7 - UART2_RX
    .cts_pin = PIN_NONE,
    .rts_pin = PIN_NONE
};

// UART缓冲区配置
static uart_buffer_config_t buffer_config = {
    .rx_buffer = uart_rx_buffer,
    .rx_buffer_size = UART_RX_BUFFER_SIZE
};

// 定义一个标志，用于指示是否需要处理接收到的数据
volatile bool process_data_flag = false;




/**
 * UART接收数据处理回调函数
 * @param buffer 接收缓冲区指针
 * @param length 接收数据长度
 * @param error 错误标志，true表示接收错误
 * @note 从UART接收数据并解析成帧，检测到完整帧后设置处理标志
 */
static void UART_RxHandler(const void *buffer, uint16_t length, bool error)
{
    if (error || buffer == NULL || length == 0) {
        return;
    }
    
    for (uint16_t i = 0; i < length; i++) {
        uint8_t byte = ((uint8_t *)buffer)[i];
        if (rx_index == 0 && byte != FRAME_HEADER) {
            continue;
        }
        if (rx_index < FRAME_SIZE) {
            uart_rx_buffer[rx_index++] = byte;
        }
        if (rx_index == FRAME_SIZE) {
            if (uart_rx_buffer[FRAME_SIZE - 1] == FRAME_FOOTER) {
                frame_received = true;
                process_data_flag = true;
            }
            rx_index = 0;
        }
    }
}

/**
 * 初始化UART通信
 * @return 无
 * @note 配置UART引脚、波特率等参数，注册接收回调函数
 */
void UART_Init(void)
{
    uapi_pin_set_mode(GPIO_07, PIN_MODE_1); // RX (UART2_RX)
    uapi_pin_set_mode(GPIO_08, PIN_MODE_1); // TX (UART2_TX)
    uapi_uart_deinit(UART_BUS_ID);
    int ret = uapi_uart_init(UART_BUS_ID, &pin_config, &uart_attr, NULL, &buffer_config);
    if (ret != 0) {
        printf("UART init failed: %d\n", ret);
        return;
    }
    ret = uapi_uart_register_rx_callback(UART_BUS_ID, UART_RX_CONDITION_MASK_IDLE, 1, UART_RxHandler);
    if (ret != ERRCODE_SUCC) {
        printf("Register RX callback failed: %d\n", ret);
    }
    printf("UART initialized successfully on GPIO7(RX) and GPIO8(TX)\n");
}

/**
 * 发送9字节数据帧
 * @param b1~b9 待发送的9个字节数据
 * @return 无
 * @note 通过UART发送固定格式的9字节数据帧
 */
void UART_SendFrame(uint8_t b1, uint8_t b2, uint8_t b3, uint8_t b4, uint8_t b5, uint8_t b6, uint8_t b7, uint8_t b8, uint8_t b9)
{
    uint8_t frame[9] = {b1, b2, b3, b4, b5, b6, b7, b8, b9};
    int ret = uapi_uart_write(UART_BUS_ID, frame, 9, 100);
    if (ret != 9) {
        printf("UART send failed, sent %d bytes\n", ret);
    }
}

/**
 * 获取答案列表
 * @return 答案列表数组指针
 * @note 返回存储语音识别答案的数组指针
 */
uint8_t* getAnswerList(void)
{
    return answer_list;
}

/**
 * 清空答案列表
 * @return 无
 * @note 重置答案列表和索引，清除历史记录
 */
void ClearAnswerList(void)
{
    memset(answer_list, 0, sizeof(answer_list));
    answer_index = 0;
}

/**
 * 基于RSSI值进行位置检测
 * @param rssi_k_main 主设备RSSI值
 * @param rssi_k_vice 从设备RSSI值
 * @return 无
 * @note 根据两个设备的RSSI信号强度判断当前所在位置区域
 */
static void location_detection(int rssi_k_main, int rssi_k_vice)
{
    // 阳台
    if (rssi_k_vice > -55 && rssi_k_vice < -40&&  ///////-50~-46
        rssi_k_main > -55 && rssi_k_main < -40 )///////-40~-41
    {
        printf("当前位置：阳台\n");
        UART_SendFrame(0xAA, 0x55, 0x0D, 0x0D, 0x00, 0x00, 0x00, 0x55, 0xAA);
    }
    // 厨房
    else if (rssi_k_vice >-40 && rssi_k_vice < -30 &&  //-37~-38
             rssi_k_main > -75 && rssi_k_main < -40)   //-52~-54
    {
        printf("当前位置:客房\n");
        UART_SendFrame(0xAA, 0x55, 0x0C, 0x0C, 0x00, 0x00, 0x00, 0x55, 0xAA);
    }
    // 主卧
    else if (rssi_k_vice > -53 && rssi_k_vice < -30 &&  //-39~-41
             rssi_k_main > -40 && rssi_k_main < -30)  //-39~-44
    {
        printf("当前位置：主卧\n");
        UART_SendFrame(0xAA, 0x55, 0x0B, 0x0B, 0x00, 0x00, 0x00, 0x55, 0xAA);
    }
    //未知区域
    else
    {
        printf("未知区域，继续扫描\n");
    }
}

/**
 * 处理接收到的UART数据帧
 * @param rssi_k_main 主设备RSSI值
 * @param rssi_k_vice 从设备RSSI值
 * @return 无
 * @note 解析接收到的数据帧，根据命令类型执行相应操作
 */
void UART_ProcessReceivedData(int rssi_k_main, int rssi_k_vice)
{
    if (process_data_flag) {
        process_data_flag = false;
        if (frame_received) {
            frame_received = false;
            if (uart_rx_buffer[0] == FRAME_HEADER && uart_rx_buffer[3] == FRAME_FOOTER) {
                uint8_t command = uart_rx_buffer[1];
                uint8_t parameter = uart_rx_buffer[2];
                printf("Received frame: %02X %02X %02X %02X\n", 
                        uart_rx_buffer[0], uart_rx_buffer[1],
                        uart_rx_buffer[2], uart_rx_buffer[3]);
                // 处理语音模块回答
                if (command == 0x01) {
                    if (parameter == 0x01) {
                        if (answer_index < MAX_ANSWERS) {
                            answer_list[answer_index++] = 1; // 是
                        }
                        printf("Answer: Yes\n");
                    } else if (parameter == 0x02) {
                        if (answer_index < MAX_ANSWERS) {
                            answer_list[answer_index++] = 2; // 否
                        }
                        printf("Answer: No\n");
                    }else if (parameter == 0x03){
                        location_detection(rssi_k_main, rssi_k_vice);
                        printf("你在哪\n");
                    }

                }
                else if (command == 0x04) {
                    if (answer_index < MAX_ANSWERS ) {
                        answer_list[answer_index++] = parameter;
                        switch(parameter) {
                            case 0x04: printf("Answer: 主卧\n"); break;
                            case 0x05: printf("Answer: 客房\n"); break;
                            case 0x06: printf("Answer: 阳台\n"); break;
                            default: break;
                        }
                    }
                }
            } else {
                printf("Invalid frame format\n");
            }
        }
    }
    osal_mdelay(200);
}


