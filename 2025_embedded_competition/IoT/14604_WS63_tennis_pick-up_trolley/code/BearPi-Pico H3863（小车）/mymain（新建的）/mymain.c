/**
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 *
 * Description: Blinky Sample Source. \n
 *
 * History: \n
 * 2023-04-03, Create file. \n
 */

#include "pinctrl.h"
#include "soc_osal.h"
#include "gpio.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "ssd1306.h"
#include "i2c.h"
#include "pwm.h"
#include "motor.h"
#include "Button.h"
#include "encoder.h"
#include "pid.h"
#include "mpu6050.h"
#include "sle_uart_client.h"
#include <math.h>
#include <string.h>

#define MYMAIN_TASK_STACK_SIZE    0x4000
#define MYMAIN_TASK_PRIO          (osPriority_t)(17)

#define   CONFIG_I2C_SCL_MASTER_PIN     16
#define   CONFIG_I2C_SDA_MASTER_PIN     15
#define   CONFIG_I2C_MASTER_PIN_MODE    2
#define   I2C_SET_BANDRATE              400000
#define   I2C_MASTER_ADDR               0x00
#define   CONFIG_I2C_MASTER_BUS_ID      1

pwm_config_t cfgA, cfgB;
bool isr_flag1, isr_flag2;
int32_t Lspeed, Rspeed;
float correctionA, correctionB, correctionAB;
PID_t pid,angle_pid;
uint64_t timer;
uint64_t now=0;
uint64_t lasttime=0;
MPU6050_Yaw_t mpu_data={0};
uint32_t number = 0;
int car_x, car_y, ball_x, ball_y;
int turning_count;
static void app_i2c_init_pin(void)
{
    /* I2C pinmux. */
    uapi_pin_set_mode(CONFIG_I2C_SCL_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    uapi_pin_set_mode(CONFIG_I2C_SDA_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);       
    uapi_pin_set_pull(CONFIG_I2C_SCL_MASTER_PIN, PIN_PULL_TYPE_UP);
    uapi_pin_set_pull(CONFIG_I2C_SDA_MASTER_PIN, PIN_PULL_TYPE_UP);
}
void Car_stright_run_control(int double_base_speed, float dt){
    MotorA_Set(1,double_base_speed);
    MotorB_Set(1,double_base_speed);
    correctionA = PID_Compute(&pid, -mpu_data.KalmanYaw, dt);
    correctionB = PID_Compute(&pid, mpu_data.KalmanYaw, dt);
    int16_t left_speed = double_base_speed + (int16_t)correctionA;
    int16_t right_speed = double_base_speed + (int16_t)correctionB;
    if(left_speed <= 10)    left_speed = 10;
    if(right_speed <= 10)    right_speed = 10;
    if(left_speed >= 80)    left_speed = 80;
    if(right_speed >= 80)    right_speed = 80;
    // 设置左右轮速度
    MotorA_Set(1, left_speed);   // 左轮
    MotorB_Set(1, right_speed);  // 右轮
}
void Car_turn_angle_control(float angle, int double_base_speed, float dt){
    angle_pid.setpoint = angle;
    if(angle - (int)mpu_data.KalmanYaw <= 0){
        MotorA_Set(1,double_base_speed);
        MotorB_Set(0,double_base_speed);
        correctionAB = PID_Compute(&angle_pid, -mpu_data.KalmanYaw, dt);
        int turning_speed = double_base_speed + correctionAB;
        if(turning_speed >= 80) turning_speed = 80;
        if(turning_speed <= 10) turning_speed = 10;
        MotorA_Set(1, turning_speed);
        MotorB_Set(0, turning_speed);

    }
    else{
        MotorA_Set(0,double_base_speed);
        MotorB_Set(1,double_base_speed);
        correctionAB = PID_Compute(&angle_pid, -mpu_data.KalmanYaw, dt);
        int turning_speed = double_base_speed + correctionAB;
        if(turning_speed >= 80) turning_speed = 80;
        if(turning_speed <= 10) turning_speed = 10;
        MotorA_Set(0, turning_speed);
        MotorB_Set(1, turning_speed);
    }

}
float angle_calculate(int x1,int y1,int x2,int y2)
{
	float dx,dy;
	dx=x2-x1;
	dy=y2-y1;
	float angle=-atan2(dx,dy)*180.0/M_PI;
	return angle;
}

static void *mymain_task(const char *arg)
{
    unused(arg);
    printf("MYMAIN111111111111\n");
    errcode_t ret;
    char spd_str[10];
    Button_Init();
    Encoder_Init();
    Motor_Init();  
    PID_Init(&pid, 1.0f, 0.0f, 0.1f, 100.0f);
    PID_Init(&angle_pid, 0.3f, 0.0f, 0.01f, 5.0f);
    app_i2c_init_pin();
    ret = uapi_i2c_master_init(CONFIG_I2C_MASTER_BUS_ID, I2C_SET_BANDRATE, I2C_MASTER_ADDR);
    if (ret != 0) {
        printf("I2C init failed: 0x%X\r\n", ret);
    }
    uapi_pin_set_mode(13, PIN_MODE_0);
    uapi_gpio_set_dir(13, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(13, GPIO_LEVEL_LOW);
    ssd1306_Init();
    ssd1306_Fill(Black);
    ssd1306_SetCursor(64, 0);
    MPU6050_Yaw_Init();
    sle_uart_client_app_init();
    char success_str[10];
    sprintf(success_str, "SUCCESS");
    ssd1306_DrawString(success_str, Font_7x10, White);
    ssd1306_UpdateScreen();
    MPU6050_Calibrate_Gyro_Z(&mpu_data, 200);  // 500次采样
    MPU6050_Reset_Yaw(&mpu_data);
    timer = uapi_systick_get_ms();
    while(1){//没收到信息时候，等待接收
        if (s_new_data_available) {
            ssd1306_SetCursor(50, 12);
            ssd1306_DrawString(data_str, Font_7x10, White);
            ssd1306_UpdateScreen();
            s_new_data_available = 0;
            break;
        }
        osal_msleep(5);
    }
    float purpose_angle = 0;
    char temp[4] = {0};
    memcpy(temp, data_str, 3);
    car_x = atoi(temp);
    memcpy(temp, data_str + 3, 3);
    car_y = atoi(temp);
    memcpy(temp, data_str + 6, 3);
    ball_x = atoi(temp);
    memcpy(temp, data_str + 9, 3);
    ball_y = atoi(temp);
    purpose_angle = angle_calculate(car_x, car_y, ball_x, ball_y);
    ssd1306_SetCursor(0, 24);
    sprintf(spd_str, "A:%.1f", purpose_angle);
    ssd1306_DrawString(spd_str, Font_7x10, White);
    ssd1306_UpdateScreen();
    while(1){
        MPU6050_Read_Gyro_Z(&mpu_data);
        MPU6050_Update_Yaw(&mpu_data);
        lasttime=now;
        now=uapi_systick_get_ms();
        if(mpu_data.KalmanYaw >=  purpose_angle + 0.3 || mpu_data.KalmanYaw <=  purpose_angle - 0.3){
            Car_turn_angle_control(purpose_angle, 25, (float)(now - lasttime) /1000);
        }
        else{
            turning_count++;
            osal_msleep(3);
        }
        if(turning_count >= 5){
            MotorA_Stop();
            MotorB_Stop();
            turning_count = 0;
            break;
        }
        sprintf(spd_str, "Raw:%.1f", mpu_data.KalmanYaw);
        ssd1306_SetCursor(0, 48);
        ssd1306_DrawString(spd_str, Font_7x10, White);
        osal_msleep(5);
        ssd1306_UpdateScreen();
    }
    s_new_data_available = 0;
    uapi_gpio_toggle(13);
    osal_msleep(200);
    uapi_gpio_toggle(13);
    osal_msleep(200);    

    MPU6050_Yaw_Init();
    
    osal_msleep(500);
    MPU6050_Reset_Yaw(&mpu_data);
    osal_msleep(1000);


    while(1){
        if(s_new_data_available != 0){
            ssd1306_ClearOLED();
            ssd1306_printf("STOP");
            ssd1306_UpdateScreen();
            MotorA_Stop();
            MotorB_Stop();
            s_new_data_available = 0;
            break;
        }
        MPU6050_Read_Gyro_Z(&mpu_data);
        MPU6050_Update_Yaw(&mpu_data);
        lasttime=now;
        now=uapi_systick_get_ms();
        Car_stright_run_control(20, (float)(now - lasttime) /1000);
        sprintf(spd_str, "LS:%7d", Lspeed);
        ssd1306_SetCursor(0, 24);
        ssd1306_DrawString(spd_str, Font_7x10, White);
        sprintf(spd_str, "RS:%7d", Rspeed);
        ssd1306_SetCursor(0, 36);
        ssd1306_DrawString(spd_str, Font_7x10, White);
        sprintf(spd_str, "Raw:%.1f", mpu_data.KalmanYaw);
        ssd1306_SetCursor(0, 48);
        ssd1306_DrawString(spd_str, Font_7x10, White);
        osal_msleep(5);
        ssd1306_UpdateScreen();
    }

    uapi_gpio_toggle(13);
    osal_msleep(200);
    uapi_gpio_toggle(13);
    osal_msleep(200);

    // while (1) {
    //     osal_msleep(10);
    //     if(isr_flag1){
    //         while(!isr_flag2){

    //             //读取陀螺仪 Z 轴数据,更新 Yaw 角
    //             while(1){
    //                 MPU6050_Read_Gyro_Z(&mpu_data);
    //                 MPU6050_Update_Yaw(&mpu_data);
    //                 lasttime=now;
    //                 now=uapi_systick_get_ms();
    //                 if((int)mpu_data.KalmanYaw != 90){
    //                     Car_turn_angle_control(90, 20, (float)(now - lasttime) /1000);
    //                 }
    //                 else{
    //                     MotorA_Stop();
    //                     MotorB_Stop();
    //                     break;
    //                 }
    //             }
    //             char spd_str[10];

    //             sprintf(spd_str, "Lspeed:%7d", Lspeed);
    //             ssd1306_SetCursor(0, 24);
    //             ssd1306_DrawString(spd_str, Font_7x10, White);
    //             sprintf(spd_str, "Rspeed:%7d", Rspeed);
    //             ssd1306_SetCursor(0, 36);
    //             ssd1306_DrawString(spd_str, Font_7x10, White);
    //             sprintf(spd_str, "Kraw:%.1f", mpu_data.KalmanYaw);
    //             ssd1306_SetCursor(0, 48);
    //             ssd1306_DrawString(spd_str, Font_7x10, White);
    //             osal_msleep(10);
    //             if (s_new_data_available) {
    //                 ssd1306_SetCursor(64, 12);
    //                 ssd1306_ClearOLED();
    //                 ssd1306_DrawString(data_str, Font_7x10, White);
    //                 s_new_data_available = 0;
    //             }
    //             ssd1306_UpdateScreen();

    //         }
    //     }
    //     isr_flag1 = 0;
    //     isr_flag2 = 0;
    //     MotorA_Stop();
    //     MotorB_Stop();
    //     MPU6050_Read_Gyro_Z(&mpu_data);
    //     MPU6050_Update_Yaw(&mpu_data);
    //     char spd_str[10];
    //     sprintf(spd_str, "Lspeed:%7d", Lspeed);
    //     ssd1306_SetCursor(0, 24);
    //     ssd1306_DrawString(spd_str, Font_7x10, White);
    //     sprintf(spd_str, "Rspeed:%7d", Rspeed);
    //     ssd1306_SetCursor(0, 36);
    //     ssd1306_DrawString(spd_str, Font_7x10, White);
    //     sprintf(spd_str, "Kraw:%.1f", mpu_data.KalmanYaw);
    //     ssd1306_SetCursor(0, 48);
    //     ssd1306_DrawString(spd_str, Font_7x10, White);
    //     if (s_new_data_available) {
    //         ssd1306_SetCursor(64, 12);
    //         ssd1306_ClearOLED();//清空
    //         ssd1306_DrawString(data_str, Font_7x10, White);
    //         s_new_data_available = 0;
    //     }   
    //     ssd1306_UpdateScreen();
    // }

    return NULL;
}
static void mymain_entry(void)
{
    osThreadAttr_t attr;

    attr.name = "BlinkyTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = MYMAIN_TASK_STACK_SIZE;
    attr.priority = MYMAIN_TASK_PRIO;

    if (osThreadNew((osThreadFunc_t)mymain_task, NULL, &attr) == NULL) {
        /* Create task fail. */
    }
}

/* Run the blinky_entry. */
app_run(mymain_entry);