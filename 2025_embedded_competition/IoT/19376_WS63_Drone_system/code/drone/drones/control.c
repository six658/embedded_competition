#include "pinctrl.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "tcxo.h"
#include "user_drone.h"
#include "sle_uart_server.h"
#include "stdio.h"
#include "tcxo.h"

// 电机通道定义
#define MOTOR_FL 3   // 左前
#define MOTOR_FR 2   // 右前
#define MOTOR_RL 1   // 左后
#define MOTOR_RR 0   // 右后

uint8_t mode;
char buff_remote[30];

typedef enum {
    ACTION_IDLE,
    ACTION_UP,       // 上升
    ACTION_DOWN,     // 下降
    ACTION_FORWARD,  // 前进
    ACTION_BACK,     // 后退
    ACTION_LEFT,     // 左移
    ACTION_RIGHT,    // 右移
    ACTION_CW,       // 顺时针旋转
    ACTION_CCW       // 逆时针旋转
} DroneAction;

#define ACCEL_THRESHOLD  0.3f  // 加速度变化阈值
#define GYRO_THRESHOLD   100   // 角速度阈值 (dps)
#define ACTION_DURATION  200   // 动作锁定时间(ms)

#define KP_ROLL  0.25f   // Roll比例系数
#define KI_ROLL  0.005f  // Roll积分系数
#define KD_ROLL  0.1f    // Roll微分系数

#define KP_PITCH 0.25f   // Pitch比例系数
#define KI_PITCH 0.005f  // Pitch积分系数
#define KD_PITCH 0.1f    // Pitch微分系数

#define MAX_TILT_ANGLE 30.0f  // 最大允许倾斜角度(度)
#define MAX_I_TERM     50.0f  // 积分项限幅值


typedef struct {
    float kp, ki, kd;
    float prev_error;
    float integral;
    float derivative;
} PIDController;


PIDController roll_pid = {KP_ROLL, KI_ROLL, KD_ROLL, 0.0f, 0.0f, 0.0f};
PIDController pitch_pid = {KP_PITCH, KI_PITCH, KD_PITCH, 0.0f, 0.0f, 0.0f};

uint8_t attitude_stable = 0;

void execute_action(DroneAction action);
// 摇杆中位值和最大值
#define JOYSTICK_MID 1650
#define JOYSTICK_MAX 3300
#define JOYSTICK_MIN (1650 - (3300-1650)) // 对称的最小值

// 最小和最大占空比（1-100）
#define DUTY_MIN 10   // 10% 最小占空比（可根据需要调整）
#define DUTY_MAX 90   // 90% 最大占空比（留有余量）

float compute_pid(PIDController* pid, float error, float dt) {
    // 积分项计算（带限幅）
    pid->integral += error * dt;
    if (pid->integral > MAX_I_TERM) pid->integral = MAX_I_TERM;
    else if (pid->integral < -MAX_I_TERM) pid->integral = -MAX_I_TERM;
    
    // 微分项计算
    pid->derivative = (error - pid->prev_error) / dt;
    pid->prev_error = error;
    
    // PID输出
    return pid->kp * error + pid->ki * pid->integral + pid->kd * pid->derivative;
}



// 新增：角度归一化函数
float normalize_angle(float angle) {
    while (angle > 180.0f) angle -= 360.0f;
    while (angle < -180.0f) angle += 360.0f;
    return angle;
}

// 新增：自稳模式控制函数
void stabilize_control(void) {
    // 1. 解析摇杆值
    int throttle_raw = remote_data[0];
    int yaw_raw = remote_data[1];
    int pitch_raw = remote_data[2];
    int roll_raw = remote_data[3];
    
    // 2. 归一化摇杆输入[-1, 1]
    float throttle = (float)(throttle_raw - JOYSTICK_MID) / (JOYSTICK_MAX - JOYSTICK_MID);
    float yaw = (float)(yaw_raw - JOYSTICK_MID) / (JOYSTICK_MAX - JOYSTICK_MID);
    float target_pitch = (float)(pitch_raw - JOYSTICK_MID) / (JOYSTICK_MAX - JOYSTICK_MID);
    float target_roll = (float)(roll_raw - JOYSTICK_MID) / (JOYSTICK_MAX - JOYSTICK_MID);
    
    // 3. 目标角度映射（摇杆满量程对应±30度）
    target_roll *= MAX_TILT_ANGLE;
    target_pitch *= MAX_TILT_ANGLE;
    
    // 4. 计算角度误差（归一化处理）
    float roll_error = normalize_angle(target_roll - roll);
    float pitch_error = normalize_angle(target_pitch - pitch);
    
    // 5. 安全检测：角度过大时进入保护模式
    if (roll > MAX_TILT_ANGLE || pitch > MAX_TILT_ANGLE) {
        attitude_stable = 0;
        // 进入紧急停止或恢复模式
        execute_action(ACTION_IDLE);
        osal_printk("ATTITUDE UNSTABLE! Entering safety mode");
        return;
    } else {
        attitude_stable = 1;
    }
    
    // 6. 计算PID控制量（时间间隔20ms = 0.02s）
    float dt = 0.02f;
    float roll_adj = compute_pid(&roll_pid, roll_error, dt);
    float pitch_adj = compute_pid(&pitch_pid, pitch_error, dt);
    
    // 7. 基础油门计算
    float base_throttle = (throttle + 1) / 2;  // [0,1]
    base_throttle = DUTY_MIN + base_throttle * (DUTY_MAX - DUTY_MIN);
    
    // 8. 混控计算（带PID调整）
    float motor_fl = base_throttle - pitch_adj + roll_adj - yaw;
    float motor_fr = base_throttle - pitch_adj - roll_adj + yaw;
    float motor_rl = base_throttle + pitch_adj + roll_adj - yaw;
    float motor_rr = base_throttle + pitch_adj - roll_adj + yaw;
    
    // 9. 输出限制和保护
    motor_fl = (motor_fl < DUTY_MIN) ? DUTY_MIN : (motor_fl > DUTY_MAX) ? DUTY_MAX : motor_fl;
    motor_fr = (motor_fr < DUTY_MIN) ? DUTY_MIN : (motor_fr > DUTY_MAX) ? DUTY_MAX : motor_fr;
    motor_rl = (motor_rl < DUTY_MIN) ? DUTY_MIN : (motor_rl > DUTY_MAX) ? DUTY_MAX : motor_rl;
    motor_rr = (motor_rr < DUTY_MIN) ? DUTY_MIN : (motor_rr > DUTY_MAX) ? DUTY_MAX : motor_rr;
    
    // 10. 更新电机
    DUTY_update(MOTOR_FL, (int)motor_fl);
    DUTY_update(MOTOR_FR, (int)motor_fr);
    DUTY_update(MOTOR_RL, (int)motor_rl);
    DUTY_update(MOTOR_RR, (int)motor_rr);
}

// 新增：姿态数据更新函数（需由IMU中断或任务调用）
void update_attitude(float roll, float pitch, float yaw) {
    roll = normalize_angle(roll);
    pitch = normalize_angle(pitch);
    // 此处可添加互补滤波或卡尔曼滤波[7,8](@ref)
}



typedef enum {
    TASK_HOVER,   // 悬停
    TASK_UP,      // 上升
    TASK_DOWN,    // 下降
    TASK_FORWARD, // 前飞
    TASK_BACK,    // 后飞
    TASK_LEFT,    // 左移
    TASK_RIGHT,   // 右移
    TASK_CW,      // 顺时针转
    TASK_CCW      // 逆时针转
} DroneTask;

