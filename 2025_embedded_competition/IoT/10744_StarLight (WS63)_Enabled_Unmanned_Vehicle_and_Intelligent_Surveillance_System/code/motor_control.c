#include "motor_control.h"
#include "i2c.h"
#include "osal_timer.h"
#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "i2c.h"
#include "app_init.h"
#include "gpio.h"
#include "hal_gpio.h"
#include "watchdog.h"
#include "io_expander.h"
// 静态缓冲区用于避免栈内存访问问题
static uint8_t static_buffer[3];


void pwm_init(void) {
    // 尝试初始化PWM频率
    pwm_write(0x16);

    // 可选：延时一小段时间，确保设备有时间响应
    osal_msleep(100);  // 延时10ms
}

void pwm_write(uint8_t reg_data){
    static_buffer[0] = reg_data;
    i2c_data_t data = {0};
    data.send_buf = static_buffer;
    data.send_len = 1;

    errcode_t ret = uapi_i2c_master_write(I2C_MASTER_BUS_ID, 0x5A, &data);
    if (ret != 0) {
        printf("pwm_write: failed, %0X!\n", ret);
        return ;
    }
    printf("pwm_write: success! address:0x5A\r\n");
}

void pwm_writes(uint8_t* reg_data){
    if (!reg_data) {
        printf("pwm_writes: NULL pointer received.\n");
        return;
    }

    i2c_data_t data = {0};
    data.send_buf = reg_data;
    data.send_len = 3;

    errcode_t ret = uapi_i2c_master_write(I2C_MASTER_BUS_ID, 0x5A, &data);
    if (ret != 0) {
        printf("pwm_writes: failed, %0X!\n", ret);
        return ;
    }
    printf("pwm_writes: success! address:0x5A\r\n");
}

void left_wheel_set(uint16_t CRR, uint16_t limit, bool dir) {
    if (CRR > limit) {
        CRR = limit;
    }

    uint8_t hi = (CRR >> 8) & 0xFF;
    uint8_t lo = CRR & 0xFF;
    if (dir) {
        uint8_t cmd1[3] = {PWM_ADDR_LEFT_CH1, 0x00, 0x00};
        uint8_t cmd2[3] = {PWM_ADDR_LEFT_CH2, hi, lo};
        pwm_writes(cmd1);
        pwm_writes(cmd2);
    } else {
        uint8_t cmd1[3] = {PWM_ADDR_LEFT_CH2, 0x00, 0x00};
        uint8_t cmd2[3] = {PWM_ADDR_LEFT_CH1, hi, lo};
        pwm_writes(cmd1);
        pwm_writes(cmd2);
    }
}

void right_wheel_set(uint16_t CRR, uint16_t limit, bool dir) {
    if (CRR > limit) {
        CRR = limit;
    }

    uint8_t hi = (CRR >> 8) & 0xFF;
    uint8_t lo = CRR & 0xFF;
    if (dir) {
        uint8_t cmd1[3] = {PWM_ADDR_RIGHT_CH1, 0x00, 0x00};
        uint8_t cmd2[3] = {PWM_ADDR_RIGHT_CH2, hi, lo};
        pwm_writes(cmd1);
        pwm_writes(cmd2);
    } else {
        uint8_t cmd1[3] = {PWM_ADDR_RIGHT_CH2, 0x00, 0x00};
        uint8_t cmd2[3] = {PWM_ADDR_RIGHT_CH1, hi, lo};
        pwm_writes(cmd1);
        pwm_writes(cmd2);
    }
}