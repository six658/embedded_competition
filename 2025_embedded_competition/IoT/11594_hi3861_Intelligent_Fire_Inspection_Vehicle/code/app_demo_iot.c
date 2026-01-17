#include <stdio.h>
#include <string.h>
#include "iot_config.h"
#include "iot_main.h"
#include "iot_profile.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifi_connecter.h"
#include "iot_gpio_ex.h"
#include "iot_gpio.h"
#include "iot_watchdog.h"
#include "cjson_init.h"
#include "hi_stdlib.h"
#include "app_demo_iot.h"
#include "iot_pwm.h"
#include <unistd.h> 
#include "hi_gpio.h"
#include "hi_io.h"
#include "hi_time.h"

void buzzer_on(void);
void buzzer_off(void);
unsigned int hi_sleep(unsigned int seconds);

#define IOT_PWM_PORT_PWM0  0
#define IOT_PWM_PORT_PWM1  1
#define IOT_PWM_PORT_PWM2  2
#define IOT_PWM_PORT_PWM3  3
#define IOT_FREQ 4000       // 蜂鸣器频率(Hz)
#define IOT_DUTY 50         // 蜂鸣器占空比(%)
#define DELYA_MS 1000

#define COUNT  10
#define FREQ_TIME 20000

#define DHT11_GPIO 7

#define TAKE_THE_INITIATIVE_TO_REPORT
#define CN_COMMAND_INDEX  "commands/request_id="
#define MOTOR      "ControlModule"
#define ON         "MOTOR_ON"
#define STOP       "MOTOR_STOP"
#define BUZZER     "Buzzer"
#define BUZZER_ON  "BUZZER_ON"
#define BUZZER_OFF "BUZZER_OFF"

#define TASK_SLEEP_MS (3000)

int g_lightStatus = -1;
uint8_t temperature, humidity;
static volatile int g_motorRun = 0;
static volatile int g_buzzerActive = 0;

/* 电机状态结构体 */
typedef struct {
    int step;       // 当前执行的步骤
    int subStep;    // 当前步骤中的子步骤(计时)
    int running;    // 是否正在运行
} MotorState;

static MotorState g_motorState = {0};

/* DHT11传感器相关函数 */
void DHT11_GPIO_Init(void) {
    hi_io_set_func(DHT11_GPIO, 0);
    hi_gpio_set_dir(DHT11_GPIO, HI_GPIO_DIR_OUT);
    hi_gpio_set_ouput_val(DHT11_GPIO, HI_GPIO_VALUE1);
}

void DHT11_IO_OUT(void) {
    hi_gpio_set_dir(DHT11_GPIO, HI_GPIO_DIR_OUT);
}

void DHT11_IO_IN(void) {
    hi_gpio_set_dir(DHT11_GPIO, HI_GPIO_DIR_IN);
    hi_io_set_pull(DHT11_GPIO, HI_IO_PULL_UP);
}

void DHT11_Rst(void) {
    DHT11_IO_OUT();
    hi_gpio_set_ouput_val(DHT11_GPIO, HI_GPIO_VALUE0);
    hi_udelay(20000);
    hi_gpio_set_ouput_val(DHT11_GPIO, HI_GPIO_VALUE1);
    hi_udelay(35);
}

uint8_t DHT11_Check(void) {
    uint8_t retry = 0;
    hi_gpio_value value;

    DHT11_IO_IN();
    while (hi_gpio_get_input_val(DHT11_GPIO, &value) == HI_ERR_SUCCESS && 
           value == HI_GPIO_VALUE1 && 
           retry < 100) {
        retry++;
        hi_udelay(1);
    }
    if (retry >= 100) return 1;

    retry = 0;
    while (hi_gpio_get_input_val(DHT11_GPIO, &value) == HI_ERR_SUCCESS && 
           value == HI_GPIO_VALUE0 && 
           retry < 100) {
        retry++;
        hi_udelay(1);
    }
    if (retry >= 100) return 1;

    return 0;
}

