#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h> 

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "hi_time.h"
#include "hi_pwm.h"
#include "hi_uart.h"
#include "iot_uart.h"
#include "lwip/sockets.h"
#include "lwip/netifapi.h"
#include "hi_wifi_api.h"
#include "wifi_device.h"
#include "lwip/inet.h"
#include "hi_task.h"
#include "lwip/ip_addr.h"

// 小车状态
typedef enum {
    CAR_NORMAL_STATUS,        // 正常状态
    CAR_STOP_STATUS,          // 停车状态
    CAR_OBSTACLE_STATUS,      // 检测到障碍物
    CAR_UDP_COMMAND_STATUS,   // UDP命令状态
    CAR_UART_COMMAND_STATUS   // UART命令状态
} CarStatus;

// 系统功能
typedef enum {
    FUNC_MOTOR = 0x01,        // 电机控制
    FUNC_ULTRASONIC = 0x02,   // 超声波
    FUNC_UART = 0x04,         // UART
    FUNC_WIFI = 0x08,         // WiFi
    FUNC_UDP = 0x10           // UDP
} SystemFunc;

// 全局变量
static CarStatus g_car_status = CAR_NORMAL_STATUS;
static uint8_t g_enabled_func = FUNC_MOTOR; // 默认只启用电机控制
static int g_wifi_connected = 0;
static int g_udp_socket = -1;
static int g_obstacle_detected = 0;         // 障碍物检测标志
static float g_obstacle_distance = 0.0f;    // 障碍物距离
static int    g_light_good = 1;             // 1=光线充足 0=不足
static uint32_t g_last_light_ms = 0;        // 最后一次收到 LIGHT:GOOD 时间

// 配置参数
#define GPIO_0    0 
#define GPIO_1    1

#define FREE_CPU_TIME_20MS      (20)
#define LEFT_PWM_GPIO    6  
#define LEFT_DIR_GPIO    7  
#define RIGHT_PWM_GPIO   10 
#define RIGHT_DIR_GPIO   2  
#define LEFT_STBY_GPIO   9  /* TB6612 A-side STBY */
#define RIGHT_STBY_GPIO  8  /* TB6612 B-side STBY */
#define ULTRASONIC_TRIG_PIN 11
#define ULTRASONIC_ECHO_PIN 12

#define LEFT_PWM_PORT     HI_PWM_PORT_PWM3
#define LEFT_DIR_PWM_PORT HI_PWM_PORT_PWM0
#define RIGHT_PWM_PORT    HI_PWM_PORT_PWM1
#define RIGHT_DIR_PWM_PORT HI_PWM_PORT_PWM2

#define FUNC_GPIO6_PWM3_OUT 5
#define FUNC_GPIO10_PWM1_OUT 5
#define FUNC_GPIO7_PWM0_OUT 5
#define FUNC_GPIO2_PWM2_OUT 5
#define GPIO_FUNC 0

#define PWM_FREQ 10000  
#define PWM_CLK_SOURCE_FREQUENCY 160000000 
#define PWM_FREQ_DIVISOR (PWM_CLK_SOURCE_FREQUENCY / PWM_FREQ)

#define SPEED_NORMAL 100
#define SPEED_SLOW   90
#define OBSTACLE_THRESHOLD 30.0f
#define UART_BUFF_SIZE 32

#define UDP_PORT 5566
#define UDP_BUFF_SIZE 64
#define LIGHT_GOOD_TIMEOUT_MS 3000   /* 若 3 秒内未收到 GOOD，则视为光线不足 */
#define WIFI_SSID "67"
#define WIFI_PASSWORD "123456789"
#define STATIC_IP "172.20.10.4"   // 固定本机 IP，与官方示例保持一致
#define ULTRASONIC_TIMEOUT_US 60000  // 60 ms timeout for ultrasonic wait

#define GPS_UART_IDX HI_UART_IDX_1
#define REPORT_PORT 5568
#define CONTROLLER_IP "172.20.10.2"   /* <<< 根据 [UDP] From 打印确认后填入 */

#if 0   // GPS 功能关闭，以下函数被排除
static double g_last_lat = 0.0;
static double g_last_lon = 0.0;
static int    g_gps_valid = 0;
#endif  // GPS 功能关闭

static struct sockaddr_in g_report_addr;
static int    g_report_addr_valid = 0;

// 函数前置声明
void car_stop(void);
void car_forward(int speed);
void car_backward(int speed);
void car_turn_left(int speed);
void car_turn_right(int speed);
float get_ultrasonic_distance(void);
int init_wifi(void);
int init_udp(void);
void handle_udp_command(char cmd);
void handle_uart_command(char cmd);
void RobotCarTask(void* param);

#if 0  // GPS 功能关闭，以下函数被排除
// 将 NMEA ddmm.mmmm 字符串转为十进制度数
static double nmea_to_decimal(const char *ddmm) {
    if (ddmm == NULL || strlen(ddmm) < 3) return 0.0;
    char degBuf[4] = {0};
    int len = (strchr(ddmm, '.') - ddmm) - 2; // 经或纬度的度部分长度: 2(for lat) or 3(for lon)
    strncpy(degBuf, ddmm, len);
    double deg = atof(degBuf);
    double min = atof(ddmm + len);
    return deg + min / 60.0;
}

