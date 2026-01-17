/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Copyright (c) kidwjb
 * Description: sle uuid server sample,ADC value report to IOT cloud.
 */
#include "securec.h"
#include "errcode.h"
#include "osal_addr.h"
#include "soc_osal.h"
#include "app_init.h"
#include "sle_common.h"
#include "sle_errcode.h"
#include "sle_ssap_server.h"
#include "sle_connection_manager.h"
#include "sle_device_discovery.h"
#include "sle_server_adv.h"
#include "sle_server.h"
#include "pinctrl.h"
#include "adc.h"
#include "adc_porting.h"
#include "common_def.h"
#include "tcxo.h"
#include <time.h>
#include <sys/time.h>


#include "debug_print.h"
#include "gpio.h"
#include <stdio.h>
#include "top.h"
#include "uart_imu948.h"


volatile uint32_t g_step_count = 0;  // volatile确保多线程/中断可见性
volatile uint32_t temperature = 0;  // volatile确保多线程/中断可见性

#define DELAY_1000MS 1000
#define CYCLES 10
#define ADC_TASK_PRIO 27
#define ADC_TASK_STACK_SIZE 0x1000
#define OCTET_BIT_LEN 8
#define UUID_LEN_2 2
#define BT_INDEX_4 4
#define BT_INDEX_5 5
#define BT_INDEX_0 0
#define DELAY_5000MS 5000



#define u32 unsigned int




#define encode2byte_little(_ptr, data)                     \
    do {                                                   \
        *(uint8_t *)((_ptr) + 1) = (uint8_t)((data) >> 8); \
        *(uint8_t *)(_ptr) = (uint8_t)(data);              \
    } while (0)

enum {
    INDEX0,
    INDEX1,
    INDEX2,
    INDEX3,
    INDEX4,
    INDEX5,
    INDEX6,
    INDEX7,
    INDEX8,
    INDEX9,
    INDEX10,
    INDEX11,
    INDEX12,
    INDEX13,
    INDEX14,
    INDEX15,
};

/* sle server app uuid for test */
char g_sle_uuid_app_uuid[UUID_LEN_2] = {0x0, 0x0};
/* server notify property uuid for test */
char g_sle_property_value[OCTET_BIT_LEN] = {0x0, 0x0, 0x0, 0x0, 0x0, 0x0};
/* sle connect acb handle */
uint16_t g_sle_conn_hdl = 0;
/* sle server handle */
uint8_t g_server_id = 0;
/* sle service handle */
uint16_t g_service_handle = 0;
/* sle ntf property handle */
uint16_t g_property_handle = 0;

static uint8_t sle_uuid_base[] = {0x37, 0xBE, 0xA8, 0x80, 0xFC, 0x70, 0x11, 0xEA,
                                  0xB7, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01};

uint16_t voltage = 0;

uint8_t flag = 0;

uint8_t step_data[] = {0xAA, 0x33, 0x00, 0x00};
uint8_t temperature_data[] = {0xAA, 0x44, 0x00, 0x00};
void get_current_time(void)
{
    while (1) {
        struct timeval current_time;
        if (gettimeofday(&current_time, NULL) == -1) {
            osal_printk("gettimeofday FAIL\r\n");
        }
        time_t rawtime = current_time.tv_sec; // Get the time in seconds
        // Convert to local time
        struct tm *local_time;
        local_time = localtime(&rawtime);
        if (local_time == NULL) {
            printf("localtime failed\r\n");
            return;
        }
        // Print local time in YYYY-MM-DD format
        printf("Local time: %04d-%02d-%02d %02d:%02d:%02d\r\n",
               local_time->tm_year + 1900, // tm_year is years since 1900
               local_time->tm_mon + 1,     // tm_mon is months since January (0-11)
               local_time->tm_mday,        // Day of the month (1-31)
               local_time->tm_hour,        // Hour (0-23)
               local_time->tm_min,         // Minutes (0-59)
               local_time->tm_sec);        // Seconds (0-59)
        osal_msleep(DELAY_5000MS);
    }
}

