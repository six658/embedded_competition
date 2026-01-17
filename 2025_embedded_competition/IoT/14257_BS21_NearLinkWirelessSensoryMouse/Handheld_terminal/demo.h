#include "common_def.h"
#include "osal_debug.h"
#include "cmsis_os2.h"


/**
 * @brief 鼠标按键状态联合体（位域+整型）
 * @note 使用位域可单独操作每个按键，整型便于快速传输
 */
typedef union mouse_key {
    struct {
        uint8_t left_key   : 1;  // 第0位：左键状态（1按下，0释放）
        uint8_t right_key  : 1;  // 第1位：右键状态
        uint8_t mid_key    : 1;  // 第2位：中键状态
    } b;                        // 位域结构体
    uint8_t d8;                 // 整体8位无符号整型
} usb_hid_mouse_key_t;

/**
 * @brief USB HID鼠标报告结构体
 * @note 必须与报告描述符严格匹配
 */
typedef struct usb_hid_mouse_report {
    uint8_t kind;            // 报告类型（可选，通常用于多报告设备）
    usb_hid_mouse_key_t key; // 按键状态（联合体，包含位域和uint8_t）
    int8_t x;               // X轴位移（负值=左移，正值=右移）
    int8_t y;               // Y轴位移（负值=上移，正值=下移）
    int8_t wheel;           // 滚轮（负值=向前滚，正值=向后滚）
} usb_hid_mouse_report_t;

extern uint8_t sle_tx_buff[32];      // SLE发送数据缓冲区
extern uint16_t sle_tx_data_len;     // 有效数据长度
extern uint8_t sle_tx_data_valid;    // 数据有效标志位