static void process_gps_uart(void) {
    static char line[128] = {0};
    static int  idx = 0;
    char buf[64];
    int rlen = IoTUartRead(GPS_UART_IDX, buf, sizeof(buf));
    for (int i = 0; i < rlen; i++) {
        char c = buf[i];
        if (c == '\n' || c == '\r') {
            if (idx > 6) { // 可能是一行有效 NMEA
                line[idx] = '\0';
                if (strncmp(line, "$GPGGA", 6) == 0 || strncmp(line, "$GNRMC", 6) == 0 || strncmp(line, "$GPRMC", 6) == 0) {
                    /* 解析 GPGGA / GNRMC / GPRMC */
                    char *tokens[15] = {0};
                    int t = 0;
                    char *p = strtok(line, ",");
                    while (p && t < 15) {
                        tokens[t++] = p;
                        p = strtok(NULL, ",");
                    }
                    /* 对于 RMC 语句，经纬度字段从索引 3 开始；对于 GGA，从 2 开始 */
                    int idxLat = (strncmp(line, "$GPGGA", 6) == 0) ? 2 : 3;
                    int idxNS  = idxLat + 1;
                    int idxLon = idxLat + 2;
                    int idxEW  = idxLat + 3;

                    if (t > idxEW && tokens[idxLat] && tokens[idxNS] && tokens[idxLon] && tokens[idxEW]) {
                        double lat = nmea_to_decimal(tokens[idxLat]);
                        if (tokens[idxNS][0] == 'S') lat = -lat;
                        double lon = nmea_to_decimal(tokens[idxLon]);
                        if (tokens[idxEW][0] == 'W') lon = -lon;
                        g_last_lat = lat;
                        g_last_lon = lon;
                        g_gps_valid = 1;
                    }
                }
            }
            idx = 0; // 重置行缓冲
        } else {
            if (idx < (int)sizeof(line) - 1) {
                line[idx++] = c;
            } else {
                idx = 0; // overflow, reset
            }
        }
    }
}
#endif // GPS 功能关闭

// 当超声波触发时，将距离(cm)以简洁文本发给 3561，例如：ULTRA,23.4\n
static void send_obstacle_report(float dist) {
    if (!g_report_addr_valid) return;   // 尚未得到 3561 IP

    char payload[32];
    snprintf(payload, sizeof(payload), "ULTRA,%.1f\n", dist);
    sendto(g_udp_socket, payload, strlen(payload), 0,
           (struct sockaddr *)&g_report_addr, sizeof(g_report_addr));
}

// 电机控制函数
void set_gpio_output(unsigned int gpio, IotGpioValue value) {
    hi_io_set_func(gpio, GPIO_FUNC);
    IoTGpioSetDir(gpio, IOT_GPIO_DIR_OUT);
    IoTGpioSetOutputVal(gpio, value);
}

void set_gpio_pwm(unsigned int gpio, hi_pwm_port port, int duty_percent) {
    if (duty_percent > 100) duty_percent = 100;
    if (duty_percent < 0) duty_percent = 0;
    
    // Slow-decay 模式：占空比与速度成正比，高 duty → 高速度
    
    switch (gpio) {
        case 6:  hi_io_set_func(gpio, FUNC_GPIO6_PWM3_OUT); break;
        case 7:  hi_io_set_func(gpio, FUNC_GPIO7_PWM0_OUT); break;
        case 10: hi_io_set_func(gpio, FUNC_GPIO10_PWM1_OUT); break;
        case 2:  hi_io_set_func(gpio, FUNC_GPIO2_PWM2_OUT); break;
        default: return;
    }
    
    hi_u16 duty = (duty_percent * PWM_FREQ_DIVISOR) / 100;
    
    if (duty_percent == 0) {
        hi_pwm_stop(port);
    } else {
        hi_pwm_start(port, duty, PWM_FREQ_DIVISOR);
    }
}

