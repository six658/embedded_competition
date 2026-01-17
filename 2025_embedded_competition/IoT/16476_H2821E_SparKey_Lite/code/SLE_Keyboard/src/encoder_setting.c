

//==============================================================================
// 系统头文件
//==============================================================================
#include "encoder.h"
#include "soc_osal.h"
#include "stdbool.h"
#include "errcode.h"
#include "watchdog.h"

//==============================================================================
// 项目头文件
//==============================================================================
#include "sle_uart_server.h"
#include "encoder_setting.h"

//==============================================================================
// 宏定义
//==============================================================================
#define ENCODER_THRESHOLD 3     // 编码器触发阈值
#define MSG_BUFFER_SIZE 4       // 消息缓冲区大小

//==============================================================================
// 全局变量定义
//==============================================================================
// 累计旋转值
int encoder_flag = 0;                                   ///旋钮状态
ec11_state_t n_encoder_state = EC11_ROTATE_NONE;       // 编码器状态



///////////////函数声明/////////////////////
static void Mode_check(void);
static void Mode_Home_encoder(ec11_state_t state);
static void Mode_Relax_encoder(ec11_state_t state);
static void Mode_Work_encoder(ec11_state_t state);
///////////////函数声明/////////////////////

//==============================================================================
// 静态函数实现
//==============================================================================
/**
 * @brief 模式检查函数
 * @note 根据当前模式调用相应的编码器处理函数
 */
static void Mode_check(void)
{
    osal_printk("Mode_check current_mode:%d\r\n", Current_Mode);
    if (Current_Mode == MODE_WORK) {
        Mode_Work_encoder(n_encoder_state);
    } else if (Current_Mode == MODE_HOME) {
        Mode_Home_encoder(n_encoder_state);
    } else if (Current_Mode == MODE_RELAX) {
        Mode_Relax_encoder(n_encoder_state);
    }
}

/**
 * @brief 工作模式编码器处理函数
 * @param state 编码器状态
 * @note 处理工作模式下的编码器事件，发送相应的SLE消息
 */
static void Mode_Work_encoder(ec11_state_t state)
{
    switch(state)
    {
        case EC11_ROTATE_CW:
         {
            osal_printk("CW\r\n");
            // 发送顺时针旋转消息：[0x01工作模式][0x05编码器][0x01顺时针][0x00保留][0xFF结束]
            uint8_t CW_msg[5] = {0x01,0x05,0x01,0x00,0xFF};
            sle_uart_server_send_report_by_handle(CW_msg, 5);
            break;
        }
        case EC11_ROTATE_CCW:
        {
            osal_printk("CCW\r\n"); 
            // 发送逆时针旋转消息：[0x01工作模式][0x05编码器][0x02逆时针][0x00保留][0xFF结束]
            uint8_t CCW_msg[5] = {0x01,0x05,0x02,0x00,0xFF};
            sle_uart_server_send_report_by_handle(CCW_msg, 5);
            break;
        }
        case EC11_BUTTON_PRESS:
        {
            osal_printk("Button Press\r\n");
            // 发送按键按下消息：[0x01工作模式][0x05编码器][0x03按下][0x00保留][0xFF结束]
            uint8_t press_msg[5] = {0x01,0x05,0x03,0x00,0xFF};
            sle_uart_server_send_report_by_handle(press_msg, 5);
            break;
        }
        case EC11_BUTTON_RELEASE:
        {
            osal_printk("Button Release\r\n");
            // 发送按键释放消息：[0x01工作模式][0x05编码器][0x04释放][0x00保留][0xFF结束]
            uint8_t release_msg[5] = {0x01,0x05,0x04,0x00,0xFF};
            sle_uart_server_send_report_by_handle(release_msg, 5);
            break;
        }
        default:
        {
            break;
        }
    }
}

/**
 * @brief 追剧模式编码器处理函数
 * @param state 编码器状态
 * @note 处理追剧模式下的编码器事件，发送连续滚动控制消息
 */