void time_convert(time_t *rawtime, uint8_t *send_time)
{
    uint64_t temp = 0;
    uint8_t i = 0;
    for (i = 0; i < 8; i++) {                           /*8：一共八个字节*/
        temp |= (uint64_t)send_time[i] << (56 - i * 8); /*时间转换 一共56位，一次8位*/
    }
    *rawtime = (time_t)temp;
}


u32 x,y,z;
struct imu_data imu_in;
struct imu_data imu_out;
struct gyr_bias Gyr_Bias;
data_type Value_limit;
bool ready;
struct position pos_out;
data_type adjust_angle;
struct imu_data imu_;
bool rst;
bool zupt_valid;
uint32 count_1;
uint32 count_0;
uint8_t targetDeviceAddress = 255;

static void app_uart_init_pin(void)
{
    uapi_pin_set_mode(CONFIG_UART1_TXD_PIN, CONFIG_UART1_PIN_MODE);
    uapi_pin_set_mode(CONFIG_UART1_RXD_PIN, CONFIG_UART1_PIN_MODE);
}

static void app_uart_init_config(void)
{
    uart_attr_t attr = {
        .baud_rate = UART_BAUDRATE,
        .data_bits = UART_DATA_BITS,
        .stop_bits = UART_STOP_BITS,
        .parity    = UART_PARITY_BIT
    };

    uart_pin_config_t pin_config = {
        .tx_pin  = S_MGPIO0,
        .rx_pin  = S_MGPIO1,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE
    };

    static uart_buffer_config_t uart_buffer_config = {
        .rx_buffer = g_app_uart_rx_buff,
        .rx_buffer_size = UART_TRANSFER_SIZE
    };

    uapi_uart_deinit(CONFIG_UART1_BUS_ID); // 重点，初始化之前去初始化
    int res = uapi_uart_init(CONFIG_UART1_BUS_ID, &pin_config, &attr, NULL, &uart_buffer_config);  // 添加缓冲区配置
    if (res != 0) {
        osal_printk("UART init failed, res = %02x\r\n", res);
    }
}


