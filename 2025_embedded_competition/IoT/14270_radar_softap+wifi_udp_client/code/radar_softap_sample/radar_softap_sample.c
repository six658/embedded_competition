/**
 * Copyright (c) @CompanyNameMagicTag 2022-2023. All rights reserved. \n
 *
 * Description: Application core main function for standard \n
 * Author: @CompanyNameTag \n
 * History: \n
 * 2022-07-27, Create file. \n
 */

#include "lwip/netifapi.h"
#include "wifi_hotspot.h"
#include "wifi_hotspot_config.h"
#include "td_base.h"
#include "td_type.h"
#include "stdlib.h"
#include "uart.h"
#include "soc_osal.h"
#include "radar_service.h"
#include "gpio.h"
#include "pinctrl.h"
#include "watchdog.h"
#include "osal_debug.h"
#include "app_init.h"
#include "string.h"
#include "cmsis_os2.h"
#include "math.h"

#define UART_BAUDRATE 115200
#define UART_DATA_BITS 3
#define UART_STOP_BITS 1
#define UART_PARITY_BIT 0
#define UART_TRANSFER_SIZE 256
#define CONFIG_UART1_TXD_PIN 8 /* 15 */
#define CONFIG_UART1_RXD_PIN 7 /* 16 */
#define CONFIG_UART1_PIN_MODE 2
#define CONFIG_UART1_BUS_ID 2  /* 1 */
#define CONFIG_UART_INT_WAIT_MS 5

#define UART_TASK_STACK_SIZE 0x1000
#define UART_TASK_DURATION_MS 100
#define UART_TASK_PRIO 17
#define CONFIG_UART_INT_TRANSFER_MODE 1

#define WIFI_IFNAME_MAX_SIZE             16
#define WIFI_MAX_KEY_LEN                 65
#define WIFI_MAX_SSID_LEN                33
#define WIFI_INIT_WAIT_TIME              5000 // 5s
#define WIFI_START_SOFTAP_DELAY          1000 // 1s
#define WIFI_IP_1                        192
#define WIFI_IP_2                        168
#define WIFI_IP_3                        130
#define WIFI_IP_4                        1
#define WIFI_IP_5                        255

#define WIFI_CHANNEL_NUM                 12
#define WIFI_SECURITY_TYPE               3

#define WIFI_BECAON_INTERVAL             100
#define WIFI_DTIM_PERIOD                 2
#define WIFI_GROUP_REKEY                 86400
#define WIFI_PROTOCOL_MODE               4
#define WIFI_HIDDEN_SSID_FLAG            1

#define RADAR_STATUS_QUERY_DELAY         1000// 1.0s

#define RADAR_DEFAULT_LOOP               8
#define RADAR_DEFAULT_PERIOD             5000
#define RADAR_DEFAULT_DBG_TYPE           1
#define RADAR_DEFAULT_WAVE               2

#define RADAR_API_NO_HUMAN 0
#define RADAR_API_RANGE_CLOSE 50
#define RADAR_API_RANGE_NEAR 100
#define RADAR_API_RANGE_MEDIUM 200
#define RADAR_API_RANGE_FAR 600

#define CONFIG_RED_LED_PIN 7
#define CONFIG_GREEN_LED_PIN 11
#define CONFIG_YELLOW_LED_PIN 10

#define RADAR_TASK_PRIO              24
#define RADAR_TASK_STACK_SIZE        0x4096

#define SERVER_PORT 8765            // port number


osEventFlagsId_t event_ID;  
uint32_t RX_DONE = 0x00000001U;
static osal_mutex mutex_printf;

uint8_t g_app_uart_tx_buff[UART_TRANSFER_SIZE] = "hello uart1";
static uint8_t g_app_uart_rx_buff[UART_TRANSFER_SIZE] = {0};
static uint32_t g_app_uart_rx_len; 

//three axis
static int g_pitch_valid = 0, g_roll_valid = 0, g_yaw_valid = 0;
static int g_pitch_value = 0, g_roll_value = 0, g_yaw_value = 0;
static int gx_int_value = 0, gy_int_value = 0, gx_int_valid = 0, gy_int_valid = 0;
static int g_send_ready = 0;
static osal_mutex g_sensor_mutex;


static uint8_t human_value = 0;
static osal_mutex radar_mutex;



//#define CONFIG_UART_POLL_TRANSFER_MODE 1
#if defined(CONFIG_UART_POLL_TRANSFER_MODE)
// 轮询读取uart值
#endif

