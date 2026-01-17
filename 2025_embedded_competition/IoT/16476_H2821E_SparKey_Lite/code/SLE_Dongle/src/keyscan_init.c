
//==============================================================================
// 系统头文件
//==============================================================================
#include "securec.h"
#include "osal_debug.h"
#include "soc_osal.h"

//==============================================================================
// 项目头文件
//==============================================================================
#include "keyscan_init.h"
#include "gadget/f_hid.h"

//==============================================================================
// 宏定义
//==============================================================================
#define USB_KEYBOARD_REPORTER_LEN           9      // USB键盘报告长度
#define USB_HID_KEYBOARD_MAX_KEY_LENTH      6      // USB键盘最大按键数量

//==============================================================================
// 类型定义
//==============================================================================
/**
 * @brief USB HID键盘报告结构体
 */
typedef struct usb_hid_keyboard_report {
    uint8_t kind;                                   // 报告类型
    uint8_t special_key;                            // 特殊键（Ctrl、Shift等）
    uint8_t reversed;                               // 保留字段，必须为0
    uint8_t key[USB_HID_KEYBOARD_MAX_KEY_LENTH];    // 普通按键数组
} usb_hid_keyboard_report_t;

//==============================================================================
// 静态变量定义
//==============================================================================
static usb_hid_keyboard_report_t g_send_keyscan_msg;   // 发送的键盘消息
static int g_usb_keyscan_hid_index = -1;               // USB键盘HID设备索引

//==============================================================================
// 静态函数声明
//==============================================================================
static void usb_keyscan_send_data(usb_hid_keyboard_report_t *rpt);

//==============================================================================
// 静态函数实现
//==============================================================================
/**
 * @brief 发送USB键盘数据
 * @param rpt 要发送的键盘报告
 */
static void usb_keyscan_send_data(usb_hid_keyboard_report_t *rpt)
{
    rpt->kind = 0x1;

    // 发送按键按下
    int32_t ret = fhid_send_data(g_usb_keyscan_hid_index, (char *)rpt, USB_KEYBOARD_REPORTER_LEN);
    if (ret == -1) {
        return;
    }

    // 发送按键释放
    usb_hid_keyboard_report_t release_report = {0};
    release_report.kind = 0x1;
    ret = fhid_send_data(g_usb_keyscan_hid_index, (char *)&release_report, USB_KEYBOARD_REPORTER_LEN);
    if (ret == -1) {
        return;
    }
}

//==============================================================================
// 公共函数实现
//==============================================================================
/**
 * @brief 初始化键盘扫描功能
 * @param hid_index HID设备索引
 */
void keyscan_init(int hid_index)
{
    g_usb_keyscan_hid_index = hid_index;
}

/**
 * @brief 发送普通按键
 * @param argv 按键值
 * @return 1 成功，0 失败
 */
int keysend(uint8_t argv)
{
    // 清空消息结构
    if (memset_s(&g_send_keyscan_msg, sizeof(g_send_keyscan_msg), 0, sizeof(g_send_keyscan_msg)) != EOK) {
        return 0;
    }
    
    // 设置按键值
    g_send_keyscan_msg.key[0] = argv;
    usb_keyscan_send_data(&g_send_keyscan_msg);
    
    return 1;
}

/**
 * @brief 发送解锁命令（Enter + 密码输入）
 * @return 1 成功，0 失败
 */
