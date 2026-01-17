#include "ble_control.h"
#include <string.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_profile.h"
#include "iot_config.h"
#include "hi_uart.h"
#include "hi_io.h"
#include "hi_errno.h"
#include "iot_uart.h"
#include "iot_errno.h"
#include "hi_time.h"
#include <stdio.h>

// 放在 ble_control.c 文件开头（或者 .h 文件中）：
static void BleRealtimeListenTask(void *arg);

// 蓝牙状态定义
typedef enum {
    BLE_STATE_IDLE,
    BLE_STATE_WORKING,
    BLE_STATE_TIMEOUT
} BleState;

// 蓝牙控制上下文
static struct {
    osMutexId_t mutex;
    osEventFlagsId_t event;
    BleState state;
    osTimerId_t timer;
    char mode[16];
    char score[16];
    char petTemp[16];  
} s_bleCtx;



static char s_bleRxBuf[BLE_RX_BUF_SIZE] = {0};
static unsigned int s_bleRxIndex = 0;



static void BleTimeoutCallback(void *arg)
{
    (void)arg;
    osEventFlagsSet(s_bleCtx.event, BLE_TIMEOUT_EVENT);
}

static void BleContextInit(void)
{
    osMutexAttr_t mutex_attr = {
        .name = "BleMutex",
        .attr_bits = osMutexRecursive
    };
    s_bleCtx.mutex = osMutexNew(&mutex_attr);
    s_bleCtx.event = osEventFlagsNew(NULL);

    osTimerAttr_t timer_attr = {
        .name = "BleTimer",
        .attr_bits = 0,
        .cb_mem = NULL,
        .cb_size = 0
    };
    s_bleCtx.timer = osTimerNew(BleTimeoutCallback, osTimerOnce, NULL, &timer_attr);
    s_bleCtx.state = BLE_STATE_IDLE;
    // 初始化字符串缓冲区
    memset(s_bleCtx.mode, 0, sizeof(s_bleCtx.mode));
    memset(s_bleCtx.score, 0, sizeof(s_bleCtx.score));
    memset(s_bleCtx.petTemp, 0, sizeof(s_bleCtx.petTemp));
  

}

void BleUartInit(void) {
    unsigned int ret;
    BleContextInit();

    IoTGpioInit(BLE_TX_GPIO);
    IoTGpioInit(BLE_RX_GPIO);
    IoSetFunc(BLE_TX_GPIO, BLE_TX_FUNC);
    IoSetFunc(BLE_RX_GPIO, BLE_RX_FUNC);

    IotUartAttribute uart_attr = {
        .baudRate = BLE_BAUDRATE,
        .dataBits = IOT_UART_DATA_BIT_8,
        .stopBits = IOT_UART_STOP_BIT_1,
        .parity = IOT_UART_PARITY_NONE,
        .rxBlock = IOT_UART_BLOCK_STATE_NONE_BLOCK,
        .txBlock = IOT_UART_BLOCK_STATE_BLOCK
    };

    ret = IoTUartInit(BLE_UART_ID, &uart_attr);
    if (ret != IOT_SUCCESS) {
        printf("[BLE] UART2 init failed, ret=%d\n", ret);
        return;
    }
    printf("[BLE] UART2 initialized (GPIO11-TX, GPIO12-RX)\n");

    osThreadAttr_t attr = {
        .name = "BleListenTask",
        .stack_size = 4096,
        .priority = osPriorityNormal,
    };
    osThreadNew(BleRealtimeListenTask, NULL, &attr);
}

static void ProcessBleData(void)
{
    char tempBuf[BLE_RX_BUF_SIZE];
    char *token;
    char *saveptr;
    int count = 0;

    strncpy(tempBuf, s_bleRxBuf, sizeof(tempBuf) - 1);
    tempBuf[sizeof(tempBuf) - 1] = '\0';

    token = strtok_r(tempBuf, ",", &saveptr);
    while (token != NULL && count < 3) {
        while (*token == ' ') token++;  // 去除前导空格

        switch (count) {
            case 0:
                strncpy(s_bleCtx.mode, token, sizeof(s_bleCtx.mode) - 1);
                s_bleCtx.mode[sizeof(s_bleCtx.mode) - 1] = '\0';
                break;
            case 1:
                strncpy(s_bleCtx.score, token, sizeof(s_bleCtx.score) - 1);
                s_bleCtx.score[sizeof(s_bleCtx.score) - 1] = '\0';
                break;
            case 2:
                strncpy(s_bleCtx.petTemp, token, sizeof(s_bleCtx.petTemp) - 1);
                s_bleCtx.petTemp[sizeof(s_bleCtx.petTemp) - 1] = '\0';
                // 去除结尾 \r \n
                size_t len = strlen(s_bleCtx.petTemp);
                while (len > 0 && (s_bleCtx.petTemp[len - 1] == '\r' || s_bleCtx.petTemp[len - 1] == '\n')) {
                    s_bleCtx.petTemp[--len] = '\0';
                }
                break;
        }

        count++;
        token = strtok_r(NULL, ",", &saveptr);
    }

    if (count == 3) {
        printf("[BLE] Parsed mode=%s, score=%s, temp=%s\n", s_bleCtx.mode, s_bleCtx.score, s_bleCtx.petTemp);
        osEventFlagsSet(s_bleCtx.event, BLE_DATA_RECEIVED_EVENT);
    } else {
        printf("[BLE] Incomplete BLE data: %s (only %d fields)\n", s_bleRxBuf, count);
    }

    s_bleRxIndex = 0;
}


