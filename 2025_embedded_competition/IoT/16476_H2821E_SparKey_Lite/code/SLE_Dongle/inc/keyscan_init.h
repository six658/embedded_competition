
#ifndef KEYSCAN_INIT_H
#define KEYSCAN_INIT_H

//==============================================================================
// 系统头文件
//==============================================================================
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

//==============================================================================
// 宏定义
//==============================================================================
// 无特殊宏定义

//==============================================================================
// 函数声明
//==============================================================================
/**
 * @brief 初始化键盘扫描功能
 * @param hid_index HID设备索引
 */
void keyscan_init(int hid_index);

/**
 * @brief 发送普通按键
 * @param argv 按键值
 * @return 1 成功，0 失败
 */
int keysend(uint8_t argv);

/**
 * @brief 发送解锁命令
 * @return 1 成功，0 失败
 */
int unlocksend(void);

/**
 * @brief 发送锁屏命令
 * @return 1 成功，0 失败
 */
int locksend(void);

/**
 * @brief 发送复制命令
 * @return 1 成功，0 失败
 */
int copysend(void);

/**
 * @brief 发送粘贴命令
 * @return 1 成功，0 失败
 */
int pastesend(void);

/**
 * @brief 发送截图命令
 * @return 1 成功，0 失败
 */
int prtscsend(void);

/**
 * @brief 发送切屏命令
 * @param flag 切屏标志
 * @return 1 成功，0 失败
 */
int changescreensend(int flag);

/**
 * @brief 发送方向键命令
 * @param flag 方向标志（1:上，2:下，3:左，4:右）
 * @return 1 成功，0 失败
 */
int towardsend(int flag);

/**
 * @brief 发送左键命令
 * @return 1 成功，0 失败
 */
int leftsend(void);

/**
 * @brief 发送右键命令
 * @return 1 成功，0 失败
 */
int rightsend(void);

/**
 * @brief 发送按键释放命令
 * @return 1 成功，0 失败
 */
int release(void);

#ifdef __cplusplus
}
#endif

#endif // KEYSCAN_INIT_H