uint8_t cmd_getpkt(uint8_t byte)
{
    static uint8_t CS=0; // 校验和
    static uint8_t i=0;
    static uint8_t RxIndex=0;

    static uint8_t buf[5+CmdPacketMaxDatSizeRx]; // 接收包缓存
    #define cmdBegin    buf[0]        // 起始码
    #define cmdAddress  buf[1]        // 通信地址
    #define cmdLen      buf[2]        // 长度
    #define cmdDat     &buf[3]        // 数据体
    #define cmdCS       buf[3+cmdLen] // 校验和
    #define cmdEnd      buf[4+cmdLen] // 结束码

    CS += byte; // 边收数据边计算校验码，校验码为地址码开始(包含地址码)到校验码之前的数据的和
    switch (RxIndex)
    {
    case 0: // 起始码
        if (byte == CmdPacket_Begin)
        {
            i = 0;
            buf[i++] = CmdPacket_Begin;
            CS = 0; // 下个字节开始计算校验码
            RxIndex = 1;
        }
        break;
    case 1: // 数据体的地址码
        buf[i++] = byte;
        if (byte == 255)
        { // 255是广播地址，模块作为从机，它的地址不可会出现255
            RxIndex = 0;
            break;
        }
        RxIndex++;
        break;
    case 2: // 数据体的长度
        buf[i++] = byte;
        if ((byte > CmdPacketMaxDatSizeRx) || (byte == 0))
        { // 长度无效
            RxIndex = 0;
            break;
        }
        RxIndex++;
        break;
    case 3: // 获取数据体的数据
        buf[i++] = byte;
        if (i >= cmdLen+3)
        { // 已收完数据体
            RxIndex++;
        }
        break;
    case 4: // 对比 效验码
        CS -= byte;
        if (CS == byte)
        {// 校验正确
            buf[i++] = byte;
            RxIndex++;
        }
        else
        {// 校验失败
            RxIndex = 0;
        }
        break;
    case 5: // 结束码
        RxIndex = 0;
        if (byte == CmdPacket_End)
        {// 捕获到完整包
            buf[i++] = byte;
            printf("ok");
            if ((targetDeviceAddress == cmdAddress) || (targetDeviceAddress == 255)){

                imu948_parser(&buf[3], i-5); // 处理数据包的数据体
                return 1;
            }
        }
        break;
    default:
        RxIndex = 0;
        break;
    }

    return 0;
}
// 输出 buf 的内容（十六进制格式）
void print_buf(const uint8_t *buf, uint8_t len) {
    printf("buf content (%d bytes):", len);
    for (uint8_t i = 0; i < len; i++) {
        printf(" %02X", buf[i]);
    }
    printf("\n");
}
uint8_t imu948_parser(uint8_t * buf,uint8_t dlen ){
    unused(dlen);
    uint16_t ctl;
    uint8_t L;
        // 调试输出
    printf("imu948_parser called, dlen = %d\n", dlen);
   // print_buf(buf, dlen);  // 输出 buf 内容
    switch (buf[0])
    {
    case 0x11: // 获取订阅的功能数据 回复或主动上报
        ctl = ((uint16_t)buf[2] << 8) | buf[1];
        L =7; 
        if ((ctl & 0x0001) != 0)
        {// 加速度xyz 去掉了重力 使用时需*scaleAccel m/s
            IMU_statistics[0] = (int16_t)(((int16_t)buf[L+1]<<8) | buf[L]) * scaleAccel; L += 2; 
            IMU_statistics[1] = (int16_t)(((int16_t)buf[L+1]<<8) | buf[L]) * scaleAccel; L += 2; 
            IMU_statistics[2] = (int16_t)(((int16_t)buf[L+1]<<8) | buf[L]) * scaleAccel; L += 2; 
        }
        if ((ctl & 0x0002) != 0)
        {// 加速度xyz 包含了重力 使用时需*scaleAccel m/s
            L += 2; 
             L += 2;
             L += 2; 
        }
        if ((ctl & 0x0004) != 0)
        {// 角速度xyz 使用时需*scaleAngleSpeed °/s
            IMU_statistics[3] = (int16_t)(((int16_t)buf[L+1]<<8) | buf[L]) * scaleAngleSpeed; L += 2; 
            IMU_statistics[4] = (int16_t)(((int16_t)buf[L+1]<<8) | buf[L]) * scaleAngleSpeed; L += 2; 
            IMU_statistics[5] = (int16_t)(((int16_t)buf[L+1]<<8) | buf[L]) * scaleAngleSpeed; L += 2; 
        }
if ((ctl & 0x0008) != 0)
        {// 磁场xyz 使用时需*scaleMag uT
             L += 2; 
            L += 2; 
            L += 2; 
        }
                if ((ctl & 0x0010) != 0)
        {// 温度 气压 高度
            uint16_t tmpRaw = ((uint16_t)buf[L+1] << 8) | buf[L];
            temperature = (uint32_t)(tmpRaw * 100 * scaleTemperature);  // 转成整型，保留2位小数
            // 转换为整数加小数的格式打印
uint16_t int_part = tmpRaw / 100;
uint16_t frac_part = tmpRaw % 100;

osal_printk("temperature: %d.%02d°C\r\n", int_part, frac_part);
            L += 2;  // 温度占2字节
            L += 3;  // 气压
            L += 3;  // 高度
        }
        if ((ctl & 0x0020) != 0)
        {// 四元素 wxyz 使用时需*scaleQuat
             L += 2; 
             L += 2;
            L += 2; 
             L += 2; 
        }
        if ((ctl & 0x0040) != 0)
        {// 欧拉角xyz 使用时需*scaleAngle
             L += 2;
            L += 2;
             L += 2; 
    
        }
        if ((ctl & 0x0080) != 0)
        {// xyz 空间位移 单位mm 转为 m
             L += 2; 
            L += 2;
             L += 2;

        }
if ((ctl & 0x0100) != 0)
{

    uint32_t tmpU32 = (uint32_t)(((uint32_t)buf[L+3]<<24) | ((uint32_t)buf[L+2]<<16) |
                             ((uint32_t)buf[L+1]<<8) | ((uint32_t)buf[L]));
    L += 4;
    g_step_count = tmpU32;  // 把解析的步数写入全局变量
    printf("\tSteps: %u\r\n", tmpU32);
    L+=1;

}
        if ((ctl & 0x0200) != 0)
        {// 加速度xyz 去掉了重力 使用时需*scaleAccel m/s
            L += 2; 
            L += 2; 
             L += 2; 
        }
        if ((ctl & 0x0400) != 0)
        {
                    L += 2; 
        }
        if ((ctl & 0x0800) != 0)
        {
        L += 1;
        }
        isNewData = 1;
        break;
    default:
        break;
    }
    
    return 0;
}

