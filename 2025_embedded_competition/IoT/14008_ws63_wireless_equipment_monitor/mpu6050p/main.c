/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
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

#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "i2c.h"
#include "osal_debug.h"
#include "app_init.h"
#include "hal_gpio.h"
#include "gpio.h"
#include "systick.h"
#include "watchdog.h"
#include "pwm.h"
#include "tcxo.h"
// #ifndef MPU6050_H
// #define MPU6050_H
// #include "mpu6050.h"
// #endif

#define CONFIG_I2C_SCL_MASTER_PIN 15
#define CONFIG_I2C_SDA_MASTER_PIN 16
#define CONFIG_I2C_MASTER_PIN_MODE 2
#define I2C_MASTER_ADDR 0x0
#define I2C_SLAVE1_ADDR 0x38
#define I2C_SET_BANDRATE 400000
#define I2C_TASK_STACK_SIZE 0x10000
#define I2C_TASK_PRIO 17

#define FREQ_TIME 20000 // 表示pwm波的20ms周期
#define BSP_SG92R 6
#define BSP_SG92R1 3
#define BSP_SG92R2 4
#define BSP_SG92R4 9
#define BUTTON_GPIO 14 // 按键
#define BUTTON_TASK_STACK_SIZE 0x1000

#define TEST_TCXO_DELAY_1000MS 1000

#define PWM_TASK_PRIO 24
#define PWM_TASK_STACK_SIZE 0x1000
#define CONFIG_PWM_PIN  2
#define CONFIG_PWM_CHANNEL 2
#define CONFIG_PWM_PIN_MODE 1
#define CONFIG_PWM_GROUP_ID 0
#define PWM2_LOAD_DIV_EN 8
#define PWM2_DIV1_CFG 4
#define PWM2_DIV1_CFG_LEN 4
#define CLDO_CRG_DIV_CTL4 0x44001118
#define CLDO_CRG_CLK_SEL 0x44001134
#define PWM_CKSEL_BIT 7
#define CLDO_SUB_CRG_CKEN_CTL0 0x44004400
#define PWM_BUS_CKEN 2
#define PWM_CHANNEL_CKEN_LEN 9

static int g_ledState = 0;
static void SetAngle4(unsigned int duty);
static void gpio_callback_func(pin_t pin, uintptr_t param)
{
    UNUSED(pin);
    UNUSED(param);
    g_ledState = !g_ledState;
    printf("Button pressed.\r\n");
    if (g_ledState) {
        for (int d = 1; d <= 10; d++) {
            SetAngle4(500);
        }
    } 
    else {
        for (int d = 1; d <= 10; d++) {
            SetAngle4(1500);
        }
    }    
}
void MPU6050_Init(void);

typedef struct {
    float angle_1;
    float angle_2;
    float angle_3;
} return_of_angle_Recognition_Low_main;

return_of_angle_Recognition_Low_main angle_Recognition_Low(void);

// extern void MPU6050_Init(void);

// extern void MPU6050_GetData(SensorData *data);

// extern void MPU6050_WriteReg(uint8_t RegAddress, uint8_t Data);

// extern void angle_Recognition_Low(void);

// extern uint8_t MPU6050_ReadReg(uint8_t RegAddress);

// extern void kalman_filter_init(kalman_filter_t *kf, float q, float r, float x_init, float p_init);

// extern float kalman_filter_update(kalman_filter_t *kf, float measurement);

// extern void readSensorData(SensorData *data); // Function to read sensor data

// extern errcode_t uapi_tcxo_delay_count(uint16_t ticks_delay);