void set_motor(unsigned int pwm_gpio, hi_pwm_port pwm_port, 
               unsigned int dir_gpio, hi_pwm_port dir_pwm_port, 
               int is_forward, int speed) {






                
    hi_io_set_func(pwm_gpio, GPIO_FUNC);
    hi_io_set_func(dir_gpio, GPIO_FUNC);
    IoTGpioSetDir(pwm_gpio, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(dir_gpio, IOT_GPIO_DIR_OUT);

    if (speed == 0) {
        /* 刹车 / 停止 */
        IoTGpioSetOutputVal(pwm_gpio, IOT_GPIO_VALUE0);
        IoTGpioSetOutputVal(dir_gpio, IOT_GPIO_VALUE0);
    } else {
        if (is_forward) {
            IoTGpioSetOutputVal(pwm_gpio, IOT_GPIO_VALUE0);
            IoTGpioSetOutputVal(dir_gpio, IOT_GPIO_VALUE1);
        } else {
            IoTGpioSetOutputVal(pwm_gpio, IOT_GPIO_VALUE1);
            IoTGpioSetOutputVal(dir_gpio, IOT_GPIO_VALUE0);
        }
    }
}

/* ------------------------------------------------------------------
 * TB6612 全 GPIO 控制：6/7/9 控左轮，10/2/8 控右轮
 *   使能脚 (6/10)  恒高电平（5 V）
 *   方向脚 (7/2)    高=前进  低=后退
 *   STBY  (9/8)     0=前进  1=后退  (保持与之前示例一致)
 * ------------------------------------------------------------------*/

static inline void gpio_set_level(unsigned int gpio, IotGpioValue v)
{
    hi_io_set_func(gpio, GPIO_FUNC);
    IoTGpioSetDir(gpio, IOT_GPIO_DIR_OUT);
    IoTGpioSetOutputVal(gpio, v);
}

#if 0   /* 保留旧 PWM 版本的 car_xxx() 实现以备恢复 */
void car_forward(int speed) {
    printf("[Car] Forward\n");
    set_motor(LEFT_PWM_GPIO, LEFT_PWM_PORT, LEFT_DIR_GPIO, LEFT_DIR_PWM_PORT, 1, speed);
    set_motor(RIGHT_PWM_GPIO, RIGHT_PWM_PORT, RIGHT_DIR_GPIO, RIGHT_DIR_PWM_PORT, 1, speed);
}

void car_backward(int speed) {
    printf("[Car] Backward\n");
    set_motor(LEFT_PWM_GPIO, LEFT_PWM_PORT, LEFT_DIR_GPIO, LEFT_DIR_PWM_PORT, 0, speed);
    set_motor(RIGHT_PWM_GPIO, RIGHT_PWM_PORT, RIGHT_DIR_GPIO, RIGHT_DIR_PWM_PORT, 0, speed);
}

void car_turn_left(int speed) {
    printf("[Car] Turn Left\n");
    set_motor(LEFT_PWM_GPIO, LEFT_PWM_PORT, LEFT_DIR_GPIO, LEFT_DIR_PWM_PORT, 0, speed);
    set_motor(RIGHT_PWM_GPIO, RIGHT_PWM_PORT, RIGHT_DIR_GPIO, RIGHT_DIR_PWM_PORT, 1, speed);
}

void car_turn_right(int speed) {
    printf("[Car] Turn Right\n");
    set_motor(LEFT_PWM_GPIO, LEFT_PWM_PORT, LEFT_DIR_GPIO, LEFT_DIR_PWM_PORT, 1, speed);
    set_motor(RIGHT_PWM_GPIO, RIGHT_PWM_PORT, RIGHT_DIR_GPIO, RIGHT_DIR_PWM_PORT, 0, speed);
}

void car_stop(void) {
    printf("[Car] Stop\n");
    set_motor(LEFT_PWM_GPIO, LEFT_PWM_PORT, LEFT_DIR_GPIO, LEFT_DIR_PWM_PORT, 0, 0);
    set_motor(RIGHT_PWM_GPIO, RIGHT_PWM_PORT, RIGHT_DIR_GPIO, RIGHT_DIR_PWM_PORT, 0, 0);
}
#endif

// 新版：纯 GPIO 控制，无 PWM
void car_forward(int speed)
{
    (void)speed;
    printf("[Car] Forward (TB6612 GPIO)\n");

    /* 左轮 A 通道 */
    gpio_set_level(LEFT_PWM_GPIO,  IOT_GPIO_VALUE1); /* PWMA 恒高 */
    gpio_set_level(LEFT_DIR_GPIO,  IOT_GPIO_VALUE1); /* AIN2 高 (前) */
    gpio_set_level(LEFT_STBY_GPIO, IOT_GPIO_VALUE0); /* STBY 低 */

    /* 右轮 B 通道 */
    gpio_set_level(RIGHT_PWM_GPIO,  IOT_GPIO_VALUE1); /* PWMB 恒高 */
    gpio_set_level(RIGHT_DIR_GPIO,  IOT_GPIO_VALUE1); /* BIN2 高 (前) */
    gpio_set_level(RIGHT_STBY_GPIO, IOT_GPIO_VALUE0); /* STBY 低 */
}

void car_backward(int speed)
{
    (void)speed;
    printf("[Car] Backward (TB6612 GPIO)\n");

    gpio_set_level(LEFT_PWM_GPIO,  IOT_GPIO_VALUE1);
    gpio_set_level(LEFT_DIR_GPIO,  IOT_GPIO_VALUE0); /* AIN2 低 (后) */
    gpio_set_level(LEFT_STBY_GPIO, IOT_GPIO_VALUE1); /* STBY 高 */

    gpio_set_level(RIGHT_PWM_GPIO,  IOT_GPIO_VALUE1);
    gpio_set_level(RIGHT_DIR_GPIO,  IOT_GPIO_VALUE0); /* BIN2 低 (后) */
    gpio_set_level(RIGHT_STBY_GPIO, IOT_GPIO_VALUE1);
}

void car_turn_left(int speed)
{
    (void)speed;
    printf("[Car] Turn Left (TB6612 GPIO)\n");

    /* 左轮后退 */
    gpio_set_level(LEFT_PWM_GPIO,  IOT_GPIO_VALUE1);
    gpio_set_level(LEFT_DIR_GPIO,  IOT_GPIO_VALUE0);
    gpio_set_level(LEFT_STBY_GPIO, IOT_GPIO_VALUE1);

    /* 右轮前进 */
    gpio_set_level(RIGHT_PWM_GPIO,  IOT_GPIO_VALUE1);
    gpio_set_level(RIGHT_DIR_GPIO,  IOT_GPIO_VALUE1);
    gpio_set_level(RIGHT_STBY_GPIO, IOT_GPIO_VALUE0);
}

void car_turn_right(int speed)
{
    (void)speed;
    printf("[Car] Turn Right (TB6612 GPIO)\n");

    /* 左轮前进 */
    gpio_set_level(LEFT_PWM_GPIO,  IOT_GPIO_VALUE1);
    gpio_set_level(LEFT_DIR_GPIO,  IOT_GPIO_VALUE1);
    gpio_set_level(LEFT_STBY_GPIO, IOT_GPIO_VALUE0);

    /* 右轮后退 */
    gpio_set_level(RIGHT_PWM_GPIO,  IOT_GPIO_VALUE1);
    gpio_set_level(RIGHT_DIR_GPIO,  IOT_GPIO_VALUE0);
    gpio_set_level(RIGHT_STBY_GPIO, IOT_GPIO_VALUE1);
}

void car_stop(void)
{
    printf("[Car] Stop (TB6612 GPIO)\n");

    gpio_set_level(LEFT_PWM_GPIO,  IOT_GPIO_VALUE1);
    gpio_set_level(LEFT_DIR_GPIO,  IOT_GPIO_VALUE0);
    gpio_set_level(LEFT_STBY_GPIO, IOT_GPIO_VALUE0);

    gpio_set_level(RIGHT_PWM_GPIO,  IOT_GPIO_VALUE1);
    gpio_set_level(RIGHT_DIR_GPIO,  IOT_GPIO_VALUE0);
    gpio_set_level(RIGHT_STBY_GPIO, IOT_GPIO_VALUE0);
}

// 超声波检测函数
float get_ultrasonic_distance(void) {
    // Send 10 µs TRIG pulse and measure ECHO high duration with timeout.
    hi_io_set_func(ULTRASONIC_TRIG_PIN, GPIO_FUNC);
    IoTGpioSetDir(ULTRASONIC_TRIG_PIN, IOT_GPIO_DIR_OUT);
    hi_io_set_func(ULTRASONIC_ECHO_PIN, GPIO_FUNC);
    IoTGpioSetDir(ULTRASONIC_ECHO_PIN, IOT_GPIO_DIR_IN);

    // Ensure a clean low level before the trigger pulse
    IoTGpioSetOutputVal(ULTRASONIC_TRIG_PIN, IOT_GPIO_VALUE0);
    hi_udelay(2);
    // 10 µs trigger
    IoTGpioSetOutputVal(ULTRASONIC_TRIG_PIN, IOT_GPIO_VALUE1);
    hi_udelay(10);
    IoTGpioSetOutputVal(ULTRASONIC_TRIG_PIN, IOT_GPIO_VALUE0);

    // Wait for ECHO to go high
    uint32_t startWait = hi_get_us();
    IotGpioValue val = IOT_GPIO_VALUE0;
    while (1) {
        IoTGpioGetInputVal(ULTRASONIC_ECHO_PIN, &val);
        if (val == IOT_GPIO_VALUE1) {
            break;
        }
        if ((hi_get_us() - startWait) > ULTRASONIC_TIMEOUT_US) {
            return -1; // timeout waiting for rising edge
        }
    }

    // Measure high duration
    uint32_t echoStart = hi_get_us();
    while (1) {
        IoTGpioGetInputVal(ULTRASONIC_ECHO_PIN, &val);
        if (val == IOT_GPIO_VALUE0) {
            break;
        }
        if ((hi_get_us() - echoStart) > ULTRASONIC_TIMEOUT_US) {
            return -1; // timeout waiting for falling edge
        }
    }
    uint32_t pulseWidth = hi_get_us() - echoStart; // in µs
    return ((float)pulseWidth) * 0.0343f / 2.0f;   // distance in cm
}

// UART初始化
void init_uart(void) {
    printf("[UART] Initializing...\n");
    
    // Initialize GPIO pins
    IoTGpioInit(GPIO_0);
    IoTGpioInit(GPIO_1);
    
    // Set pin functions for UART
    unsigned int ret1 = hi_io_set_func(GPIO_0, HI_IO_FUNC_GPIO_0_UART1_TXD);
    unsigned int ret2 = hi_io_set_func(GPIO_1, HI_IO_FUNC_GPIO_1_UART1_RXD);
    
    printf("[UART] GPIO config: TX(GPIO0)=%u, RX(GPIO1)=%u\n", ret1, ret2);
    
    // Configure UART parameters
    IotUartAttribute uart_attr = {
        .baudRate = 9600,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
        .rxBlock = IOT_UART_BLOCK_STATE_BLOCK,
    };
    
    // Initialize UART
    unsigned int uart_ret = IoTUartInit(HI_UART_IDX_1, &uart_attr);
    printf("[UART] Init result: %u\n", uart_ret);
    
    // // Flush buffer
    // IoTUartFlush(HI_UART_IDX_1);
    
    g_enabled_func |= FUNC_UART;
    printf("[UART] Initialized at 9600 baud (GPS)\n");
}

// WiFi状态回调
static void on_wifi_connection_changed(int state, WifiLinkedInfo* info) {
    (void)info; // suppress unused parameter warning
    if (state == WIFI_STATE_AVALIABLE) {
        g_wifi_connected = 1;
        printf("[WiFi] Connected to AP\n");
    } else {
        g_wifi_connected = 0;
        printf("[WiFi] Disconnected, state=%d\n", state);
    }
}

// WiFi初始化
int init_wifi(void) {
    printf("[WiFi] Initializing...\n");
    
    WifiDeviceConfig config = {0};
    strncpy(config.ssid, WIFI_SSID, sizeof(config.ssid) - 1);
    strncpy(config.preSharedKey, WIFI_PASSWORD, sizeof(config.preSharedKey) - 1);
    config.securityType = WIFI_SEC_TYPE_PSK;

    WifiEvent events = {0};
    events.OnWifiConnectionChanged = on_wifi_connection_changed;
    
    WifiErrorCode ret = RegisterWifiEvent(&events);
    if (ret != WIFI_SUCCESS) {
        printf("[WiFi] Register events failed: %d\n", ret);
        return -1;
    }
    
    ret = EnableWifi();
    if (ret != WIFI_SUCCESS) {
        printf("[WiFi] Enable failed: %d\n", ret);
        return -1;
    }
    
    ret = Scan();
    if (ret != WIFI_SUCCESS) {
        printf("[WiFi] Scan failed: %d\n", ret);
        return -1;
    }
    
    osDelay(3000); // 等待扫描完成
    
    int netId = 0;
    ret = AddDeviceConfig(&config, &netId);
    if (ret != WIFI_SUCCESS) {
        printf("[WiFi] Add config failed: %d\n", ret);
        return -1;
    }
    
    ret = ConnectTo(netId);
    if (ret != WIFI_SUCCESS) {
        printf("[WiFi] Connect failed: %d\n", ret);
        return -1;
    }
    
    // 等待连接
    int timeout = 100;
    while (!g_wifi_connected && timeout > 0) {
        osDelay(100);
        timeout--;
    }
    
    if (!g_wifi_connected) {
        printf("[WiFi] Connection timeout\n");
        return -1;
    }
    
    /* 配置固定 IP 到 wlan0 接口 */
    struct netif *n = netif_find("wlan0");
    if (n) {
        ip4_addr_t ipaddr, netmask, gw;
        ip4addr_aton(STATIC_IP, &ipaddr);
        IP4_ADDR(&netmask, 255, 255, 255, 0);
        ip4addr_aton("0.0.0.0", &gw);
        netifapi_netif_set_addr(n, &ipaddr, &netmask, &gw);
    }
    printf("[WiFi] Using static IP: %s\n", STATIC_IP);
    
    g_enabled_func |= FUNC_WIFI;
    printf("[WiFi] Initialized\n");
    return 0;
}

int init_udp(void)
{
    printf("[UDP] Initializing...\n");
    if (!(g_enabled_func & FUNC_WIFI) || !g_wifi_connected) {
        printf("[UDP] WiFi not connected\n");
        return -1;
    }

    /* 1. 创建 socket（阻塞） */
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        printf("[UDP] Create socket failed\n");
        return -1;
    }

    /* 2. 给协议栈一点时间，不要立刻 bind */
    hi_sleep(100);                      // ***关键差异 1***

    /* 3. 绑定到本机实际 IP */
    const char *ipStr = STATIC_IP;
    printf("[UDP] Local IP: %s\n", ipStr);

    struct sockaddr_in addr = {0};
    addr.sin_family      = AF_INET;
    addr.sin_port        = htons(UDP_PORT);
    addr.sin_addr.s_addr = inet_addr(ipStr);

    if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        printf("[UDP] Bind failed\n");
        close(sock);
        return -1;
    }

    /* 4. 如果确实想非阻塞，可以 bind 成功后再设；否则保持阻塞 */
    // int fl = fcntl(sock, F_GETFL, 0);
    // fcntl(sock, F_SETFL, fl | O_NONBLOCK);

    g_udp_socket   = sock;
    g_enabled_func |= FUNC_UDP;
    printf("[UDP] Initialized on %s:%d\n", ipStr, UDP_PORT);

    #ifdef CONTROLLER_IP
        /* 提前配置 g_report_addr，避免必须等待对端先发包 */
        memset(&g_report_addr, 0, sizeof(g_report_addr));
        g_report_addr.sin_family = AF_INET;
        g_report_addr.sin_port   = htons(REPORT_PORT);
        g_report_addr.sin_addr.s_addr = inet_addr(CONTROLLER_IP);
        g_report_addr_valid = 1;
        printf("[UDP] Fixed controller IP set to %s:%d for ULTRA report\n", CONTROLLER_IP, REPORT_PORT);
    #endif

    return 0;
}