static void app_uart_read_int_handler(const void *buffer, uint16_t length, bool error)
{
    unused(error);
    if (buffer == NULL || length == 0) {
        osal_printk("uart%d int mode transfer illegal data!\r\n", CONFIG_UART1_BUS_ID);
        return;
    }

    uint8_t *buff = (uint8_t *)buffer;
    cmd_getpkt(*buff);
}
static void *adc_task(const char *arg)
{
    unused(arg);
    osal_printk("start adc sample\r\n");

    while (1) {
        step_data[INDEX2] = (uint8_t)((g_step_count >> 8) & 0xFF); // 高8位
        step_data[INDEX2+1] = (uint8_t)(g_step_count & 0xFF);        // 低8位
        osal_printk("Send step: %u\r\n", g_step_count);
        osal_printk("Step data bytes: ");
        for (size_t  i = 0; i < sizeof(step_data); i++) {
            osal_printk("%02X ", step_data[i]);
        }
        osal_printk("\r\n");
        sle_uuid_server_send_report_by_handle(step_data, sizeof(step_data));
        temperature_data[INDEX2]=temperature;
        temperature_data[INDEX2 + 1] = (uint8_t)((temperature >> 8) & 0xFF);  // 高字节
        osal_printk("Send temperature_data: %u\r\n", temperature);
        osal_printk("Temperature data bytes: ");
        for (size_t  i = 0; i < sizeof(temperature_data); i++) {
        osal_printk("%02X ", temperature_data[i]);
        }
        osal_printk("\r\n");
       sle_uuid_server_send_report_by_handle(temperature_data, sizeof(temperature_data));
        
         osal_msleep(DELAY_1000MS);
    }
    

    return NULL;
}

static void adc_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)adc_task, 0, "AdcTask", ADC_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, ADC_TASK_PRIO);
    }
    osal_kthread_unlock();
}

static void sle_uuid_set_base(sle_uuid_t *out)
{
    (void)memcpy_s(out->uuid, SLE_UUID_LEN, sle_uuid_base, SLE_UUID_LEN);
    out->len = UUID_LEN_2;
}

static void sle_uuid_setu2(uint16_t u2, sle_uuid_t *out)
{
    sle_uuid_set_base(out);
    out->len = UUID_LEN_2;
    encode2byte_little(&out->uuid[INDEX14], u2);
    osal_printk("[set2 check uuid ADC] : %02x %02x\r\n", out->uuid[INDEX14], out->uuid[INDEX15]);
}

static void ssaps_read_request_cbk(uint8_t server_id,
                                   uint16_t conn_id,
                                   ssaps_req_read_cb_t *read_cb_para,
                                   errcode_t status)
{
    osal_printk("[uuid server] ssaps read request cbk server_id:%x, conn_id:%x, handle:%x, status:%x\r\n", server_id,
                conn_id, read_cb_para->handle, status);
}

static void ssaps_write_request_cbk(uint8_t server_id,
                                    uint16_t conn_id,
                                    ssaps_req_write_cb_t *write_cb_para,
                                    errcode_t status)
{
    osal_printk("[uuid server] ssaps write request cbk server_id:%x, conn_id:%x, handle:%x, status:%x\r\n", server_id,
                conn_id, write_cb_para->handle, status);
    osal_printk("write request data: %s\r\n", write_cb_para->value);
    if (write_cb_para->value[INDEX0] == 0xAA && write_cb_para->value[INDEX1] == 0x33 &&
        write_cb_para->value[INDEX10] == 0xFF) {
        time_t rawtime;
        time_convert(&rawtime, &(write_cb_para->value[INDEX2]));
        struct timeval current_time;
        current_time.tv_sec = rawtime;
        current_time.tv_usec = 0;
        if (settimeofday(&current_time, NULL) == -1) {
            osal_printk("settimeofday FAIL\r\n");
            return;
        }
        osal_printk("settimeofday SUCC\r\n");
    }
}

