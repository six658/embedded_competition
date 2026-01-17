#ifndef CARBUTTON_H
#define CARBUTTON_H

#include <stdint.h>
#include <time.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include "sample_comm.h"
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/fcntl.h>

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#define F1 2 // 按键F1是Pin2
#define F2 1 // 按键F2是Pin1

// 按键事件类型
typedef enum {
    BTN_EVT_NONE = 0,
    BTN_EVT_PRESSED,
    BTN_EVT_RELEASED,
    BTN_EVT_SHORT_PRESS,
    BTN_EVT_LONG_PRESS
} BtnEvent;

// 前向声明
typedef struct GPIOButton GPIOButton;

// 回调函数类型
typedef void (*BtnCallback)(GPIOButton *self, BtnEvent ev);

// “类”定义
struct GPIOButton {
    int           pin;
    int           fd;
    unsigned int  debounce_ms;
    unsigned int  longpress_ms;
    struct timespec t_press;
    int           pressed;      // 当前状态(1代表按键被按下,0代表按键未被按下)
    BtnCallback   on_press;
    BtnCallback   on_release;
    BtnCallback   on_short;
    BtnCallback   on_long;
};

/**
 * 初始化一个 GPIOButton 对象
 * - pin:       GPIO 编号
 * - edge:      "rising","falling","both"
 * - db_ms:     消抖时间（毫秒）
 * - lp_ms:     长按阈值（毫秒）
 */
int GPIOButton_Init(GPIOButton *btn,int pin,const char *edge,unsigned int db_ms,unsigned int lp_ms);
/** 反初始化，关闭 fd 并取消导出 */
void GPIOButton_Deinit(GPIOButton *btn);
/** 将此 btn 的 fd 加入 pollfd 列表前，使用 btn->fd */
int  GPIOButton_Fd(const GPIOButton *btn);
/** 有事件时调用，内部做消抖 & 回调分发 */
void GPIOButton_HandleEvent(GPIOButton *btn);
/** 注册按键的回调函数 */
void Button_Callback_Register(GPIOButton *btn);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif