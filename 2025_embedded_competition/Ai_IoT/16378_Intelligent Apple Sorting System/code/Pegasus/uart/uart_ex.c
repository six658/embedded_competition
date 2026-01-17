/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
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
 
#include <hi_stdlib.h>
// #include <hisignalling_protocol.h>
#include <hi_uart.h>
#include <iot_uart.h>
#include <hi_gpio.h>
#include <hi_io.h>


#include "ohos_init.h"
#include "cmsis_os2.h"

#include "uart_ex.h"
#include "hal_iot_gpio_ex.h"
// #include "app_demo_iot.h"


UartDefConfig uartDefConfig = {0};

void UartGpioInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_0);
    // 设置GPIO0的管脚复用关系为UART1_TX Set the pin reuse relationship of GPIO0 to UART1_ TX
    IoSetFunc(IOT_IO_NAME_GPIO_0, IOT_IO_FUNC_GPIO_0_UART1_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_1);
    // 设置GPIO1的管脚复用关系为UART1_RX Set the pin reuse relationship of GPIO1 to UART1_ RX
    IoSetFunc(IOT_IO_NAME_GPIO_1, IOT_IO_FUNC_GPIO_1_UART1_RXD);
}

int SetUartRecvFlag(UartRecvDef def)
{
    if (def == UART_RECV_TRUE) {
        uartDefConfig.g_uartReceiveFlag = HI_TRUE;
    } else {
        uartDefConfig.g_uartReceiveFlag = HI_FALSE;
    }
    
    return uartDefConfig.g_uartReceiveFlag;
}

int GetUartConfig(UartDefType type)
{
    int receive = 0;

    switch (type) {
        case UART_RECEIVE_FLAG:
            receive = uartDefConfig.g_uartReceiveFlag;
            break;
        case UART_RECVIVE_LEN:
            receive = uartDefConfig.g_uartLen;
            break;
        default:
            break;
    }
    return receive;
}

void ResetUartReceiveMsg(void)
{
    (void)memset_s(uartDefConfig.g_receiveUartBuff, sizeof(uartDefConfig.g_receiveUartBuff),
        0x0, sizeof(uartDefConfig.g_receiveUartBuff));
}

unsigned char *GetUartReceiveMsg(void)
{
    return uartDefConfig.g_receiveUartBuff;
}

//接收3516发来的消息
//接收3516发来的消息
char tankflag = 100; //定义全局变量来接收苹果的检测状态 1代表好苹果;2代表坏苹果;0代表无效苹果
int x_min; //定义全局变量来接收tank坐标1
int y_min; //定义全局变量来接收tank坐标2
int x_max; //定义全局变量来接收tank坐标3
int y_max; //定义全局变量来接收tank坐标4
char uart_status;//定义一个全局变量用于监听uart是否打开
static hi_void UartDemoTask(char *param)
{
    hi_u8 uartBuff[UART_BUFF_SIZE] = {0};//这里指定一个Buffer来接收3516发来的消息
    hi_unref_param(param);
    // printf("Initialize uart successfully, please enter some datas via DEMO_UART_NUM port...\n");
    UartGpioInit();//使用GPIO,都需要调用该接口 

    int tankflag_count[8] = {0, 0, 0, 0, 0, 0, 0, 0}; // 记录每个tankflag值出现的次数
    int tankflag_max_count = 0; // 记录出现次数最多的tankflag值的次数
    int tankflag_max_value = 0; // 记录出现次数最多的tankflag值

    int count = 0;

    // 原图尺寸
    const float IMG_WIDTH = 1920.0f;
    const float IMG_HEIGHT = 1080.0f;
    
    // 归一化系数（与发送端保持一致）
    const float NORMALIZE_FACTOR = 255.0f;

    for (;;) {
        printf("\nUartDemoTask running...\n");
        //IoTUartRead:这里就相当于去接收3516通过串口发送来的信息。然后进行判断
        uartDefConfig.g_uartLen = IoTUartRead(DEMO_UART_NUM, uartBuff, UART_BUFF_SIZE);
        osDelay(10); // 100
        
        printf("接收到数据长度: %d\n", uartDefConfig.g_uartLen);
        printf("接收到数据内容: ");
        for (int i = 0; i < uartDefConfig.g_uartLen; i++) {
            printf("%02x ", uartBuff[i]);// 打印接收到的每个字节
        }

        // 检查帧头 (根据发送端代码，帧头为HISIGNALLING_HEAD_1和HISIGNALLING_HEAD_2)
        if ((uartDefConfig.g_uartLen >= 11) &&  // 确保数据长度足够
            (uartBuff[0] == 0xaa) && 
            (uartBuff[1] == 0x55) &&
            (uartBuff[6] == 0xff))  {  // 检查帧尾
            
            uart_status = 1; // 表明uart串口正在工作
            
            // 解析苹果类型 (根据发送端代码，类型信息在第4-7字节)
            int type_code = uartBuff[5]; // 假设发送端代码中的type_code对应这里的uartBuff[5]
            
            // 将发送端的refuseClassification映射到本地的tankflag值
            // 根据发送端的switch语句逻辑
            switch (type_code) {
                case 1: tankflag = 1; break; // FujiAppleSmall
                case 2: tankflag = 2; break; // FujiAppleLarge
                case 3: tankflag = 3; break; // GuoguangAppleSmall
                case 4: tankflag = 4; break; // GuoguangAppleLarge
                case 5: tankflag = 5; break; // HuangYuanshuaiSmall
                case 6: tankflag = 6; break; // HuangYuanshuaiLarge
                case 7: tankflag = 7; break; // RottenApple (标记为坏苹果)
                default: tankflag = 0; break; // InvalidApple
            }
            
            // 更新tankflag值的出现次数
            tankflag_count[tankflag]++;
            count++;

            // 解析归一化坐标并还原为原图尺寸
            // 发送端代码中，坐标信息在第6-9字节，范围0-255
            x_min = (int)((uartBuff[6] / NORMALIZE_FACTOR) * IMG_WIDTH);
            y_min = (int)((uartBuff[7] / NORMALIZE_FACTOR) * IMG_HEIGHT);
            x_max = (int)((uartBuff[8] / NORMALIZE_FACTOR) * IMG_WIDTH);
            y_max = (int)((uartBuff[9] / NORMALIZE_FACTOR) * IMG_HEIGHT);

            printf("\n接收到苹果类型: %d, 坐标: (%d,%d,%d,%d)\n", 
                   tankflag, x_min, y_min, x_max, y_max);
            
            // 如果连续收到11次有效数据，执行多数表决
            if (count == 3) { // 11
                // 找出出现次数最多的tankflag值
                tankflag_max_count = 0;
                tankflag_max_value = 0;
                for (int i = 0; i < 8; i++) {
                    if (tankflag_count[i] > tankflag_max_count) {
                        tankflag_max_count = tankflag_count[i];
                        tankflag_max_value = i;
                    }
                }
                
                // 重置计数器
                memset(tankflag_count, 0, sizeof(tankflag_count));
                count = 0;
                
                // 使用多数表决结果
                tankflag = tankflag_max_value;
                printf("\n多数表决结果 - 苹果类型: %d\n", tankflag);
            }
        }
        else {
            uart_status = 0; // 表明uart串口未工作
            tankflag = 100;  // 重置tankflag为无效值
            osDelay(10); //100
        }
        
        osDelay(10); //100
    }
    return NULL;
}