int unlocksend(void)
{
    usb_hid_keyboard_report_t esc = {0};    
    esc.kind = 0x1;
    esc.special_key = 0x00;
    esc.reversed = 0;
    esc.key[0] = 0x29;  // Esc键
    fhid_send_data(g_usb_keyscan_hid_index, (char *)&esc, USB_KEYBOARD_REPORTER_LEN);

    usb_hid_keyboard_report_t enter = {0};    
    enter.kind = 0x1;
    enter.special_key = 0x00;
    enter.reversed = 0;
    enter.key[0] = 0x28;  // Enter键

    usb_hid_keyboard_report_t release = {0};
    release.kind = 0x1;
    fhid_send_data(g_usb_keyscan_hid_index, (char *)&release, USB_KEYBOARD_REPORTER_LEN);

    osal_msleep(500);  // 等待系统响应

    // 输入密码序列
    usb_hid_keyboard_report_t password_chars[] = {
        {0x1, 0x00, 0, {0x1A, 0x1B}},      // wy
        {0x1, 0x00, 0, {0x1B}},            // x
        {0x1, 0x00, 0, {0x16, 0x1D, 0x0B}}, // szh
        {0x1, 0x00, 0, {0x0F, 0x06}},      // lc
        {0x1, 0x00, 0, {0x06}},            // c
    };

    // 发送每个字符
    for (size_t i = 0; i < sizeof(password_chars) / sizeof(password_chars[0]); i++) {
        fhid_send_data(g_usb_keyscan_hid_index, (char *)&password_chars[i], USB_KEYBOARD_REPORTER_LEN);
        fhid_send_data(g_usb_keyscan_hid_index, (char *)&release, USB_KEYBOARD_REPORTER_LEN);
        osal_msleep(50);
    }
    
    // 最后发送Enter确认
    fhid_send_data(g_usb_keyscan_hid_index, (char *)&enter, USB_KEYBOARD_REPORTER_LEN); 
    fhid_send_data(g_usb_keyscan_hid_index, (char *)&release, USB_KEYBOARD_REPORTER_LEN);
    
    return 1;
}

/**
 * @brief 发送锁屏命令（Win + L）
 * @return 1 成功，0 失败
 */
int locksend(void)
{
    usb_hid_keyboard_report_t win_l = {0};
    win_l.kind = 0x1;
    win_l.special_key = 0x08;  // Right GUI (Win键)
    win_l.reversed = 0;
    win_l.key[0] = 0x0F;       // L键
    fhid_send_data(g_usb_keyscan_hid_index, (char *)&win_l, USB_KEYBOARD_REPORTER_LEN);
    
    usb_hid_keyboard_report_t release = {0};
    release.kind = 0x1;
    fhid_send_data(g_usb_keyscan_hid_index, (char *)&release, USB_KEYBOARD_REPORTER_LEN);
    
    return 1;
}

/**
 * @brief 发送复制命令（Ctrl + C）
 * @return 1 成功，0 失败
 */
int copysend(void)
{
    usb_hid_keyboard_report_t ctrl_c = {0};
    ctrl_c.kind = 0x1;
    ctrl_c.special_key = 0x01;  // Left Ctrl
    ctrl_c.reversed = 0;
    ctrl_c.key[0] = 0x06;       // C键
    fhid_send_data(g_usb_keyscan_hid_index, (char *)&ctrl_c, USB_KEYBOARD_REPORTER_LEN);
    
    usb_hid_keyboard_report_t release = {0};
    release.kind = 0x1;
    fhid_send_data(g_usb_keyscan_hid_index, (char *)&release, USB_KEYBOARD_REPORTER_LEN);
    
    return 1;
}

/**
 * @brief 发送粘贴命令（Ctrl + V）
 * @return 1 成功，0 失败
 */
int pastesend(void)
{
    usb_hid_keyboard_report_t ctrl_v = {0};
    ctrl_v.kind = 0x1;
    ctrl_v.special_key = 0x01;  // Left Ctrl
    ctrl_v.reversed = 0;
    ctrl_v.key[0] = 0x19;       // V键
    fhid_send_data(g_usb_keyscan_hid_index, (char *)&ctrl_v, USB_KEYBOARD_REPORTER_LEN);
    
    usb_hid_keyboard_report_t release = {0};
    release.kind = 0x1;
    fhid_send_data(g_usb_keyscan_hid_index, (char *)&release, USB_KEYBOARD_REPORTER_LEN);
    
    return 1;
}

/**
 * @brief 发送截图命令（Win + Shift + S）
 * @return 1 成功，0 失败
 */
int prtscsend(void)
{
    usb_hid_keyboard_report_t win_shift_s = {0};
    win_shift_s.kind = 0x1;
    win_shift_s.special_key = 0x08;  // Right GUI (Win键)
    win_shift_s.reversed = 0;
    win_shift_s.key[0] = 0x46;       // PrintScreen键
    fhid_send_data(g_usb_keyscan_hid_index, (char *)&win_shift_s, USB_KEYBOARD_REPORTER_LEN);
    
    usb_hid_keyboard_report_t release = {0};
    release.kind = 0x1;
    fhid_send_data(g_usb_keyscan_hid_index, (char *)&release, USB_KEYBOARD_REPORTER_LEN);
    
    osal_msleep(100);
    return 1;
}

/**
 * @brief 发送切屏命令（Ctrl + Win + 左右箭头）
 * @param flag 切屏标志（1:右屏，0:左屏）
 * @return 1 成功，0 失败
 */
int changescreensend(int flag)
{
    usb_hid_keyboard_report_t change_screen = {0};
    change_screen.kind = 0x1;
    change_screen.special_key = 0x01 | 0x08;  // Left Ctrl + Right GUI
    change_screen.reversed = 0;
    change_screen.key[0] = 0x08;  // E键
    change_screen.key[1] = (flag == 1) ? 0x4F : 0x50;  // 右箭头或左箭头
    fhid_send_data(g_usb_keyscan_hid_index, (char *)&change_screen, USB_KEYBOARD_REPORTER_LEN);
    
    usb_hid_keyboard_report_t release = {0};
    release.kind = 0x1;
    fhid_send_data(g_usb_keyscan_hid_index, (char *)&release, USB_KEYBOARD_REPORTER_LEN);
    
    osal_msleep(100);
    return 1;
}

/**
 * @brief 发送方向键命令
 * @param flag 方向标志（1:上，2:下，3:左，4:右）
 * @return 1 成功，0 失败
 */
int towardsend(int flag)
{
    usb_hid_keyboard_report_t direction = {0};
    direction.kind = 0x1;
    direction.special_key = 0x00;
    direction.reversed = 0;
    
    // 根据flag设置方向键
    switch (flag) {
        case 1: direction.key[0] = 0x52; break;  // 上箭头
        case 2: direction.key[0] = 0x51; break;  // 下箭头
        case 3: direction.key[0] = 0x50; break;  // 左箭头
        case 4: direction.key[0] = 0x4F; break;  // 右箭头
        default: return 0;
    }
    
    fhid_send_data(g_usb_keyscan_hid_index, (char *)&direction, USB_KEYBOARD_REPORTER_LEN);
    
    usb_hid_keyboard_report_t release = {0};
    release.kind = 0x1;
    fhid_send_data(g_usb_keyscan_hid_index, (char *)&release, USB_KEYBOARD_REPORTER_LEN);
    
    return 1;
}

/**
 * @brief 发送长按左键命令
 * @return 1 成功，0 失败
 */
int leftsend(void)
{
    usb_hid_keyboard_report_t left_key = {0};
    left_key.kind = 0x1;
    left_key.special_key = 0x00;
    left_key.reversed = 0;
    left_key.key[0] = 0x50;  // 左箭头
    fhid_send_data(g_usb_keyscan_hid_index, (char *)&left_key, USB_KEYBOARD_REPORTER_LEN);
    
    return 1;
}

/**
 * @brief 发送右键命令
 * @return 1 成功，0 失败
 */
int rightsend(void)
{
    usb_hid_keyboard_report_t right_key = {0};
    right_key.kind = 0x1;
    right_key.special_key = 0x00;
    right_key.reversed = 0;
    right_key.key[0] = 0x4F;  // 右箭头
    fhid_send_data(g_usb_keyscan_hid_index, (char *)&right_key, USB_KEYBOARD_REPORTER_LEN);
    
    return 1;
}

/**
 * @brief 发送按键释放命令
 * @return 1 成功，0 失败
 */
int release(void)
{
    // 先发送按键释放
    usb_hid_keyboard_report_t release_report = {0};
    release_report.kind = 0x1;
    fhid_send_data(g_usb_keyscan_hid_index, (char *)&release_report, USB_KEYBOARD_REPORTER_LEN);
    
    // 发送空格键
    usb_hid_keyboard_report_t space_report = {0};
    space_report.kind = 0x1;
    space_report.special_key = 0x00;
    space_report.reversed = 0;
    space_report.key[0] = 0x2C; 
    fhid_send_data(g_usb_keyscan_hid_index, (char *)&space_report, USB_KEYBOARD_REPORTER_LEN);
    
    // 再次发送释放命令，释放空格键
    usb_hid_keyboard_report_t final_release = {0};
    final_release.kind = 0x1;
    fhid_send_data(g_usb_keyscan_hid_index, (char *)&final_release, USB_KEYBOARD_REPORTER_LEN);
    
    return 1;
}