static void ssaps_mtu_changed_cbk(uint8_t server_id, uint16_t conn_id, ssap_exchange_info_t *mtu_size, errcode_t status)
{
    osal_printk("[uuid server] ssaps write request cbk server_id:%x, conn_id:%x, mtu_size:%x, status:%x\r\n", server_id,
                conn_id, mtu_size->mtu_size, status);
}

static void ssaps_start_service_cbk(uint8_t server_id, uint16_t handle, errcode_t status)
{
    osal_printk("[uuid server] start service cbk server_id:%x, handle:%x, status:%x\r\n", server_id, handle, status);
}

static void sle_ssaps_register_cbks(void)
{
    ssaps_callbacks_t ssaps_cbk = {0};
    ssaps_cbk.start_service_cb = ssaps_start_service_cbk;
    ssaps_cbk.mtu_changed_cb = ssaps_mtu_changed_cbk;
    ssaps_cbk.read_request_cb = ssaps_read_request_cbk;
    ssaps_cbk.write_request_cb = ssaps_write_request_cbk;
    ssaps_register_callbacks(&ssaps_cbk);
}

static errcode_t sle_uuid_server_service_add(void)
{
    errcode_t ret;
    sle_uuid_t service_uuid = {0};
    sle_uuid_setu2(SLE_UUID_SERVER_SERVICE_ADC, &service_uuid);
    ret = ssaps_add_service_sync(g_server_id, &service_uuid, 1, &g_service_handle); /* 1： is primary*/
    if (ret != ERRCODE_SLE_SUCCESS) {
        osal_printk("[uuid server] sle uuid add service fail, ret:%x\r\n", ret);
        return ERRCODE_SLE_FAIL;
    }
    return ERRCODE_SLE_SUCCESS;
}

static errcode_t sle_uuid_server_property_add(void)
{
    errcode_t ret;
    ssaps_property_info_t property = {0};
    ssaps_desc_info_t descriptor = {0};
    uint8_t ntf_value[] = {0x01, 0x0};

    property.permissions = SLE_UUID_TEST_PROPERTIES;
    sle_uuid_setu2(SLE_UUID_SERVER_NTF_REPORT, &property.uuid);
    property.value = osal_vmalloc(sizeof(g_sle_property_value));
    property.operate_indication = SSAP_OPERATE_INDICATION_BIT_READ | SSAP_OPERATE_INDICATION_BIT_NOTIFY;
    if (property.value == NULL) {
        osal_printk("[uuid server] sle property mem fail\r\n");
        return ERRCODE_SLE_FAIL;
    }
    if (memcpy_s(property.value, sizeof(g_sle_property_value), g_sle_property_value, sizeof(g_sle_property_value)) !=
        EOK) {
        osal_vfree(property.value);
        osal_printk("[uuid server] sle property mem cpy fail\r\n");
        return ERRCODE_SLE_FAIL;
    }
    ret = ssaps_add_property_sync(g_server_id, g_service_handle, &property, &g_property_handle);
    if (ret != ERRCODE_SLE_SUCCESS) {
        osal_printk("[uuid server] sle uuid add property fail, ret:%x\r\n", ret);
        osal_vfree(property.value);
        return ERRCODE_SLE_FAIL;
    }
    descriptor.permissions = SLE_UUID_TEST_DESCRIPTOR;
    descriptor.operate_indication = SSAP_OPERATE_INDICATION_BIT_READ | SSAP_OPERATE_INDICATION_BIT_WRITE;
    descriptor.type = SSAP_DESCRIPTOR_USER_DESCRIPTION;
    descriptor.value_len = sizeof(ntf_value);
    descriptor.value = osal_vmalloc(sizeof(ntf_value));
    if (descriptor.value == NULL) {
        osal_printk("[uuid server] sle descriptor mem fail\r\n");
        osal_vfree(property.value);
        return ERRCODE_SLE_FAIL;
    }
    if (memcpy_s(descriptor.value, sizeof(ntf_value), ntf_value, sizeof(ntf_value)) != EOK) {
        osal_printk("[uuid server] sle descriptor mem cpy fail\r\n");
        osal_vfree(property.value);
        osal_vfree(descriptor.value);
        return ERRCODE_SLE_FAIL;
    }
    ret = ssaps_add_descriptor_sync(g_server_id, g_service_handle, g_property_handle, &descriptor);
    if (ret != ERRCODE_SLE_SUCCESS) {
        osal_printk("[uuid server] sle uuid add descriptor fail, ret:%x\r\n", ret);
        osal_vfree(property.value);
        osal_vfree(descriptor.value);
        return ERRCODE_SLE_FAIL;
    }
    osal_vfree(property.value);
    osal_vfree(descriptor.value);
    return ERRCODE_SLE_SUCCESS;
}