uint8_t DHT11_Read_Bit(void) {
    uint8_t retry = 0;
    hi_gpio_value value;

    while (hi_gpio_get_input_val(DHT11_GPIO, &value) == HI_ERR_SUCCESS && 
           value == HI_GPIO_VALUE1 && 
           retry < 100) {
        retry++;
        hi_udelay(1);
    }

    retry = 0;
    while (hi_gpio_get_input_val(DHT11_GPIO, &value) == HI_ERR_SUCCESS && 
           value == HI_GPIO_VALUE0 && 
           retry < 100) {
        retry++;
        hi_udelay(1);
    }

    hi_udelay(40);
    hi_gpio_get_input_val(DHT11_GPIO, &value);
    return (value == HI_GPIO_VALUE1) ? 1 : 0;
}

uint8_t DHT11_Read_Byte(void) {
    uint8_t i, data = 0;
    for (i = 0; i < 8; i++) {
        data <<= 1;
        data |= DHT11_Read_Bit();
    }
    return data;
}

uint8_t DHT11_Read_Data(uint8_t *temp, uint8_t *humi) {
    uint8_t buf[5] = {0};
    uint8_t i;

    DHT11_Rst();
    if (DHT11_Check() == 0) {
        for (i = 0; i < 5; i++) {
            buf[i] = DHT11_Read_Byte();
        }
        if ((buf[0] + buf[1] + buf[2] + buf[3]) == buf[4]) {
            *humi = buf[0];
            *temp = buf[2];
            return 0;
        }
    }
    return 1;
}

static void DHT11_Task(void *arg) {
    (void)arg;
    while (1) {
        if (DHT11_Read_Data(&temperature, &humidity) == 0) {
            printf("Temperature: %d°C, Humidity: %d%%\n", temperature, humidity);
            
            // 温湿度异常时触发蜂鸣器
            if (temperature > 50 || humidity < 20) {
                buzzer_on();
                motorstop();
            } else {
                buzzer_off();
            }
        }
        hi_sleep(5000);
    }
}

/* 电机控制相关函数 */
void motorInit(void) {
    IoTGpioInit(IOT_IO_NAME_GPIO_9);
    IoSetFunc(IOT_IO_NAME_GPIO_9, IOT_IO_FUNC_GPIO_9_GPIO);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_9, IOT_GPIO_DIR_OUT);
    
    IoTGpioInit(IOT_IO_NAME_GPIO_5);
    IoSetFunc(IOT_IO_NAME_GPIO_5, IOT_IO_FUNC_GPIO_5_GPIO);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_5, IOT_GPIO_DIR_OUT);
    
    IoTGpioInit(IOT_IO_NAME_GPIO_6);
    IoSetFunc(IOT_IO_NAME_GPIO_6, IOT_IO_FUNC_GPIO_6_GPIO);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_6, IOT_GPIO_DIR_OUT);
    
    IoTGpioInit(IOT_IO_NAME_GPIO_10);
    IoSetFunc(IOT_IO_NAME_GPIO_10, IOT_IO_FUNC_GPIO_10_GPIO);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_10, IOT_GPIO_DIR_OUT);
    
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_5, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_6, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_9, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_10, IOT_GPIO_VALUE0);
}

static void motorPatrolStep(void) {
    while (g_motorState.running) {
        switch (g_motorState.step) {
            case 0: // 直线前进
                IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_5, IOT_GPIO_VALUE1);
                IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_10, IOT_GPIO_VALUE1);
                IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_6, IOT_GPIO_VALUE0);
                IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_9, IOT_GPIO_VALUE0);
                
                for(g_motorState.subStep = 0; g_motorState.subStep < 30 && g_motorState.running; g_motorState.subStep++) {
                    TaskMsleep(100);
                }
                if(g_motorState.running) g_motorState.step++;
                break;
                
            case 1: // 左转
                IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_5, IOT_GPIO_VALUE0);
                IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_10, IOT_GPIO_VALUE1);
                
                for(g_motorState.subStep = 0; g_motorState.subStep < 7 && g_motorState.running; g_motorState.subStep++) {
                    TaskMsleep(100);
                }
                if(g_motorState.running) g_motorState.step++;
                break;
                
            case 2: // 继续前进
                IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_5, IOT_GPIO_VALUE1);
                IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_10, IOT_GPIO_VALUE1);
                
                for(g_motorState.subStep = 0; g_motorState.subStep < 30 && g_motorState.running; g_motorState.subStep++) {
                    TaskMsleep(100);
                }
                if(g_motorState.running) g_motorState.step++;
                break;
                
            case 3: // 左转
                IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_5, IOT_GPIO_VALUE0);
                IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_10, IOT_GPIO_VALUE1);
                
                for(g_motorState.subStep = 0; g_motorState.subStep < 7 && g_motorState.running; g_motorState.subStep++) {
                    TaskMsleep(100);
                }
                if(g_motorState.running) g_motorState.step++;
                break;
                
            case 4: // 继续前进
                IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_5, IOT_GPIO_VALUE1);
                IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_10, IOT_GPIO_VALUE1);
                
                for(g_motorState.subStep = 0; g_motorState.subStep < 20 && g_motorState.running; g_motorState.subStep++) {
                    TaskMsleep(100);
                }
                if(g_motorState.running) g_motorState.step++;
                break;
                
            case 5: // 左转
                IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_5, IOT_GPIO_VALUE0);
                IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_10, IOT_GPIO_VALUE1);
                
                for(g_motorState.subStep = 0; g_motorState.subStep < 7 && g_motorState.running; g_motorState.subStep++) {
                    TaskMsleep(100);
                }
                if(g_motorState.running) g_motorState.step++;
                break;
                
            case 6: // 继续前进
                IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_5, IOT_GPIO_VALUE1);
                IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_10, IOT_GPIO_VALUE1);
                
                for(g_motorState.subStep = 0; g_motorState.subStep < 20 && g_motorState.running; g_motorState.subStep++) {
                    TaskMsleep(100);
                }
                if(g_motorState.running) {
                    // 巡逻完成，重置状态
                    g_motorState.step = 0;
                    g_motorState.subStep = 0;
                }
                break;
        }
    }
    
    // 确保电机停止
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_10, IOT_GPIO_VALUE0); 
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_5, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_6, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_9, IOT_GPIO_VALUE0);
}

static void MotorControlTask(void *arg) {
    (void)arg;
    printf("Motor control task started.\n");
    
    while (1) {
        if (g_motorRun == 1) {
            printf("Motor running at step %d, subStep %d...\n", g_motorState.step, g_motorState.subStep);
            motorPatrolStep();
            if(g_motorRun) {
                printf("Motor patrol sequence completed, waiting for next cycle...\n");
                TaskMsleep(1000);
            }
        } else {
            // 确保电机停止状态
            IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_10, IOT_GPIO_VALUE0); 
            IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_5, IOT_GPIO_VALUE0);
            TaskMsleep(100);
        }
    }
}

void motoron(void) {
    g_motorState.running = 1;
    g_motorRun = 1;
}

void motorstop(void) {
    g_motorState.running = 0;
    g_motorRun = 0;
    // 立即停止电机
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_10, IOT_GPIO_VALUE0); 
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_5, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_6, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_9, IOT_GPIO_VALUE0);
}

/* 蜂鸣器控制相关函数 */
void GA12N20Init(void) {
    IoTGpioInit(IOT_IO_NAME_GPIO_12);
    IoSetFunc(IOT_IO_NAME_GPIO_12, IOT_IO_FUNC_GPIO_12_PWM3_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_12, IOT_GPIO_DIR_OUT);
    IoTPwmInit(IOT_PWM_PORT_PWM3);
    IoTPwmStop(IOT_PWM_PORT_PWM3);
}

static void BuzzerTask(void *arg) {
    (void)arg;
    
    while (1) {
        if (g_buzzerActive) {
            IoTPwmStart(IOT_PWM_PORT_PWM3, IOT_DUTY, IOT_FREQ);
            TaskMsleep(100);
        } else {
            IoTPwmStop(IOT_PWM_PORT_PWM3);
            TaskMsleep(100);
        }
    }
}

void buzzer_on(void) {
    g_buzzerActive = 1;
}

void buzzer_off(void) {
    g_buzzerActive = 0;
    IoTPwmStop(IOT_PWM_PORT_PWM3);
}

/* 物联网消息回调函数 */
static void MotorMsgRcvCallBack(char *payload) {
    printf("Received motor command: %s\n", payload); 
    if (strstr(payload, ON) != NULL) { 
        motoron();
    } else if (strstr(payload, STOP) != NULL) {
        motorstop();
    }
        
    if (strstr(payload, BUZZER) != NULL) {
        if (strstr(payload, BUZZER_ON) != NULL) {
            buzzer_on();
        } else if (strstr(payload, BUZZER_OFF) != NULL) {
            buzzer_off();
        }
    }
}

