/**
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2022-2023. All rights reserved.
 *
 * Description: Application core main function for standard \n
 *
 * History: \n
 * 2022-07-27, Create file. \n
 */
#include"hal_gpio.h"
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
#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "hal_gpio.h"
#include "systick.h"
#include "watchdog.h"
#include "common_def.h"
#include "pinctrl.h"
#include "pwm.h"
#include "tcxo.h"
#include "soc_osal.h"
#include "pinctrl.h"
#include "pinctrl.h"
#include "soc_osal.h"
#include "gpio.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include <std_def.h>
#include "soc_osal.h"
#include "stdlib.h"
#include "string.h"
#include "unistd.h"
#include "td_base.h"
#include "td_type.h"
#include "MQTTClient.h"
#include "mqtt_client.h"
#include "MQTTClient.h" 
#include "MQTTClientPersistence.h" 
#include "osal_debug.h" 
#include "MQTTClient.h" 
#include "los_memory.h" 
#include "los_task.h" 

osEventFlagsId_t evt_id;   // EVENT id handle
#include <string.h> // For sscanf
#define BASE_YEAR 2025
#define BASE_MONTH 1
#define BASE_DAY 1
#define BASE_HOUR 0
#define BASE_MINUTE 0
#define BASE_SECOND 0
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


