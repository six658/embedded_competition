/*
 * Copyright (c) 2024 HiSilicon Technologies CO., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "lwip/netifapi.h"
#include "wifi_hotspot.h"
#include "wifi_hotspot_config.h"
#include "stdlib.h"
#include "uart.h"
#include "lwip/nettool/misc.h"
#include "soc_osal.h"
#include "app_init.h"
#include "cmsis_os2.h"
#include "wifi_device.h"
#include "wifi_event.h"
#include "lwip/sockets.h"
#include "lwip/ip4_addr.h"
#include "i2c.h"
#include "pinctrl.h"
#include "spi.h"
#include "gpio.h"
#include "math.h"

#define WIFI_TASK_STACK_SIZE 0x2000
#define WIFI_SCAN_AP_LIMIT 64
#define WIFI_CONN_STATUS_MAX_GET_TIMES 5 /* 启动连接之后，判断是否连接成功的最大尝试次数 */
#define DHCP_BOUND_STATUS_MAX_GET_TIMES 20 /* 启动DHCP Client端功能之后，判断是否绑定成功的最大尝试次数 */
#define WIFI_STA_IP_MAX_GET_TIMES 5 /* 判断是否获取到IP的最大尝试次数 */

#define CONFIG_WIFI_SSID "Top_One"        // ssid is top one
#define CONFIG_WIFI_PWD "123456789"        // password for ap
#define CONFIG_SERVER_IP "192.168.130.1" // server ip
#define CONFIG_SERVER_PORT 8765            // port number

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
 *                            {SensorTag [0x100:], value [int][float][string]}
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
        char value_s[16];
    };
} SensorData;

/* udp tes string */
//static const char *SEND_DATA = "Hello! this comes from udp client!\r\n";
//static char trx_buffer[128];

/* Compiling issue, Fixme 
SensorData s_data[] = {
    {{1}, {9}},    
    {{2}, {99}},
    {{3}, {999}},
    {{4}, {9999}},
    {{5}, {99999}},
    {{6}, {3.14f}},
    {{7}, {'H', 'e', 'l', 'l', 'o', '!'}}
};
*/
//static SensorData sensor_data;

#if 1 /* avoid compilation error */
static void send_sensor_data(int sock_fd, struct sockaddr_in *addr, SensorData *data)
{
    char *p;
    if ((data == NULL) || (addr == NULL))
    {
        /* nothing can do */
        return;
    }

    p = (char *)data;
    int16_t numBytes = sizeof(SensorData)/sizeof(char);

#if 0    
    printf("Sensor date %d bytes\r\n", numBytes);
    for (int nnn=0; nnn<numBytes; nnn++)
    {
        printf("Bytes[%d] = 0x%02x\r\n", nnn, p[nnn]);
    }
#endif
    
    printf("Sending Sensor data...\r\n");
    sendto(sock_fd, p, numBytes, 0, (struct sockaddr *)addr, sizeof(struct sockaddr_in));
}

static int receive_sensor_response(int sock_fd, struct sockaddr_in *addr, char *data)
{
    socklen_t addr_length = sizeof(struct sockaddr_in);
    int bytes_received = recvfrom(sock_fd, data, 64, 0, (struct sockaddr *)addr, &addr_length);
    if (bytes_received < 0)
    {
        //Panic if we can't receive any bytes 
        printf("Received failed!\r\n");
    }
    data[bytes_received] = '\0';
    printf("Received %d bytes.\r\n", bytes_received);

    SensorData *d = (SensorData *)data;
    printf("Server response: Tag: 0x%02x, value: %d\r\n", d->data_type, d->value_i);

#if 0
    switch (d->data_type) 
    {
        case 0x40:
            /* code */
            printf("Server response type 0x%08x and value 0x%08x", d->data_type, d->value_i);
            return(d->value_i);

        default:
            /* error */
            return(-1);
    }
#endif 
    
    return 0;           
}
#endif

