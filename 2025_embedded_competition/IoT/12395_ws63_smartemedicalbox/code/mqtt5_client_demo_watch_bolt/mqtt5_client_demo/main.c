#include "lwip/netifapi.h"
#include "wifi_hotspot.h"
#include "wifi_hotspot_config.h"
#include "td_base.h"
#include "td_type.h"
#include "stdlib.h"
#include "uart.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "soc_osal.h"
#include "mqtt_client.h"
#include "common_def.h"
#include "pinctrl.h"
#include "tcxo.h"
#include "osal_debug.h"
#include "MAX.h"
#include "algorithm.h"
#include "gpio.h"
#include "i2c.h"
#include "ssd1306_fonts.h"
#include "ssd1306.h"
#include <std_def.h>
#include "string.h"
#include "unistd.h"
#include "MQTTClient.h"
osEventFlagsId_t evt_id;   // EVENT id handle

#define WIFI_GOT_IP 0x00000001ul

#define WIFI_IFNAME_MAX_SIZE             16
#define WIFI_MAX_SSID_LEN                33
#define WIFI_SCAN_AP_LIMIT               64
#define WIFI_MAC_LEN                     6
#define WIFI_STA_SAMPLE_LOG              "[WIFI_STA_SAMPLE]"
#define WIFI_NOT_AVALLIABLE              0
#define WIFI_AVALIABE                    1
#define WIFI_GET_IP_MAX_COUNT            300

#define WIFI_TASK_PRIO                  (osPriority_t)(13)
#define WIFI_TASK_DURATION_MS           2000
#define WIFI_TASK_STACK_SIZE            0x1000
#define I2C_MASTER_ADDR                   0x0
#define I2C_SET_BAUDRATE                  400000
#define I2C_MASTER_PIN_MODE               2

#define I2C_TASK_STACK_SIZE               0x1000
#define I2C_TASK_DURATION_MS              500
#define I2C_TASK_PRIO                     (osPriority_t)(17)
bool button_pressed_1=false;
static td_void wifi_scan_state_changed(td_s32 state, td_s32 size);
static td_void wifi_connection_changed(td_s32 state, const wifi_linked_info_stru *info, td_s32 reason_code);
extern char get_message[512];
extern int spo2;
extern int hr;
wifi_event_stru wifi_event_cb = {
    .wifi_event_connection_changed      = wifi_connection_changed,
    .wifi_event_scan_state_changed      = wifi_scan_state_changed,
};

enum {
    WIFI_STA_SAMPLE_INIT = 0,       /* 0:初始态 */
    WIFI_STA_SAMPLE_SCANING,        /* 1:扫描中 */
    WIFI_STA_SAMPLE_SCAN_DONE,      /* 2:扫描完成 */
    WIFI_STA_SAMPLE_FOUND_TARGET,   /* 3:匹配到目标AP */
    WIFI_STA_SAMPLE_CONNECTING,     /* 4:连接中 */
    WIFI_STA_SAMPLE_CONNECT_DONE,   /* 5:关联成功 */
    WIFI_STA_SAMPLE_GET_IP,         /* 6:获取IP */
} wifi_state_enum;
extern char* datetime_watch; // 用于存储时间字符串，初始化为 NULL
extern bool datetime_watch_set;
char *time_os_watch="2025-07-09 15:30:20";
uint64_t count_before_get_ms;
 uint64_t count_after_get_ms;
 typedef struct {
    int year;
    int month;
    int day;
    int hour;
    int minute;
    int second;
} DateTime;