static void BleCommTask(void *arg)
{
    (void)arg;

    osMutexAcquire(s_bleCtx.mutex, osWaitForever);
    s_bleCtx.state = BLE_STATE_WORKING;
    s_bleRxIndex = 0;

    // 逐字发送 "WORK"，每字延时1秒（保持原有延时逻辑）
    const char *cmd = "WORK";
    for (size_t i = 0; i < strlen(cmd); i++) {
        IoTUartWrite(BLE_UART_ID, (unsigned char *)&cmd[i], 1);
        hi_udelay(1000000); // 1000ms 延时（保持原有延时）
        printf("[BLE] Sent char: %c (0x%02X)\n", cmd[i], (unsigned char)cmd[i]);
    }
    
    // 发送换行符
    char newline = '\n';
    IoTUartWrite(BLE_UART_ID, (unsigned char *)&newline, 1);
    hi_udelay(1000000); // 1000ms 延时（保持原有延时）
    printf("[BLE] Sent newline (0x%02X)\n", (unsigned char)newline);

    printf("[BLE] Sent WORK command one char at a time with delay\n");
    
    // 等待1秒再开始接收数据
    printf("[BLE] Waiting 1 second before receiving data\n");
    osDelay(1000); // 等待1秒（1000毫秒）

    // 设置超时时间（根据实际情况调整）
    osTimerStart(s_bleCtx.timer, 10000); // 10秒超时

    while (1) {
        unsigned char data;
        unsigned int ret = IoTUartRead(BLE_UART_ID, &data, 1);
        if (ret == 1) {
            // 打印接收到的原始字节
            printf("[BLE] Received byte: 0x%02X ('%c')\n", data, (data >= 32 && data <= 126) ? data : '.');
            
            if (data == '\n' || s_bleRxIndex >= BLE_RX_BUF_SIZE - 1) {
                s_bleRxBuf[s_bleRxIndex] = '\0';
                ProcessBleData();
            } else {
                s_bleRxBuf[s_bleRxIndex++] = data;
            }
        }

        uint32_t flags = osEventFlagsGet(s_bleCtx.event);
        if (flags & (BLE_DATA_RECEIVED_EVENT | BLE_TIMEOUT_EVENT)) {
            break;
        }

        osDelay(10);
    }

    osTimerStop(s_bleCtx.timer);

    uint32_t finalFlags = osEventFlagsGet(s_bleCtx.event);
    if (finalFlags & BLE_DATA_RECEIVED_EVENT) {
        printf("[BLE] Parsed mode=%s, score=%s, temp=%s\n",
               s_bleCtx.mode, s_bleCtx.score, s_bleCtx.petTemp);

        ReportAccelAndGyroData(s_bleCtx.mode, s_bleCtx.score, s_bleCtx.petTemp);

    } else if (finalFlags & BLE_TIMEOUT_EVENT) {
        printf("[BLE] Timeout waiting for response\n");
    }

    s_bleCtx.state = BLE_STATE_IDLE;
    osMutexRelease(s_bleCtx.mutex);
}



void StartBleCommunication(void)
{
    if (s_bleCtx.state != BLE_STATE_IDLE) {
        printf("[BLE] Already communicating\n");
        return;
    }

    s_bleCtx.state = BLE_STATE_WORKING;

    // 发送 WORK 指令
    BleSendData("WORK");
    printf("[BLE] Sent WORK command\n");
    osDelay(500);

    // 清空缓冲区
    s_bleRxIndex = 0;
    memset(s_bleRxBuf, 0, sizeof(s_bleRxBuf));

    // 启动超时定时器
    osEventFlagsClear(s_bleCtx.event, 0xFFFFFFFF);
    osTimerStart(s_bleCtx.timer, 5000);

    // 串口接收直到 '\n'
    while (1) {
        unsigned char data;
        if (IoTUartRead(BLE_UART_ID, &data, 1) == 1) {
            printf("[BLE] Received byte: 0x%02X ('%c')\n", data, (data >= 32 && data <= 126) ? data : '.');

            if (data == '\n' || s_bleRxIndex >= BLE_RX_BUF_SIZE - 1) {
                s_bleRxBuf[s_bleRxIndex] = '\0';
                ProcessBleData();  // 会填充 s_bleCtx.mode 等
                osEventFlagsSet(s_bleCtx.event, BLE_DATA_RECEIVED_EVENT);
                break;
            } else {
                s_bleRxBuf[s_bleRxIndex++] = data;
            }
        }

        // 检查超时
        uint32_t flags = osEventFlagsGet(s_bleCtx.event);
        if (flags & BLE_TIMEOUT_EVENT) {
            break;
        }

        osDelay(10);
    }

    // 退出前状态检查
    osTimerStop(s_bleCtx.timer);
    uint32_t finalFlags = osEventFlagsGet(s_bleCtx.event);

    if (finalFlags & BLE_DATA_RECEIVED_EVENT) {
        ReportAccelAndGyroData(s_bleCtx.mode, s_bleCtx.score, s_bleCtx.petTemp);
    } else if (finalFlags & BLE_TIMEOUT_EVENT) {
        printf("[BLE] Timeout: no data received\n");
    }

    s_bleCtx.state = BLE_STATE_IDLE;
}