// 处理UDP命令 - 修改后的版本，考虑障碍物检测
void handle_udp_command(char cmd)
{
    if (g_obstacle_detected) {
        printf("[Safety] UDP command '%c' ignored due to obstacle at %.1f cm\n", cmd, g_obstacle_distance);
        return;
    }

    if (!g_light_good) {
        /* 光线不足：执行你专门写的动作 */
        switch (cmd) {
            case '0': 
                car_turn_right(SPEED_NORMAL); 
                g_car_status = CAR_NORMAL_STATUS;
                osDelay(50);                       // 运行 1 秒
                car_stop();
                g_car_status = CAR_STOP_STATUS;
                printf("[UDP] Command '%c' executed (turn right, 1s) then auto-stop\n", cmd);
                return;          // 执行完直接返回，后面不再走
            case '1': 
                car_turn_left(SPEED_NORMAL); 
                g_car_status = CAR_NORMAL_STATUS;
                osDelay(50);
                car_stop();
                g_car_status = CAR_STOP_STATUS;
                printf("[UDP] Command '%c' executed (turn left, 1s) then auto-stop\n", cmd);
                return;          // 执行完直接返回，后面不再走
            case '2': 
                car_stop(); 
                g_car_status = CAR_STOP_STATUS;
                osDelay(150);
                printf("[UDP] Command '%c' executed (stop); 100 ms delay\n", cmd);
                return;          // 执行完直接返回，后面不再走
            case '3': 
                car_forward(SPEED_NORMAL); 
                g_car_status = CAR_NORMAL_STATUS;
                osDelay(150);
                car_stop();
                g_car_status = CAR_STOP_STATUS;
                printf("[UDP] Command '%c' executed (forward, 1s) then auto-stop\n", cmd);
                return;          // 执行完直接返回，后面不再走
            case '4': 
                car_backward(SPEED_NORMAL); 
                g_car_status = CAR_NORMAL_STATUS;
                osDelay(150);
                car_stop();
                g_car_status = CAR_STOP_STATUS;
                printf("[UDP] Command '%c' executed (backward, 1s) then auto-stop\n", cmd);
                return;          // 执行完直接返回，后面不再走
            case '5': 
                car_forward(SPEED_SLOW); 
                g_car_status = CAR_NORMAL_STATUS;
                osDelay(150);
                car_stop();
                g_car_status = CAR_STOP_STATUS;
                printf("[UDP] Command '%c' executed (forward slow, 1s) then auto-stop\n", cmd);
                return;          // 执行完直接返回，后面不再走
            case '6': 
                car_turn_left(SPEED_SLOW); 
                g_car_status = CAR_NORMAL_STATUS;
                osDelay(5);
                car_stop();
                g_car_status = CAR_STOP_STATUS;
                printf("[UDP] Command '%c' executed (forward slow, 1s) then auto-stop\n", cmd);
                return;          // 执行完直接返回，后面不再走
            case '7': 
                car_turn_right(SPEED_SLOW); 
                g_car_status = CAR_NORMAL_STATUS;
                osDelay(5);
                car_stop();
                g_car_status = CAR_STOP_STATUS;
                printf("[UDP] Command '%c' executed (forward slow, 1s) then auto-stop\n", cmd);
                return;          // 执行完直接返回，后面不再走
        }
    } else {
        /* 光线正常：执行原来那套动作 */
        switch(cmd) {
            case '0': 
                car_turn_right(SPEED_NORMAL); 
                g_car_status = CAR_NORMAL_STATUS;
                osDelay(50);                       // 运行 1 秒
                car_stop();
                g_car_status = CAR_STOP_STATUS;
                printf("[UDP] Command '%c' executed (turn right, 1s) then auto-stop\n", cmd);
                break;
            case '1': 
                car_turn_left(SPEED_NORMAL); 
                g_car_status = CAR_NORMAL_STATUS;
                osDelay(50);
                car_stop();
                g_car_status = CAR_STOP_STATUS;
                printf("[UDP] Command '%c' executed (turn left, 1s) then auto-stop\n", cmd);
                break;
            case '2': 
                car_stop(); 
                g_car_status = CAR_STOP_STATUS;
                osDelay(150);
                printf("[UDP] Command '%c' executed (stop); 100 ms delay\n", cmd);
                break;
            case '3': 
                car_forward(SPEED_NORMAL); 
                g_car_status = CAR_NORMAL_STATUS;
                osDelay(150);
                car_stop();
                g_car_status = CAR_STOP_STATUS;
                printf("[UDP] Command '%c' executed (forward, 1s) then auto-stop\n", cmd);
                break;
            case '4': 
                car_backward(SPEED_NORMAL); 
                g_car_status = CAR_NORMAL_STATUS;
                osDelay(150);
                car_stop();
                g_car_status = CAR_STOP_STATUS;
                printf("[UDP] Command '%c' executed (backward, 1s) then auto-stop\n", cmd);
                break;
            case '5': 
                car_forward(SPEED_SLOW); 
                g_car_status = CAR_NORMAL_STATUS;
                osDelay(150);
                car_stop();
                g_car_status = CAR_STOP_STATUS;
                printf("[UDP] Command '%c' executed (forward slow, 1s) then auto-stop\n", cmd);
                break;
            case '6': 
                car_turn_left(SPEED_SLOW); 
                g_car_status = CAR_NORMAL_STATUS;
                osDelay(15);
                car_stop();
                g_car_status = CAR_STOP_STATUS;
                printf("[UDP] Command '%c' executed (forward slow, 1s) then auto-stop\n", cmd);
                break;
            case '7': 
                car_turn_right(SPEED_SLOW); 
                g_car_status = CAR_NORMAL_STATUS;
                osDelay(15);
                car_stop();
                g_car_status = CAR_STOP_STATUS;
                printf("[UDP] Command '%c' executed (forward slow, 1s) then auto-stop\n", cmd);
                break;
            case '8': 
                car_turn_left(SPEED_SLOW); 
                g_car_status = CAR_NORMAL_STATUS;
                osDelay(6);
                car_stop();
                g_car_status = CAR_STOP_STATUS;
                printf("[UDP] Command '%c' executed (forward slow, 1s) then auto-stop\n", cmd);
                break;
            case '9': 
                car_turn_right(SPEED_SLOW); 
                g_car_status = CAR_NORMAL_STATUS;
                osDelay(6);
                car_stop();
                g_car_status = CAR_STOP_STATUS;
                printf("[UDP] Command '%c' executed (forward slow, 1s) then auto-stop\n", cmd);
                break;
        }
    }
}