// 判断是否是闰年
bool is_leap_year(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

// 获取某年某月的天数
int get_days_in_month(int year, int month) {
    switch (month) {
        case 1: case 3: case 5: case 7: case 8: case 10: case 12:
            return 31;
        case 4: case 6: case 9: case 11:
            return 30;
        case 2:
            return is_leap_year(year) ? 29 : 28;
        default:
            return 0; // 无效月份
    }
}
int add_time_to_string(void) // 现在没有参数了
{
    // 直接访问全局变量 time_os_watch
    if (time_os_watch == NULL) {
        return -1;
    }

    DateTime dt;

    // 手动解析字符串
    // 直接访问全局变量 time_os_watch
    if (sscanf(time_os_watch, "%4d-%2d-%2d %2d:%2d:%2d",
               &dt.year, &dt.month, &dt.day,
               &dt.hour, &dt.minute, &dt.second) != 6) {
        return -1; // 解析失败
    }

    // 将毫秒转换为秒，并累加到现有秒数
    // 取整数秒：1900ms视为1s
    // 直接访问全局变量 count_after_get_ms
    dt.second += count_after_get_ms / 1000;

    // 处理进位：秒 -> 分 -> 时 -> 天 -> 月 -> 年
    while (dt.second >= 60) {
        dt.second -= 60;
        dt.minute++;
    }

    while (dt.minute >= 60) {
        dt.minute -= 60;
        dt.hour++;
    }

    while (dt.hour >= 24) {
        dt.hour -= 24;
        dt.day++;
    }

    while (true) {
        int days_in_current_month = get_days_in_month(dt.year, dt.month);
        if (dt.day <= days_in_current_month) {
            break; // 天数在当前月份范围内，停止循环
        }
        dt.day -= days_in_current_month;
        dt.month++;
        if (dt.month > 12) {
            dt.month = 1;
            dt.year++;
        }
    }

    // 重新格式化回字符串
    // snprintf 是安全的，因为它会限制写入的字符数
    // 确保 time_os_watch 指向的字符数组有足够的空间，至少 19 + 1 (null terminator) = 20 字节
    if (snprintf(time_os_watch, 20, "%04d-%02d-%02d %02d:%02d:%02d",
               dt.year, dt.month, dt.day,
               dt.hour, dt.minute, dt.second) < 19) {
        return -1; // 写入失败或缓冲区不足
    }

    return 0; // 成功
}

static void app_max_init_pin(void)
{
    uapi_gpio_init();
    uapi_pin_set_mode(GPIO_12, HAL_PIO_FUNC_GPIO); 
    uapi_pin_set_mode(GPIO_10, HAL_PIO_FUNC_GPIO); 
    uapi_gpio_set_dir(GPIO_12,GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(GPIO_10,GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(GPIO_12,GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(GPIO_10,GPIO_LEVEL_HIGH);

}
void draw_health_data(int hr_1, int spo2_1) {
     char buffer[20]; // 用于存储转换后的字符串
    uint8_t text_line_height = 10; // 假设 Font_7x10 的行高为10像素

    // 小图标数据 (静态局部变量，只初始化一次)
    // 示例：一个3x3的方块图标
    // 如果您有实际的图标数据，请替换它。
    // 这是一个3像素宽，3像素高的图标，以列主序存储，每列一个字节。
    static const uint8_t SMALL_ICON_BMP[] = {
        0x07, // 第一列 (0b00000111)
        0x07, // 第二列 (0b00000111)
        0x07  // 第三列 (0b00000111)
    };
    // 图标的宽度和高度也可以定义为常量，但为了完全在函数内操作，
    // 我们在绘制时直接使用字面值，或者在函数内部再定义一个const变量
    const uint8_t SMALL_ICON_WIDTH = 3;
    const uint8_t SMALL_ICON_HEIGHT = 3;


    // 清空屏幕
    ssd1306_Fill(Black);

    // 第一行: HUAWEI
    ssd1306_SetCursor(0, 0); // 设置光标到屏幕左上角 (X, Y)
    ssd1306_DrawString("HUAWEI", Font_7x10, White);

    // 第二行: HR:xx
    ssd1306_SetCursor(0, text_line_height * 1 + 5); // 设置光标到第二行 (根据字体高度调整，加5像素是为了行间距)
    sprintf(buffer, "HR:%d", hr_1);
    ssd1306_DrawString(buffer, Font_7x10, White);

    // 第三行: SpO2:xx
    ssd1306_SetCursor(0, text_line_height * 2 + 10); // 设置光标到第三行
    sprintf(buffer, "SpO2:%d", spo2_1);
    ssd1306_DrawString(buffer, Font_7x10, White);

    // 第四行: release 1 for time
    ssd1306_SetCursor(0, text_line_height * 3 + 15); // 设置光标到第四行
    ssd1306_DrawString("release 1 for time", Font_7x10, White);

    // 在右边添加小图标
    // 计算图标的X坐标，使其尽可能靠右
    uint8_t icon_x = SSD1306_WIDTH - SMALL_ICON_WIDTH - 5; // 距离右边缘5像素
    // 计算图标的Y坐标，使其与第四行文字的中间对齐
    uint8_t icon_y = text_line_height * 3 + 15 + (text_line_height - SMALL_ICON_HEIGHT) / 2;

    // 绘制小图标
    for (uint8_t col = 0; col < SMALL_ICON_WIDTH; col++) {
        uint8_t col_byte = SMALL_ICON_BMP[col];
        for (uint8_t row_in_byte = 0; row_in_byte < 8; row_in_byte++) {
            // 只绘制图标实际高度内的像素
            if (row_in_byte < SMALL_ICON_HEIGHT) {
                if ((col_byte >> row_in_byte) & 0x01) {
                    ssd1306_DrawPixel(icon_x + col, icon_y + row_in_byte, White);
                } else {
                    // 如果图标数据中是0，也可以选择绘制黑色，或者不绘制（透明效果）
                    ssd1306_DrawPixel(icon_x + col, icon_y + row_in_byte, Black);
                }
            }
        }
    }

    // 更新屏幕显示
    ssd1306_UpdateScreen();
}
void update_oled_time_display(char *time_os_watch_1)
 {
    char date_buf[11];  // "YYYY-MM-DD\0"
    char time_buf[9];   // "HH:MM:SS\0"
    char year_buf[5];   // "YYYY\0"
    char month_day_buf[6]; // "MM-DD\0"
    ssd1306_Fill(Black);
    if (time_os_watch_1 != NULL) {
        strncpy(date_buf, time_os_watch_1, 10);
        date_buf[10] = '\0';
        strncpy(time_buf, time_os_watch_1 + 11, 8); // 从第11个字符（索引11）开始复制
        time_buf[8] = '\0';
        strncpy(year_buf, time_os_watch_1, 4);
        year_buf[4] = '\0';
        strncpy(month_day_buf, time_os_watch_1 + 5, 5); // MM-DD
        month_day_buf[5] = '\0';
        ssd1306_SetCursor(0, 0); // 顶部左侧
        ssd1306_DrawString(year_buf, Font_7x10, White); // Font_7x10 只是示例，请根据实际字体调整)
        ssd1306_SetCursor(0, 12); // 假设字体高度为10像素，留2像素间距
        ssd1306_DrawString(month_day_buf, Font_7x10, White);
        ssd1306_SetCursor(0, 30); // 暂时靠左显示，实际需根据字体居中
        ssd1306_DrawString(time_buf, Font_11x18, White); // Font_11x18 只是示例，请根据实际字体调整

    } 
    // --- 绘制底部提示信息 ---
    // 提示信息通常放在底部，用较小字体
    char* menu_prompt = "Press 1 for Menu";
    // 计算居中位置
    // int prompt_str_width = strlen(menu_prompt) * Font_7x10.FontWidth;
    // ssd1306_SetCursor((SSD1306_WIDTH - prompt_str_width) / 2, SSD1306_HEIGHT - Font_7x10.FontHeight - 2); // 底部居中
    ssd1306_SetCursor(0, 54); // 暂时靠左显示，实际需根据字体居中
    ssd1306_DrawString(menu_prompt, Font_7x10, White);
    ssd1306_UpdateScreen();
}
void set_global_time_os_watch(const char* new_value)
 {
    if (time_os_watch != NULL) {
        osal_vfree(time_os_watch);
        time_os_watch = NULL;
    }
    if (new_value != NULL) {
        size_t len = strlen(new_value);
        time_os_watch = (char*)osal_vmalloc(len + 1);
        if (time_os_watch != NULL) {
            strncpy(time_os_watch, new_value,1000);
        } else {
            printf("Error: Failed to allocate memory for time_os_watch!\n");
        }
    }
}
void update_device_time(void) {
    // 检查 datetime_watch_set 标志
    // 这是确保 datetime_watch 指向有效数据且已更新的关键
    if (datetime_watch_set) {
        if (datetime_watch != NULL) {
            printf("设备时间更新函数：检测到新的时间设置：%s\n", datetime_watch);
            int year, month, day, hour, minute, second;
            if (sscanf(datetime_watch, "%d-%d-%d %d:%d:%d",
                       &year, &month, &day, &hour, &minute, &second) == 6) {
                printf("解析出的时间：年=%d, 月=%d, 日=%d, 时=%d, 分=%d, 秒=%d\n",
                       year, month, day, hour, minute, second);
                 char temp_time_str[20];
                snprintf(temp_time_str, sizeof(temp_time_str), "%04d-%02d-%02d %02d:%02d:%02d",
                         year, month, day, hour, minute, second);
                set_global_time_os_watch(temp_time_str);
            } else {
                printf("错误：无法解析时间字符串：%s\n", datetime_watch);
            }
            printf("datetime_watch 已使用，标志已重置为 false。\n");
        } else {
            // datetime_watch_set 为 true 但 datetime_watch 为 NULL，这表示有错误发生
            printf("警告datetime_watch_set 为 true但 datetime_watch 为 NULL\n");
        }
    } else {
        printf("设备时间更新函数：没有新的时间设置。\n");
    }
}
static void app_i2c_init_pin(void)
{
    /* I2C pinmux. */
    uapi_pin_set_mode(15, I2C_MASTER_PIN_MODE);
    uapi_pin_set_mode(16, I2C_MASTER_PIN_MODE);       
    uapi_pin_set_pull(15, PIN_PULL_TYPE_UP);
    uapi_pin_set_pull(16, PIN_PULL_TYPE_UP);
}


static td_u8 g_wifi_state = WIFI_STA_SAMPLE_INIT;

/*****************************************************************************
  STA 扫描事件回调函数
*****************************************************************************/
static td_void wifi_scan_state_changed(td_s32 state, td_s32 size)
{
    UNUSED(state);
    UNUSED(size);
    PRINT("%s::Scan done!.\r\n", WIFI_STA_SAMPLE_LOG);
    g_wifi_state = WIFI_STA_SAMPLE_SCAN_DONE;
    return;
}

/*****************************************************************************
  STA 关联事件回调函数
*****************************************************************************/
static td_void wifi_connection_changed(td_s32 state, const wifi_linked_info_stru *info, td_s32 reason_code)
{
    UNUSED(info);
    UNUSED(reason_code);

    if (state == WIFI_NOT_AVALLIABLE) {
        PRINT("%s::Connect fail!. try agin !\r\n", WIFI_STA_SAMPLE_LOG);
        g_wifi_state = WIFI_STA_SAMPLE_INIT;
    } else {
        PRINT("%s::Connect succ!.\r\n", WIFI_STA_SAMPLE_LOG);
        g_wifi_state = WIFI_STA_SAMPLE_CONNECT_DONE;
    }
}

/*****************************************************************************
  STA 匹配目标AP
*****************************************************************************/
td_s32 example_get_match_network(wifi_sta_config_stru *expected_bss)
{
    td_s32  ret;
    td_u32  num = 64; /* 64:扫描到的Wi-Fi网络数量 */
    td_char expected_ssid[] = "HONOR 90";
    td_char key[] = "koishi514"; /* 待连接的网络接入密码 */
    td_bool find_ap = TD_FALSE;
    td_u8   bss_index;
    /* 获取扫描结果 */
    td_u32 scan_len = sizeof(wifi_scan_info_stru) * WIFI_SCAN_AP_LIMIT;
    wifi_scan_info_stru *result = osal_kmalloc(scan_len, OSAL_GFP_ATOMIC);
    if (result == TD_NULL) {
        return -1;
    }
    memset_s(result, scan_len, 0, scan_len);
    ret = wifi_sta_get_scan_info(result, &num);
    if (ret != 0) {
        osal_kfree(result);
        return -1;
    }
    /* 筛选扫描到的Wi-Fi网络，选择待连接的网络 */
    for (bss_index = 0; bss_index < num; bss_index ++) {
        if (strlen(expected_ssid) == strlen(result[bss_index].ssid)) {
            if (memcmp(expected_ssid, result[bss_index].ssid, strlen(expected_ssid)) == 0) {
                find_ap = TD_TRUE;
                break;
            }
        }
    }
    /* 未找到待连接AP,可以继续尝试扫描或者退出 */
    if (find_ap == TD_FALSE) {
        osal_kfree(result);
        return -1;
    }
    /* 找到网络后复制网络信息和接入密码 */
    if (memcpy_s(expected_bss->ssid, WIFI_MAX_SSID_LEN, expected_ssid, strlen(expected_ssid)) != 0) {
        osal_kfree(result);
        return -1;
    }
    if (memcpy_s(expected_bss->bssid, WIFI_MAC_LEN, result[bss_index].bssid, WIFI_MAC_LEN) != 0) {
        osal_kfree(result);
        return -1;
    }
    expected_bss->security_type = result[bss_index].security_type;
    if (memcpy_s(expected_bss->pre_shared_key, WIFI_MAX_SSID_LEN, key, strlen(key)) != 0) {
        osal_kfree(result);
        return -1;
    }
    expected_bss->ip_type = 1; /* 1：IP类型为动态DHCP获取 */
    osal_kfree(result);
    return 0;
}

/*****************************************************************************
  STA 关联状态查询
*****************************************************************************/
td_bool example_check_connect_status(td_void)
{
    td_u8 index;
    wifi_linked_info_stru wifi_status;
    /* 获取网络连接状态，共查询5次，每次间隔500ms */
    for (index = 0; index < 5; index ++) {
        (void)osDelay(50); /* 50: 延时500ms */
        memset_s(&wifi_status, sizeof(wifi_linked_info_stru), 0, sizeof(wifi_linked_info_stru));
        if (wifi_sta_get_ap_info(&wifi_status) != 0) {
            continue;
        }
        if (wifi_status.conn_state == 1) {
            return 0; /* 连接成功退出循环 */
        }
    }
    return -1;
}

/*****************************************************************************
  STA DHCP状态查询
*****************************************************************************/
td_bool example_check_dhcp_status(struct netif *netif_p, td_u32 *wait_count)
{
    if ((ip_addr_isany(&(netif_p->ip_addr)) == 0) && (*wait_count <= WIFI_GET_IP_MAX_COUNT)) {
        /* DHCP成功 */
        PRINT("%s::STA DHCP success.\r\n", WIFI_STA_SAMPLE_LOG);
        return 0;
    }

    if (*wait_count > WIFI_GET_IP_MAX_COUNT) {
        PRINT("%s::STA DHCP timeout, try again !.\r\n", WIFI_STA_SAMPLE_LOG);
        *wait_count = 0;
        g_wifi_state = WIFI_STA_SAMPLE_INIT;
    }
    return -1;
}

td_s32 example_sta_function(td_void)
{
    td_char ifname[WIFI_IFNAME_MAX_SIZE + 1] = "wlan0"; /* 创建的STA接口名 */
    wifi_sta_config_stru expected_bss = {0}; /* 连接请求信息 */
    struct netif *netif_p = TD_NULL;
    td_u32 wait_count = 0;

    /* 创建STA接口 */
    if (wifi_sta_enable() != 0) {
        return -1;
    }
    PRINT("%s::STA enable succ.\r\n", WIFI_STA_SAMPLE_LOG);

    do {
        (void)osDelay(1); /* 1: 等待10ms后判断状态 */
        if (g_wifi_state == WIFI_STA_SAMPLE_INIT) {
            PRINT("%s::Scan start!\r\n", WIFI_STA_SAMPLE_LOG);
            g_wifi_state = WIFI_STA_SAMPLE_SCANING;
            /* 启动STA扫描 */
            if (wifi_sta_scan() != 0) {
                g_wifi_state = WIFI_STA_SAMPLE_INIT;
                continue;
            }
        } else if (g_wifi_state == WIFI_STA_SAMPLE_SCAN_DONE) {
            /* 获取待连接的网络 */
            if (example_get_match_network(&expected_bss) != 0) {
                PRINT("%s::Do not find AP, try again !\r\n", WIFI_STA_SAMPLE_LOG);
                g_wifi_state = WIFI_STA_SAMPLE_INIT;
                continue;
            }
            g_wifi_state = WIFI_STA_SAMPLE_FOUND_TARGET;
        } else if (g_wifi_state == WIFI_STA_SAMPLE_FOUND_TARGET) {
            PRINT("%s::Connect start.\r\n", WIFI_STA_SAMPLE_LOG);
            g_wifi_state = WIFI_STA_SAMPLE_CONNECTING;
            /* 启动连接 */
            if (wifi_sta_connect(&expected_bss) != 0) {
                g_wifi_state = WIFI_STA_SAMPLE_INIT;
                continue;
            }
        } else if (g_wifi_state == WIFI_STA_SAMPLE_CONNECT_DONE) {
            PRINT("%s::DHCP start.\r\n", WIFI_STA_SAMPLE_LOG);
            g_wifi_state = WIFI_STA_SAMPLE_GET_IP;
            netif_p = netifapi_netif_find(ifname);
            if (netif_p == TD_NULL || netifapi_dhcp_start(netif_p) != 0) {
                PRINT("%s::find netif or start DHCP fail, try again !\r\n", WIFI_STA_SAMPLE_LOG);
                g_wifi_state = WIFI_STA_SAMPLE_INIT;
                continue;
            }
        } else if (g_wifi_state == WIFI_STA_SAMPLE_GET_IP) {
            if (example_check_dhcp_status(netif_p, &wait_count) == 0) {
                osEventFlagsSet(evt_id, WIFI_GOT_IP);
                break;
            }
            wait_count++;
        }
    } while (1);

    return 0;
}

int sta_sample_init(void *param)
{
    param = param;

    /* 注册事件回调 */
    if (wifi_register_event_cb(&wifi_event_cb) != 0) {
        PRINT("%s::wifi_event_cb register fail.\r\n", WIFI_STA_SAMPLE_LOG);
        return -1;
    }
    PRINT("%s::wifi_event_cb register succ.\r\n", WIFI_STA_SAMPLE_LOG);

    /* 等待wifi初始化完成 */
    while (wifi_is_wifi_inited() == 0) {
        (void)osDelay(10); /* 1: 等待100ms后判断状态 */
    }
    PRINT("%s::wifi init succ.\r\n", WIFI_STA_SAMPLE_LOG);

    if (example_sta_function() != 0) {
        PRINT("%s::example_sta_function fail.\r\n", WIFI_STA_SAMPLE_LOG);
        return -1;
    }
    osEventFlagsWait(evt_id, WIFI_GOT_IP, osFlagsWaitAny, osWaitForever);
    mqtt_client_init();


    uint32_t baudrate = I2C_SET_BAUDRATE;
    uint8_t hscode = I2C_MASTER_ADDR;

    /* I2C master init config. */

    app_i2c_init_pin();
    uapi_i2c_master_init(1, baudrate, hscode);
 
        uapi_pin_set_mode(2, HAL_PIO_FUNC_GPIO);
    gpio_select_core(2, CORES_APPS_CORE);
    uapi_gpio_set_dir(2, GPIO_DIRECTION_INPUT);
    uapi_pin_set_pull(2, PIN_PULL_TYPE_UP);
       uapi_pin_set_mode(3, HAL_PIO_FUNC_GPIO);
    gpio_select_core(3, CORES_APPS_CORE);
    uapi_gpio_set_dir(3, GPIO_DIRECTION_INPUT);
    uapi_pin_set_pull(3, PIN_PULL_TYPE_UP);

    ssd1306_Init();
    ssd1306_Fill(Black);
    ssd1306_SetCursor(0, 0);
    ssd1306_SetCursor(0, 0);
    ssd1306_DrawString("Time N/A", Font_7x10, White);
    ssd1306_SetCursor(0, 12);
    ssd1306_DrawString("Waiting MQTT", Font_7x10, White);
    count_after_get_ms = uapi_tcxo_get_ms();
    ssd1306_UpdateScreen();
    osal_msleep(20*I2C_TASK_DURATION_MS);
     
    app_max_init_pin();
    MAX_Init();
    while (1)
    {  
     
     osal_printk("get %s",get_message);
       osal_printk("get %d",hal_gpio_get_inval(2));
     osal_printk("get %d\n",hal_gpio_get_inval(3));
       if(hal_gpio_get_inval(2)==0&&hr!=200)
       {
        pub_hr_sp(hr,spo2);
        while (1)
        {
            draw_health_data(hr,spo2);
            osal_msleep(I2C_TASK_DURATION_MS);
            if(hal_gpio_get_inval(2)!=0)
            {
                break;
            }
        }
        
       }
       
        PRINT("kai shi xun huan");
        osal_msleep(I2C_TASK_DURATION_MS);
        set_time();
         char date_buf[11];  // "YYYY-MM-DD\0"
    char time_buf[9];   // "HH:MM:SS\0"
    char year_buf[5];   // "YYYY\0"
    char month_day_buf[6]; // "MM-DD\0"
    ssd1306_Fill(Black);
    if (datetime_watch != NULL) {
        strncpy(date_buf, datetime_watch, 10);
        date_buf[10] = '\0';
        strncpy(time_buf, datetime_watch + 11, 8); // 从第11个字符（索引11）开始复制
        time_buf[8] = '\0';
        strncpy(year_buf, datetime_watch, 4);
        year_buf[4] = '\0';
        strncpy(month_day_buf, datetime_watch + 5, 5); // MM-DD
        month_day_buf[5] = '\0';
        ssd1306_SetCursor(0, 0); // 顶部左侧
        ssd1306_DrawString(year_buf, Font_7x10, White); // Font_7x10 只是示例，请根据实际字体调整)
         PRINT("%s::example_sta_function fail.\r\n", year_buf);
        ssd1306_SetCursor(0, 12); // 假设字体高度为10像素，留2像素间距
        ssd1306_DrawString(month_day_buf, Font_7x10, White);
         PRINT("%s::example_sta_function fail.\r\n", month_day_buf);
        ssd1306_SetCursor(0, 30); // 暂时靠左显示，实际需根据字体居中
        ssd1306_DrawString(time_buf, Font_11x18, White); // Font_11x18 只是示例，请根据实际字体调整
         PRINT("%s::example_sta_function fail.\r\n", WIFI_STA_SAMPLE_LOG);
         returndatetime(datetime_watch);
    } 
    else{
        PRINT("shi jian mei you huo qu");
    }
    char* menu_prompt = "Press 1 for Menu";
    ssd1306_SetCursor(0, 54); 
    ssd1306_DrawString(menu_prompt, Font_7x10, White);
    ssd1306_UpdateScreen();
        (void)osDelay(100);
       
    }
    
}

static void sta_sample_entry(void)
{
    evt_id = osEventFlagsNew(NULL); 
    
    osThreadAttr_t attr;
    attr.name       = "sta_sample_task";
    attr.attr_bits  = 0U;
    attr.cb_mem     = NULL;
    attr.cb_size    = 0U;
    attr.stack_mem  = NULL;
    attr.stack_size = WIFI_TASK_STACK_SIZE;
    attr.priority   = WIFI_TASK_PRIO;
    if (osThreadNew((osThreadFunc_t)sta_sample_init, NULL, &attr) == NULL) {
        PRINT("%s::Create sta_sample_task fail.\r\n", WIFI_STA_SAMPLE_LOG);
    }
    PRINT("%s::Create sta_sample_task succ.\r\n", WIFI_STA_SAMPLE_LOG);
}

/* Run the sta_sample_task. */
app_run(sta_sample_entry);