static errcode_t sle_uuid_server_add(void)
{
    errcode_t ret;
    sle_uuid_t app_uuid = {0};

    osal_printk("[uuid server] sle uuid add service in\r\n");
    app_uuid.len = sizeof(g_sle_uuid_app_uuid);
    if (memcpy_s(app_uuid.uuid, app_uuid.len, g_sle_uuid_app_uuid, sizeof(g_sle_uuid_app_uuid)) != EOK) {
        return ERRCODE_SLE_FAIL;
    }
    ssaps_register_server(&app_uuid, &g_server_id);

    if (sle_uuid_server_service_add() != ERRCODE_SLE_SUCCESS) {
        ssaps_unregister_server(g_server_id);
        return ERRCODE_SLE_FAIL;
    }

    if (sle_uuid_server_property_add() != ERRCODE_SLE_SUCCESS) {
        ssaps_unregister_server(g_server_id);
        return ERRCODE_SLE_FAIL;
    }
    osal_printk("[uuid server] sle uuid add service, server_id:%x, service_handle:%x, property_handle:%x\r\n",
                g_server_id, g_service_handle, g_property_handle);
    ret = ssaps_start_service(g_server_id, g_service_handle);
    if (ret != ERRCODE_SLE_SUCCESS) {
        osal_printk("[uuid server] sle uuid add service fail, ret:%x\r\n", ret);
        return ERRCODE_SLE_FAIL;
    }
    osal_printk("[uuid server] sle uuid add service out\r\n");
    return ERRCODE_SLE_SUCCESS;
}

/* device通过uuid向host发送数据：report */
errcode_t sle_uuid_server_send_report_by_uuid(const uint8_t *data, uint16_t len)
{
    ssaps_ntf_ind_by_uuid_t param = {0};
    param.type = SSAP_PROPERTY_TYPE_VALUE;
    param.start_handle = g_service_handle;
    param.end_handle = g_property_handle;
    param.value_len = len;
    param.value = osal_vmalloc(len);
    if (param.value == NULL) {
        osal_printk("[uuid server] send report new fail\r\n");
        return ERRCODE_SLE_FAIL;
    }
    if (memcpy_s(param.value, param.value_len, data, len) != EOK) {
        osal_printk("[uuid server] send input report memcpy fail\r\n");
        osal_vfree(param.value);
        return ERRCODE_SLE_FAIL;
    }
    sle_uuid_setu2(SLE_UUID_SERVER_NTF_REPORT, &param.uuid);
    ssaps_notify_indicate_by_uuid(g_server_id, g_sle_conn_hdl, &param);
    osal_vfree(param.value);
    return ERRCODE_SLE_SUCCESS;
}

