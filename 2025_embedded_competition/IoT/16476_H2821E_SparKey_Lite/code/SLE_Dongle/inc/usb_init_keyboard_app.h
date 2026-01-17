
#ifndef USB_INIT_KEYBOARD_APP_H
#define USB_INIT_KEYBOARD_APP_H

//==============================================================================
// 系统头文件
//==============================================================================
#include "implementation/usb_init.h"
#include "gadget/f_hid.h"

#ifdef __cplusplus
extern "C" {
#endif

//==============================================================================
// 函数声明
//==============================================================================
/**
 * @brief 初始化USB键盘应用
 * @return USB HID设备索引，失败返回-1
 */
int usb_init_keyboard_app(void);

/**
 * @brief 反初始化USB键盘应用
 * @return 0 成功
 */
int usb_deinit_app(void);

#ifdef __cplusplus
}
#endif

#endif // USB_INIT_KEYBOARD_APP_H