#define COUNT 20
#define SG92R_TASK_STACK_SIZE 0x1000
#define SG92R_TASK_PRIO 17
#define SG92R_TASK_PRIO2 24
#define BSP_SG92R 6
#define BSP_SG92R2 3
#define BSP_SG92R3 7
#define FREQ_TIME 20000
extern char Messge_Recieved[10];
char Command_get[2];
int is_leap(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

// 获取某年某月的天数
int get_days_in_month(int year, int month) {
    int days_in_month[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && is_leap(year)) {
        return 29;
    }
    return days_in_month[month];
}
long long datetime_to_seconds_from_base(const char *datetime_str)
 {
     int year, month, day, hour, minute, second;

    // 解析字符串
    if (sscanf(datetime_str, "%d-%d-%d %d:%d:%d",
               &year, &month, &day, &hour, &minute, &second) != 6) {
      //  fprintf(stderr, "Error: Invalid datetime string format.\n");
        return -1; // 返回错误码
    }

    long long total_seconds = 0;
    int i;

    // 计算天数差
    long long days_diff = 0;

    if (year >= BASE_YEAR) {
        // 从基准年到目标年之间的完整年份的天数
        for (i = BASE_YEAR; i < year; i++) {
            days_diff += (is_leap(i) ? 366 : 365);
        }

        // 目标年内，从基准月到目标月前一个月的完整月份天数
        for (i = BASE_MONTH; i < month; i++) {
            days_diff += get_days_in_month(year, i);
        }

        // 目标月内，从基准日到目标日的天数
        days_diff += (day - BASE_DAY);

        // 如果月份小于基准月份，需要减去多余的天数
        if (month < BASE_MONTH) {
            days_diff -= get_days_in_month(year, BASE_MONTH); // 减去基准月的天数
            // 需要更复杂的调整，或者从较早的年份开始计算
            // 简单起见，这里假设通常是向前计算
        }

    } else { // 目标年份早于基准年份
        // 从目标年到基准年前一年的完整年份的天数（负数）
        for (i = BASE_YEAR - 1; i >= year; i--) {
            days_diff -= (is_leap(i) ? 366 : 365);
        }

        // 目标年内，从目标月到基准月前一个月的完整月份天数 (负数)
        for (i = BASE_MONTH - 1; i >= month; i--) { // 从大月到小月计算
             days_diff -= get_days_in_month(year, i);
        }

        // 目标月内，从目标日到基准日的天数 (负数)
        days_diff -= (BASE_DAY - day);

         // 如果月份大于基准月份，需要减去多余的天数
        if (month > BASE_MONTH) {
            days_diff += get_days_in_month(year, month); // 加上当前月的天数
            // 同样，需要更复杂的调整
        }
    }

    // 将天数差转换为秒
    total_seconds = days_diff * 24 * 60 * 60;

    // 加上小时、分钟、秒的差值
    total_seconds += (long long)(hour - BASE_HOUR) * 3600;
    total_seconds += (long long)(minute - BASE_MINUTE) * 60;
    total_seconds += (long long)(second - BASE_SECOND);

    return total_seconds;
}

int compareDateTimeStrings(const char *time_str1, const char *time_str2) {
    struct tm tm1, tm2;
    time_t t1, t2;
    if (strptime(time_str1, "%Y-%m-%d %H:%M:%S", &tm1) == NULL) {
      //  fprintf(stderr, "Error parsing time_str1: %s\n", time_str1);
        return 0; // 或者返回一个错误码
    }

    // 将第二个字符串解析为tm结构
    if (strptime(time_str2, "%Y-%m-%d %H:%M:%S", &tm2) == NULL) {
       // fprintf(stderr, "Error parsing time_str2: %s\n", time_str2);
        return 0; // 或者返回一个错误码
    }

    // 将tm结构转换为time_t (自纪元以来的秒数)
    t1 = mktime(&tm1);
    t2 = mktime(&tm2);

    // 检查mktime是否成功（通常返回-1表示错误）
    if (t1 == (time_t)-1 || t2 == (time_t)-1) {
      //  fprintf(stderr, "Error converting to time_t for comparison.\n");
        return 0; // 或者返回一个错误码
    }

    // 比较time_t值
    if (t1 < t2) {
        return -1;
    } else if (t1 > t2) {
        return 1;
    } else {
        return 0;
    }
}
void SetAngle(unsigned int duty)
{
    unsigned int time = FREQ_TIME;

    uapi_gpio_set_val(BSP_SG92R, GPIO_LEVEL_HIGH);
    uapi_systick_delay_us(duty);
    uapi_gpio_set_val(BSP_SG92R, GPIO_LEVEL_LOW);
    uapi_systick_delay_us(time - duty);
}
void SetAngle2(unsigned int duty)
{
    unsigned int time = FREQ_TIME;
   uapi_gpio_set_val(BSP_SG92R2, GPIO_LEVEL_HIGH);
    uapi_systick_delay_us(duty);
    uapi_gpio_set_val(BSP_SG92R2, GPIO_LEVEL_LOW);
    uapi_systick_delay_us(time - duty);
}
void SetAngle3(unsigned int duty)
{
    unsigned int time = FREQ_TIME;
  
     uapi_gpio_set_val(BSP_SG92R3, GPIO_LEVEL_HIGH);
    uapi_systick_delay_us(duty);
    uapi_gpio_set_val(BSP_SG92R3, GPIO_LEVEL_LOW);
    uapi_systick_delay_us(time - duty);
}
void RegressMiddle(void)
{
    unsigned int angle = 1500;
    for (int i = 0; i < COUNT; i++) {
        SetAngle(angle);
    }
        osal_printk("RegressMiddle");
}

void EngineTurnRight(void)
{
    unsigned int angle = 500;
    for (int i = 0; i < COUNT; i++) {
        SetAngle(angle);
    }
  osal_printk("EngineTurnRight");
}


void EngineTurnLeft(void)
{
    unsigned int angle = 2500;
    for (int i = 0; i < COUNT; i++) {
        SetAngle(angle);
        
    }
    osal_printk("EngineTurnLeft");
}
void RegressMiddle2(void)
{
    unsigned int angle = 1500;
    for (int i = 0; i < COUNT; i++) {
        SetAngle2(angle);
    }
    osal_printk("RegressMiddle2");
}

void EngineTurnRight2(void)
{
    unsigned int angle = 500;
    for (int i = 0; i < COUNT; i++) {
        SetAngle2(angle);
    }
     osal_printk("EngineTurnRight2");
    
}
void EngineTurnLeft2(void)
{
    unsigned int angle = 2500;
    for (int i = 0; i < COUNT; i++) {
        SetAngle2(angle);
    }
 osal_printk("EngineTurnLeft2");
}

void RegressMiddle3(void)
{
    unsigned int angle = 1500;
    for (int i = 0; i < COUNT; i++) {
         SetAngle3(angle);
    }
    osal_printk("RegressMiddle3");
}

void EngineTurnRight3(void)
{
    unsigned int angle = 500;
    for (int i = 0; i < COUNT; i++) {
        SetAngle3(angle);
    }
    osal_printk("EngineTurnRight3");

}


void EngineTurnLeft3(void)
{
    unsigned int angle = 2500;
    for (int i = 0; i < COUNT; i++) {
        SetAngle3(angle);
    }
   osal_printk("EngineTurnLeft30");
}
void process_servo_command(const char *command_str)
{
    // 首先检查 command_str 是否为 NULL，以避免空指针解引用
    if (command_str == NULL) {
        osal_printk("Error: Received NULL command string.\n");
        return;
    }

    // 舵机1 (BSP_SG92R) 的命令
    if (strcmp(command_str, "1r") == 0) {
        osal_printk("Command recognized: Servo 1 Turn Right.\n");
         EngineTurnLeft();
    } else if (strcmp(command_str, "1s") == 0) {
        osal_printk("Command recognized: Servo 1 Regress Middle.\n");
        RegressMiddle();
    } else if (strcmp(command_str, "1l") == 0) {
        osal_printk("Command recognized: Servo 1 Turn Left.\n");
       
        EngineTurnRight();
    }
    // 舵机2 (BSP_SG92R2) 的命令
    else if (strcmp(command_str, "2r") == 0) {
        osal_printk("Command recognized: Servo 2 Turn Right.\n");
        EngineTurnRight2();
    } else if (strcmp(command_str, "2s") == 0) {
        osal_printk("Command recognized: Servo 2 Regress Middle.\n");
        RegressMiddle2();
    } else if (strcmp(command_str, "2l") == 0) {
        osal_printk("Command recognized: Servo 2 Turn Left.\n");
        EngineTurnLeft2();
    }
    // 舵机3 (BSP_SG92R3) 的命令
    else if (strcmp(command_str, "3r") == 0) {
        osal_printk("Command recognized: Servo 3 Turn Right.\n");
        EngineTurnRight3();
    } else if (strcmp(command_str, "3s") == 0) {
        osal_printk("Command recognized: Servo 3 Regress Middle.\n");
        RegressMiddle3();
    } else if (strcmp(command_str, "3l") == 0) {
        osal_printk("Command recognized: Servo 3 Turn Left.\n");
        EngineTurnLeft3();
    }
    // 如果不是以上九个命令之一
    else {
        osal_printk("Unknown command received: %s\n", command_str);
    }
}
void S92RInit(void)
{
    uapi_pin_set_mode(BSP_SG92R, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(BSP_SG92R, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(BSP_SG92R, GPIO_LEVEL_LOW);
}
void S92RInit2(void)
{

    uapi_pin_set_mode(BSP_SG92R2, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(BSP_SG92R2, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(BSP_SG92R2, GPIO_LEVEL_LOW);
}
void S92RInit3(void)
{
    uapi_pin_set_mode(BSP_SG92R3, HAL_PIO_FUNC_GPIO); // 或者其他适合您硬件的模式
    uapi_gpio_set_dir(BSP_SG92R3, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(BSP_SG92R3, GPIO_LEVEL_LOW);
}

static td_void wifi_scan_state_changed(td_s32 state, td_s32 size);
static td_void wifi_connection_changed(td_s32 state, const wifi_linked_info_stru *info, td_s32 reason_code);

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
    S92RInit();
    S92RInit2();
    S92RInit3();
     uapi_pin_set_mode(8, HAL_PIO_FUNC_GPIO);
    gpio_select_core(8, CORES_APPS_CORE);
    uapi_gpio_set_dir(8, GPIO_DIRECTION_INPUT);
    uapi_pin_set_pull(8, PIN_PULL_TYPE_UP);
       uapi_pin_set_mode(9, HAL_PIO_FUNC_GPIO);
    gpio_select_core(9, CORES_APPS_CORE);
    uapi_gpio_set_dir(9, GPIO_DIRECTION_INPUT);
    uapi_pin_set_pull(9, PIN_PULL_TYPE_UP);
           uapi_pin_set_mode(10, HAL_PIO_FUNC_GPIO);
    gpio_select_core(10, CORES_APPS_CORE);
    uapi_gpio_set_dir(10, GPIO_DIRECTION_INPUT);
    uapi_pin_set_pull(10, PIN_PULL_TYPE_UP);
           uapi_pin_set_mode(11, HAL_PIO_FUNC_GPIO);
    gpio_select_core(11, CORES_APPS_CORE);
    uapi_gpio_set_dir(11, GPIO_DIRECTION_INPUT);
    uapi_pin_set_pull(11, PIN_PULL_TYPE_UP);
           uapi_pin_set_mode(12, HAL_PIO_FUNC_GPIO);
    gpio_select_core(12, CORES_APPS_CORE);
    uapi_gpio_set_dir(12, GPIO_DIRECTION_INPUT);
    uapi_pin_set_pull(12, PIN_PULL_TYPE_UP);
           uapi_pin_set_mode(13, HAL_PIO_FUNC_GPIO);
    gpio_select_core(13, CORES_APPS_CORE);
    uapi_gpio_set_dir(13, GPIO_DIRECTION_INPUT);
    uapi_pin_set_pull(13, PIN_PULL_TYPE_UP);
    while(1)
      {
        
        
    osal_printk("get %d",hal_gpio_get_inval(13));
     osal_printk("get %d\n",hal_gpio_get_inval(8));
     osal_printk("get %d",hal_gpio_get_inval(9));
     osal_printk("get %d\n",hal_gpio_get_inval(10));
     osal_printk("get %d",hal_gpio_get_inval(11));
     osal_printk("get %d\n",hal_gpio_get_inval(12));
     osal_msleep(2000);
    // EngineTurnLeft2();
     //EngineTurnLeft3();
    // EngineTurnLeft();
    Command_get[0]=Messge_Recieved[0];
    Command_get[1]=Messge_Recieved[1];
     osal_printk("get %s\n",Command_get);
     process_servo_command(Command_get);
         Command_get[0]='\0';
    Command_get[1]='\0';
    for(int chsgadjks=0;chsgadjks<=9;chsgadjks++)
    {
       Messge_Recieved[chsgadjks]='\0';
    }
     get_time_();
     }
    return 0;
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