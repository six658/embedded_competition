#ifndef UART_BSPINIT_H
#define UART_BSPINIT_H
#include "osal_debug.h"
#include "osal_task.h"
#include "securec.h"
#include "gpio.h"
#include "pinctrl.h"
#include "uart.h"
#include "osal_addr.h"
#include "osal_wait.h"
#include "osal_msgqueue.h"
#include "pwm.h"
#include "tcxo.h"
#include "stdio.h"
#include "pinctrl_porting.h"
#include "common_def.h"
#include "soc_osal.h"
#include "app_init.h"
#include "cmsis_os2.h"
#include "platform_core_rom.h"
#include "systick.h"
#include "watchdog.h"

#define DEIVER_BOARD 0

/* 通用io */
#define USER_LED GPIO_10    // 板载led
#define USER_BEEP GPIO_14   // 蜂鸣器
// #define KEY GPIO_03 // 按键
#define FINGER_KEY GPIO_00  // 指纹模块触摸检测按键
// #define FINGER_LOCK GPIO_02 // 指纹模块锁（led代替）
#define UART_ID UART_BUS_2
#define USER_FIRE    12//火焰传感器
#define Humidifier   3//加湿器

#define USER_PWM2    2 //GPIO2 风扇1.
#define PWM2_CHANNEL 2

#define USER_PWM3    9 //GPIO9 空调
#define PWM1_CHANNEL 1

#define COUNT 10 // 通过计算舵机转到对应角度需要发送10个左右的波形
#define BSP_SG92R   4//门
#define PWM4_CHANNEL 4

#define USER_Curtain   5    // 窗帘
#define PWM5_CHANNEL   5 //窗帘

/*IO4留给舵机开门*/

#define Lamp_bedroom  6
#define Lamp_kitchen  10
#define Lamp_toilet   11
#define Lamp_livingroom  13

/* 串口接收数据结构体 */
typedef struct {
    uint8_t *value;
    uint16_t value_len;
} fingerprint_uart_msg_data_t;

// 锁的模式
typedef enum {
    KEY_PATTERN_INPUT = 0, // 录入
    KEY_PATTERN_TEST,// 测试
} te_key_pattern_t;

// 状态
typedef enum {
    STATUS_OFF = 0, // 关闭
    STATUS_ON, // 开启
} te_key_status_t;

typedef struct {
    float temperatureThresholdMax;
    uint16_t ps_threshold_value;
    uint16_t als_threshold_value;
    float humidityThresholdMax;//湿度上限
} sensor_threshold;

typedef struct {
    int top;   // 上边距
    int left;  // 下边距
    int width; // 宽
    int hight; // 高
} margin_t;    // 边距类型

typedef struct peripheral_statues{
    bool isFanOpen;//空调风扇状态
    bool isFanAirOpen;//排气扇
    bool beep_status;//蜂鸣器状态
    bool lamp_state;//运行指示灯状态
    uint8_t fan_level;//风扇强度
    uint8_t DoorAlertMode;//门禁报警模式
    bool isPeopleAroundDoor;//门边是否有人
    bool isAlert;//是否启用蜂鸣器报警
    bool isHumidifierOpen;//加湿器状态
    bool air_conditioning;//空调状态
    bool isDoorOpen;//门的状态
    bool isAirDamage;//空气是否危险
    bool isLamp_livingroomOn;
    bool isLamp_bedroomOn;
    bool isLamp_kitchenOn;
    bool isLamp_toiletOn;
    bool isCurtainOpen;//窗帘
}peripheral_statues_t;

typedef struct message_data {
    float humidity;    // 湿度值
    float temperature; // 温度值
    float humidity2;    // 湿度值2
    float temperature2; // 温度值2
    bool is_Body;   // 有人或没人
    bool isFire;   // 有火或没火
    uint8_t selectedMode;//模式选择
    uint32_t AirQuality;//空气质量
    uint32_t AirQuality2;//空气质量2
    uint16_t irData;
    uint16_t irData2;//红外强度2
    uint16_t alsData;
    uint16_t alsData2;//光强2
    uint8_t touch_key;
    uint16_t psData; // 接近传感器值
    uint16_t psData2; // 接近传感器值2
    sensor_threshold threshold_value;
} msg_data_t;

typedef struct _system1_value {
    te_key_pattern_t key_pattern; // 指纹锁的模式
    te_key_status_t key_status;// 指纹锁的状态;
    uint32_t lock_status;// 按键标志位
    uint8_t finger_int_io;// pcf8574 IO STATE
    uint8_t input_flag;// 是否录入指纹标志
    uint8_t warning_flag;// 录入 检测报警标志
} system_value_t;



extern system_value_t systemdata; // 系统全局变量
extern char oledShowBuff[50];
/* 消息队列结构体 */
extern unsigned long fingerprint_g_msg_queue;
extern unsigned int fingerprint_msg_rev_size;


void finger_io_init(void);
void fingerprint_app_uart_init_config(void);
uint32_t fingerprint_uart_send_buff(uint8_t *str, uint16_t len);
void recv_finger_hex(fingerprint_uart_msg_data_t *recv);

void fire_senor_init(void);
void user_led_init(void);
void user_beep_init(void);
void KEY_Init(void);
void user_pwm_init(void);
void user_Humidifier_init(void);

void the_door_init(void);
void open_the_door(void);
void close_the_door(void);
void open_the_Humidifier(void);
void close_the_Humidifier(void);
void user_airc_init(void);
void open_the_air(void);
void close_the_air(void);
void the_curtain_init(void);
void open_the_curtain(void);
void close_the_curtain(void);


extern pwm_config_t PWM1_Level0;
extern pwm_config_t PWM1_Level1;
extern pwm_config_t PWM1_Level2;
extern pwm_config_t PWM1_Level3;
extern msg_data_t sys_msg_data; // 传感器的数据
extern peripheral_statues_t my_peripheral_statues;
extern char g_send_buffer[1024]; // 发布数据缓冲区
extern uint8_t selectedMode;//家居模式
extern uint8_t emergency_ventilation;
extern uint8_t come_home;


#define DATA_SEND                                                                                           \
    "{\"services\": [{\"service_id\": \"base\",\"properties\": {\"humidity\" : \"%.1f\",\"temperature\" : "   \
    "\"%.1f\",\"fan\" : \"%s\" , \"AirQuality\" : \"%d\", \"fan_level\" : \"%d\",  \"autoMode\" : \"%s\" ,     \"alsData\" : \"%d\" ,   \"is_Body\" : \"%s\" , " \
    "\"lamp_state\" : \"%s\" ,\"temp_threshold\" : \"%d\" , \"ps_threshold\" : \"%d\" ,   \"beep\" : \"%s\",\"isFire\" : \"%d\"}}]}"


 #endif









