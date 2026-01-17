#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "gpio.h"
#include "hal_gpio.h"
#include "app_init.h"
#include "i2c.h"
#include "timer.h"
#include "motor_control.h"
#include "osal_timer.h"

#define WDT_TASK_PRIO 24
#define WDT_TASK_STACK_SIZE 0x1000
#define CONFIG_I2C_SCL_MASTER_PIN 15
#define CONFIG_I2C_SDA_MASTER_PIN 16
#define CONFIG_I2C_MASTER_PIN_MODE 2

void pwm_write(uint8_t reg_data)
{
    uint8_t buffer[] = {reg_data};
    i2c_data_t data = {0};
    data.send_buf = buffer;
    data.send_len = sizeof(buffer);
    errcode_t ret = uapi_i2c_master_write(I2C_MASTER_BUS_ID, 0x5A, &data);
    if (ret != 0) {
        printf("pwm_write: failed, %0X!\n", ret);
        return;
    }
    printf("pwm_write: success! address:0x5A\r\n");
}

void pwm_writes(uint8_t *reg_data)
{
    i2c_data_t data = {0};
    data.send_buf = reg_data;
    data.send_len = sizeof(reg_data);
    errcode_t ret = uapi_i2c_master_write(I2C_MASTER_BUS_ID, 0x5A, &data);
    if (ret != 0) {
        printf("pwm_write: failed, %0X!\n", ret);
        return;
    }
    printf("pwm_write: success! address:0x5A\r\n");
}

void left_wheel_set(uint16_t CRR, uint16_t limit, bool dir)
{
    if (CRR > limit) {
        CRR = limit;
    }

    uint8_t CRRH = (CRR >> 8) & 0xFF;
    uint8_t CRRL = CRR & 0xFF;

    uint8_t PWM1CH1[3] = {0xa0, 0x00, 0x00};
    uint8_t PWM1CH2[3];

    if (dir) {
        // 正向
        uint8_t PWM_LOW[3] = {0xa0, 0x00, 0x00};
        pwm_writes(PWM_LOW); // 先关掉反向

        PWM1CH2[0] = 0x90;
        PWM1CH2[1] = CRRH;
        PWM1CH2[2] = CRRL;
        pwm_writes(PWM1CH2);
    } else {
        // 反向
        uint8_t PWM_LOW[3] = {0x90, 0x00, 0x00};
        pwm_writes(PWM_LOW); // 先关掉正向

        PWM1CH1[0] = 0xa0;
        PWM1CH1[1] = CRRH;
        PWM1CH1[2] = CRRL;
        pwm_writes(PWM1CH1);
    }

    pwm_writes(PWM1CH1);
    pwm_writes(PWM1CH2);
}

void right_wheel_set(uint16_t CRR, uint16_t limit, bool dir)
{
    if (CRR > limit) {
        CRR = limit;
    }

    uint8_t CRRH = (CRR >> 8) & 0xFF;
    uint8_t CRRL = CRR & 0xFF;

    uint8_t PWM2CH1[3] = {0x70, 0x00, 0x00};
    uint8_t PWM2CH2[3];

    if (dir) {
        // 正向
        uint8_t PWM_LOW[3] = {0x70, 0x00, 0x00};
        pwm_writes(PWM_LOW); // 先关掉反向

        PWM2CH2[0] = 0x80;
        PWM2CH2[1] = CRRH;
        PWM2CH2[2] = CRRL;
        pwm_writes(PWM2CH2);
    } else {
        // 反向
        uint8_t PWM_LOW[3] = {0x80, 0x00, 0x00};
        pwm_writes(PWM_LOW); // 先关掉正向

        PWM2CH1[0] = 0x70;
        PWM2CH1[1] = CRRH;
        PWM2CH1[2] = CRRL;
        pwm_writes(PWM2CH1);
    }

    pwm_writes(PWM2CH1);
    pwm_writes(PWM2CH2);
}