// Enable interrupt read/write
#if defined(CONFIG_UART_INT_TRANSFER_MODE)
//static uint8_t g_app_uart_int_rx_flag = 0;
#endif
static uart_buffer_config_t g_app_uart_buffer_config = {.rx_buffer = g_app_uart_rx_buff,
                                                        .rx_buffer_size = UART_TRANSFER_SIZE};

static void app_uart_init_pin(void)
{
    uapi_pin_set_mode(CONFIG_UART1_TXD_PIN, CONFIG_UART1_PIN_MODE);
    uapi_pin_set_mode(CONFIG_UART1_RXD_PIN, CONFIG_UART1_PIN_MODE);
}

static void app_uart_init_config(void)
{
    uart_attr_t attr = {.baud_rate = UART_BAUDRATE,
                        .data_bits = UART_DATA_BITS,
                        .stop_bits = UART_STOP_BITS,
                        .parity = UART_PARITY_BIT};

    uart_pin_config_t pin_config = {.tx_pin = S_MGPIO0, .rx_pin = S_MGPIO1, .cts_pin = PIN_NONE, .rts_pin = PIN_NONE};
    uapi_uart_deinit(CONFIG_UART1_BUS_ID); // 重点，UART初始化之前需要去初始化，否则会报0x80001044
    int res = uapi_uart_init(CONFIG_UART1_BUS_ID, &pin_config, &attr, NULL, &g_app_uart_buffer_config);
    if (res != 0) {
        printf("uart init failed res = %02x\r\n", res);
    }
    printf("uart init success with res = %02x\r\n", res);
}

#if defined(CONFIG_UART_INT_TRANSFER_MODE)
static void uart_read_cb(const void *buffer, uint16_t length, bool error)
{
    //the function will be called, when TX done. 
    unused(error);

    if (buffer == NULL || length == 0) {
        printf("input param error.\r\n");
        return;
    }

    //Copy data from driver 
    g_app_uart_rx_len = length;
    if (memcpy_s(g_app_uart_rx_buff, length, (uint8_t *)buffer, length) != EOK) {
        printf("memcpy_s call with error.\r\n");
        return;
    }

    // start to inform read api the data is available  
    osEventFlagsSet(event_ID, RX_DONE);
    return;
}

static void uart_write_cb(const void *buffer, uint32_t length, const void *params)
{
    //the function will be called, when TX done. 
    unused(params);
    unused(buffer);
    unused(length);
}

//read at command via uart
static uint32_t atcmd_read(const void *buffer, uint32_t length) 
{
    //reset buffer length 
    //uint32_t flags = 0;

    if (buffer == NULL) 
    {
        printf("input param error.\r\n");
        return (0);
    }

    //waiting for RX_DONE 
    osEventFlagsWait(event_ID, RX_DONE, osFlagsWaitAll, osWaitForever);
    //flags = osEventFlagsWait(event_ID, RX_DONE, osFlagsWaitAll, osWaitForever);
    //printf("receive event is OK %d\n", flags);

    //copy the data from buffer
    if (memcpy_s((uint8_t *)buffer, g_app_uart_rx_len, g_app_uart_rx_buff, g_app_uart_rx_len) != EOK) 
    {
        //error case
        return 0;
    }
    length = g_app_uart_rx_len;
    return (length);
}

//Send AT command via uart
static uint32_t atcmd_write(const void *buffer, uint32_t length) 
{
    //uint32_t ret;
    //osal_printk("uart%d int mode send back!\r\n", CONFIG_UART1_BUS_ID);
    if (uapi_uart_write_int(CONFIG_UART1_BUS_ID, buffer, length, 0, uart_write_cb) == ERRCODE_SUCC) 
    {
        //osal_printk("uart%d send succ!\r\n", CONFIG_UART1_BUS_ID);
        return (length);
    }
    else{
        osal_printk("uart%d send failure!\r\n", CONFIG_UART1_BUS_ID);
        return (0);
    }
}
// End
#endif

#define INFO_PRINTF(format, ...) do {                                                           \
                                     osal_mutex_lock_timeout(&mutex_printf, OSAL_WAIT_FOREVER); \
                                     printf(format, __VA_ARGS__);                                \
                                     osal_mutex_unlock(&mutex_printf);                          \
                                 } while(0) 

//static const char *SEND_DATA = "Hello, UDP client, Already received your message!\r\n";