/*char tankflag = 100; //定义全局变量来接收苹果的检测状态 1代表好苹果;2代表坏苹果;0代表无效苹果
int x_min; //定义全局变量来接收tank坐标1
int y_min; //定义全局变量来接收tank坐标2
int x_max; //定义全局变量来接收tank坐标3
int y_max; //定义全局变量来接收tank坐标4
char uart_status;//定义一个全局变量用于监听uart是否打开

// 定义帧结构
#define FRAME_HEADER1 0xaa
#define FRAME_HEADER2 0x55
#define FRAME_TAIL    0xff
#define DATA_LENGTH   8     // 数据长度
#define CHECKSUM_LENGTH 4  // 校验位长度（保留定义，但不使用）
#define FRAME_LENGTH (2 + DATA_LENGTH + 1 + CHECKSUM_LENGTH)  // 总帧长度: 帧头(2) + 数据(8) + 帧尾(1) + 校验(4)

// 接收缓冲区和状态
#define RX_BUFFER_SIZE 1024
static hi_u8 rx_buffer[RX_BUFFER_SIZE];
static int rx_buffer_len = 0;

static hi_void UartDemoTask(char *param)
{
    hi_u8 uartBuff[UART_BUFF_SIZE] = {0};//这里指定一个Buffer来接收3516发来的消息
    hi_unref_param(param);
    
    UartGpioInit();//使用GPIO,都需要调用该接口 

    int tankflag_count[8] = {0, 0, 0, 0, 0, 0, 0, 0}; // 记录每个tankflag值出现的次数
    int tankflag_max_count = 0; // 记录出现次数最多的tankflag值的次数
    int tankflag_max_value = 0; // 记录出现次数最多的tankflag值

    int count = 0;

    // 原图尺寸
    const float IMG_WIDTH = 1920.0f;
    const float IMG_HEIGHT = 1080.0f;
    
    // 归一化系数（与发送端保持一致）
    const float NORMALIZE_FACTOR = 255.0f;

    for (;;) {
        // 读取串口数据到临时缓冲区
        uartDefConfig.g_uartLen = IoTUartRead(DEMO_UART_NUM, uartBuff, UART_BUFF_SIZE);
        
        if (uartDefConfig.g_uartLen > 0) {
            printf("\n接收到数据长度: %d\n", uartDefConfig.g_uartLen);
            printf("接收到数据内容: ");
            for (int i = 0; i < uartDefConfig.g_uartLen; i++) {
                printf("%02x ", uartBuff[i]); // 打印接收到的每个字节
            }
            printf("\n");
            
            // 将新数据添加到接收缓冲区
            if (rx_buffer_len + uartDefConfig.g_uartLen <= RX_BUFFER_SIZE) {
                memcpy(rx_buffer + rx_buffer_len, uartBuff, uartDefConfig.g_uartLen);
                rx_buffer_len += uartDefConfig.g_uartLen;
            } else {
                printf("警告: 接收缓冲区溢出，丢弃数据\n");
                rx_buffer_len = 0;
            }
            
            // 解析接收缓冲区中的数据帧
            int parsed_bytes = 0;
            while (rx_buffer_len - parsed_bytes >= FRAME_LENGTH) {
                // 查找帧头
                if (rx_buffer[parsed_bytes] == FRAME_HEADER1 && 
                    rx_buffer[parsed_bytes + 1] == FRAME_HEADER2) {
                    
                    // 检查帧尾位置（在数据部分之后，忽略校验位）
                    if (rx_buffer[parsed_bytes + 2 + DATA_LENGTH] == FRAME_TAIL) {
                        uart_status = 1; // 表明uart串口正在工作
                        
                        // 解析苹果类型 (数据部分的第3字节，索引为parsed_bytes+4)
                        int type_code = rx_buffer[parsed_bytes + 4];
                        
                        // 将发送端的refuseClassification映射到本地的tankflag值
                        switch (type_code) {
                            case 1: tankflag = 1; break; // FujiAppleSmall
                            case 2: tankflag = 2; break; // FujiAppleLarge
                            case 3: tankflag = 3; break; // GuoguangAppleSmall
                            case 4: tankflag = 4; break; // GuoguangAppleLarge
                            case 5: tankflag = 5; break; // HuangYuanshuaiSmall
                            case 6: tankflag = 6; break; // HuangYuanshuaiLarge
                            case 7: tankflag = 2; break; // RottenApple (标记为坏苹果)
                            default: tankflag = 0; break; // InvalidApple
                        }
                        
                        // 更新tankflag值的出现次数
                        tankflag_count[tankflag]++;
                        count++;

                        // 解析归一化坐标并还原为原图尺寸
                        // 假设坐标信息在数据部分的第4-7字节
                        x_min = (int)((rx_buffer[parsed_bytes + 5] / NORMALIZE_FACTOR) * IMG_WIDTH);
                        y_min = (int)((rx_buffer[parsed_bytes + 6] / NORMALIZE_FACTOR) * IMG_HEIGHT);
                        x_max = (int)((rx_buffer[parsed_bytes + 7] / NORMALIZE_FACTOR) * IMG_WIDTH);
                        y_max = (int)((rx_buffer[parsed_bytes + 8] / NORMALIZE_FACTOR) * IMG_HEIGHT);

                        printf("解析到有效帧 - 苹果类型: %d, 坐标: (%d,%d,%d,%d)\n", 
                               tankflag, x_min, y_min, x_max, y_max);
                        
                        // 如果连续收到11次有效数据，执行多数表决
                        if (count == 11) {
                            // 找出出现次数最多的tankflag值
                            tankflag_max_count = 0;
                            tankflag_max_value = 0;
                            for (int i = 0; i < 8; i++) {
                                if (tankflag_count[i] > tankflag_max_count) {
                                    tankflag_max_count = tankflag_count[i];
                                    tankflag_max_value = i;
                                }
                            }
                            
                            // 重置计数器
                            memset(tankflag_count, 0, sizeof(tankflag_count));
                            count = 0;
                            
                            // 使用多数表决结果
                            tankflag = tankflag_max_value;
                            printf("多数表决结果 - 苹果类型: %d\n", tankflag);
                        }
                        
                        // 移动解析位置（跳过整个帧，包括校验位）
                        parsed_bytes += FRAME_LENGTH;
                    } else {
                        // 帧尾位置错误，尝试下一个可能的帧头
                        parsed_bytes++;
                    }
                } else {
                    // 不是帧头，继续查找
                    parsed_bytes++;
                }
            }
            
            // 移除已解析的数据
            if (parsed_bytes > 0) {
                memmove(rx_buffer, rx_buffer + parsed_bytes, rx_buffer_len - parsed_bytes);
                rx_buffer_len -= parsed_bytes;
            }
        } else {
            // 没有数据可读
            uart_status = 0; // 表明uart串口未工作
            osDelay(10); // 减少CPU占用
        }
    }
    return NULL;
}
*/
/*
 * This demo simply shows how to read datas from UART2 port and then echo back.
 */