// 新增监听任务
static void BleRealtimeListenTask(void *arg)
{
    (void)arg;
    printf("[BLE] Entering realtime listen mode\n");

    while (1) {
        // 接收数据并解析
        unsigned char data;
        unsigned int ret = IoTUartRead(BLE_UART_ID, &data, 1);

        if (ret == 1) {
            printf("[BLE] Real-time received byte: 0x%02X ('%c')\n", data, (data >= 32 && data <= 126) ? data : '.');

            if (data == '\n' || s_bleRxIndex >= BLE_RX_BUF_SIZE - 1) {
                s_bleRxBuf[s_bleRxIndex] = '\0';
                ProcessBleData();

                // 上报数据
                ReportAccelAndGyroData(s_bleCtx.mode, s_bleCtx.score, s_bleCtx.petTemp);

                // 清空状态
                s_bleRxIndex = 0;
            } else {
                s_bleRxBuf[s_bleRxIndex++] = data;
            }
        } else {
            // 如果没有接收到数据，则延时进入低功耗
            osDelay(200);  // 减少功耗，降低轮询频率
        }
    }
}


void BleProcessUartData(void)
{
    unsigned char data;
    unsigned int ret;

    if (s_bleCtx.state != BLE_STATE_WORKING) {
        return;
    }

    ret = IoTUartRead(BLE_UART_ID, &data, 1);
    if (ret == 0) {
        return;
    }

    // 打印接收到的原始字节
    printf("[BLE] Received byte: 0x%02X ('%c')\n", data, (data >= 32 && data <= 126) ? data : '.');

    if (data == '\n' || s_bleRxIndex >= BLE_RX_BUF_SIZE - 1) {
        s_bleRxBuf[s_bleRxIndex] = '\0';
        ProcessBleData();
    } else {
        s_bleRxBuf[s_bleRxIndex++] = data;
    }
}

void BleSendData(const char *data) {
    if (data == NULL) return;

    size_t len = strlen(data);
    for (size_t i = 0; i < len; i++) {
        IoTUartWrite(BLE_UART_ID, (unsigned char *)&data[i], 1);
        hi_udelay(50000);  // 50ms 延时，确保ESP处理
    }
    char newline = '\n';
    IoTUartWrite(BLE_UART_ID, (unsigned char *)&newline, 1);
    hi_udelay(50000);
    printf("[BLE] Sent data: %s\n", data);
}

void ReportAccelAndGyroData(const char *modeRaw, const char *score, const char *petTemp)
{
    IoTProfileService service;
    IoTProfileKV kvMode, kvScore, kvTemp;

    char activityLevel[16] = "unknown";

    // 映射 mode1 -> high, mode2 -> middium, mode3 -> low
    if (strcmp(modeRaw, "mode1") == 0) {
        strcpy(activityLevel, "良好");
    } else if (strcmp(modeRaw, "mode2") == 0) {
        strcpy(activityLevel, "正常");
    } else if (strcmp(modeRaw, "mode3") == 0) {
        strcpy(activityLevel, "偏低");
    }

    memset(&service, 0, sizeof(service));
    memset(&kvMode, 0, sizeof(kvMode));
    memset(&kvScore, 0, sizeof(kvScore));
    memset(&kvTemp, 0, sizeof(kvTemp));

    kvMode.key = "activity_level";
    kvMode.type = EN_IOT_DATATYPE_STRING;
    kvMode.value = activityLevel;
    kvMode.nxt = &kvScore;

    kvScore.key = "activity_score";
    kvScore.type = EN_IOT_DATATYPE_STRING;
    kvScore.value = (char *)score;
    kvScore.nxt = &kvTemp;

    kvTemp.key = "pet_temp";
    kvTemp.type = EN_IOT_DATATYPE_STRING;
    kvTemp.value = (char *)petTemp;
    kvTemp.nxt = NULL;

    service.serviceID = "CollarService";
    service.serviceProperty = &kvMode;
    service.eventTime = NULL;
    service.nxt = NULL;

    printf("[BLE] Reporting: level=%s, score=%s, temp=%s\n", activityLevel, score, petTemp);
    int ret = IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
    if (ret != 0) {
        printf("[BLE] Upload failed: %d\n", ret);
    }
}