/* device通过handle向host发送数据：report */
errcode_t sle_uuid_server_send_report_by_handle(const uint8_t *data, uint8_t len)
{
    ssaps_ntf_ind_t param = {0};

    param.handle = g_property_handle;
    param.type = SSAP_PROPERTY_TYPE_VALUE;
    param.value = osal_vmalloc(len);
    param.value_len = len;
    if (param.value == NULL) {
        osal_printk("[uuid server] send report new fail\r\n");
        return ERRCODE_SLE_FAIL;
    }
    if (memcpy_s(param.value, param.value_len, data, len) != EOK) {
        osal_printk("[uuid server] send input report memcpy fail\r\n");
        osal_vfree(param.value);
        return ERRCODE_SLE_FAIL;
    }
    ssaps_notify_indicate(g_server_id, g_sle_conn_hdl, &param);
    osal_vfree(param.value);
    return ERRCODE_SLE_SUCCESS;
}

static void sle_connect_state_changed_cbk(uint16_t conn_id,
                                          const sle_addr_t *addr,
                                          sle_acb_state_t conn_state,
                                          sle_pair_state_t pair_state,
                                          sle_disc_reason_t disc_reason)
{
    osal_printk(
        "[uuid server] connect state changed conn_id:0x%02x, conn_state:0x%x, pair_state:0x%x, \
        disc_reason:0x%x\r\n",
        conn_id, conn_state, pair_state, disc_reason);
    osal_printk("[uuid server] connect state changed addr:%02x:**:**:**:%02x:%02x\r\n", addr->addr[BT_INDEX_0],
                addr->addr[BT_INDEX_4], addr->addr[BT_INDEX_5]);
    g_sle_conn_hdl = conn_id;
    if (conn_state == SLE_ACB_STATE_DISCONNECTED) {
        sle_start_announce(SLE_ADV_HANDLE_DEFAULT);
    }
}

static void sle_pair_complete_cbk(uint16_t conn_id, const sle_addr_t *addr, errcode_t status)
{
    osal_printk("[uuid server] pair complete conn_id:%02x, status:%x\r\n", conn_id, status);
    osal_printk("[uuid server] pair complete addr:%02x:**:**:**:%02x:%02x\r\n", addr->addr[BT_INDEX_0],
                addr->addr[BT_INDEX_4], addr->addr[BT_INDEX_5]);
}

static void sle_conn_register_cbks(void)
{
    sle_connection_callbacks_t conn_cbks = {0};
    conn_cbks.connect_state_changed_cb = sle_connect_state_changed_cbk;
    conn_cbks.pair_complete_cb = sle_pair_complete_cbk;
    sle_connection_register_callbacks(&conn_cbks);
}

/* 初始化uuid server */
errcode_t sle_uuid_server_init(void)
{
    app_uart_init_pin();
    app_uart_init_config();

    if (uapi_uart_register_rx_callback(CONFIG_UART1_BUS_ID,
                                       UART_RX_CONDITION_FULL_OR_SUFFICIENT_DATA_OR_IDLE,
                                       1, app_uart_read_int_handler) == ERRCODE_SUCC) {
        osal_printk("uart%d int mode register receive callback succ!\r\n", CONFIG_UART1_BUS_ID);
    } else {
        osal_printk("uart%d int mode register receive callback failed!\r\n", CONFIG_UART1_BUS_ID);
    }
    osal_printk("qinyuxdaociyiyou\r\n");
    adc_entry();
    enable_sle();
    sle_conn_register_cbks();
    sle_ssaps_register_cbks();
    sle_uuid_server_add();
    sle_uuid_server_adv_init();
    osal_printk("[uuid server] init ok\r\n");
    return ERRCODE_SLE_SUCCESS;
}

#define SLE_UUID_SERVER_TASK_PRIO 26
#define SLE_UUID_SERVER_STACK_SIZE 0x2000
#define GET_CURRENT_TIME_PIO 27
#define GET_CURRENT_TIME_STACK_SIZE 0x1000

static void sle_uuid_server_entry(void)
{
        osal_printk("qinyuxdaociyiyou\r\n");
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)sle_uuid_server_init, 0, "sle_uuid_server",
                                      SLE_UUID_SERVER_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, SLE_UUID_SERVER_TASK_PRIO);
        osal_kfree(task_handle);
    }

    task_handle =
        osal_kthread_create((osal_kthread_handler)get_current_time, 0, "get_time", GET_CURRENT_TIME_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, GET_CURRENT_TIME_PIO);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();
}

/* Run the app entry. */
app_run(sle_uuid_server_entry);