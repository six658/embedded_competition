
//==============================================================================
// 系统头文件
//==============================================================================
#include "securec.h"
#include "osal_debug.h"

//==============================================================================
// 项目头文件
//==============================================================================
#include "judge.h"
#include "keyscan_init.h"
#include "surface_dial_hid.h"

//==============================================================================
// 宏定义
//==============================================================================
// 5字节命令匹配宏：检查命令格式是否为 b0 b1 b2 0x00 0xFF
#define MATCH_5BYTE_CMD(b0, b1, b2) \
    (g_buff[0] == (b0) && g_buff[1] == (b1) && g_buff[2] == (b2) && \
     g_buff[3] == 0x00 && g_buff[4] == 0xFF)

//==============================================================================
// 静态函数声明
//==============================================================================
static inline bool process_office_cmd(void);
static inline bool process_relax_cmd(void);

//==============================================================================
// 静态函数实现
//==============================================================================
/**
 * @brief 处理办公模式命令（5字节命令：0x01,0xXX,0xXX,0x00,0xFF）
 * @return true 处理成功，false 处理失败
 */
static inline bool process_office_cmd(void)
{
    if (g_buff[0] != PREFIX_OFFICE) return false;
    
    // 解锁/锁屏切换 (0x01,0x01,0x01/0x02,0x00,0xFF)
    if (g_buff[1] == 0x01) {
        if (g_buff[2] == 0x01) {
            return unlocksend();        // 解锁
        } else if (g_buff[2] == 0x02) {
            return locksend();          // 锁屏
        }
    }
    // 复制/粘贴切换 (0x01,0x02,0x01/0x02,0x00,0xFF)
    else if (g_buff[1] == 0x02) {
        if (g_buff[2] == 0x01) {
            return copysend();          // 复制
        } else if (g_buff[2] == 0x02) {
            return pastesend();         // 粘贴
        }
    }
    // 截图 (0x01,0x03,0x01,0x00,0xFF)
    else if (MATCH_5BYTE_CMD(0x01, 0x03, 0x01)) {
        return prtscsend();
    }
    // 切屏 (0x01,0x04,0x01,0x00,0xFF)
    else if (MATCH_5BYTE_CMD(0x01, 0x04, 0x01)) {
        screenflag = (screenflag + 1) % 2;
        return changescreensend(screenflag);
    }
     else if (MATCH_5BYTE_CMD(0x01, 0x04, 0x02)) {
        screenflag = (screenflag + 1) % 2;
        return changescreensend(screenflag);
    }
    // Surface Dial功能 (0x01,0x05,0xXX,0x00,0xFF)
    else if (g_buff[1] == 0x05) {
        switch (g_buff[2]) {
            case 0x01:  // 顺时针旋转
                counter = (counter >= 100) ? 0 : counter + 1;
                return (surface_dial_send_rotation(120) == 0);
            case 0x02:  // 逆时针旋转
                counter = (counter <= 0) ? 100 : counter - 1;
                return (surface_dial_send_rotation(-120) == 0);
            case 0x03:  // 按下
                return (surface_dial_send_button(1) == 0);
            case 0x04:  // 释放
                return (surface_dial_send_button(0) == 0);
        }
    }
    
    return false;
}

/**
 * @brief 处理追剧模式命令（5字节命令：0x03,0xXX,0xXX,0x00,0xFF）
 * @return true 处理成功，false 处理失败
 */
static inline bool process_relax_cmd(void)
{
    if (g_buff[0] != PREFIX_RELAX) return false;
    
    // 方向键命令 (0x03,0x01-0x04,0x01,0x00,0xFF)
    if (g_buff[1] >= 0x01 && g_buff[1] <= 0x04 && g_buff[2] == 0x01) {
        return towardsend(g_buff[1]);
    }
    // 连续操作控制 (0x03,0x05,0xXX,0x00,0xFF)
    else if (g_buff[1] == 0x05) {
        switch (g_buff[2]) {
            case 0x01:  // 连续右移
                return rightsend();
            case 0x02:  // 连续左移
                return leftsend();
            case 0x03:  // 停止连续
                return release();
        }
    }
    
    return false;
}

//==============================================================================
// 公共函数实现
//==============================================================================
/**
 * @brief 主要的命令判断和处理函数
 *        只处理5字节控制命令（办公模式和追剧模式）
 */
void judge(void) 
{
    // 检查数据有效性
    if (g_buff_len == 0) {
        return;
    }
    
    // 只处理5字节控制命令
    if (g_buff_len == CONTROL_CMD_LEN) {
        // 尝试处理办公模式或追剧模式命令
        if (!process_office_cmd() && !process_relax_cmd()) {
            // 调试模式下输出未处理的命令
            #ifdef DEBUG_MODE
            osal_printk("Unprocessed: len=%d, data=[%02X %02X %02X %02X %02X]\n", 
                       g_buff_len, g_buff[0], g_buff[1], g_buff[2], g_buff[3], g_buff[4]);
            #endif
        }
    }
    
    // 清理缓冲区
    if (g_buff != NULL) {
        memset(g_buff, 0, g_buff_len);
    }
    g_buff_len = 0;
}