void S92RInit(void)
{
    uapi_pin_set_mode(BSP_SG92R, HAL_PIO_FUNC_GPIO); 
    uapi_gpio_set_dir(BSP_SG92R, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(BSP_SG92R, GPIO_LEVEL_LOW);
    
    uapi_pin_set_mode(BSP_SG92R1, HAL_PIO_FUNC_GPIO); 
    uapi_gpio_set_dir(BSP_SG92R1, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(BSP_SG92R1, GPIO_LEVEL_LOW);

    uapi_pin_set_mode(BSP_SG92R2, HAL_PIO_FUNC_GPIO); 
    uapi_gpio_set_dir(BSP_SG92R2, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(BSP_SG92R2, GPIO_LEVEL_LOW);

    uapi_pin_set_mode(BSP_SG92R4, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(BSP_SG92R4, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(BSP_SG92R4, GPIO_LEVEL_LOW);

    uapi_pin_set_mode(BUTTON_GPIO, HAL_PIO_FUNC_GPIO); //按键初始化
    gpio_select_core(BUTTON_GPIO, CORES_APPS_CORE);
    uapi_gpio_set_dir(BUTTON_GPIO, GPIO_DIRECTION_INPUT);
}

void SetAngle(unsigned int duty) ////通过控制 GPIO 引脚输出高电平和低电平的时间，来调节舵机的角度。
{
    static unsigned int time = FREQ_TIME;
    time = FREQ_TIME;
    uapi_gpio_set_val(BSP_SG92R, GPIO_LEVEL_HIGH);
    uapi_systick_delay_us(duty);
    uapi_gpio_set_val(BSP_SG92R, GPIO_LEVEL_LOW);
    uapi_systick_delay_us(time - duty);
}

void SetAngle1(unsigned int duty) ////通过控制 GPIO 引脚输出高电平和低电平的时间，来调节舵机的角度。
{
    static unsigned int time = FREQ_TIME;
    time = FREQ_TIME;
    uapi_gpio_set_val(BSP_SG92R1, GPIO_LEVEL_HIGH);
    uapi_systick_delay_us(duty);
    uapi_gpio_set_val(BSP_SG92R1, GPIO_LEVEL_LOW);
    uapi_systick_delay_us(time - duty);
}

void SetAngle2(unsigned int duty) ////通过控制 GPIO 引脚输出高电平和低电平的时间，来调节舵机的角度。
{
    static unsigned int time = FREQ_TIME;
    time = FREQ_TIME;
    uapi_gpio_set_val(BSP_SG92R2, GPIO_LEVEL_HIGH);
    uapi_systick_delay_us(duty);
    uapi_gpio_set_val(BSP_SG92R2, GPIO_LEVEL_LOW);
    uapi_systick_delay_us(time - duty);
}

void SetAngle4(unsigned int duty) ////通过控制 GPIO 引脚输出高电平和低电平的时间，来调节舵机的角度。
{
    static unsigned int time = FREQ_TIME;
    time = FREQ_TIME;
    uapi_gpio_set_val(BSP_SG92R4, GPIO_LEVEL_HIGH);
    uapi_systick_delay_us(duty);
    uapi_gpio_set_val(BSP_SG92R4, GPIO_LEVEL_LOW);
    uapi_systick_delay_us(time - duty);
}
void app_i2c_init_pin(void) // 复用GPIO15和GPIO16,将引脚复用为I2C bus1
{
    /* I2C pinmux. */
    uapi_pin_set_mode(CONFIG_I2C_SCL_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    uapi_pin_set_mode(CONFIG_I2C_SDA_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);

    // ??????????????
    uapi_pin_set_pull(CONFIG_I2C_SDA_MASTER_PIN, PIN_PULL_TYPE_STRONG_UP);
    uapi_pin_set_pull(CONFIG_I2C_SCL_MASTER_PIN, PIN_PULL_TYPE_STRONG_UP);

    // ????????????
    uapi_gpio_set_val(CONFIG_I2C_SCL_MASTER_PIN, GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(CONFIG_I2C_SDA_MASTER_PIN, GPIO_LEVEL_HIGH);
    printf("i2c_init_pin succ");
}

void setangle0(int16_t pitch) // 修改参数类型为 int16_t，以支持负值
{
    int16_t angle;

    // 将 pitch 值从 -90 ~ +90 映射到 0 ~ 180 的角度范围
    if (pitch > 0) {
        angle = pitch; 
    } else {
        angle = 0 ; 
    }

    if (angle > 90) { // 角度是否大于180°
        angle = 90; // 角度默认最大为180°
    }
    // static bool it_is_first_time = false;

    // 计算 pulse (500us~2500us)
    uint32_t pulse = 500 + angle * (2000) / 180; // us
    // 计算 low (10666~53333)
    uint32_t high = (uint32_t)((uint64_t)pulse * 53333 / 20000);
    // 计算 high (53333 - low)
    uint32_t low = 53333 - high;
    pwm_config_t cfg_no_repeat = {low, high, 0, 1, true};
    // if(it_is_first_time){
    //     uapi_pwm_close(CONFIG_PWM_CHANNEL);
    // }
    uapi_pwm_open(CONFIG_PWM_CHANNEL, &cfg_no_repeat);
    // it_is_first_time = true;
    osal_printk("low_time= %u, high_time = %u\r\n", cfg_no_repeat.low_time, cfg_no_repeat.high_time);
    uint8_t channel_id = CONFIG_PWM_CHANNEL;
    uapi_pwm_set_group(CONFIG_PWM_GROUP_ID, &channel_id, 1);
    uapi_pwm_start_group(CONFIG_PWM_GROUP_ID);
    uapi_tcxo_delay_ms(100); // 延时1000ms，角度每隔1S变化一次，舵机大概需要9个以上数量的波形，才能转到对应角度
}


void pwm_init_and_config(void)
{
    osal_printk("PWM start. \r\n");
    
    // Set PWM pin mode
    uapi_pin_set_mode(CONFIG_PWM_PIN, CONFIG_PWM_PIN_MODE);
    uapi_pin_set_mode(BSP_SG92R2, CONFIG_PWM_PIN_MODE);
    // Reinitialize PWM hardware
    uapi_pwm_deinit();
    uapi_pwm_init();
    
    // Configure PWM clock settings
    uapi_reg_clrbit(CLDO_CRG_CLK_SEL, PWM_CKSEL_BIT);
    
    // Enable PWM clock gates
    reg32_setbits(CLDO_SUB_CRG_CKEN_CTL0, PWM_BUS_CKEN, PWM_CHANNEL_CKEN_LEN, 0x1FF);
    
    // Configure PWM divider settings
    reg32_clrbit(CLDO_CRG_DIV_CTL4, PWM2_LOAD_DIV_EN);
    reg32_setbits(CLDO_CRG_DIV_CTL4, PWM2_DIV1_CFG, PWM2_DIV1_CFG_LEN, 0xF);
    reg32_setbit(CLDO_CRG_DIV_CTL4, PWM2_LOAD_DIV_EN);
    return ;
}

void MPU6050_Task(void)
{
    uint32_t baudrate = I2C_SET_BANDRATE;
    uint32_t hscode = I2C_MASTER_ADDR;
    static double MPU6050_Task_angle_front_back = 0.0; // 向前磕头数值变大
    static double MPU6050_Task_angle_left_right = 0.0; // 向左弯腰数值变大
    static double MPU6050_Task_angle_yaw = 0.0;        // 向左旋转为正

    unused(MPU6050_Task_angle_front_back);
    unused(MPU6050_Task_angle_left_right);
    unused(MPU6050_Task_angle_yaw);

    uapi_watchdog_disable(); // 杀狗
    app_i2c_init_pin();

    S92RInit(); // 对驱动舵机的GPIO进行初始化

    static return_of_angle_Recognition_Low_main angle_recv;
    unused(angle_recv);
    unused(baudrate);
    unused(hscode);
    errcode_t ret = uapi_i2c_master_init(1, baudrate, hscode);
    if (ret != 0) {
        printf("i2c init failed, ret = %0x\r\n", ret);
    }
    MPU6050_Init();
    printf("i2c MPU6050_Init Succ\n");
    static bool dir_flag = false;
    unused(dir_flag);
    // int i = 500;
    // unused(i);
    uint32_t left_time_of_time = 0;
    unused(left_time_of_time);
    
    unused(MPU6050_Task_angle_front_back);
    unused(MPU6050_Task_angle_left_right);
    unused(MPU6050_Task_angle_yaw);
    errcode_t re = uapi_gpio_register_isr_func(BUTTON_GPIO, GPIO_INTERRUPT_FALLING_EDGE, gpio_callback_func);
    if (re != 0) {
        uapi_gpio_unregister_isr_func(BUTTON_GPIO);
    }
    
    osal_printk("PWM start. \r\n");
    uapi_pin_set_mode(CONFIG_PWM_PIN, CONFIG_PWM_PIN_MODE);
    uapi_pwm_deinit();
    uapi_pwm_init();
    uapi_reg_clrbit(CLDO_CRG_CLK_SEL, PWM_CKSEL_BIT);
    reg32_setbits(CLDO_SUB_CRG_CKEN_CTL0, PWM_BUS_CKEN, PWM_CHANNEL_CKEN_LEN, 0x1FF);
    reg32_clrbit(CLDO_CRG_DIV_CTL4, PWM2_LOAD_DIV_EN);
    reg32_setbits(CLDO_CRG_DIV_CTL4, PWM2_DIV1_CFG, PWM2_DIV1_CFG_LEN, 0xF);
    reg32_setbit(CLDO_CRG_DIV_CTL4, PWM2_LOAD_DIV_EN);
    pwm_init_and_config();
    // setangle(0); // 0°
    // setangle(45); // 45°
    // setangle(90); // 90°
    // setangle(135); // 135°
    // setangle(180); // 180°
    while (1) {
        angle_recv = angle_Recognition_Low();
        
        uapi_watchdog_kick(); // 喂狗，防止程序出现异常系统挂死
        // setangle(0); // 0°
        // setangle(45); // 45°
        // setangle(90); // 90°
        // setangle(135); // 135°
        // setangle(180); // 180°
        int i=1000;
        for(int a=1;a<=10;a++) {
            SetAngle(i);
        }
        setangle0(angle_recv.angle_1);
        //roll
        int r=1500;
        int roll = (int)angle_recv.angle_2; 
        r=1500 + (roll / 90.0) * 1000;
        if (r < 1000)
            r = 1000; 
        if (r > 2000)
            r = 2000; 
        for (int b = 1; b <= 10; b++) {
            SetAngle1(r);
        }
         
        // sgro_angle_set(i,1,angle_of_sgro_last_time[1]);
        // angle_of_sgro_last_time[1] = i;
        // uapi_systick_delay_ms(1);
        // osal_msleep(5);
        unused(angle_recv);
        unused(MPU6050_Task_angle_front_back);
        unused(MPU6050_Task_angle_left_right);
        unused(MPU6050_Task_angle_yaw);
    }
    return;
}

void MPU6050_entry(void)
{
    uint32_t ret;
    osal_task *taskid;
    // ???????????
    osal_kthread_lock();
    // ????????1
    taskid = osal_kthread_create((osal_kthread_handler)MPU6050_Task, NULL, "MPU6050Task", I2C_TASK_STACK_SIZE);
    ret = osal_kthread_set_priority(taskid, I2C_TASK_PRIO);
    if (ret != OSAL_SUCCESS) {
        printf("create task1 failed .\n");
    }
    osal_kthread_unlock();
}

app_run(MPU6050_entry);