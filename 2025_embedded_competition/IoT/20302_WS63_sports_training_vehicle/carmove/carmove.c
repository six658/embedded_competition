#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "gpio.h"
#include "hal_gpio.h"
#include "app_init.h"
#include "i2c.h"
#include "tcxo.h"
#include "timer.h"
#include "motor_control.h"      
#include "io_expander.h"
#include "ssd1306_fonts.h"
#include "ssd1306.h"
#include "chip_core_irq.h"

//任务配置及总线配置
#define MOVE_TASK_PRIO 24
#define MOVE_TASK_STACK_SIZE 0x1000
#define CONFIG_I2C_SCL_MASTER_PIN 15
#define CONFIG_I2C_SDA_MASTER_PIN 16
#define CONFIG_I2C_MASTER_PIN_MODE 2
#define I2C_SET_BANDRATE          100000
#define I2C_MASTER_ADDR           0x00
#define CONFIG_I2C_SUPPORT_MASTER  1
//定时器中断配置
#define TIMER_INDEX_1       1
#define TIMER_INDEX_2       2
#define TIMER_PRIO_1        1
#define TIMER_PRIO_2        2
#define TIMER_DELAY_1000_US 1000
//参数设定
#define DIR_FORE      1
#define DIR_BACK      0
/*#define ENCODER_LEFT  0x90
#define ENCODER_RIGHT 0x80*/ //是否用到？存疑。
#define SPEED_LIMIT 1000
#define HEART_RATE_LIMIT 200
#define PI 3.1415
#define DELAY_TIME 5

// 菜单状态枚举
typedef enum {
    MENU_MAIN_START,
    MENU_MAIN_SPEED,
    MENU_MAIN_HEARTRATE,
    MENU_SPEED_SETTING,
    MENU_HEART_RATE_SETTING,
    MENU_WORKING
} MenuState;

// PID参数结构体
typedef struct {
    float Kp;
    float Ki;
    float Kd;
    float integral;
    float prev_error;
} PIDController;

void carmove(void);
timer_handle_t timer = 0;

// 全局变量
static MenuState currentState = MENU_MAIN_START;
static int speedSetting = 60;    // 默认速度值 (cm/s)
static int heartRateThreshold = 100; // 默认心率预警值 (BPM)
static float currentSpeed = 0;     // 当前实时速度
//static int currentHR = 100;         // 实时心率
float targetSpeed = 1000.0; // 目标速度40cm/s
const float wheelCircumference = 20.0; // 假设轮子周长20cm
const float trackWidth = 18.0; // 小车轴距18cm
const float turnRadius = 365.0; // 转弯半径3.65米=365cm
bool btn_1 = 0;
bool btn_2 = 0;
bool btn_3 = 0;
bool running_flag = 0;

// 菜单显示函数
void displayMenu(void) {
    ssd1306_SetCursor(0, 0);
    ssd1306_ClearOLED();
    switch(currentState) {
        case MENU_MAIN_START:
            ssd1306_printf("   MAIN MENU   ");
            ssd1306_printf("> Start");
            ssd1306_printf("  Speed Setting:%d", speedSetting);
            ssd1306_printf("  HR Threshold:%d", heartRateThreshold);
            break;
        
        case MENU_MAIN_SPEED:
            ssd1306_printf("   MAIN MENU   ");
            ssd1306_printf("  Start");
            ssd1306_printf("> Speed Setting:%d", speedSetting);
            ssd1306_printf("  HR Threshold:%d", heartRateThreshold);
            break;
        
        case MENU_MAIN_HEARTRATE:
            ssd1306_printf("   MAIN MENU   ");
            ssd1306_printf("  Start");
            ssd1306_printf("  Speed Setting:%d", speedSetting);
            ssd1306_printf("> HR Threshold:%d", heartRateThreshold);
            break;
            
            
        case MENU_SPEED_SETTING:
            ssd1306_printf(" SPEED SETTING ");
            ssd1306_printf("Current: %d km/h", speedSetting);
            ssd1306_printf("Press to confirm");
            break;
            
        case MENU_HEART_RATE_SETTING:
            ssd1306_printf(" HEART RATE SETTING ");
            ssd1306_printf("Threshold: %d BPM", heartRateThreshold);
            ssd1306_printf("Use encoder to adjust");
            ssd1306_printf("Press to confirm");
            break;

        case MENU_WORKING:
            ssd1306_printf("   MAIN MENU   ");
            ssd1306_printf("  Speed:%d", currentSpeed);
            ssd1306_printf("  HeartRate:%d", heartRateThreshold);
            ssd1306_printf("> EXIT");
            break;
            
    }
    ssd1306_UpdateScreen();
}