/*
 * Simple data exchange protocol between udp client and udp server 
 * Server        <---->       Client
 * {type, value}              {type, value}
 * 
 *                            Configuraion
 *               <----        {0x20, 1} reset operation continues till server is ready
 * {0x40, 2}     ---->        Server is ready 
 *                            
 *                            Sensor data exchange 
 *                            {SensorTag [0x60:], value [int][float][string]}
 *               <----        {0x60, 99} Sensor Tag 1
 * {0x40, 0x60}  ---->        Sensor tag =100 has been well received
 *                            in case timeout, resend any way
 * 
 *               <----        {0x61, 87} Sensor Tag 2
 * {0x40, 0x61}  ---->        Sensor tag =101 has been well received
 * 
 *                ... 
 */

 typedef struct {
    uint8_t data_type;
    union {
        int32_t value_i;
        float value_f;
        char value_s[64];
    };
} SensorData;

static SensorData sensor_data;

static void send_sensor_response(int sock_fd, struct sockaddr_in *addr, SensorData *data)
{
    if ((data == NULL) || (addr == NULL))
    {
        /* nothing can do */
        return;
    }

    char *p = (char *)data;
    int16_t numBytes = sizeof(SensorData)/sizeof(char);
    //printf("Sending sensor data.\r\n");
    sendto(sock_fd, p, numBytes, 0, (struct sockaddr *)addr, sizeof(struct sockaddr_in));
}

static int receive_sensor_data(int sock_fd, struct sockaddr_in *addr, char *data)
{
    socklen_t addr_length = sizeof(struct sockaddr_in);
    int bytes_received = recvfrom(sock_fd, data, 64/*sizeof(SensorData)*/, 0, (struct sockaddr *)addr, &addr_length);
    if (bytes_received <= 0)
    {
        //Panic if we can't receive any bytes 
        printf("No data receved from recvfrom().\r\n");
    }
    data[bytes_received] = '\0';
    //printf("Received %d bytes.\r\n", bytes_received);

#if 0 /* check buffer */
    char *p = (char *)data;
    for (int nnn=0; nnn<bytes_received; nnn++)
    {
        printf("Bytes[%d] = 0x%02x\r\n", nnn, p[nnn]);
    }
#endif

    //Can't use float type, need come back to check
    //float s_dat = 3.14f;
    //Test float point 
    //printf("s_dat = %.2f\r\n", s_dat);

    SensorData *d = (SensorData *)data;

    switch (d->data_type) 
    {
        // handle reset
        case 0x20:
            /* code */
            if (d->value_i == (int32_t)1)
            {
                printf("UDP Client request reset!\r\n");
                //send back reset response, server is now ready to collect sensor data
                sensor_data.data_type = 0x40;
                sensor_data.value_i   = 2;
                send_sensor_response(sock_fd, addr, &sensor_data);

                // Now is ready for sensor monitoring 
                // state machine is in ready state
            }
            else
            {
                printf("UDP send command code 0x%02x not yet supported.\r\n", d->value_i);
            }
            break;
        osal_mutex_lock(&g_sensor_mutex);
        //Pitch Value Case
        case 0x60:
            /* code */
            //printf("Pitch receive successfully\r\n");
            g_pitch_value = d->value_i;
            g_pitch_valid = 1;
            printf("Tag: 0x%02x, Pitch: %d.\r\n", d->data_type, d->value_i);
            if(d->value_i > 3000 || d->value_i < -3000 )
            {
            printf("Alarm: Pitch value is abnormal, indicating fall of old man.\n\r");
            }
            sensor_data.data_type = 0x40;
            sensor_data.value_i   = (int32_t)d->data_type;
            send_sensor_response(sock_fd, addr, &sensor_data);
            break;

        //Roll Value Case
        case 0x61:
            /* code */
            //printf("Roll receive successfully\r\n");
            g_roll_value = d->value_i;
            g_roll_valid = 1;
            printf("Tag: 0x%02x, Roll: %d.\r\n", d->data_type, d->value_i);
            sensor_data.data_type = 0x40;
            sensor_data.value_i   = (int32_t)d->data_type;
            send_sensor_response(sock_fd, addr, &sensor_data);
            break;
          
        //Yaw Value Case
        case 0x62:
            /* code */
            //printf("Yaw receive successfully\r\n");
            g_yaw_value = d->value_i;
            g_yaw_valid = 1;
            printf("Tag: 0x%02x, Yaw: %d.\r\n", d->data_type, d->value_i);
            sensor_data.data_type = 0x40;
            sensor_data.value_i   = (int32_t)d->data_type;
            send_sensor_response(sock_fd, addr, &sensor_data);
            break;
        
        //pitch angle rate Case
        case 0x63:
            gx_int_value = d->value_i;
            gx_int_valid = 1;
            printf("Tag: 0x%02x, Pitch_rate: %d.\r\n", d->data_type, d->value_i);
            sensor_data.data_type = 0x40;
            sensor_data.value_i   = (int32_t)d->data_type;
            send_sensor_response(sock_fd, addr, &sensor_data);
            break;
        //roll angle rate Case
        case 0x64:
            gy_int_value = d->value_i;
            gy_int_valid = 1;
            printf("Tag: 0x%02x, Yaw_rate: %d.\r\n", d->data_type, d->value_i);
            sensor_data.data_type = 0x40;
            sensor_data.value_i   = (int32_t)d->data_type;
            send_sensor_response(sock_fd, addr, &sensor_data);
            break;




#if 0   /* float is not support at the moment */           
        case 0x61:
            /* code */
            printf("UDP sent sensor #0x%02x with its value %.2f.\r\n", d->data_type, d->value_f);
            sensor_data.data_type = 0x40;
            sensor_data.value_i   = (int32_t)d->data_type;
            send_sensor_response(sock_fd, addr, &sensor_data);
            break;
#endif
        default:
            /* maybe not error */
            printf("UDP: Tag: 0x%02x, Value: %d.\r\n", d->data_type, d->value_i);
            sensor_data.data_type = 0x40;
            sensor_data.value_i   = (int32_t)d->data_type;
            send_sensor_response(sock_fd, addr, &sensor_data);
            break;
    }
    if(g_pitch_valid&&g_roll_valid&&g_yaw_valid&&gx_int_valid&&gy_int_valid)
    {
      g_send_ready = 1;

    }
    osal_mutex_unlock(&g_sensor_mutex);
    return(0);
}

