#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <poll.h>
#include <sys/time.h>
#include <sys/select.h>
#include <errno.h>
#include <math.h>
#include <sys/prctl.h>
#include <limits.h>
#include "sample_comm.h"
#include "hi_mipi_tx.h"
#include "CarUtil.h"
#include "autoconf.h"
#include "../rtsp_lib/rtsp_demo.h"
#include "CarLcd.h"
#include "CarButton.h"
#include "app_callbacks.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

// 简单写 sysfs
static int write_sysfs(const char *path, const char *val) 
{
    int fd = open(path, O_WRONLY);
    if (fd < 0) return -1;
    write(fd, val, strlen(val));
    close(fd);
    return 0;
}

// 辅助:路径 + 值
static int write_gpio(const char *file, int pin, const char *val) 
{
    char path[64];
    snprintf(path, sizeof(path),"/sys/class/gpio/gpio%d/%s", pin, file);
    return write_sysfs(path, val);
}

/**
 * 初始化一个 GPIOButton 对象
 * - pin:       GPIO 编号
 * - edge:      "rising","falling","both"
 * - db_ms:     消抖时间（毫秒）
 * - lp_ms:     长按阈值（毫秒）
 */
int GPIOButton_Init(GPIOButton *btn,int pin,const char *edge,unsigned int db_ms,unsigned int lp_ms)
{
    if (!btn) return -1;
    memset(btn, 0, sizeof(*btn));
    btn->pin           = pin;
    btn->debounce_ms   = db_ms;
    btn->longpress_ms  = lp_ms;
    // 导出
    char buf[8];
    snprintf(buf, sizeof(buf), "%d", pin);
    write_sysfs("/sys/class/gpio/export", buf);
    // 配置方向与边沿
    write_gpio("direction", pin, "in");
    write_gpio("edge",      pin, edge);
    // 打开 value
    char path[64];
    snprintf(path, sizeof(path),"/sys/class/gpio/gpio%d/value", pin);
    btn->fd = open(path, O_RDONLY | O_NONBLOCK);
    if (btn->fd < 0) return -1;
    // 读取一次初始电平，记录 pressed 状态
    char c;
    lseek(btn->fd, 0, SEEK_SET);// 把文件读指针移动到文件开头
    read(btn->fd, &c, 1);
    btn->pressed = (c=='0') ? 1 : 0;// 如果读到的是字符 '0'，就认为按键当前是“按下”状态（pressed = 1），否则就是“未按下”（pressed = 0）
    return 0;
}

void GPIOButton_Deinit(GPIOButton *btn)
{
    if (!btn) return;
    if (btn->fd >= 0) close(btn->fd);
    // 取消导出
    char buf[8];
    snprintf(buf, sizeof(buf), "%d", btn->pin);
    write_sysfs("/sys/class/gpio/unexport", buf);
}

int GPIOButton_Fd(const GPIOButton *btn)
{
    return btn->fd;
}

static void ms_sleep(unsigned int ms) 
{
    struct timespec ts = {
        .tv_sec  = ms / 1000,
        .tv_nsec = (ms % 1000) * 1000000
    };
    nanosleep(&ts, NULL);
}

static unsigned int diff_ms(const struct timespec *a, const struct timespec *b)
{
    return (a->tv_sec - b->tv_sec) * 1000 + (a->tv_nsec - b->tv_nsec) / 1000000;
}

void GPIOButton_HandleEvent(GPIOButton *btn)
{
    if (!btn) return;
    // 第一次读，清标志
    char c1, c2;
    lseek(btn->fd, 0, SEEK_SET);
    read(btn->fd, &c1, 1);
    // 去抖
    ms_sleep(btn->debounce_ms);
    lseek(btn->fd, 0, SEEK_SET);
    read(btn->fd, &c2, 1);
    if (c1 != c2) return;  // 抖动，忽略

    int level = (c2 == '0');// 低电平代表按键被按下,level = 1
    // 拿到当前单调时钟时间，用于后续长按时间计算
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);

    // 判断是“按下”还是“松开”事件
    if (level && !btn->pressed) {
        // 刚刚从“未按下”变成“按下” —— 按下事件
        btn->pressed = 1;
        btn->t_press = now;
        if (btn->on_press)  btn->on_press(btn, BTN_EVT_PRESSED);
    }
    else if (!level && btn->pressed) 
    {
        // 松开
        btn->pressed = 0;
        if (btn->on_release) btn->on_release(btn, BTN_EVT_RELEASED);
        unsigned int d = diff_ms(&now, &btn->t_press);
        if (d >= btn->longpress_ms) {
            if (btn->on_long) 
                btn->on_long(btn, BTN_EVT_LONG_PRESS);
        }
        else {
            if (btn->on_short) 
                btn->on_short(btn, BTN_EVT_SHORT_PRESS);
        }
    }
}

/* 注册按键的回调函数 */
void Button_Callback_Register(GPIOButton *btn)
{
    btn->on_press   = NULL;       // 不单独处理按下事件
    btn->on_release = NULL;       // 不单独处理松开事件

    switch(btn->pin)
    {
        case F1:
        {
            btn->on_short = F1_short_press;// 短按(松开时触发)
            btn->on_long  = F1_long_press; // 长按(松开时触发)
            break;
        }
        case F2:
        {
            btn->on_short = F2_short_press;// 短按(松开时触发)
            btn->on_long  = F2_long_press; // 长按(松开时触发)
            break;
        }
        default:
        {
            printf("[ERROR]Unknown key\n");
            break;
        }
    }
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */