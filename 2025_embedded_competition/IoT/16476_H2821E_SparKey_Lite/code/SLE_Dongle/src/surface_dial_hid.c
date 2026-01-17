/**
 * Copyright (c) @CompanyNameMagicTag 2023-2023. All rights reserved.
 * 
 * Description: Surface Dial HID implementation for End_Dongle2 project
 * Author: @CompanyNameTag
 * History: 2023-04-03, Create file.
 */

//==============================================================================
// 系统头文件
//==============================================================================
#include "securec.h"
#include "osal_debug.h"

//==============================================================================
// 项目头文件
//==============================================================================
#include "surface_dial_hid.h"

//==============================================================================
// 宏定义
//==============================================================================
#define SURFACE_DIAL_VENDOR_ID          0x1D50      // OpenMoko开源硬件VID
#define SURFACE_DIAL_PRODUCT_ID         0x6D1A      // 产品ID
#define SURFACE_DIAL_RELEASE_NUM        0x0110      // 版本号
#define SURFACE_DIAL_REPORT_ID          0x05        // 报告ID
#define SURFACE_DIAL_ROTATION_MIN       -3600       // 旋转最小值
#define SURFACE_DIAL_ROTATION_MAX       3600        // 旋转最大值
#define SURFACE_DIAL_ROTATION_MASK      0x7FFF      // 旋转值掩码（15位）

//==============================================================================
// 静态变量定义
//==============================================================================
static bool g_surface_dial_inited = false;         // 初始化标志
static int g_surface_dial_hid_index = -1;          // HID设备索引

//==============================================================================
// 静态函数声明
//==============================================================================
static int surface_dial_set_device_info(void);
static int surface_dial_add_report_descriptor(void);

//==============================================================================
// 公共函数实现
//==============================================================================
/**
 * @brief 初始化Surface Dial HID设备
 * @return HID设备索引，失败返回-1
 */
int surface_dial_init(void)
{
    if (g_surface_dial_inited) {
        return g_surface_dial_hid_index;
    }

    // 设置设备信息
    if (surface_dial_set_device_info() != 0) {
        osal_printk("Failed to set surface device info\n");
        return -1;
    }

    // 添加HID报告描述符
    if (surface_dial_add_report_descriptor() != 0) {
        osal_printk("Failed to add HID report descriptor\n");
        return -1;
    }

    g_surface_dial_inited = true;
    osal_printk("Surface Dial initialized successfully\n");
    return g_surface_dial_hid_index;
}

/**
 * @brief 反初始化Surface Dial HID设备
 */
void surface_dial_deinit(void)
{
    if (!g_surface_dial_inited) {
        return;
    }

    usb_deinit();
    g_surface_dial_inited = false;
    g_surface_dial_hid_index = -1;
    osal_printk("Surface Dial deinitialized\n");
}

/**
 * @brief 发送Surface Dial旋转数据
 * @param rotation 旋转值（-3600到3600）
 * @return 0 成功，-1 失败
 */
int surface_dial_send_rotation(int16_t rotation)
{
    // 检查设备是否已初始化
    if (!g_surface_dial_inited || g_surface_dial_hid_index < 0) {
        return -1;
    }

    // 限制旋转值范围
    if (rotation < SURFACE_DIAL_ROTATION_MIN) {
        rotation = SURFACE_DIAL_ROTATION_MIN;
    }
    if (rotation > SURFACE_DIAL_ROTATION_MAX) {
        rotation = SURFACE_DIAL_ROTATION_MAX;
    }

    // 构造HID报告
    uint8_t report[3];
    report[0] = SURFACE_DIAL_REPORT_ID;  // 报告ID

    // 按钮状态为0，旋转值为15位有符号数
    uint16_t rotation_bits = (uint16_t)(rotation & SURFACE_DIAL_ROTATION_MASK);
    report[1] = rotation_bits & 0x7F;        // 低7位，最高位为按钮位（设为0）
    report[2] = (rotation_bits >> 7) & 0xFF; // 高8位

    // 发送数据
    int32_t ret = fhid_send_data(g_surface_dial_hid_index, (char *)&report, sizeof(report));
    if (ret == -1) {
        osal_printk("Failed to send rotation data\n");
        return -1;
    }

    return 0;
}

/**
 * @brief 发送Surface Dial按钮数据
 * @param pressed 按钮状态（0:释放，1:按下）
 * @return 0 成功，-1 失败
 */
int surface_dial_send_button(uint8_t pressed)
{
    // 检查设备是否已初始化
    if (!g_surface_dial_inited || g_surface_dial_hid_index < 0) {
        return -1;
    }

    // 构造HID报告
    uint8_t report[3];
    report[0] = SURFACE_DIAL_REPORT_ID;  // 报告ID

    // 按钮状态在最低位，旋转值为0
    report[1] = pressed ? 0x01 : 0x00;   // 按钮状态在bit 0
    report[2] = 0x00;                    // 旋转值高8位为0

    // 发送数据
    int32_t ret = fhid_send_data(g_surface_dial_hid_index, (char *)&report, sizeof(report));
    if (ret == -1) {
        osal_printk("Failed to send button data\n");
        return -1;
    }

    return 0;
}

//==============================================================================
// 静态函数实现
//==============================================================================
/**
 * @brief 设置Surface Dial设备信息
 * @return 0 成功，-1 失败
 */
static int surface_dial_set_device_info(void)
{
    // 厂商字符串："Microsoft"
    const char manufacturer[] = {'M', 0, 'i', 0, 'c', 0, 'r', 0, 'o', 0, 's', 0, 'o', 0, 'f', 0, 't', 0};
    struct device_string str_manufacturer = {
        .str = manufacturer,
        .len = sizeof(manufacturer)
    };

    // 产品字符串："Surface Dial"
    const char product[] = {'S', 0, 'u', 0, 'r', 0, 'f', 0, 'a', 0, 'c', 0, 'e', 0, ' ', 0, 'D', 0, 'i', 0, 'a', 0, 'l', 0};
    struct device_string str_product = {
        .str = product,
        .len = sizeof(product)
    };

    // 序列号字符串："12345678"
    const char serial[] = {'1', 0, '2', 0, '3', 0, '4', 0, '5', 0, '6', 0, '7', 0, '8', 0};
    struct device_string str_serial_number = {
        .str = serial,
        .len = sizeof(serial)
    };

    // 设备ID信息
    struct device_id dev_id = {
        .vendor_id = SURFACE_DIAL_VENDOR_ID,
        .product_id = SURFACE_DIAL_PRODUCT_ID,
        .release_num = SURFACE_DIAL_RELEASE_NUM
    };

    // 设置设备信息，使Windows可以识别为Surface Dial
    return usbd_set_device_info(DEV_HID, &str_manufacturer, &str_product, &str_serial_number, dev_id);
}

/**
 * @brief 添加Surface Dial HID报告描述符
 * @return 0 成功，-1 失败
 */
static int surface_dial_add_report_descriptor(void)
{
    // 添加HID报告描述符，注册为HID设备
    g_surface_dial_hid_index = hid_add_report_descriptor(
        g_surface_dial_report_desc,
        sizeof(g_surface_dial_report_desc),
        0);

    if (g_surface_dial_hid_index < 0) {
        return -1;
    }

    return 0;
}