static void wifi_scan_state_changed(td_s32 state, td_s32 size)
{
    UNUSED(state);
    UNUSED(size);
    printf("Scan done!\r\n");
    return;
}
static void wifi_connection_changed(td_s32 state, const wifi_linked_info_stru *info, td_s32 reason_code)
{
    UNUSED(reason_code);

    if (state == WIFI_STATE_AVALIABLE)
        printf("[WiFi]:%s, [RSSI]:%d\r\n", info->ssid, info->rssi);
}
/*****************************************************************************
  STA 扫描-关联 sample用例
*****************************************************************************/
static errcode_t example_get_match_network(const char *expected_ssid,
                                           const char *key,
                                           wifi_sta_config_stru *expected_bss)
{
    uint32_t num = WIFI_SCAN_AP_LIMIT; /* 64:扫描到的Wi-Fi网络数量 */
    uint32_t bss_index = 0;

    /* 获取扫描结果 */
    uint32_t scan_len = sizeof(wifi_scan_info_stru) * WIFI_SCAN_AP_LIMIT;
    wifi_scan_info_stru *result = osal_kmalloc(scan_len, OSAL_GFP_ATOMIC);
    if (result == NULL) {
        return ERRCODE_MALLOC;
    }

    memset_s(result, scan_len, 0, scan_len);
    if (wifi_sta_get_scan_info(result, &num) != ERRCODE_SUCC) {
        osal_kfree(result);
        return ERRCODE_FAIL;
    }

    /* 筛选扫描到的Wi-Fi网络，选择待连接的网络 */
    for (bss_index = 0; bss_index < num; bss_index++) {
        if (strlen(expected_ssid) == strlen(result[bss_index].ssid)) {
            if (memcmp(expected_ssid, result[bss_index].ssid, strlen(expected_ssid)) == 0) {
                break;
            }
        }
    }

    /* 未找到待连接AP,可以继续尝试扫描或者退出 */
    if (bss_index >= num) {
        osal_kfree(result);
        return ERRCODE_FAIL;
    }
    /* 找到网络后复制网络信息和接入密码 */
    if (memcpy_s(expected_bss->ssid, WIFI_MAX_SSID_LEN, result[bss_index].ssid, WIFI_MAX_SSID_LEN) != EOK) {
        osal_kfree(result);
        return ERRCODE_MEMCPY;
    }
    if (memcpy_s(expected_bss->bssid, WIFI_MAC_LEN, result[bss_index].bssid, WIFI_MAC_LEN) != EOK) {
        osal_kfree(result);
        return ERRCODE_MEMCPY;
    }
    expected_bss->security_type = result[bss_index].security_type;
    if (memcpy_s(expected_bss->pre_shared_key, WIFI_MAX_KEY_LEN, key, strlen(key)) != EOK) {
        osal_kfree(result);
        return ERRCODE_MEMCPY;
    }
    expected_bss->ip_type = DHCP; /* IP类型为动态DHCP获取 */
    osal_kfree(result);
    return ERRCODE_SUCC;
}

static errcode_t wifi_connect(void)
{
    char ifname[WIFI_IFNAME_MAX_SIZE + 1] = "wlan0"; /* WiFi STA 网络设备名 */
    wifi_sta_config_stru expected_bss = {0};         /* 连接请求信息 */
    const char expected_ssid[] = CONFIG_WIFI_SSID;
    const char key[] = CONFIG_WIFI_PWD; /* 待连接的网络接入密码 */
    struct netif *netif_p = NULL;
    wifi_linked_info_stru wifi_status;
    uint8_t index = 0;

    /* 创建STA */
    if (wifi_sta_enable() != ERRCODE_SUCC) {
        printf("STA enbale fail !\r\n");
        return ERRCODE_FAIL;
    }
    do {
        printf("Start Scan !\r\n");
        (void)osDelay(100); /* 100: 延时1s  */
        /* 启动STA扫描 */
        if (wifi_sta_scan() != ERRCODE_SUCC) {
            printf("STA scan fail, try again !\r\n");
            continue;
        }

        (void)osDelay(300); /* 300: 延时3s  */

        /* 获取待连接的网络 */
        if (example_get_match_network(expected_ssid, key, &expected_bss) != ERRCODE_SUCC) {
            printf("Can not find AP, try again !\r\n");
            continue;
        }

        printf("STA start connect.\r\n");
        /* 启动连接 */
        if (wifi_sta_connect(&expected_bss) != ERRCODE_SUCC) {
            continue;
        }

        /* 检查网络是否连接成功 */
        for (index = 0; index < WIFI_CONN_STATUS_MAX_GET_TIMES; index++) {
            (void)osDelay(50); /* 50： 延时500ms */
            memset_s(&wifi_status, sizeof(wifi_linked_info_stru), 0, sizeof(wifi_linked_info_stru));
            if (wifi_sta_get_ap_info(&wifi_status) != ERRCODE_SUCC) {
                continue;
            }
            if (wifi_status.conn_state == WIFI_CONNECTED) {
                break;
            }
        }
        if (wifi_status.conn_state == WIFI_CONNECTED) {
            break; /* 连接成功退出循环 */
        }
    } while (1);

    /* DHCP获取IP地址 */
    netif_p = netifapi_netif_find(ifname);
    if (netif_p == NULL) {
        return ERRCODE_FAIL;
    }

    if (netifapi_dhcp_start(netif_p) != ERR_OK) {
        printf("STA DHCP Fail.\r\n");
        return ERRCODE_FAIL;
    }

    for (uint8_t i = 0; i < DHCP_BOUND_STATUS_MAX_GET_TIMES; i++) {
        (void)osDelay(50); /* 延时500ms */
        if (netifapi_dhcp_is_bound(netif_p) == ERR_OK) {
            printf("STA DHCP bound success.\r\n");
            break;
        }
    }

    for (uint8_t i = 0; i < WIFI_STA_IP_MAX_GET_TIMES; i++) {
        osDelay(1); /* 1: 延时10ms  */
        if (netif_p->ip_addr.u_addr.ip4.addr != 0) {
            printf("STA IP %u.%u.%u.%u\r\n", (netif_p->ip_addr.u_addr.ip4.addr & 0x000000ff),
                   (netif_p->ip_addr.u_addr.ip4.addr & 0x0000ff00) >> 8,   /* 8: 移位  */
                   (netif_p->ip_addr.u_addr.ip4.addr & 0x00ff0000) >> 16,  /* 16: 移位  */
                   (netif_p->ip_addr.u_addr.ip4.addr & 0xff000000) >> 24); /* 24: 移位  */

            /* 连接成功 */
            printf("STA connect success.\r\n");
            return ERRCODE_SUCC;
        }
    }
    printf("STA connect fail.\r\n");
    return ERRCODE_FAIL;
}