void UartTransmit(hi_void)
{
    hi_u32 ret = 0;

    IotUartAttribute uartAttr = {
        .baudRate = 115200, /* baudRate: 115200 */
        // .baudRate = 9600, /* baudRate: 9600 */
        .dataBits = 8, /* dataBits: 8bits */
        .stopBits = 1, /* stop bit */
        .parity = 0,
    };
    /* Initialize uart driver */
    ret = IoTUartInit(DEMO_UART_NUM, &uartAttr);  // 如果接收数据有问题，将DEMO_UART_NUM宏定义改为HI_UART_IDX_2试试
    if (ret != HI_ERR_SUCCESS) {
        printf("Failed to init tankuart! Err code = %d\n", ret);
        return;
    }

    /* Create a task to handle uart communication */
    osThreadAttr_t attr = {0};
    attr.stack_size = UART_DEMO_TASK_STAK_SIZE;
    attr.priority = UART_DEMO_TASK_PRIORITY;
    // attr.priority = 25; //这里的优先级是数字越大则优先级越
    attr.name = (hi_char*)"uart demo";
    if (osThreadNew((osThreadFunc_t)UartDemoTask, NULL, &attr) == NULL) {
        printf("Falied to create tankuart demo task!\n");
    }
}
SYS_RUN(UartTransmit);
// APP_FEATURE_INIT(Tank_UartTransmit);