static void gpio_set_value(pin_t pin)
{
    uapi_pin_set_mode(pin, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(pin, GPIO_DIRECTION_OUTPUT);
}

static void radar_led_init(void)
{
    // 1. 初始化所有GPIO并设置GPIO的类型
    uapi_gpio_init();
    gpio_set_value(CONFIG_RED_LED_PIN);
    gpio_set_value(CONFIG_GREEN_LED_PIN);
    gpio_set_value(CONFIG_YELLOW_LED_PIN);
}

static void radar_switch_green_on_off(bool onoff)
{
    if (onoff) {
        uapi_gpio_set_val(CONFIG_GREEN_LED_PIN, GPIO_LEVEL_LOW);
    } else {
        uapi_gpio_set_val(CONFIG_GREEN_LED_PIN, GPIO_LEVEL_HIGH);
    }
}

static void radar_switch_yellow_on_off(bool onoff)
{
    if (onoff) {
        uapi_gpio_set_val(CONFIG_YELLOW_LED_PIN, GPIO_LEVEL_LOW);
    } else {
        uapi_gpio_set_val(CONFIG_YELLOW_LED_PIN, GPIO_LEVEL_HIGH);
    }
}

static void radar_switch_red_on_off(bool onoff)
{
    if (onoff) {
        uapi_gpio_set_val(CONFIG_RED_LED_PIN, GPIO_LEVEL_LOW);
    } else {
        uapi_gpio_set_val(CONFIG_RED_LED_PIN, GPIO_LEVEL_HIGH);
    }
}

static void radar_ctrl_led(radar_result_t *res)
{
   

    if (res->is_human_presence) {
        radar_switch_green_on_off(true);
    } else {
        radar_switch_green_on_off(false);
    }
    if (res->lower_boundary == 0 && res->upper_boundary == RADAR_API_RANGE_NEAR) {
        printf("R 1 meters\r\n");
        radar_switch_red_on_off(true);
        radar_switch_yellow_on_off(true);
    } else if ((res->lower_boundary == RADAR_API_RANGE_NEAR && res->upper_boundary == RADAR_API_RANGE_MEDIUM)) {
        printf("R 2 meters\r\n");
        radar_switch_red_on_off(false);
        radar_switch_yellow_on_off(true);
    } else {
        printf("R xxxx meters\r\n");
        radar_switch_red_on_off(false);
        radar_switch_yellow_on_off(false);
    }
}


/*****************************************************************************
  Radar SoftAP+Socket sample用例
*****************************************************************************/
static errcode_t radar_start_softap(void)
{
    /* SoftAp接口的信息 */
    char ssid[WIFI_MAX_SSID_LEN] = "Top_One";
    char pre_shared_key[WIFI_MAX_KEY_LEN] = "123456789";
    softap_config_stru hapd_conf = {0};
    softap_config_advance_stru config = {0};
    char ifname[WIFI_IFNAME_MAX_SIZE + 1] = "ap0"; /* 创建的SoftAp接口名 */
    struct netif *netif_p = TD_NULL;
    ip4_addr_t   st_gw;
    ip4_addr_t   st_ipaddr;
    ip4_addr_t   st_netmask;
    IP4_ADDR(&st_ipaddr, WIFI_IP_1, WIFI_IP_2, WIFI_IP_3, WIFI_IP_4); /* IP地址设置：192.168.43.1 */
    IP4_ADDR(&st_netmask, WIFI_IP_5, WIFI_IP_5, WIFI_IP_5, 0); /* 子网掩码设置：255.255.255.0 */
    IP4_ADDR(&st_gw, WIFI_IP_1, WIFI_IP_2, WIFI_IP_3, WIFI_IP_4); /* 网关地址设置：192.168.43.2 */

    osal_msleep(WIFI_INIT_WAIT_TIME);
    printf("SoftAP try enable.\r\n");

    (void)memcpy_s(hapd_conf.ssid, sizeof(hapd_conf.ssid), ssid, sizeof(ssid));
    (void)memcpy_s(hapd_conf.pre_shared_key, WIFI_MAX_KEY_LEN, pre_shared_key, WIFI_MAX_KEY_LEN);
    hapd_conf.security_type = WIFI_SECURITY_TYPE; /* 3: 加密方式设置为WPA_WPA2_PSK */
    hapd_conf.channel_num = WIFI_CHANNEL_NUM; /* 12：工作信道设置为12信道 */
    hapd_conf.wifi_psk_type = 0;

    /* 配置SoftAp网络参数 */
    config.beacon_interval = WIFI_BECAON_INTERVAL; /* 100：Beacon周期设置为100ms */
    config.dtim_period = WIFI_DTIM_PERIOD; /* 2：DTIM周期设置为2 */
    config.gi = 0; /* 0：short GI默认关闭 */
    config.group_rekey = WIFI_GROUP_REKEY; /* 86400：组播秘钥更新时间设置为1天 */
    config.protocol_mode = WIFI_PROTOCOL_MODE; /* 4：协议类型设置为802.11b + 802.11g + 802.11n + 802.11ax */
    config.hidden_ssid_flag = WIFI_HIDDEN_SSID_FLAG; /* 1：不隐藏SSID */
    if (wifi_set_softap_config_advance(&config) != 0) {
        return -1;
    }
    /* 启动SoftAp接口 */
    if (wifi_softap_enable(&hapd_conf) != 0) {
        return -1;
    }
    /* 配置DHCP服务器 */
    netif_p = netif_find(ifname);
    if (netif_p == TD_NULL) {
        (void)wifi_softap_disable();
        return -1;
    }
    if (netifapi_netif_set_addr(netif_p, &st_ipaddr, &st_netmask, &st_gw) != 0) {
        (void)wifi_softap_disable();
        return -1;
    }
    if (netifapi_dhcps_start(netif_p, NULL, 0) != 0) {
        (void)wifi_softap_disable();
        return -1;
    }
    printf("SoftAp start success.\r\n");
    return 0;
}

static void radar_printf_res(radar_result_t *res)
{
    human_value = res->is_human_presence;
    printf("[RADAR_SAMPLE] lb:%u, hb:%u, hm:%u\r\n", res->lower_boundary, res->upper_boundary, res->is_human_presence);
    radar_ctrl_led(res);
}

typedef struct {
    uint8_t times; // 发射次数, 0-无限次
    uint8_t loop; // 单次雷达工作, TRx的波形数量
    uint8_t ant; // Rx天线数量
    uint8_t wave; // 波形选择, 0-320M/40M CTA, 1-160M/20M CW
    uint8_t dbg_type; // 维测方式. 0-不外发维测数据, 1-外发脉压后的数据, 2-外发相干累加后的数据
    uint16_t period; // 雷达工作间隔
} radar_driver_para_t;

static void radar_set_driver_para_weakref(radar_driver_para_t *para) __attribute__ ((weakref("radar_set_driver_para")));

static void radar_init_para(void)
{
    radar_driver_para_t para;
    para.ant = 0;
    para.dbg_type = RADAR_DEFAULT_DBG_TYPE;
    para.loop = RADAR_DEFAULT_LOOP;
    para.period = RADAR_DEFAULT_PERIOD;
    para.times = 0; // 1-使用软件控雷达, 0-使用硬件控雷达
    para.wave = RADAR_DEFAULT_WAVE;
    radar_set_driver_para_weakref(&para);
}


static void wifi_softap_udp_srv(const char *arg)
{
    UNUSED(arg);
    uint8_t buffer_str[256]; 
    uint8_t send_warning_flag = 0;
    uint8_t radar_message_is_send = 0;
    long long sum = 0;
    osal_msleep(11000);

    //if (sensor_data_available == 1)
    
    //setup uart1 for L610 
    app_uart_init_pin();
    app_uart_init_config();
    osal_mutex_init(&g_sensor_mutex);

    printf("uart%d int mode register receive callback start!\r\n", CONFIG_UART1_BUS_ID);
    if (uapi_uart_register_rx_callback(CONFIG_UART1_BUS_ID, UART_RX_CONDITION_FULL_OR_SUFFICIENT_DATA_OR_IDLE, 1,
                                       uart_read_cb /*app_uart_read_int_handler*/) == ERRCODE_SUCC) 
    {
        printf("uart%d int mode register receive callback succ!\r\n", CONFIG_UART1_BUS_ID);
    }

    event_ID = osEventFlagsNew(NULL);
    if (event_ID != NULL) {
        printf("ID = %d, Create event_ID is OK!\r\n", event_ID);
    }
    
        /* use AT commands to create connection to cloud  */
        //First, 关闭回显
        memset(g_app_uart_tx_buff, 0, sizeof(g_app_uart_tx_buff));
        snprintf((char *)g_app_uart_tx_buff,UART_TRANSFER_SIZE, "ATE0\r\n");
        atcmd_write(g_app_uart_tx_buff, sizeof(g_app_uart_tx_buff));
    
        //the we collect the response 
        memset(buffer_str, 0, sizeof(buffer_str));
        atcmd_read(buffer_str, g_app_uart_rx_len); 
        memset(buffer_str, 0, sizeof(buffer_str));
        printf("Command for ATE0,Receive Response from L610 is:%s\n\r", buffer_str);

        osal_msleep(20);                              
        //Then we send command to L610 to get IP for it
        memset(g_app_uart_tx_buff, 0, sizeof(g_app_uart_tx_buff));
        snprintf((char *)g_app_uart_tx_buff, UART_TRANSFER_SIZE, "AT+MIPCALL=1\r\n");
        atcmd_write(g_app_uart_tx_buff, sizeof(g_app_uart_tx_buff));
    
        //the we collect the response from L610
        memset(buffer_str, 0, sizeof(buffer_str));
        atcmd_read(buffer_str, g_app_uart_rx_len); 
        printf("Command for AT+MIPCALL=1,Receive Response from L610 is:%s\n\r", buffer_str);
        
        osal_msleep(20);
        //Third we send command to L610 to connect to Huawei Cloud
        memset(g_app_uart_tx_buff, 0, sizeof(g_app_uart_tx_buff));
        snprintf((char *)g_app_uart_tx_buff, UART_TRANSFER_SIZE, "AT+HMCON=0,60,\"117.78.5.125\",\"1883\",\"6862a0ded582f2001836aff7_L610test001\",\"123456789\",0\r\n");
        atcmd_write(g_app_uart_tx_buff, sizeof(g_app_uart_tx_buff));

        //the we collect the response 
        memset(buffer_str, 0, sizeof(buffer_str));
        atcmd_read(buffer_str, g_app_uart_rx_len); 
        printf("Command for connecting Huawei Cloud,Receive Response from L610 is:%s\n\r", buffer_str);
        osal_msleep(50);
    //setup uart2 end 

    while (1)
    {
        // Plan to do as below:
        /* firstly, check if any sensor data avaialble  */
        //if (sensor_data_available == 1)
        
            //memset(recv_buf, 0, 64);
            //receive_sensor_data(server_fd, &address, recv_buf);
            //osal_msleep(50);
        
        /* secondly, do analyziaiton and decide what data(radar warning or angle warning) should send to cloud */
        osal_mutex_lock(&g_sensor_mutex);
        int ready = g_send_ready;
        int pitch = g_pitch_value;
        int gx = gx_int_value;
        int gy = gy_int_value;
        //int roll = g_roll_value;
        //int yaw = g_yaw_value;
        osal_mutex_unlock(&g_sensor_mutex);

        osal_mutex_lock(&radar_mutex);
        uint8_t hm = human_value;
        osal_mutex_unlock(&g_sensor_mutex);
        
        /* and third, we transfer these data to clond */
        if (ready)
        {
        osal_msleep(50);
        sum = ((long long)gx*gx)+ ((long long)gy*gy);
        printf("The square sum of gx and gy:%lld\n\r",sum);
        //判断pitch的值是否异常,判断老人跌倒,并确认L610返回值含OK
        memset(g_app_uart_tx_buff, 0, sizeof(g_app_uart_tx_buff));
        if(sum>3500000)
        {
        if((pitch >3500 || pitch <-3500) && send_warning_flag ==0)
        {
        snprintf((char *)g_app_uart_tx_buff, UART_TRANSFER_SIZE, "AT+HMPUB=1,\"$oc/devices/6862a0ded582f2001836aff7_L610test001/sys/properties/report\",76,""\"{\\\"services\\\":[{\\\"service_id\\\":\\\"L610_server\\\",\\\"properties\\\":{\\\"data_transfer\\\":1}}]}\"\r\n");
        atcmd_write(g_app_uart_tx_buff, sizeof(g_app_uart_tx_buff));
        send_warning_flag = 1;
        osal_msleep(20);
        //the we collect the response 
        memset(buffer_str, 0, sizeof(buffer_str));    
        atcmd_read(buffer_str, g_app_uart_rx_len); 
        printf("Command for upload Warning message(pitch+roll && pitchroll rate are abnormal),Receive Response from L610 is:%s\n\r", buffer_str);
        } 
        else if((pitch >3500 || pitch <-3500)&& send_warning_flag == 1 )
        {
        osal_msleep(10);
        }
        else if((pitch <3500 && pitch >-3500)&& send_warning_flag == 1 )
        {
        send_warning_flag = 0;
        osal_msleep(10);
        }
        else{osal_msleep(10);}
        }
        else{
        if(send_warning_flag ==1 && (pitch <3500 && pitch >-3500)){
         send_warning_flag = 0;
        }
            osal_msleep(10);
        }

        //judge whether there is human, send one warning each time detect a new human(if there is persistent persence of human,no warnnig will be send)
        memset(g_app_uart_tx_buff, 0, sizeof(g_app_uart_tx_buff));
        if(radar_message_is_send==0 && hm == 1)
        {
        snprintf((char *)g_app_uart_tx_buff, UART_TRANSFER_SIZE, "AT+HMPUB=1,\"$oc/devices/6862a0ded582f2001836aff7_L610test001/sys/properties/report\",76,""\"{\\\"services\\\":[{\\\"service_id\\\":\\\"L610_server\\\",\\\"properties\\\":{\\\"data_transfer\\\":2}}]}\"\r\n");
        atcmd_write(g_app_uart_tx_buff, sizeof(g_app_uart_tx_buff));
        radar_message_is_send = 1;
        osal_msleep(10);
        //the we collect the response
        memset(buffer_str, 0, sizeof(buffer_str));
        atcmd_read(buffer_str, g_app_uart_rx_len); 
        printf("Command for uploading radar_trigged_humam_presence,Receive Response from L610 is:%s\n\r", buffer_str);
        }
        else if(radar_message_is_send == 1 && hm==1)
        {osal_msleep(10);}
        else if(radar_message_is_send ==1 && hm==0)
        {
        radar_message_is_send = 0;
        osal_msleep(10);}
        

        /*
        //Testing:For example we send 3axis value to the cloud
        memset(g_app_uart_tx_buff, 0, sizeof(g_app_uart_tx_buff));
        snprintf((char *)g_app_uart_tx_buff, UART_TRANSFER_SIZE, "AT+HMPUB=1,\"$oc/devices/6862a0ded582f2001836aff7_L610test001/sys/properties/report\",76,""\"{\\\"services\\\":[{\\\"service_id\\\":\\\"L610_server\\\",\\\"properties\\\":{\\\"pitch\\\":%d}}]}\"\r\n",pitch);
        atcmd_write(g_app_uart_tx_buff, UART_TRANSFER_SIZE);
        //Then we collect response from L610
        memset(buffer_str, 0, sizeof(buffer_str));
        atcmd_read(buffer_str, g_app_uart_rx_len); 
        printf("Command for sending pitch,Receive Response from L610 is:%s\n\r", buffer_str);
        */
            //清除本轮标志
            osal_mutex_lock(&g_sensor_mutex);
            g_pitch_valid = g_roll_valid = g_yaw_valid = gx_int_valid= gy_int_valid =0;
            g_send_ready = 0;
            osal_mutex_unlock(&g_sensor_mutex);
           

        }

        osal_msleep(200);
    }
}

static void radar_demo_init(const char *arg)
{
    UNUSED(arg);
    //printf("[RADAR_SAMPLE] radar_demo_init softap!\r\n");
    radar_led_init();
    radar_start_softap();
    radar_init_para();
    osal_mutex_init(&radar_mutex);
    uapi_radar_register_result_cb(radar_printf_res);
    // 启动雷达
    osal_msleep(WIFI_START_SOFTAP_DELAY);
    uapi_radar_set_status(RADAR_STATUS_START);

    for (;;) {
        uapi_radar_set_delay_time(8); // 设置退出延迟时间为8S,目前最小时间为8
        osal_msleep(RADAR_STATUS_QUERY_DELAY);
        uint8_t sts;
        uapi_radar_get_status(&sts);
        uint16_t time;
        uapi_radar_get_delay_time(&time);
        uint16_t iso;
        uapi_radar_get_isolation(&iso);
    }
}
static void sensor_data_srv(const char *arg)
{
    UNUSED(arg);
    int server_fd;
    struct sockaddr_in address;
    socklen_t address_length;
    char recv_buf[64];
    /* waiting 10s till wifi and radar initialization is complete */
    osal_msleep(10000);

    /* Create socket */
    printf("Start wifi udp server!\r\n");
    if ((server_fd = socket(AF_INET, SOCK_DGRAM, 0)) != ERRCODE_SUCC) {
        printf("create socket failed!\r\n");
    }
    printf("create socket succ!\r\n");

    /* Binding */
    address.sin_family      = AF_INET;
    address.sin_port        = htons(SERVER_PORT);
    address.sin_addr.s_addr = INADDR_ANY;
    address_length          = sizeof(address);
    if (bind(server_fd, (const struct sockaddr *)&address, address_length) < 0)
    {
        printf("Binding failed!");
    }
    printf("udp server is now listening on port #%d\r\n", SERVER_PORT);


    for (;;) {
        
        osal_msleep(50);
        memset(recv_buf, 0, 64);
        receive_sensor_data(server_fd, &address, recv_buf);
        

    }    
}



static void radar_entry(void)
{
    /* We create 2 tasks handling Radar and WIFI respecively */    
    osal_task *task_handle      = NULL;
    osal_task *task_handle_wifi = NULL;
    osal_task *task_handle_sensor = NULL;
    // osal_task *task_handle_uart = NULL;

    osal_mutex_init(&mutex_printf);
    osal_kthread_lock();
    /* Radar task */
    task_handle      = osal_kthread_create((osal_kthread_handler)radar_demo_init, 0, "RadarTask", RADAR_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, RADAR_TASK_PRIO);
        osal_kfree(task_handle);
    }

    /* Wifi task */
    task_handle_wifi = osal_kthread_create((osal_kthread_handler)wifi_softap_udp_srv, 0, "WifiSoftapTask", 0x1000);
    if (task_handle_wifi != NULL) {
        /* WIFI task is less important than Radar task */
        osal_kthread_set_priority(task_handle_wifi, (RADAR_TASK_PRIO -1));
        osal_kfree(task_handle_wifi);
    }
    /*Get sensor data task*/
    task_handle_sensor = osal_kthread_create((osal_kthread_handler)sensor_data_srv, 0, "SensordataTask", 0x1000);
    if (task_handle_sensor != NULL) {
        /* WIFI task is less important than Radar task */
        osal_kthread_set_priority(task_handle_sensor, (RADAR_TASK_PRIO -2));
        osal_kfree(task_handle_sensor);
    }

#if 0   
    // remove the task and put everyting into wifi task   
    /* UART task */
    task_handle_uart = osal_kthread_create((osal_kthread_handler)uart_task, 0, "UartTask", UART_TASK_STACK_SIZE);
    if (task_handle_uart != NULL) {
        /* UART task is the least important*/
        osal_kthread_set_priority(task_handle_uart, (UART_TASK_PRIO));
        osal_kfree(task_handle_uart);
    }
#endif     

    osal_kthread_unlock();
    osal_mutex_destroy(&mutex_printf);
}

/* Run the radar_entry. */
app_run(radar_entry);