// Sensor code start
#define CONFIG_I2C_SCL_MASTER_PIN 15
#define CONFIG_I2C_SDA_MASTER_PIN 16
#define CONFIG_I2C_MASTER_PIN_MODE 2
#define CONFIG_I2C_MASTER_BUS_ID 1
#define I2C_MASTER_ADDR 0x0
#define I2C_SLAVE1_ADDR 0xD4  // SA0 = 0, or 0xD6 if SA0 = 1
#define I2C_SET_BANDRATE 400000

static void app_i2c_init_pin(void)
{
    /* I2C pinmux. */
    uapi_pin_set_mode(CONFIG_I2C_SCL_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    uapi_pin_set_mode(CONFIG_I2C_SDA_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
}
// sendor code end

// Sensor attached to spi
#define SPI_READ ((unsigned char)0x80)
#define SPI_WRITE ((unsigned char)0x00)

/* sensor output data */
#define LSM6DSL_OUTX_L_G 0X22
#define LSM6DSL_OUTX_H_G 0X23
#define LSM6DSL_OUTY_L_G 0X24
#define LSM6DSL_OUTY_H_G 0X25
#define LSM6DSL_OUTZ_L_G 0X26
#define LSM6DSL_OUTZ_H_G 0X27

#define LSM6DSL_OUTX_L_XL 0X28
#define LSM6DSL_OUTX_H_XL 0X29
#define LSM6DSL_OUTY_L_XL 0X2A
#define LSM6DSL_OUTY_H_XL 0X2B
#define LSM6DSL_OUTZ_L_XL 0X2C
#define LSM6DSL_OUTZ_H_XL 0X2D
/* sensor control reg */
#define LSM6DSL_CTRL1_XL 0X10
#define LSM6DSL_CTRL2_G 0X11
#define LSM6DSL_CTRL3_C 0X12
#define LSM6DSL_CTRL8_XL 0X17
#define LSM6DSL_CTRL9_XL 0X18
#define LSM6DSL_CTRL10_C 0X19
#define LSM6DSL_INT2_CTRL 0X0E
#define LSM6DSL_WHO_AM_I 0x0F // get id
#define LSM6DSL_STATUS_REG 0x1E

#define LSM6DSL_SENSORHUB11_REG 0X38
#define LSM6DSL_TAP_CFG 0X58
#define LSM6DSL_TAP_THS_6D 0X59
#define LSM6DSL_INT_DUR2 0X5A
#define LSM6DSL_WAKE_UP_THS 0X5B
#define LSM6DSL_WAKE_UP_DUR 0X5C
#define LSM6DSL_FREE_FALL 0X5D
#define LSM6DSL_MD1_CFG 0X5E

#define SPI_SLAVE_NUM 1
#define SPI_BUS_CLK 32000000
#define SPI_FREQUENCY 2
#define SPI_CLK_POLARITY 1
#define SPI_CLK_PHASE 1
#define SPI_FRAME_FORMAT 0
#define SPI_FRAME_FORMAT_STANDARD 0
#define SPI_FRAME_SIZE_8 0x1f
#define SPI_TMOD 0
#define SPI_WAIT_CYCLES 0x10

//GPIO used for spi 
#define CONFIG_SPI_DI_MASTER_PIN 11
#define CONFIG_SPI_DO_MASTER_PIN 9
#define CONFIG_SPI_CLK_MASTER_PIN 7
#define CONFIG_SPI_CS_MASTER_PIN 8

#define CONFIG_SPI_MASTER_PIN_MODE 3
#define CONFIG_SPI_TRANSFER_LEN 2
#define CONFIG_SPI_MASTER_BUS_ID 0

#define gyroKp (20.0f)     // 比例增益支配率收敛到加速度计/磁强计
#define gyroKi (0.0004f)   // 积分增益支配率的陀螺仪偏见的衔接
#define gyroHalfT (0.005f) // 采样周期的一半
#define PAI 3.14
#define DEGREES 180

float q0 = 1, q1 = 0, q2 = 0, q3 = 0;        // 四元数的元素，代表估计方向
float exInt = 0, eyInt = 0, ezInt = 0;       // 按比例缩小积分误差
float g_gyro_yaw, g_gyro_pitch, g_gyro_roll; // 偏航角，俯仰角，翻滚角
float gx, gy;                                //俯仰角速度，翻滚角速度
static float yaw_conv = 0.0f;


static void app_spi_init_pin(void)
{
    uapi_pin_set_mode(CONFIG_SPI_DI_MASTER_PIN, CONFIG_SPI_MASTER_PIN_MODE);
    uapi_pin_set_mode(CONFIG_SPI_DO_MASTER_PIN, CONFIG_SPI_MASTER_PIN_MODE);
    uapi_pin_set_mode(CONFIG_SPI_CLK_MASTER_PIN, CONFIG_SPI_MASTER_PIN_MODE);
    uapi_pin_set_mode(CONFIG_SPI_CS_MASTER_PIN, 0);
    uapi_gpio_set_dir(CONFIG_SPI_CS_MASTER_PIN, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(CONFIG_SPI_CS_MASTER_PIN, GPIO_LEVEL_HIGH);
}

static uint8_t gyro_spi_write_read(uint8_t addr, uint8_t writedata, uint8_t *rx_data)
{
    uint32_t ret = 0;
    uint8_t tx_data[CONFIG_SPI_TRANSFER_LEN] = {addr, writedata};
    spi_xfer_data_t data = {
        .tx_buff = tx_data,
        .tx_bytes = CONFIG_SPI_TRANSFER_LEN,
        .rx_buff = rx_data,
        .rx_bytes = CONFIG_SPI_TRANSFER_LEN,
    };
    uapi_gpio_set_val(CONFIG_SPI_CS_MASTER_PIN, GPIO_LEVEL_LOW);

    ret = uapi_spi_master_write(CONFIG_SPI_MASTER_BUS_ID, &data, 0xFFFFFFFF);
    if (ret != 0) {
        printf("spi = %0x master send failed\r\n", ret);
        return ret;
    }
    ret = uapi_spi_master_read(CONFIG_SPI_MASTER_BUS_ID, &data, 0xFFFFFFFF);
    if (ret != 0) {
        printf("spi = %0x master read failed\r\n", ret);
        return ret;
    }
    for (int i = 0; i < 2; i++) {
        //printf("%0x, readbuff[%d] = %0x\r\n", tx_data[0], i, data.rx_buff[i]);
    }
    uapi_gpio_set_val(CONFIG_SPI_CS_MASTER_PIN, GPIO_LEVEL_HIGH);
    return data.rx_buff[1];
}

void  IMU_YAW_CAL(float gyroZ)
{
    //int ret = 0;

    //static char Pitchline[32] = {0};
    //static char Rollline[32] = {0};
    //static char Yawline[32] = {0};

    static float dt = 0.03; // 0.03代表300ms读取陀螺仪数据
    static float yaw = 0.0f, temp = 0.0f;
// 除去零偏
#if 0
    static int a = 0;
    a++;
    if (hi_get_seconds() <= 5) { // 5s
        printf("---------times-----------:%d\n", a);
    }
#endif
    if (fabs(gyroZ) < 0.04) { // 0.04标准值
        temp = 0;
    } else {
        temp = gyroZ * dt;
    }
    yaw += temp;
    yaw_conv = yaw * 57.32; // 57.32 初始值
    // 360°一个循环
    if (fabs(yaw_conv) > 360.0f) {
        if ((yaw_conv) < 0) {
            yaw_conv += 360.0f;
        } else {
            yaw_conv -= 360.0f;
        }
    }

    //ssd1306_SetCursor(0, 15); // 0为横坐标，15为纵坐标
    //ret = sprintf(Pitchline, "Pitch: %.2f", g_gyro_pitch);
    //if (ret < 0) {
    //    printf("Pitch failed\r\n");
    //}
    // show g_gyro_pitch via uart instead of OLED
    //ssd1306_DrawString(Pitchline, Font_7x10, White);
    //char templine[32] = {0};
    //printf(templine,"Pitch:%.2f", g_gyro_pitch);
    //printf("printing pitch");
    printf("Pitch:%d\r\n", (int)(g_gyro_pitch*100));
    //printf("Pitch: %.2f", g_gyro_pitch);

    //ssd1306_SetCursor(0, 30); // 0为横坐标，30为纵坐标
    //ret = sprintf(Rollline, "roll: %.2f", g_gyro_roll);
    //if (ret < 0) {
    //    printf("roll failed\r\n");
    //}
    //ssd1306_DrawString(Rollline, Font_7x10, White);
    
    //memset(templine, 0, 32);
    //sprintf(templine,"Roll:%.2f", g_gyro_roll);
    //printf("printing roll");
    printf("Roll:%d\r\n", (int)(g_gyro_roll*100));
    //printf("roll: %.2f", g_gyro_roll);

    //ssd1306_SetCursor(0, 0); // 0为横坐标，0为纵坐标
    //ret = sprintf(Yawline, "roll: %.2f", yaw_conv);
    //if (ret < 0) {
    //    printf("yaw failed\r\n");
    //}
    //ssd1306_DrawString(Yawline, Font_7x10, White);
    //ssd1306_UpdateScreen();

    printf("yaw: %df\r\n", (int)(yaw_conv*100));
    
    


}

void GetRoll(float atan2x, float atan2y)
{
    float atan2_x = atan2x;
    float atan2_y = atan2y;
    
    if (atan2_x > 0) {
        g_gyro_roll = atan(atan2_y / atan2_x) * DEGREES / PAI;
    } else if (atan2_x < 0 && atan2_y >= 0) {
        g_gyro_roll = atan(atan2_y / atan2_x) * DEGREES / PAI + DEGREES;
    } else if (atan2_x < 0 && atan2_y < 0) {
        g_gyro_roll = atan(atan2_y / atan2_x) * DEGREES / PAI - DEGREES;
    } else if (atan2_y > 0 && atan2_x == 0) {
        g_gyro_roll = 90; // 90°
    } else if (atan2_y < 0 && atan2_x == 0) {
        g_gyro_roll = -90; // -90°
    } else {
        printf("undefined\n");
    }
}

void GetPitch(float atan2x, float atan2y)
{
    float atan2_x = atan2x;
    float atan2_y_pitch = atan2y;
    if (atan2_x > 0) {
        g_gyro_pitch = atan(atan2_y_pitch / atan2_x) * DEGREES / PAI;
    } else if (atan2_x < 0 && atan2_y_pitch >= 0) {
        g_gyro_pitch = atan(atan2_y_pitch / atan2_x) * DEGREES / PAI + DEGREES;
    } else if (atan2_x < 0 && atan2_y_pitch < 0) {
        g_gyro_pitch = atan(atan2_y_pitch / atan2_x) * DEGREES / PAI - DEGREES;
    } else if (atan2_y_pitch > 0 && atan2_x == 0) {
        g_gyro_pitch = 90; // 90°
    } else if (atan2_y_pitch < 0 && atan2_x == 0) {
        g_gyro_pitch = -90; // -90°
    } else {
        printf("undefined\n");
    }
}

void IMU_Attitude_cal(float gcx, float gcy, float gcz, float acx, float acy, float acz)
{
    float norm;
    float vx, vy, vz;
    float ex, ey, ez;
    float atan2_x, atan2_y;
    float atan2_y_pitch;
    float ax = acx, ay = acy, az = acz;
    float gz = gcz;
    gx = gcx, gy = gcy;

    // 把采集到的三轴加速度转化为单位向量，即向量除以模
    norm = (float)sqrt((float)(ax * ax + ay * ay + az * az));
    if (norm == 0) {
        printf("209 norm = 0,failed\n");
    }
    ax = ax / norm;
    ay = ay / norm;
    az = az / norm;

    // 把四元素换算成方向余弦中的第三行的三个元素
    // vx、vy、vz其实就是上一次的欧拉角(四元数)机体参考坐标系换算出来的重力的单位向量
    vx = 2 * (q1 * q3 - q0 * q2); // 2计算系数
    vy = 2 * (q0 * q1 + q2 * q3); // 2计算系数
    vz = q0 * q0 - q1 * q1 - q2 * q2 + q3 * q3;

    // 对向量叉乘，求出姿态误差
    // ex、ey、ez为三轴误差元素
    ex = (ay * vz - az * vy);
    ey = (az * vx - ax * vz);
    ez = (ax * vy - ay * vx);

    // 叉乘向量仍旧是机体坐标系上的，而陀螺仪积分误差也是机体坐标系
    // 而且叉积的大小与陀螺仪误差成正比，正好拿来纠正陀螺
    exInt = exInt + ex * gyroKi;
    eyInt = eyInt + ey * gyroKi;
    ezInt = ezInt + ez * gyroKi;

    // 调整后的陀螺仪测量
    gx = gx + gyroKp * ex + exInt;
    gy = gy + gyroKp * ey + eyInt;
    gz = gz + gyroKp * ez + ezInt;

    // 使用一阶龙格库塔解四元数微分方程
    q0 = q0 + (-q1 * gx - q2 * gy - q3 * gz) * gyroHalfT;
    q1 = q1 + (q0 * gx + q2 * gz - q3 * gy) * gyroHalfT;
    q2 = q2 + (q0 * gy - q1 * gz + q3 * gx) * gyroHalfT;
    q3 = q3 + (q0 * gz + q1 * gy - q2 * gx) * gyroHalfT;

    // 四元数归一化
    norm = sqrt(q0 * q0 + q1 * q1 + q2 * q2 + q3 * q3);
    if (norm == 0) {
        printf("247 norm = 0,failed\n");
    }
    q0 = q0 / norm;
    q1 = q1 / norm;
    q2 = q2 / norm;
    q3 = q3 / norm;

    // 计算姿态角，本文Roll为横滚角，Pitch为俯仰角
    atan2_x = -2 * q1 * q1 - 2 * q2 * q2 + 1; // 2 计算参数
    atan2_y = 2 * q2 * q3 + 2 * q0 * q1;      // 2 计算参数
    
    GetRoll(atan2_x, atan2_y);
    // 俯仰角
    atan2_y_pitch = -2 * q1 * q3 + 2 * q0 * q2; // 2 计算参数
 
    GetPitch(atan2_x, atan2_y_pitch);
    printf("angle_rate_gx: %d\r\n", (int)(gx*100));
    printf("angle_rate_gy: %d\r\n", (int)(gy*100));
}

void Lsm_Get_RawAcc(void)
{
    unsigned char buf[12] = {0};
    short acc_x = 0, acc_y = 0, acc_z = 0;
    float acc_x_conv = 0, acc_y_conv = 0, acc_z_conv = 0;
    short ang_rate_x = 0, ang_rate_y = 0, ang_rate_z = 0;
    float ang_rate_x_conv = 0, ang_rate_y_conv = 0, ang_rate_z_conv = 0;
    unsigned char read_buff[2] = {0};
    if ((gyro_spi_write_read(LSM6DSL_STATUS_REG | SPI_READ, 0xff, read_buff) & 0x01) != 0) {

        buf[0] = gyro_spi_write_read(LSM6DSL_OUTX_H_XL | SPI_READ, 0xff, read_buff);
        buf[1] = gyro_spi_write_read(LSM6DSL_OUTX_L_XL | SPI_READ, 0xff, read_buff);
        buf[2] = gyro_spi_write_read(LSM6DSL_OUTY_H_XL | SPI_READ, 0xff, read_buff);
        buf[3] = gyro_spi_write_read(LSM6DSL_OUTY_L_XL | SPI_READ, 0xff, read_buff);
        buf[4] = gyro_spi_write_read(LSM6DSL_OUTZ_H_XL | SPI_READ, 0xff, read_buff);
        buf[5] = gyro_spi_write_read(LSM6DSL_OUTZ_L_XL | SPI_READ, 0xff, read_buff);

        buf[6] = gyro_spi_write_read(LSM6DSL_OUTX_H_G | SPI_READ, 0xff, read_buff);
        buf[7] = gyro_spi_write_read(LSM6DSL_OUTX_L_G | SPI_READ, 0xff, read_buff);
        buf[8] = gyro_spi_write_read(LSM6DSL_OUTY_H_G | SPI_READ, 0xff, read_buff);
        buf[9] = gyro_spi_write_read(LSM6DSL_OUTY_L_G | SPI_READ, 0xff, read_buff);
        buf[10] = gyro_spi_write_read(LSM6DSL_OUTZ_H_G | SPI_READ, 0xff, read_buff);
        buf[11] = gyro_spi_write_read(LSM6DSL_OUTZ_L_G | SPI_READ, 0xff, read_buff);

        ang_rate_x = (buf[6] << 8) | buf[7];   // 将buff6 右移8位在与上buff 7
        ang_rate_y = (buf[8] << 8) | buf[9];   // 将buff8 右移8位在与上buff 9
        ang_rate_z = (buf[10] << 8) | buf[11]; // 将buff10 右移8位在与上buff 11

        acc_x = (buf[0] << 8) | buf[1]; // 将buff0 右移8位在与上buff 1
        acc_y = (buf[2] << 8) | buf[3]; // 将buff2 右移8位在与上buff 3
        acc_z = (buf[4] << 8) | buf[5]; // 将buff4 右移8位在与上buff 5

        ang_rate_x_conv = PAI / 180.0 * ang_rate_x / 14.29; // 180.0代表度数 14.29量程
        ang_rate_y_conv = PAI / 180.0 * ang_rate_y / 14.29; // 180.0代表度数 14.29量程
        ang_rate_z_conv = PAI / 180.0 * ang_rate_z / 14.29; // 180.0代表度数 14.29量程

        acc_x_conv = acc_x / 4098.36; // 4098.36量程
        acc_y_conv = acc_y / 4098.36; // 4098.36量程
        acc_z_conv = acc_z / 4098.36; // 4098.36量程


        //printf("Start imu\n\r");
        IMU_Attitude_cal(ang_rate_x_conv, ang_rate_y_conv, ang_rate_z_conv, acc_x_conv, acc_y_conv, acc_z_conv);
        IMU_YAW_CAL(ang_rate_z_conv);
    }
}

void Lsm6d3s_Init(void)
{
    uint8_t read_buff[CONFIG_SPI_TRANSFER_LEN] = {0};
    gyro_spi_write_read(LSM6DSL_CTRL3_C, 0x34, read_buff);
    gyro_spi_write_read(LSM6DSL_CTRL2_G, 0X4C, read_buff);
    gyro_spi_write_read(LSM6DSL_CTRL10_C, 0x38, read_buff);
    gyro_spi_write_read(LSM6DSL_CTRL1_XL, 0x4F, read_buff);
    gyro_spi_write_read(LSM6DSL_TAP_CFG, 0x10, read_buff);
    gyro_spi_write_read(LSM6DSL_WAKE_UP_DUR, 0x00, read_buff);
    gyro_spi_write_read(LSM6DSL_WAKE_UP_THS, 0x02, read_buff);
    gyro_spi_write_read(LSM6DSL_TAP_THS_6D, 0x40, read_buff);
    gyro_spi_write_read(LSM6DSL_CTRL8_XL, 0x01, read_buff);
}

static void app_spi_master_init_config(void)
{
    spi_attr_t config = {0};
    spi_extra_attr_t ext_config = {0};

    config.is_slave = false;
    config.slave_num = SPI_SLAVE_NUM;
    config.bus_clk = SPI_BUS_CLK;
    config.freq_mhz = SPI_FREQUENCY;
    config.clk_polarity = SPI_CLK_POLARITY;
    config.clk_phase = SPI_CLK_PHASE;
    config.frame_format = SPI_FRAME_FORMAT;
    config.spi_frame_format = HAL_SPI_FRAME_FORMAT_STANDARD;
    // config.frame_size = SPI_FRAME_SIZE_8; // 80001338代表发送数据的格式不对，需要修改配置参数
    config.frame_size = HAL_SPI_FRAME_SIZE_8;
    config.tmod = SPI_TMOD;
    config.sste = 1;

    ext_config.qspi_param.wait_cycles = SPI_WAIT_CYCLES;
    int ret = uapi_spi_init(CONFIG_SPI_MASTER_BUS_ID, &config, &ext_config);
    if (ret != 0) {
        printf("spi init fail %0x\r\n", ret);
    }
}

static int sta_sample_init(const char *argument)
{
    argument = argument;
    int sock_fd;
    // 服务器的地址信息
    struct sockaddr_in send_addr;
    //socklen_t addr_length = sizeof(send_addr);
    char recv_buf[64];
    SensorData s_dat;

    wifi_event_stru wifi_event_cb = {0};

    wifi_event_cb.wifi_event_scan_state_changed = wifi_scan_state_changed;
    wifi_event_cb.wifi_event_connection_changed = wifi_connection_changed;
    /* 注册事件回调 */
    if (wifi_register_event_cb(&wifi_event_cb) != 0) {
        printf("wifi_event_cb register fail.\r\n");
        return -1;
    }
    printf("wifi_event_cb register succ.\r\n");

    /* 等待wifi初始化完成 */
    while (wifi_is_wifi_inited() == 0) {
        (void)osDelay(10); /* 10: 延时100ms  */
    }
    wifi_connect();

    printf("create socket start! \r\n");
    if ((sock_fd = socket(AF_INET, SOCK_DGRAM, 0)) != ERRCODE_SUCC) {
        printf("create socket failed!\r\n");
        return -1;
    }
    printf("create socket succ!\r\n");

    /* 初始化预连接的服务端地址 */
    send_addr.sin_family = AF_INET;
    send_addr.sin_port = htons(CONFIG_SERVER_PORT);
    send_addr.sin_addr.s_addr = inet_addr(CONFIG_SERVER_IP);
    //addr_length = sizeof(send_addr);

    // setup sensor
#define CONFIG_I2C_TRANSFER_LEN 8

    i2c_data_t data = { 0 };
    uint16_t dev_addr = I2C_SLAVE1_ADDR;  
    uint8_t tx_buff[CONFIG_I2C_TRANSFER_LEN] = { 0 };
    uint8_t rx_buff[CONFIG_I2C_TRANSFER_LEN] = { 0 };

    for (uint32_t loop = 0; loop < CONFIG_I2C_TRANSFER_LEN; loop++) {
        tx_buff[loop] = (loop & 0xFF);
    }
    data.send_buf = tx_buff;
    data.send_len = CONFIG_I2C_TRANSFER_LEN;
    data.receive_buf = rx_buff;
    data.receive_len = CONFIG_I2C_TRANSFER_LEN;

    app_i2c_init_pin();
    errcode_t ret = uapi_i2c_master_init(CONFIG_I2C_MASTER_BUS_ID, I2C_SET_BANDRATE, I2C_MASTER_ADDR);
    if (ret != 0) {
        printf("i2c init failed, ret = %0x\r\n", ret);
    }

    // Sensor using SPI
    app_spi_init_pin();
    app_spi_master_init_config();
    uint8_t read_buff[CONFIG_SPI_TRANSFER_LEN] = {0};
    while (gyro_spi_write_read(LSM6DSL_WHO_AM_I | SPI_READ, 0x00/*0xff*/, read_buff) != 0x6a) {
        osal_mdelay(300); // 等待IMU上电复位成功
        printf("Reading IMU ID!\r\n");
    }
    // 
    gyro_spi_write_read(LSM6DSL_WHO_AM_I | SPI_READ, 0x00/*0xff*/, read_buff);
    gyro_spi_write_read(LSM6DSL_WHO_AM_I | SPI_READ, 0x00/*0xff*/, read_buff);
    gyro_spi_write_read(LSM6DSL_WHO_AM_I | SPI_READ, 0x00/*0xff*/, read_buff);
    
    Lsm6d3s_Init();

    while (1) {
#if 0
        // UDP Tx and Rx test,          
        memset(recv_buf, 0, sizeof(recv_buf));
        /* 发送数据到服务远端 */
        printf("send to srv ...\r\n");
        //sendto(sock_fd, SEND_DATA, strlen(SEND_DATA), 0, (struct sockaddr *)&send_addr, addr_length);
        /* send original value */
        s_dat.data_type = 0x20;
        s_dat.value_i   = 1;
        send_sensor_data(sock_fd, &send_addr, &s_dat);
        memset(recv_buf, 0, 64);
        receive_sensor_response(sock_fd, &send_addr, recv_buf);
        osDelay(50); /* 100: 延时1s  */

        s_dat.data_type = 0x60;
        s_dat.value_i   = 999;
        send_sensor_data(sock_fd, &send_addr, &s_dat);
        memset(recv_buf, 0, 64);
        receive_sensor_response(sock_fd, &send_addr, recv_buf);
        osDelay(50); /* 100: 延时1s  */

        s_dat.data_type = 0x81;
        s_dat.value_f  = 9999;
        send_sensor_data(sock_fd, &send_addr, &s_dat);
        memset(recv_buf, 0, 64);
        receive_sensor_response(sock_fd, &send_addr, recv_buf);
        osDelay(50); /* 100: 延时1s  */

        /* 接收服务端返回的字符串 */
        // recvfrom(sock_fd, recv_buf, sizeof(recv_buf), 0, (struct sockaddr *)&send_addr, &addr_length);
        // printf("recvfrom:%s\n", recv_buf);
#else

        // Get sensor data
        Lsm_Get_RawAcc();
        int g_gyro_pitch_int = (int)(g_gyro_pitch*100);
        int g_gyro_roll_int = (int)(g_gyro_roll*100);
        int g_gyro_yaw_int = (int)(yaw_conv*100);
        int gx_int = (int)(gx*100);
        int gy_int = (int)(gy*100);

        osal_msleep(500);//500ms interval update socket buffer
        //发送Pitch
        s_dat.data_type = 0x60;
        s_dat.value_i   = g_gyro_pitch_int;
        send_sensor_data(sock_fd, &send_addr, &s_dat);
        memset(recv_buf, 0, 64);
        receive_sensor_response(sock_fd, &send_addr, recv_buf);
        osDelay(20); /*  延时20ms  */

          //发送Roll
        s_dat.data_type = 0x61;
        s_dat.value_i   = g_gyro_roll_int;
        send_sensor_data(sock_fd, &send_addr, &s_dat);
        memset(recv_buf, 0, 64);
        receive_sensor_response(sock_fd, &send_addr, recv_buf);
        osDelay(20); /*  延时20ms  */


        //发送Yaw
        s_dat.data_type = 0x62;
        s_dat.value_i   = g_gyro_yaw_int;
        send_sensor_data(sock_fd, &send_addr, &s_dat);
        memset(recv_buf, 0, 64);
        receive_sensor_response(sock_fd, &send_addr, recv_buf);
        osDelay(20); /*  延时20ms  */

        //发送俯仰角速度
        s_dat.data_type = 0x63;
        s_dat.value_i   = gx_int;
        send_sensor_data(sock_fd, &send_addr, &s_dat);
        memset(recv_buf, 0, 64);
        receive_sensor_response(sock_fd, &send_addr, recv_buf);
        osDelay(20); /*  延时20ms  */

        //发送翻滚角速度
        s_dat.data_type = 0x64;
        s_dat.value_i   = gy_int;
        send_sensor_data(sock_fd, &send_addr, &s_dat);
        memset(recv_buf, 0, 64);
        receive_sensor_response(sock_fd, &send_addr, recv_buf);
        osDelay(20); /*  延时20ms  */



       if (uapi_i2c_master_write(CONFIG_I2C_MASTER_BUS_ID, dev_addr, &data) == ERRCODE_SUCC) {
           printf("i2c%d master send succ!\r\n", CONFIG_I2C_MASTER_BUS_ID);
        } else {
            continue;
        }
 
        if (uapi_i2c_master_read(CONFIG_I2C_MASTER_BUS_ID, dev_addr, &data) == ERRCODE_SUCC) {
           for (uint32_t i = 0; i < data.receive_len; i++) {
             printf("i2c%d master receive data is %x\r\n", CONFIG_I2C_MASTER_BUS_ID, data.receive_buf[i]);
           }
           printf("i2c%d master receive succ!\r\n", CONFIG_I2C_MASTER_BUS_ID);
        }
#endif
    }
    lwip_close(sock_fd);
    return 0;
}

static void sta_sample(void)
{
    osThreadAttr_t attr;

    attr.name = "sta_sample_task";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = WIFI_TASK_STACK_SIZE;
    attr.priority = osPriorityNormal;
    if (osThreadNew((osThreadFunc_t)sta_sample_init, NULL, &attr) == NULL) {
        printf("Create sta_sample_task fail.\r\n");
    }
    printf("Create sta_sample_task succ.\r\n");
}

/* Run the sample. */
app_run(sta_sample);