#include "motor_control.h"
#include "i2c.h"
#include "osal_timer.h"
void pwm_write(uint8_t reg_data){
    uint8_t buffer[] = {reg_data};
    i2c_data_t data = {0};
    data.send_buf = buffer;
    data.send_len = sizeof(buffer);
    errcode_t ret = uapi_i2c_master_write(I2C_MASTER_BUS_ID, 0x5A, 
&data);
    if (ret != 0) {
        printf("pwm_write: failed, %0X!\n", ret);
        return ;
    }
    printf("pwm_write: success! address:0x5A\r\n");
}

void pwm_writes(uint8_t* reg_data){
    i2c_data_t data = {0};
    data.send_buf = reg_data;
    data.send_len = sizeof(reg_data);
    errcode_t ret = uapi_i2c_master_write(I2C_MASTER_BUS_ID, 0x5A, 
&data);
    if (ret != 0) {
        printf("pwm_write: failed, %0X!\n", ret);
        return ;
    }
    printf("pwm_write: success! address:0x5A\r\n");
}
void left_wheel_set(uint16_t CRR, uint16_t limit, bool dir) {
    // 检查CRR是否超过limit
    if (CRR > limit) {
        CRR = limit;
    }
    
    // 拆解CRR为高8位和低8位
    uint8_t CRRH = (CRR >> 8) & 0xFF;
    uint8_t CRRL = CRR & 0xFF;
    
    // 根据方向设置PWM数据
    if (dir) {
        // 正向旋转
        uint8_t PWM1CH1[3] = {0x70, 0x00, 0x00};
        uint8_t PWM1CH2[3] = {0x80, CRRH, CRRL};
        pwm_writes(PWM1CH1);
        pwm_writes(PWM1CH2);
    } else {
        // 反向旋转
        uint8_t PWM1CH1[3] = {0x70, CRRH, CRRL};
        uint8_t PWM1CH2[3] = {0x80, 0x00, 0x00};
        pwm_writes(PWM1CH1);
        pwm_writes(PWM1CH2);
      
    }
}

void right_wheel_set(uint16_t CRR, uint16_t limit, bool dir) {
    // 检查CRR是否超过limit
    if (CRR > limit) {
        CRR = limit;
    }
    
    // 拆解CRR为高8位和低8位
    uint8_t CRRH = (CRR >> 8) & 0xFF;
    uint8_t CRRL = CRR & 0xFF;
    
    // 根据方向设置PWM数据
    if (dir) {
        // 正向旋转
        uint8_t PWM2CH1[3] = {0x90, CRRH, CRRL};
        uint8_t PWM2CH2[3] = {0xA0, 0x00, 0x00};
        pwm_writes(PWM2CH1);
        pwm_writes(PWM2CH2);
    } else {
        // 反向旋转
        uint8_t PWM2CH1[3] = {0x90, 0x00, 0x00};
        uint8_t PWM2CH2[3] = {0xA0, CRRH, CRRL};
        pwm_writes(PWM2CH1);
        pwm_writes(PWM2CH2);
    }
}
