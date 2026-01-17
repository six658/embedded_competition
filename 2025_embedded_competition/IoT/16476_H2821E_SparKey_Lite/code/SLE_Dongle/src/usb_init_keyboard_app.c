/**
 * Copyright (c) @CompanyNameMagicTag 2023-2023. All rights reserved.
 * 
 * Description: USB Initialize implementation for End_Dongle2 project
 * Author: @CompanyNameTag
 * History: 2023-07-07, Create file.
 */

//==============================================================================
// 系统头文件
//==============================================================================
#include "securec.h"
#include "osal_debug.h"

//==============================================================================
// 项目头文件
//==============================================================================
#include "usb_init_keyboard_app.h"

//==============================================================================
// 宏定义
//==============================================================================
#define USB_KEYBOARD_VENDOR_ID          0x1D50      // OpenMoko开源硬件VID
#define USB_KEYBOARD_PRODUCT_ID         0x6000      // USB键盘产品ID
#define USB_KEYBOARD_RELEASE_NUM        0x0110      // 版本号
#define USB_KEYBOARD_REPORT_DESC_SIZE   63          // 键盘报告描述符大小

//==============================================================================
// 静态变量定义
//==============================================================================
// USB键盘HID报告描述符
static const uint8_t g_usb_keyboard_report_desc[] = {
    0x05, 0x01,       // USAGE_PAGE (Generic Desktop)
    0x09, 0x06,       // USAGE (Keyboard)
    0xa1, 0x01,       // COLLECTION (Application)
    0x85, 0x01,       // REPORT_ID (1)
    0x05, 0x07,       // USAGE_PAGE (Keyboard)
    0x19, 0xe0,       // USAGE_MINIMUM (Keyboard LeftControl)
    0x29, 0xe7,       // USAGE_MAXIMUM (Keyboard Right GUI)
    0x15, 0x00,       // LOGICAL_MINIMUM (0)
    0x25, 0x01,       // LOGICAL_MAXIMUM (1)
    0x75, 0x01,       // REPORT_SIZE (1)
    0x95, 0x08,       // REPORT_COUNT (8)
    0x81, 0x02,       // INPUT (Data,Var,Abs)
    0x95, 0x01,       // REPORT_COUNT (1)
    0x75, 0x08,       // REPORT_SIZE (8)
    0x81, 0x01,       // INPUT (Cnst,Ary,Abs)
    0x95, 0x06,       // REPORT_COUNT (6)
    0x75, 0x08,       // REPORT_SIZE (8)
    0x15, 0x00,       // LOGICAL_MINIMUM (0)
    0x25, 0x65,       // LOGICAL_MAXIMUM (101)
    0x05, 0x07,       // USAGE_PAGE (Keyboard)
    0x19, 0x00,       // USAGE_MINIMUM (Reserved (no event indicated))
    0x29, 0x65,       // USAGE_MAXIMUM (Keyboard Application)
    0x81, 0x00,       // INPUT (Data,Ary,Abs)
    0xc0              // END_COLLECTION
};

//==============================================================================
// 静态函数声明
//==============================================================================
static int usb_keyboard_set_device_info(void);
static int usb_keyboard_add_report_descriptor(void);

//==============================================================================
// 公共函数实现
//==============================================================================
/**
 * @brief 初始化USB键盘应用
 * @return USB HID设备索引，失败返回-1
 */
int usb_init_keyboard_app(void)
{
    // 设置USB键盘设备信息
    if (usb_keyboard_set_device_info() != 0) {
        osal_printk("Failed to set USB keyboard device info\n");
        return -1;
    }

    // 添加键盘HID报告描述符
    int hid_index = usb_keyboard_add_report_descriptor();
    if (hid_index < 0) {
        osal_printk("Failed to add keyboard HID report descriptor\n");
        return -1;
    }

    osal_printk("USB keyboard initialized successfully, HID index: %d\n", hid_index);
    return hid_index;
}

/**
 * @brief 反初始化USB键盘应用
 * @return 0 成功
 */
int usb_deinit_app(void)
{
    // 反初始化USB设备
    usb_deinit();
    osal_printk("USB keyboard deinitialized\n");
    return 0;
}

//==============================================================================
// 静态函数实现
//==============================================================================
/**
 * @brief 设置USB键盘设备信息
 * @return 0 成功，-1 失败
 */
static int usb_keyboard_set_device_info(void)
{
    // 厂商字符串："HiSilicon"
    const char manufacturer[] = {'H', 0, 'i', 0, 'S', 0, 'i', 0, 'l', 0, 'i', 0, 'c', 0, 'o', 0, 'n', 0};
    struct device_string str_manufacturer = {
        .str = manufacturer,
        .len = sizeof(manufacturer)
    };

    // 产品字符串："USB Keyboard"
    const char product[] = {'U', 0, 'S', 0, 'B', 0, ' ', 0, 'K', 0, 'e', 0, 'y', 0, 'b', 0, 'o', 0, 'a', 0, 'r', 0, 'd', 0};
    struct device_string str_product = {
        .str = product,
        .len = sizeof(product)
    };

    // 序列号字符串："KB001"
    const char serial[] = {'K', 0, 'B', 0, '0', 0, '0', 0, '1', 0};
    struct device_string str_serial_number = {
        .str = serial,
        .len = sizeof(serial)
    };

    // 设备ID信息
    struct device_id dev_id = {
        .vendor_id = USB_KEYBOARD_VENDOR_ID,
        .product_id = USB_KEYBOARD_PRODUCT_ID,
        .release_num = USB_KEYBOARD_RELEASE_NUM
    };

    // 设置USB设备信息
    int ret = usbd_set_device_info(DEV_HID, &str_manufacturer, &str_product, &str_serial_number, dev_id);
    if (ret != 0) {
        osal_printk("Failed to set USB device info, ret: %d\n", ret);
        return -1;
    }

    return 0;
}

/**
 * @brief 添加键盘HID报告描述符
 * @return HID设备索引，失败返回-1
 */
static int usb_keyboard_add_report_descriptor(void)
{
    // 添加HID报告描述符，注册为HID键盘设备
    int hid_index = hid_add_report_descriptor(
        g_usb_keyboard_report_desc,
        sizeof(g_usb_keyboard_report_desc),
        0  // 接口号
    );

    if (hid_index < 0) {
        osal_printk("Failed to add keyboard HID report descriptor, index: %d\n", hid_index);
        return -1;
    }

    osal_printk("Keyboard HID report descriptor added successfully, index: %d\n", hid_index);
    return hid_index;
}