// 处理UART命令 - 修改后的版本，考虑障碍物检测
void handle_uart_command(char cmd) {
    // 如果检测到障碍物，只允许安全命令
    if (g_obstacle_detected) {
        switch(cmd) {
            case '2': // 停止命令始终允许
                car_stop(); 
                g_car_status = CAR_STOP_STATUS;
                osDelay(100);
                printf("[UDP] Command '%c' executed (stop); 100 ms delay\n", cmd);
                break;
            case '4': // 后退命令允许(远离障碍物)
                car_backward(SPEED_NORMAL); 
                g_car_status = CAR_NORMAL_STATUS;
                osDelay(100);
                printf("[UDP] Command '%c' executed (backward-safe); 100 ms delay\n", cmd);
                break;
            default:
                printf("[Safety] UART command '%c' ignored due to obstacle at %.1f cm\n", cmd, g_obstacle_distance);
                break;
        }
    } else {
        // 无障碍物时正常处理命令
        switch(cmd) {
            case '0': 
                car_turn_right(SPEED_NORMAL); 
                g_car_status = CAR_NORMAL_STATUS;
                osDelay(100);
                car_stop();
                g_car_status = CAR_STOP_STATUS;
                printf("[UART] Command '%c' executed (turn right, 1s) then auto-stop\n", cmd);
                break;
            case '1': 
                car_turn_left(SPEED_NORMAL); 
                g_car_status = CAR_NORMAL_STATUS;
                osDelay(100);
                car_stop();
                g_car_status = CAR_STOP_STATUS;
                printf("[UART] Command '%c' executed (turn left, 1s) then auto-stop\n", cmd);
                break;
            case '2': 
                car_stop(); 
                g_car_status = CAR_STOP_STATUS;
                osDelay(100);
                printf("[UDP] Command '%c' executed (stop); 100 ms delay\n", cmd);
                break;
            case '3': 
                car_forward(SPEED_NORMAL); 
                g_car_status = CAR_NORMAL_STATUS;
                osDelay(100);
                car_stop();
                g_car_status = CAR_STOP_STATUS;
                printf("[UART] Command '%c' executed (forward, 1s) then auto-stop\n", cmd);
                break;
            case '4': 
                car_backward(SPEED_NORMAL); 
                g_car_status = CAR_NORMAL_STATUS;
                osDelay(100);
                car_stop();
                g_car_status = CAR_STOP_STATUS;
                printf("[UART] Command '%c' executed (backward, 1s) then auto-stop\n", cmd);
                break;
            case '5': 
                car_forward(SPEED_SLOW); 
                g_car_status = CAR_NORMAL_STATUS;
                osDelay(100);
                printf("[UDP] Command '%c' executed (forward slow); 100 ms delay\n", cmd);
                break;
        }
    }
}

