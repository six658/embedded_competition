#include <stdio.h>
#include <string.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "iot_uart.h"
#include "iot_pwm.h"
// #include <unistd.h>


#define UART_PORT 1
#define UART_TX_GPIO HI_IO_NAME_GPIO_0
#define UART_RX_GPIO HI_IO_NAME_GPIO_1
#define UART_TX_FUNC HI_IO_FUNC_GPIO_0_UART1_TXD
#define UART_RX_FUNC HI_IO_FUNC_GPIO_1_UART1_RXD

// 电机引脚定义
#define MOTOR_PIN_1  6
#define MOTOR_PIN_2  7
#define MOTOR_PIN_3  9
#define MOTOR_PIN_4  10

// PWM配置
#define PWM_FREQUENCY 4000  // 10kHz PWM频率
#define MAX_DUTY_CYCLE 100   // 最大占空比100%
#define MIN_DUTY_CYCLE 35    // 最小占空比30%
#define DEFAULT_SPEED 55     // 默认速度50%

// PWM端口定义
#define MOTOR_PWM_EN1  2   // PWM0电机1的ENA
#define MOTOR_PWM_EN2  8   // PWM1电机2的ENB

// PWM端口号（对应IoTPwmInit/IoTPwmStart参数）
#define MOTOR_PWM_PORT_EN1  2   // PWM2
#define MOTOR_PWM_PORT_EN2  1   // PWM1

// 动态优先级状态机
#define HISTORY_FRAME_COUNT 5  // 历史帧缓存数量
typedef struct {
    uint16_t center_x_history[HISTORY_FRAME_COUNT]; // 历史中心点坐标
    uint8_t history_index;      // 当前写入位置
    int16_t moving_trend;       // 移动趋势（>0向右，<0向左）
} CrackTrackingState;

static CrackTrackingState trackingState = {0};

// 电机状态机
typedef enum {
    MOTOR_STATE_IDLE,      // 空闲状态
    MOTOR_STATE_RUNNING,   // 运行状态
    MOTOR_STATE_STOPPING   // 停止中状态
} MotorState;

static MotorState currentMotorState = MOTOR_STATE_IDLE;
static uint8_t currentSpeed = DEFAULT_SPEED; // 当前速度

/* 协议类型定义 */
typedef enum {
    PROTOCOL_TYPE_GESTURE_ONLY = 0x01,   // 仅手势类型
    PROTOCOL_TYPE_GESTURE_WITH_BOX = 0x02 // 手势+坐标框
} ProtocolType;

typedef enum {
    Crack_Vertical  = 0x01,       // 裂缝1：横裂纹 0x01
    Crack_Pits = 0x02,       // 裂缝2：坑洼 0x02
    Crack_Transverse = 0x03,         // 裂缝3：竖裂纹 0x03
    Crack_Complex = 0x04,       // 裂缝4：复杂裂纹 0x04
    Crack_Repair = 0x05,        // 裂缝5：修复裂纹 0x05
} GestureType;

/* 裂缝坐标协议结构体 */
#pragma pack(push, 1)
typedef struct {
    uint8_t header1;        // 0xAA
    uint8_t header2;        // 0x55
    uint8_t protocolType;   // 协议类型
    uint8_t gestureType;    // 手势类型
    uint16_t x1;            // 左上角x
    uint16_t y1;            // 左上角y
    uint16_t x2;            // 右下角x
    uint16_t y2;            // 右下角y
    uint8_t checksum;       // 校验和
} GestureBoxProtocol;
#pragma pack(pop)

// 新增：面积变化检测结构体
typedef struct {
    uint16_t area_history[HISTORY_FRAME_COUNT];
    uint8_t area_index;
    int16_t area_trend; // >0表示面积在增大
} AreaTrendState;

static AreaTrendState areaState = {0};

#define PROTOCOL_HEADER_1   0xAA
#define PROTOCOL_HEADER_2   0x55
#define GESTURE_TYPE_OFFSET 5

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define CLAMP(x, min, max) (x < min ? min : (x > max ? max : x))