// 处理按键和编码器输入
static void screenswitch(uintptr_t data) {
    unused(data);
    if (btn_1) {
        osal_msleep(100);
        if (currentState < MENU_MAIN_HEARTRATE){
            currentState ++;
            displayMenu();
        }
        else if (currentState == MENU_MAIN_HEARTRATE){
            currentState  = MENU_MAIN_START;
            displayMenu();
        }
        else if (currentState == MENU_SPEED_SETTING && speedSetting < SPEED_LIMIT) {
            speedSetting ++;
            targetSpeed = speedSetting * 10;
            displayMenu();
            }
        else if (currentState == MENU_HEART_RATE_SETTING && heartRateThreshold < HEART_RATE_LIMIT) {
            heartRateThreshold ++;
            displayMenu();
            }
        btn_1 = 0;
    } 
    else if (btn_2) {
        osal_msleep(100);
        if (currentState > MENU_MAIN_START && currentState <= MENU_MAIN_HEARTRATE){
            currentState --;
            displayMenu();
        }
        else{
            currentState = MENU_MAIN_HEARTRATE;
            displayMenu();
        }
        if (currentState == MENU_SPEED_SETTING && speedSetting < SPEED_LIMIT) {
            speedSetting --;
            targetSpeed = speedSetting * 10;
            displayMenu();
            }
        if (currentState == MENU_HEART_RATE_SETTING && heartRateThreshold < HEART_RATE_LIMIT) {
            heartRateThreshold --;
            displayMenu();
            }
        btn_2 = 0;
    }
    else if (btn_3){
        osal_msleep(100);
        switch (currentState){
            case MENU_MAIN_START:
                currentState = MENU_WORKING;
                running_flag = 1;
                displayMenu();
                break;

            case MENU_MAIN_SPEED:
                currentState = MENU_SPEED_SETTING;
                displayMenu();
                break;

            case MENU_MAIN_HEARTRATE:
                currentState = MENU_HEART_RATE_SETTING;
                displayMenu();
                break;

            case MENU_SPEED_SETTING:
            case MENU_HEART_RATE_SETTING:
            case MENU_WORKING:
                running_flag = 0;
                currentState = MENU_MAIN_START;
                displayMenu();
                break;
        }
        btn_3 = 0;
    }
    uapi_timer_start(timer,TIMER_DELAY_1000_US,screenswitch,0);
}


// PID计算函数
float computePID(PIDController* pid, float error, float dt) {
    pid->integral += error * dt;
    float derivative = (error - pid->prev_error) / dt;
    float output = pid->Kp * error + pid->Ki * pid->integral + pid->Kd * derivative;
    pid->prev_error = error;
    return output;
}

// 设置电机速度
void setMotorSpeeds(float leftSpeed, float rightSpeed) {
    // 这里调用实际的电机控制函数
    // 假设setMotorSpeed函数接受0-1000的值
    pwm_write(0x16);
    left_wheel_set(leftSpeed,SPEED_LIMIT,DIR_FORE);
    right_wheel_set(rightSpeed,SPEED_LIMIT,DIR_FORE);
}