// 主控任务
void RobotCarTask(void* param) {
    (void)param;
    unsigned int counter = 0;
    char udp_buffer[UDP_BUFF_SIZE];
    char uart_buffer[UART_BUFF_SIZE];
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);

    
    // 在RobotCarTask开始处，添加这段代码，放在任何打印之前
// 立即配置所有GPIO为安全状态
    IoTGpioInit(LEFT_PWM_GPIO);
    IoTGpioInit(LEFT_DIR_GPIO);
    IoTGpioInit(RIGHT_PWM_GPIO);
    IoTGpioInit(RIGHT_DIR_GPIO);

    hi_io_set_func(LEFT_PWM_GPIO, GPIO_FUNC);
    hi_io_set_func(LEFT_DIR_GPIO, GPIO_FUNC);
    hi_io_set_func(RIGHT_PWM_GPIO, GPIO_FUNC);
    hi_io_set_func(RIGHT_DIR_GPIO, GPIO_FUNC);

    IoTGpioSetDir(LEFT_PWM_GPIO, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(LEFT_DIR_GPIO, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(RIGHT_PWM_GPIO, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(RIGHT_DIR_GPIO, IOT_GPIO_DIR_OUT);

// 全部设为低电平
    IoTGpioSetOutputVal(LEFT_PWM_GPIO, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(LEFT_DIR_GPIO, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(RIGHT_PWM_GPIO, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(RIGHT_DIR_GPIO, IOT_GPIO_VALUE0);





    printf("[System] Robot car task started\n");
    
    // 初始化电机控制
    printf("[Motor] Initializing...\n");
    hi_pwm_set_clock(PWM_CLK_160M);
#if 0   /* PWM 不再使用，注释掉初始化 */
    hi_pwm_init(LEFT_PWM_PORT);
    hi_pwm_init(RIGHT_PWM_PORT);
    hi_pwm_init(LEFT_DIR_PWM_PORT);
    hi_pwm_init(RIGHT_DIR_PWM_PORT);
#endif
    car_stop();
    printf("[Debug] Called car_stop after PWM init\n");
    osDelay(100); // 等待500ms
    printf("[Motor] Initialized\n");
    
    // 初始化UART
    // init_uart();   // 用于接收 GPS NMEA
    
    // 自动初始化WiFi和UDP，开机自动启动
    printf("[System] Starting WiFi and UDP initialization...\n");
    if (init_wifi() == 0 && init_udp() == 0) {
        printf("[System] WiFi and UDP enabled successfully\n");
    } else {
        printf("[System] WiFi/UDP initialization failed\n");
    }
    
    //启用超声波
    g_enabled_func |= FUNC_ULTRASONIC;
       // 超声波模块未连接，禁用此功能
    // g_enabled_func &= ~FUNC_ULTRASONIC;
    // printf("[System] Ultrasonic disabled (hardware not connected)\n");
    
    // printf("[System] Basic initialization complete\n");
    
    // 主循环
    while (1) {
        /******************** ① 超声波避障（每 5 个周期测一次） ********************/
        if (g_enabled_func & FUNC_ULTRASONIC)  {
            float distance = get_ultrasonic_distance();
            if (distance > 0) {
                g_obstacle_distance = distance;
                if (distance < OBSTACLE_THRESHOLD) {
                    if (!g_obstacle_detected) {
                        printf("[Ultrasonic] Obstacle detected: %.1f cm\n", distance);
                        car_stop();
                        g_car_status      = CAR_OBSTACLE_STATUS;
                        g_obstacle_detected = 1;
                        send_obstacle_report(distance); // 第一次检测到障碍立即上报
                    }
                } else {
                    if (g_obstacle_detected) {
                        printf("[Ultrasonic] Obstacle cleared: %.1f cm\n", distance);
                        g_obstacle_detected = 0;
                    }
                }
            }
            printf("[Ultrasonic] raw %.1f cm\n", distance);
        }

        /******************** ② UDP 命令处理（阻塞 I/O + 超时） ********************/
        if ((g_enabled_func & FUNC_UDP) && g_udp_socket >= 0) {
            /* 200 ms 超时的 select，可同时让协议栈有机会调度 */
            struct timeval tv = {0, 200 * 1000};   // 0.2 s
            fd_set rfds;
            FD_ZERO(&rfds);
            FD_SET(g_udp_socket, &rfds);

            int selRet = select(g_udp_socket + 1, &rfds, NULL, NULL, &tv);
            if (selRet > 0 && FD_ISSET(g_udp_socket, &rfds)) {
                char buf[UDP_BUFF_SIZE] = {0};
                struct sockaddr_in cli  = {0};
                socklen_t cliLen        = sizeof(cli);

                char pc_buf[32] = {0};   // 保存本轮最后一条 PC 指令
                char drv_cmd = 0;        // 保存本轮最后一条 CMD 指令
                char light_buf[16] = {0};  // 保存光线信息

                /* 把缓冲区中的报文全部取出并分类 */
                while (1) {
                    int len = recvfrom(g_udp_socket, buf, sizeof(buf) - 1, MSG_DONTWAIT,
                                       (struct sockaddr *)&cli, &cliLen);
                    if (len <= 0) {
                        break; // 没有更多数据
                    }
                    buf[len] = 0;
                    printf("[UDP] Raw (%d): %s\n", len, buf);

                    /* 打印对端 IP:Port，方便调试并填写到 3561 端 */
                    printf("[UDP] From %s:%d\n", inet_ntoa(cli.sin_addr), ntohs(cli.sin_port));

                    /* 保存对端 IP，用于上报 */
                    g_report_addr          = cli;
                    g_report_addr.sin_port = htons(REPORT_PORT);
                    g_report_addr_valid    = 1;

                    if ((len >= 5 && memcmp(buf, "LEFT:", 5) == 0) ||
                        (len >= 6 && memcmp(buf, "RIGHT:", 6) == 0)) {
                        strncpy(pc_buf, buf, sizeof(pc_buf) - 1);
                    } else if (len >= 5 && memcmp(buf, "CMD:", 4) == 0) {
                        drv_cmd = buf[4];
                    } else if (len >= 6 && memcmp(buf, "LIGHT:", 6) == 0) {
                        strncpy(light_buf, buf + 6, sizeof(light_buf) - 1);
                    }
                }

                /* 根据 LIGHT:XXX 更新光照状态 */
                if (light_buf[0] != '\0') {
                    if (strncasecmp(light_buf, "GOOD", 4) == 0) {
                        g_light_good = 1;
                        g_last_light_ms = hi_get_milli_seconds();
                        printf("[UDP] LIGHT GOOD\n");
                    } else if (strncasecmp(light_buf, "BAD", 3) == 0) {
                        g_light_good = 0;
                        printf("[UDP] LIGHT BAD\n");
                    }
                }

                /* 若需要超时回落到 BAD，可在此添加逻辑；当前保持默认 GOOD */

                /* 按优先级执行：障碍 > PC 修正 > 普通 CMD */
                if (!g_obstacle_detected) {
                    if (pc_buf[0] != '\0') {
                        char dir = (pc_buf[0] == 'L') ? 'L' : 'R';
                        const char *numPtr = pc_buf + (dir == 'L' ? 5 : 6); // 指向数字部分
                        float sec = strtof(numPtr, NULL);       // 解析秒数
                        uint32_t ticks = (uint32_t)(sec * 100); // 秒→tick

                        if (ticks == 0) {                       // 小于 10 ms – 不执行
                            printf("[UDP] PC cmd %s too short, ignored\n", pc_buf);
                            /* continue;  // 直接进入下一循环 */
                        } else {
                            if (dir == 'L') car_turn_left(SPEED_SLOW);
                            else            car_turn_right(SPEED_SLOW);

                            osDelay(ticks);                     // 运行指定时长
                            car_stop();
                        }
                    } else if (drv_cmd) {
                        printf("[UDP] Command: %c\n", drv_cmd);
                        g_car_status = CAR_UDP_COMMAND_STATUS;
                        handle_udp_command(drv_cmd);
                    }
                }
            }
        }

        /******************** ③ GPS UART 解析 ******************************/
        // process_gps_uart();   // GPS 功能已禁用

        /******************** ④ 其他业务可按需放在此处 ********************/
        /* …… */

        // counter++;
        osDelay(50);               // 让出 CPU，给协议栈任务时间
    }
}

// 应用入口
static void RobotDemo(void) {
    printf("[Init] Starting robot car demo\n");
    
    osThreadAttr_t attr = {0};
    attr.name = "RobotCarTask";
    attr.stack_size = 4096;  // 分配足够的栈空间
    attr.priority = osPriorityNormal;
    
    osThreadId_t taskId = osThreadNew(RobotCarTask, NULL, &attr);
    if (taskId == NULL) {
        printf("[Error] Failed to create robot car task!\n");
    } else {
        printf("[Init] Robot car task created\n");
    }
}

// 使用正确的宏初始化应用
APP_FEATURE_INIT(RobotDemo);