static void Mode_Relax_encoder(ec11_state_t state)
{
    switch(state)
    {
        case EC11_ROTATE_CW:
        {
            osal_printk("continous_right_\r\n");
            // 发送连续右滚动消息：[0x03追剧模式][0x05编码器][0x01右滚动][0x00保留][0xFF结束]
            uint8_t cright_msg[5] = {0x03,0x05,0x01,0x00,0xFF};
            sle_uart_server_send_report_by_handle(cright_msg, 5);
            break;
        }
        case EC11_ROTATE_CCW:
        {
            osal_printk("continous_left\r\n"); 
            // 发送连续左滚动消息：[0x03追剧模式][0x05编码器][0x02左滚动][0x00保留][0xFF结束]
            uint8_t cleft_msg[5] = {0x03,0x05,0x02,0x00,0xFF};
            sle_uart_server_send_report_by_handle(cleft_msg, 5);
            break;
        }
        case EC11_BUTTON_PRESS:
        {
            osal_printk("Stop continous function\r\n");
            // 发送停止连续功能消息：[0x03追剧模式][0x05编码器][0x03停止][0x00保留][0xFF结束]
            uint8_t stop_msg[5] = {0x03,0x05,0x03,0x00,0xFF};
            sle_uart_server_send_report_by_handle(stop_msg, 5);
            break;
        }
        case EC11_BUTTON_RELEASE:
        {
            break;
        }
        default:
        {
            break;
        }
    }
}

/**
 * @brief 居家模式编码器处理函数
 * @param state 编码器状态
 * @note 处理居家模式下的编码器事件，通过SLE广播控制LED亮度
 */
static void Mode_Home_encoder(ec11_state_t state)
{
    switch(state)
    {
        case EC11_ROTATE_CW:
        {
            osal_printk("CW\r\n");
            // 顺时针旋转：设置LED调亮广播数据并发送广播
            sle_set_led_up_announce_data();
            sle_start_announce(SLE_ADV_HANDLE_BUTTON);
            osal_msleep(300);
            sle_stop_announce(SLE_ADV_HANDLE_BUTTON);
            break;
        }
        case EC11_ROTATE_CCW:
        {
            osal_printk("CCW\r\n"); 
            // 逆时针旋转：设置LED调暗广播数据并发送广播
            sle_set_led_down_announce_data();
            sle_start_announce(SLE_ADV_HANDLE_BUTTON);
            osal_msleep(300);
            sle_stop_announce(SLE_ADV_HANDLE_BUTTON);
            break;
        }
        case EC11_BUTTON_PRESS:
        {
            break;
        }
        case EC11_BUTTON_RELEASE:
        {
            break;
        }
        default:
        {
            break;
        }
    }
}

/**
 * @brief 旋钮状态变化回调函数
 * @param state 编码器状态
 * @param arg 用户参数（未使用）
 * @note 编码器状态变化时被调用，设置全局状态标志
 */
//旋钮状态变化回调函数
static void ec11_event_handler(ec11_state_t state, void *arg)
{
    unused(arg);
    n_encoder_state = state;
    encoder_flag = 1;
}

//==============================================================================
// 公共函数实现
//==============================================================================
/**
 * @brief 编码器初始化函数
 * @note 配置EC11编码器的引脚、去抖时间和回调函数
 */
// 主函数
void encoder_init(void)
{
    
    // 配置EC11编码器
    ec11_config_t config = {
        .pin_a = 4,                    // A相连接到GPIO 4
        .pin_b = 3,                    // B相连接到GPIO 3
        .pin_button = 2,               // 按键连接到GPIO 2
        .has_button = true,             // 启用按键功能
        .debounce_ms = 5,               // 5ms去抖
        .callback = ec11_event_handler, // 设置回调函数
        .user_data = NULL               // 不使用用户数据
    };

    // 初始化EC11编码器
    errcode_t ret = ec11_init(&config);
    if (ret != ERRCODE_SUCC)
    {
        osal_printk("EC11 init failed! %d\r\n",ret);
        return ;
    }

    osal_printk("EC11 init succ!\r\n");

    
    return;
}

/**
 * @brief 编码器任务函数
 * @note 循环检查编码器事件标志，处理编码器状态变化
 */
void Encoder_task(void)
{
    while(1)
    {
        if(encoder_flag)
        {
            Mode_check();//清空编码器状态
            encoder_flag = 0;//清空旋钮状态
        }
        osal_msleep(50);
        uapi_watchdog_kick();
    }
}