void execute_action(DroneAction action) {
    int base_duty = 50; // 基础油门（悬停态）
    int delta = 50;   // 基础差动量（可调整）
    int delta_rotate = 25; // 旋转差动量（大于平移）
    int down_duty;
    switch (action) {
        // 垂向运动：四电机同增/同减
        case ACTION_UP:
            DUTY_update(MOTOR_FL, base_duty + delta);
            DUTY_update(MOTOR_FR, base_duty + delta);
            DUTY_update(MOTOR_RL, base_duty + delta);
            DUTY_update(MOTOR_RR, base_duty + delta);
            osal_printk("ACTION_UP");
            break;
        
        case ACTION_DOWN:
            // 降幅限制防止失速（最小占空比保护）
            down_duty = (base_duty - delta < DUTY_MIN + 5) ? DUTY_MIN + 5 : base_duty - delta;
            DUTY_update(MOTOR_FL, down_duty);
            DUTY_update(MOTOR_FR, down_duty);
            DUTY_update(MOTOR_RL, down_duty);
            DUTY_update(MOTOR_RR, down_duty);
            osal_printk("ACTION_DOWN");
            break;
        
        // 横向运动：差动推力
        case ACTION_FORWARD:  // 前进：后侧电机加速，前侧减速
            DUTY_update(MOTOR_RL, base_duty + delta);
            DUTY_update(MOTOR_RR, base_duty + delta);
            DUTY_update(MOTOR_FL, base_duty - delta/2);
            DUTY_update(MOTOR_FR, base_duty - delta/2);
            osal_printk("ACTION_FORWARD");
            break;
        
        case ACTION_BACK:     // 后退：前侧电机加速，后侧减速
            DUTY_update(MOTOR_FL, base_duty + delta);
            DUTY_update(MOTOR_FR, base_duty + delta);
            DUTY_update(MOTOR_RL, base_duty - delta/2);
            DUTY_update(MOTOR_RR, base_duty - delta/2);
            osal_printk("ACTION_BACK");
            break;
        
        case ACTION_LEFT:     // 左移：右侧电机加速
            DUTY_update(MOTOR_FR, base_duty + delta);
            DUTY_update(MOTOR_RR, base_duty + delta);
            DUTY_update(MOTOR_FL, base_duty - delta/2);
            DUTY_update(MOTOR_RL, base_duty - delta/2);
            osal_printk("ACTION_LEFT");
            break;
        
        case ACTION_RIGHT:    // 右移：左侧电机加速
            DUTY_update(MOTOR_FL, base_duty + delta);
            DUTY_update(MOTOR_RL, base_duty + delta);
            DUTY_update(MOTOR_FR, base_duty - delta/2);
            DUTY_update(MOTOR_RR, base_duty - delta/2);
            osal_printk("ACTION_RIGHT");
            break;
        
        // 旋转：对角电机反向输出
        case ACTION_CW:       // 顺时针：FL/RR加速，FR/RL减速
            DUTY_update(MOTOR_FL, base_duty + delta_rotate);
            DUTY_update(MOTOR_RR, base_duty + delta_rotate);
            DUTY_update(MOTOR_FR, base_duty - delta_rotate);
            DUTY_update(MOTOR_RL, base_duty - delta_rotate);
            osal_printk("ACTION_CW");
            break;
        
        case ACTION_CCW:      // 逆时针：FR/RL加速，FL/RR减速
            DUTY_update(MOTOR_FR, base_duty + delta_rotate);
            DUTY_update(MOTOR_RL, base_duty + delta_rotate);
            DUTY_update(MOTOR_FL, base_duty - delta_rotate);
            DUTY_update(MOTOR_RR, base_duty - delta_rotate);
            osal_printk("ACTION_CCW");
            break;
        
        // 默认状态：悬停（安全保护）
        case ACTION_IDLE:
        default:
            DUTY_update(MOTOR_FL, base_duty);
            DUTY_update(MOTOR_FR, base_duty);
            DUTY_update(MOTOR_RL, base_duty);
            DUTY_update(MOTOR_RR, base_duty);
            osal_printk("ACTION_IDLE");
            break;
    }
}

// 电机控制函数
void drone_motor_control(void) {
    // 1. 解析摇杆值（确保 remote_data 索引 0-3）
    int throttle_raw = remote_data[0];  // adc1 油门
    int yaw_raw = remote_data[1];       // adc2 偏航
    int pitch_raw = remote_data[2];     // adc3 俯仰
    int roll_raw = remote_data[3];      // adc4 横滚
    
    // 2. 将摇杆值归一化到[-1, 1]范围
    float throttle = (float)(throttle_raw - JOYSTICK_MID) / (JOYSTICK_MAX - JOYSTICK_MID);
    float yaw = (float)(yaw_raw - JOYSTICK_MID) / (JOYSTICK_MAX - JOYSTICK_MID);
    float pitch = (float)(pitch_raw - JOYSTICK_MID) / (JOYSTICK_MAX - JOYSTICK_MID);
    float roll = (float)(roll_raw - JOYSTICK_MID) / (JOYSTICK_MAX - JOYSTICK_MID);
    
    // 限制在[-1, 1]范围内
    throttle = (throttle < -1) ? -1 : (throttle > 1) ? 1 : throttle;
    yaw = (yaw < -1) ? -1 : (yaw > 1) ? 1 : yaw;
    pitch = (pitch < -1) ? -1 : (pitch > 1) ? 1 : pitch;
    roll = (roll < -1) ? -1 : (roll > 1) ? 1 : roll;
    
    // 3. 计算基础油门（假设油门摇杆向上是增加）
    float base_throttle = (throttle + 1) / 2;  // 转换为[0,1]
    
    // 4. 混控计算（四旋翼X模式）
    float motor_fl = base_throttle - pitch + roll - yaw;
    float motor_fr = base_throttle - pitch - roll + yaw;
    float motor_rl = base_throttle + pitch + roll - yaw;
    float motor_rr = base_throttle + pitch - roll + yaw;
    
    // 5. 限制电机输出在[0,1]范围内
    motor_fl = (motor_fl < 0) ? 0 : (motor_fl > 1) ? 1 : motor_fl;
    motor_fr = (motor_fr < 0) ? 0 : (motor_fr > 1) ? 1 : motor_fr;
    motor_rl = (motor_rl < 0) ? 0 : (motor_rl > 1) ? 1 : motor_rl;
    motor_rr = (motor_rr < 0) ? 0 : (motor_rr > 1) ? 1 : motor_rr;
    
    // 6. 转换为1-100的占空比并更新
    DUTY_update(MOTOR_FL, DUTY_MIN + (int)(motor_fl * (DUTY_MAX - DUTY_MIN)));
    DUTY_update(MOTOR_FR, DUTY_MIN + (int)(motor_fr * (DUTY_MAX - DUTY_MIN)));
    DUTY_update(MOTOR_RL, DUTY_MIN + (int)(motor_rl * (DUTY_MAX - DUTY_MIN)));
    DUTY_update(MOTOR_RR, DUTY_MIN + (int)(motor_rr * (DUTY_MAX - DUTY_MIN)));
}

DroneAction detect_joystick_action(void) {
    // 1. 解析原始摇杆值（与您原有代码一致）
    int throttle_raw = remote_data[0]; // 油门
    int yaw_raw = remote_data[1];      // 偏航
    int pitch_raw = remote_data[2];    // 俯仰
    int roll_raw = remote_data[3];      // 横滚

    // 2. 归一化到[-1,1]范围
    float throttle = (float)(throttle_raw - JOYSTICK_MID) / (JOYSTICK_MAX - JOYSTICK_MID);
    float yaw = (float)(yaw_raw - JOYSTICK_MID) / (JOYSTICK_MAX - JOYSTICK_MID);
    float pitch = (float)(pitch_raw - JOYSTICK_MID) / (JOYSTICK_MAX - JOYSTICK_MID);
    float roll = (float)(roll_raw - JOYSTICK_MID) / (JOYSTICK_MAX - JOYSTICK_MID);

    // 3. 限制范围
    throttle = (throttle < -1) ? -1 : (throttle > 1) ? 1 : throttle;
    yaw = (yaw < -1) ? -1 : (yaw > 1) ? 1 : yaw;
    pitch = (pitch < -1) ? -1 : (pitch > 1) ? 1 : pitch;
    roll = (roll < -1) ? -1 : (roll > 1) ? 1 : roll;

    // 4. 动作触发阈值（可调整）
    const float ACTION_THRESHOLD = 0.85f; // 超过70%偏移触发动作
    // 5. 优先级：垂直运动 > 水平运动 > 旋转

    if (throttle > ACTION_THRESHOLD)       return ACTION_UP;
    else if (throttle < -ACTION_THRESHOLD)      return ACTION_DOWN;
    else if (pitch > ACTION_THRESHOLD)          return ACTION_FORWARD;
    else if (pitch < -ACTION_THRESHOLD)         return ACTION_BACK;
    else if (roll > ACTION_THRESHOLD)           return ACTION_RIGHT;
    else if (roll < -ACTION_THRESHOLD)          return ACTION_LEFT;
    else if (yaw > ACTION_THRESHOLD)            return ACTION_CW;
    else if (yaw < -ACTION_THRESHOLD)            return ACTION_CCW;

    return ACTION_IDLE; // 默认悬停
}

static uint64_t last_action_time = 0;
static DroneAction current_action = ACTION_IDLE;

uint8_t flag_auto_mode = 0;

DroneAction get_locked_action(void) {
    DroneAction new_action = detect_joystick_action();
    /*
    uint64_t now = uapi_tcxo_get_ms();

    // 条件1：检测到新动作且与当前不同
    // 条件2：满足时间锁定要求或当前为悬停
    if (new_action != current_action) {
        if (new_action != ACTION_IDLE && 
            ((float)(now - last_action_time) > ACTION_DURATION || 
             new_action == ACTION_IDLE)) {
            current_action = new_action;
            last_action_time = now;
        }
    }
    */
    return new_action;
}

uint8_t flag_start;
uint8_t remote_control;

static void start_control(void)
{
    if(mode_user == 0){
        if(start == 1)
        {   
            if(++flag_start == 2) flag_start = 0;
            start = 0;
        }
        if(flag_start == 0)
        {
            pwm_stop();
            remote_control = 0;
        }
        if(flag_start == 1&&remote_control == 0)
        {
            pwm_start();
            remote_control = 1;
        }
        if(flag_start == 1&&remote_control == 1)
        {
            if (remote_control) {
            if (mode == 0) { // 动作触发模式
                DroneAction action = get_locked_action();
                execute_action(action); // 调用预设动作
            }
            else if (mode == 1) { // 测试模式（如强制上升）
                
            }
         }
        }
    }
    else if(mode_user == 1)
    {   
        if(flag_auto_mode == 0){
        pwm_start();
        flag_auto_mode = 1;
        }
        execute_action(ACTION_IDLE);
    }
    else if(mode_user == 2)
    {
        switch (wx_control){
            case 1:
            execute_action(ACTION_UP);
            break;
            case 2:
            execute_action(ACTION_DOWN);
            break;
            case 3:
            execute_action(ACTION_LEFT);
            break;
            case 4:
            execute_action(ACTION_RIGHT);
            break;
            case 5:
            execute_action(ACTION_FORWARD);
            break;
            case 6:
            execute_action(ACTION_BACK);
            break;
            case 7:
            pwm_stop();
            break;
            case 8:
            execute_action(ACTION_IDLE);
            break;
        }
    }
}
void *control_task(const char *arg)
{
    UNUSED(arg);
    
    while(1) {
        
        start_control();


        osal_msleep(20);
    }
    return NULL;
}