static void DemoMsgRcvCallBack(int qos, char *topic, char *payload) {
    const char *requesID;
    char *tmp;
    IoTCmdResp resp;
    printf("Received message - QOS:%d Topic:%s Payload:%s\n", qos, topic, payload);
    
    MotorMsgRcvCallBack(payload);
    
    tmp = strstr(topic, CN_COMMAND_INDEX);
    if (tmp != NULL) {
        requesID = tmp + strlen(CN_COMMAND_INDEX);
        resp.requestID = requesID;
        resp.respName = NULL;
        resp.retCode = 0;
        resp.paras = NULL;
        (void)IoTProfileCmdResp(CONFIG_DEVICE_PWD, &resp);
    }
}

void IotPublishTempHumidity(void) {
    IoTProfileService service;
    IoTProfileKV temp_property;
    IoTProfileKV humi_property;
    
    char temp_str[16] = {0};
    char humi_str[16] = {0};
    int ret;
    
    printf("[DEBUG] Raw Data - Temp:%d°C Humi:%d%%\n", temperature, humidity);

    // 准备温度数据
    snprintf(temp_str, sizeof(temp_str), "%d", temperature);
    memset(&temp_property, 0, sizeof(temp_property));
    temp_property.key = "Temperature";
    temp_property.value = temp_str;
    temp_property.type = EN_IOT_DATATYPE_STRING;  
    
    // 准备湿度数据
    snprintf(humi_str, sizeof(humi_str), "%d", humidity);
    memset(&humi_property, 0, sizeof(humi_property));
    humi_property.key = "Humidity";
    humi_property.value = humi_str;
    humi_property.type = EN_IOT_DATATYPE_STRING;  
    
    // 构建链表结构
    temp_property.nxt = &humi_property;
    humi_property.nxt = NULL;
    
    // 初始化服务
    memset(&service, 0, sizeof(service));
    service.serviceID = "EnvironmentMonitor";
    service.serviceProperty = &temp_property;  // 指向链表头部
    
    // 上报数据
    ret = IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
    if (ret != 0) {
        printf("[ERROR] Failed to report data: %d\n", ret);
    } else {
        printf("[SUCCESS] Published - Temp:%s, Humi:%s\n", temp_str, humi_str);
    }
}

/* 主任务函数 */
static void DemoEntry(void) {
    printf("Application demo starting...\n");
    
    // 连接WiFi热点
    ConnectToHotspot();
    
    // 初始化各模块
    motorInit();
    CJsonInit();
    IoTMain();
    GA12N20Init();
    DHT11_GPIO_Init();
    
    // 设置消息回调
    IoTSetMsgCallback(DemoMsgRcvCallBack);
    
    // 创建各功能任务
    osThreadAttr_t attr;
    
    // DHT11传感器任务
    attr.name = "DHT11_Task";
    attr.stack_size = 2048;
    attr.priority = osPriorityNormal;
    osThreadNew(DHT11_Task, NULL, &attr);
    
    // 蜂鸣器任务
    attr.name = "BuzzerTask";
    osThreadNew(BuzzerTask, NULL, &attr);
    
    // 电机控制任务
    attr.name = "MotorControlTask";
    attr.stack_size = 4096;  // 需要更大的栈空间
    osThreadNew(MotorControlTask, NULL, &attr);

    printf("All tasks created, entering main loop.\n");
    
    // 主循环
    while (1) {
        // 发布物联网数据
        IotPublishTempHumidity();
        TaskMsleep(TASK_SLEEP_MS);
    }
}

/* 应用入口函数 */
#define CN_IOT_TASK_STACKSIZE  0x1000
#define CN_IOT_TASK_PRIOR 28
#define CN_IOT_TASK_NAME "IOTDEMO"

static void AppDemoIot(void) {
    osThreadAttr_t attr;
    
    // 禁用看门狗
    IoTWatchDogDisable();
    
    // 设置主任务属性
    attr.name = CN_IOT_TASK_NAME;
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = CN_IOT_TASK_STACKSIZE;
    attr.priority = CN_IOT_TASK_PRIOR;

    // 创建主任务
    if (osThreadNew((osThreadFunc_t)DemoEntry, NULL, &attr) == NULL) {
        printf("Failed to create IOTDEMO task!\n");
    } else {
        printf("IOTDEMO task created successfully.\n");
    }
}

// 系统运行入口
SYS_RUN(AppDemoIot);