// 初始化PWM时配置引脚复用
static void InitPWM(void) {
    IoTGpioInit(MOTOR_PWM_EN1);
    IoTGpioInit(MOTOR_PWM_EN2);
    IoSetFunc(MOTOR_PWM_EN1, HI_IO_FUNC_GPIO_2_PWM2_OUT);  // GPIO2复用为PWM2
    IoSetFunc(MOTOR_PWM_EN2, HI_IO_FUNC_GPIO_8_PWM1_OUT);  // GPIO8复用为PWM1
    IoTGpioSetDir(MOTOR_PWM_EN1, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(MOTOR_PWM_EN2, IOT_GPIO_DIR_OUT);

    IoTPwmInit(MOTOR_PWM_PORT_EN1);  // 初始化PWM2
    IoTPwmInit(MOTOR_PWM_PORT_EN2);  // 初始化PWM1
    printf("PWM initialized: GPIO2=PWM2, GPIO8=PWM1\n");
}
/**
 * @brief 设置电机方向和速度
 * @param dir1 电机1方向（1正转，0反转）
 * @param dir2 电机2方向（1正转，0反转）
 * @param speed 速度百分比（30-100）
 */
static void SetMotorDirectionAndSpeed(uint8_t dir1, uint8_t dir2, uint8_t speed) {
    // 方向控制（保持不变）
    IoTGpioSetOutputVal(MOTOR_PIN_1, dir1 ? 1 : 0);
    IoTGpioSetOutputVal(MOTOR_PIN_2, dir1 ? 0 : 1);
    IoTGpioSetOutputVal(MOTOR_PIN_3, dir2 ? 1 : 0);
    IoTGpioSetOutputVal(MOTOR_PIN_4, dir2 ? 0 : 1);

    // PWM调速
    IoTPwmStart(MOTOR_PWM_PORT_EN1, speed, 4000);  // PWM2
    IoTPwmStart(MOTOR_PWM_PORT_EN2, speed, 4000);  // PWM1
    printf("Motors: Dir1=%d, Dir2=%d, Speed=%d%%\n", dir1, dir2, speed);
}

/**
 * @brief 初始化所有电机GPIO和PWM
 */
static void InitMotorGpios(void) {
    // 初始化GPIO
    IoTGpioInit(MOTOR_PIN_1);
    IoTGpioInit(MOTOR_PIN_2);
    IoTGpioInit(MOTOR_PIN_3);
    IoTGpioInit(MOTOR_PIN_4);
    
    IoTGpioSetDir(MOTOR_PIN_1, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(MOTOR_PIN_2, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(MOTOR_PIN_3, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(MOTOR_PIN_4, IOT_GPIO_DIR_OUT);
    
    // 初始状态全部置低
    IoTGpioSetOutputVal(MOTOR_PIN_1, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(MOTOR_PIN_2, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(MOTOR_PIN_3, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(MOTOR_PIN_4, IOT_GPIO_VALUE0);
    
    // 初始化PWM
    InitPWM();
    //初始化时默认设置方向为正
    SetMotorDirectionAndSpeed(0, 0, DEFAULT_SPEED);
    
    currentMotorState = MOTOR_STATE_IDLE;
    printf("Motor GPIOs and PWM initialized, state: IDLE\n");
}

static void SafeStopAllMotors(void) {
    // 停止PWM输出
    IoTPwmStop(MOTOR_PWM_PORT_EN1);
    IoTPwmStop(MOTOR_PWM_PORT_EN2);
    
    // 方向引脚置低
    IoTGpioSetOutputVal(MOTOR_PIN_1, 0);
    IoTGpioSetOutputVal(MOTOR_PIN_2, 0);
    IoTGpioSetOutputVal(MOTOR_PIN_3, 0);
    IoTGpioSetOutputVal(MOTOR_PIN_4, 0);
    printf("Motors STOPPED\n");
}

static void SafeStartAllMotors(void) {
    // 默认正向启动，速度由currentSpeed决定
    SetMotorDirectionAndSpeed(1, 1, currentSpeed);
    printf("Motors STARTED (Forward)\n");
}

/**
 * @brief 控制电机运动
 */
static void ControlMotor(uint8_t dir1, uint8_t dir2, uint32_t duration) {
    SetMotorDirectionAndSpeed(dir1, dir2, currentSpeed);
    currentMotorState = MOTOR_STATE_RUNNING;
    
    if (duration > 0) {
        usleep(duration * 1000); 
        SafeStartAllMotors(); // 转弯后恢复直行
    }
}


static void ProcessBoxCoordinates(uint16_t center_x, uint16_t area, uint8_t crackType) {
    trackingState.center_x_history[trackingState.history_index] = center_x;
    
    areaState.area_history[areaState.area_index] = area;
    areaState.area_index = (areaState.area_index + 1) % HISTORY_FRAME_COUNT;
    trackingState.history_index = (trackingState.history_index + 1) % HISTORY_FRAME_COUNT;
    
    //计算面积变化趋势
    int32_t area_sum = 0;
    for (int i = 0; i < HISTORY_FRAME_COUNT - 1; i++) {
        int j = (areaState.area_index + i) % HISTORY_FRAME_COUNT;
        int k = (areaState.area_index + i + 1) % HISTORY_FRAME_COUNT;
        area_sum += (areaState.area_history[k] - areaState.area_history[j]);
    }
    areaState.area_trend = area_sum / (HISTORY_FRAME_COUNT - 1);
    
    //计算位置移动趋势
    int32_t pos_sum = 0;
    for (int i = 0; i < HISTORY_FRAME_COUNT; i++) {
        int weight = (i + 1) * 2;
        pos_sum += trackingState.center_x_history[i] * weight;
    }
    trackingState.moving_trend = pos_sum / (HISTORY_FRAME_COUNT * (HISTORY_FRAME_COUNT + 1)) - 320;
    
    //根据裂缝类型采取不同策略
    switch(crackType) {
        case Crack_Transverse:
        case Crack_Complex:
        case Crack_Repair:
            // 面积增大时减速
            if (areaState.area_trend > 1000) { // 面积增大趋势明显
                currentSpeed = MAX(MIN_DUTY_CYCLE, currentSpeed - 10); // 减速
                printf("Slowing down due to growing crack (Type: %d)\n", crackType);
            }
            break;
            
        case Crack_Pits:
        case Crack_Vertical:
            // 这些类型裂缝根据位置调整方向
            if (areaState.area_trend > 1000) { // 面积增大时才响应
                if (center_x < 240) { // 左侧区域
                    printf("Turning right (Pits/Vertical crack on left)\n");
                    ControlMotor(1, 0, 500); // 右转
                } 
                else if (center_x > 400) { // 右侧区域
                    printf("Turning left (Pits/Vertical crack on right)\n");
                    ControlMotor(0, 1, 500); // 左转
                } 
                else if (center_x > 280 && center_x < 320) { // 中间区域
                    if (trackingState.moving_trend < -20) { // 有向左移动趋势
                        printf("Correcting right (Center-left)\n");
                        ControlMotor(1, 0, 300); // 轻微右转
                    } 
                    else if (trackingState.moving_trend > 20) { // 有向右移动趋势
                        printf("Correcting left (Center-right)\n");
                        ControlMotor(0, 1, 300); // 轻微左转
                    } 
                    else {
                        printf("Moving forward (Center)\n");
                        SafeStartAllMotors(); // 直行
                    }
                }
            }
            break;
            
        default:
            // 无裂缝或未知类型，正常行驶
            currentSpeed = DEFAULT_SPEED;
            SafeStartAllMotors();
            break;
    }
    
    currentSpeed = CLAMP(currentSpeed, MIN_DUTY_CYCLE, MAX_DUTY_CYCLE);
}

static IotUartAttribute uart_attr = {
    .baudRate = 9600,
    .dataBits = 8,
    .stopBits = 1,
    .parity = 0
};

static void InitUart(void) {
    IoSetFunc(UART_TX_GPIO, UART_TX_FUNC);
    IoSetFunc(UART_RX_GPIO, UART_RX_FUNC);
    IoTUartInit(UART_PORT, &uart_attr);
}

// 透传数据到ESP8266
static void SendToESP8266(GestureBoxProtocol *box) {
    char sendBuf[256];
    
    // 类型名称转换
    const char *crackTypeName = "Unknown";
    switch(box->gestureType) {
        case Crack_Transverse: crackTypeName = "Transverse"; break;
        case Crack_Pits: crackTypeName = "Pits"; break;
        case Crack_Vertical: crackTypeName = "Vertical"; break;
        case Crack_Complex: crackTypeName = "Complex"; break;
        case Crack_Repair: crackTypeName = "Repair"; break;
    }
    
    // 计算面积
    uint16_t area = (box->x2 - box->x1) * (box->y2 - box->y1);
    
    // 类型编号,类型名称,x1,y1,x2,y2,面积
    snprintf(sendBuf, sizeof(sendBuf),
             "CRACK,%d,%s,%d,%d,%d,%d,%d\n",
             box->gestureType, crackTypeName, 
             box->x1, box->y1, box->x2, box->y2,
             area);
             
    IoTUartWrite(UART_PORT, (uint8_t *)sendBuf, strlen(sendBuf));
    printf("[ESP8266] Sent: %s", sendBuf);
}

static void *UartMotorTask(void *arg) {
    (void)arg;
    unsigned char uart_buf[32] = {0};
    InitMotorGpios();
    InitUart();

    printf("UART Motor Control Task Started\n");

    while (1) {
        int recv_len = IoTUartRead(UART_PORT, uart_buf, sizeof(GestureBoxProtocol));
        if (recv_len >= sizeof(GestureBoxProtocol)) {
            GestureBoxProtocol *box = (GestureBoxProtocol *)uart_buf;
            if (box->header1 == PROTOCOL_HEADER_1 && 
                box->header2 == PROTOCOL_HEADER_2 &&
                box->protocolType == PROTOCOL_TYPE_GESTURE_WITH_BOX) {

                const char *crackTypeName = "Unknown";                           
                switch(box->gestureType) {
                    case Crack_Transverse: crackTypeName = "Transverse"; break;   
                    case Crack_Pits: crackTypeName = "Pits"; break;               
                    case Crack_Vertical: crackTypeName = "Vertical"; break;       
                    case Crack_Complex: crackTypeName = "Complex"; break;         
                    case Crack_Repair: crackTypeName = "Repair"; break;          
                }
                printf("Box: (%u,%u)-(%u,%u) Crack Type: %s\n",
                       box->x1, box->y1, box->x2, box->y2, crackTypeName);

                uint16_t center_x = (box->x1 + box->x2) / 2;
                uint16_t area = (box->x2 - box->x1) * (box->y2 - box->y1);
                printf("Center X: %u, Area: %u\n", center_x, area);
                ProcessBoxCoordinates(center_x, area, box->gestureType);
                SendToESP8266(box);  // 增加透传
            }
        }
    }
    return NULL;
}

SYS_RUN(UartMotorTask);