// 直线行驶函数
void driveStraight(float distance) {
    uint64_t time_begin = uapi_tcxo_get_ms();
    uint64_t time_last = distance / targetSpeed; 
    // 设置电机速度
    setMotorSpeeds(targetSpeed, targetSpeed);
    osal_printk("targetSpeed:%d",targetSpeed);
    while ((uapi_tcxo_get_ms() - time_begin)/1000 < time_last) {
        osal_msleep(10); // 10ms控制周期
    }
    
    // 停止电机
    //setMotorSpeeds(0, 0);
}

// 转弯函数
void turn(float radius_cm, float angle_deg) {
    float targetLeftSpeed, targetRightSpeed;
    
    // 计算内外轮速度
    if (radius_cm >= trackWidth/2) {
        // 外转弯
        targetLeftSpeed = targetSpeed * (radius_cm + trackWidth/2) / radius_cm;
        targetRightSpeed = targetSpeed * (radius_cm - trackWidth/2) / radius_cm;
    } else {
        // 内转弯(原地旋转)
        targetLeftSpeed = targetSpeed;
        targetRightSpeed = -targetSpeed;
    }
    
    // 计算转弯弧长
    //float arcLength = 2 * PI * radius_cm * (angle_deg / 360.0);
    float leftArcLength = 2 * PI * (radius_cm + trackWidth/2) * (angle_deg / 360.0);
    uint64_t time_begin = uapi_tcxo_get_ms();
    uint64_t time_last = leftArcLength / targetLeftSpeed;
    // 设置电机速度
    setMotorSpeeds(targetLeftSpeed, targetRightSpeed);
    
    while ((uapi_tcxo_get_ms() - time_begin)/1000 < time_last) {
        osal_msleep(10); // 10ms控制周期
    }
    
    // 停止电机
    //setMotorSpeeds(0, 0);
}

void carmove(void){
    // 1. 前进8.5米
    printf("Moving forward 8.5m...\n");
    driveStraight(8500.0);
    osal_msleep(500); // 暂停500ms
    
    // 2. 以3.65米半径转弯180度
    printf("Turning with 3.65m radius...\n");
    turn(365.0, 1800.0);
    osal_msleep(500); // 暂停500ms
    
    // 3. 前进8.5米
    printf("Moving forward 8.5m...\n");
    driveStraight(8500.0);
    osal_msleep(500); // 暂停500ms
    
    // 4. 以3.65米半径转弯180度
    printf("Turning with 3.65m radius...\n");
    turn(365.0, 1800.0);
    printf("Movement completed!\n");
}

// 主控制任务
static int *carmove_task(const char *arg)
{
    unused(arg);
    
    uapi_pin_set_mode(CONFIG_I2C_SCL_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    uapi_pin_set_mode(CONFIG_I2C_SDA_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    uint32_t baudrate = I2C_SET_BANDRATE;
    uint32_t hscode = I2C_MASTER_ADDR;
    errcode_t ret = uapi_i2c_master_init(1, baudrate, hscode);
    if (ret != 0) {
        printf("i2c init failed, ret = %0x\r\n", ret);
        return 0;
    }
    
    // 初始化OLED
    ssd1306_Init();
    ssd1306_SetCursor(0, 0);
    ssd1306_UpdateScreen();
    
    // 初始化IO扩展器 (按键和编码器)
    io_expander_init();
    
    //定时器中断
    uapi_timer_init();
    uapi_timer_adapter(TIMER_INDEX_1,TIMER_0_IRQN,TIMER_PRIO_1);
    uapi_timer_create(TIMER_INDEX_1,&timer);
    uapi_timer_start(timer,TIMER_DELAY_1000_US,screenswitch,0);

    // 显示初始菜单
    currentState = MENU_MAIN_START;
    displayMenu();
    while(1){
        if(running_flag){
             running_flag = 0;
             carmove();
        }
        osal_msleep(DELAY_TIME);
    }
    return 0;
}

static void carmove_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)carmove_task, 0, "CARMOVETask", MOVE_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, MOVE_TASK_PRIO);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();
}

/* Run the tcxo_entry. */
app_run(carmove_entry);