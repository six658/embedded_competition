#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "gpio.h"
#include "gpio.h"
#include "app_init.h"
#include "max30102.h"
#include "i2c.h"
#include "max30102_Reg.h"
#include "algorithm.h"

#define MAX_BRIGHTNESS 255

//心率
uint8_t heart_rate;

int aun_ir_buffer[500]; // IR LED sensor data
int n_ir_buffer_length;  // data length
int aun_red_buffer[500]; // Red LED sensor data
int n_sp02;              // SPO2 value
char ch_spo2_valid;      // indicator to show if the SP02 calculation is valid
int n_heart_rate;        // heart rate value
char ch_hr_valid;        // indicator to show if the heart rate calculation is valid


#define I2C_MASTER_BUS_ID 1

static void max30102_write_reg(uint8_t reg, uint8_t value) {
    uint8_t buffer[] = {reg, value};
    i2c_data_t data = {0};
    data.send_buf = buffer;
    data.send_len = sizeof(buffer);
    errcode_t ret = uapi_i2c_master_write(I2C_MASTER_BUS_ID, MAX30102_ADDR >> 1, &data);
    if (ret != 0) {
        osal_printk("MAX30102:WriteREG(0x%02X) failed, 0x%02X!\r\n", reg, ret);
    }
}

static uint8_t max30102_read_reg(uint8_t reg) {
    uint8_t send_buffer[] = {reg};
    uint8_t read_buffer[1] = {0};
    i2c_data_t data = {0};
    data.send_buf = send_buffer;
    data.send_len = sizeof(send_buffer);
    data.receive_buf = read_buffer;
    data.receive_len = sizeof(read_buffer);
    errcode_t ret = uapi_i2c_master_writeread(I2C_MASTER_BUS_ID, MAX30102_ADDR >> 1, &data);
    if (ret != 0) {
        osal_printk("MAX30102:ReadREG(0x%02X) failed, 0x%02X!\r\n", reg, ret);
        return 0;
    }
    return data.receive_buf[0];
}

void MAX30102_Init(void) {
    MAX30102_reset();

    max30102_write_reg(REG_INTR_ENABLE_1,0xc0);
    max30102_write_reg(REG_INTR_ENABLE_2,0x00);
    max30102_write_reg(REG_FIFO_WR_PTR,0x00);
    max30102_write_reg(REG_OVF_COUNTER,0x00);
    max30102_write_reg(REG_FIFO_RD_PTR,0x00);
    max30102_write_reg(REG_FIFO_CONFIG,0x0f);
    max30102_write_reg(REG_MODE_CONFIG,0x03);
    max30102_write_reg(REG_SPO2_CONFIG,0x27);
    max30102_write_reg(REG_LED1_PA,0x24);
    max30102_write_reg(REG_LED2_PA,0x24);
    max30102_write_reg(REG_PILOT_PA,0x7f);
    osal_printk("MAX30102 init succ!");
}

void MAX30102_reset(void){
    max30102_write_reg(REG_MODE_CONFIG,0x40);
}

void MAX30102_read_fifo(int *red_buffer, int *ir_buffer) {
    int reg_temp;
    *red_buffer = 0;
    *ir_buffer = 0;
    unsigned char sendbuf[1] = {0};
    unsigned char rcvbuf[6] = {0};

    i2c_data_t data = {0};
    data.send_buf = sendbuf;
    data.send_len = sizeof(sendbuf);
    data.receive_buf =rcvbuf;
    data.receive_len = sizeof(rcvbuf);

    //读取时自动清除状态寄存器
    max30102_read_reg(REG_INTR_STATUS_1);
    max30102_read_reg(REG_INTR_STATUS_2);

    sendbuf[0] = REG_FIFO_DATA; //存入FIFO数据的地址
    uapi_i2c_master_writeread(I2C_MASTER_BUS_ID, MAX30102_ADDR >> 1, &data);

    reg_temp = (unsigned char)rcvbuf[0];
    reg_temp <<= 16;
    *red_buffer += reg_temp;
    reg_temp = (unsigned char)rcvbuf[1];
    reg_temp <<=8;
    *red_buffer += reg_temp;
    reg_temp = (unsigned char)rcvbuf[2];
    *red_buffer += reg_temp;

    reg_temp = (unsigned char)rcvbuf[3];
    reg_temp <<= 16;
    *ir_buffer += reg_temp;
    reg_temp = (unsigned char)rcvbuf[4];
    reg_temp <<= 8;
    *ir_buffer += reg_temp;
    reg_temp = (unsigned char)rcvbuf[5];
    *ir_buffer += reg_temp;
    *red_buffer = *red_buffer & 0x03FFFF; // Mask MSB [23:18]
    *ir_buffer = *ir_buffer & 0x03FFFF;  // Mask MSB [23:18]
}

void MAX_Task(void)
{
    int un_min, un_max, un_prev_data=0; // 用于计算反映心跳的板载 LED 亮度的变量
    int i=0;
    int n_brightness=0;
    float f_temp=0;

    MAX30102_reset(); // 复位 MAX30102
    osal_msleep(1);

    max30102_read_reg(0x00); // 读取并清除状态寄存器

    MAX30102_Init(); // 初始化 MAX30102

    n_brightness = 0; // LED 亮度初始化为 0
    un_min = 0x3FFFF; // 红光传感器数据最小值初始化为 最大值
    un_max = 0;       // 红光传感器数据最大值初始化为 0

    n_ir_buffer_length = 500; // 缓冲区长度为 500，存储运行于 100sps 的样本的 5 秒钟的数据

    // 读取前 500 个样本，确定信号范围
    for (i = 0; i < n_ir_buffer_length; i++)
    {
        MAX30102_read_fifo((aun_red_buffer + i), (aun_ir_buffer + i)); // 从 MAX30102 FIFO 缓存区中读取

        if (un_min > aun_red_buffer[i])
            un_min = aun_red_buffer[i]; // 更新信号最小值
        if (un_max < aun_red_buffer[i])
            un_max = aun_red_buffer[i]; // 更新信号最大值
    }
    un_prev_data = aun_red_buffer[i];

    // 在读取前 500 个样本后计算心率和 SpO2(即前 5 秒钟的样本)
    maxim_heart_rate_and_oxygen_saturation(aun_ir_buffer, n_ir_buffer_length, aun_red_buffer, &n_sp02, &ch_spo2_valid, &n_heart_rate, &ch_hr_valid);

    // 持续从 MAX30102 中采集样本，每 1 秒计算一次心率和 SpO2
    while (1)
    {
        i = 0;
        un_min = 0x3FFFF; // 同上
        un_max = 0;       // 同上

        // 把内存中的前 100 组样本丢弃，并把后面的 400 组样本移到最前面
        for (i = 100; i < 500; i++)
        {
            aun_red_buffer[i - 100] = aun_red_buffer[i]; // 将红光传感器数据中前 100 组样本丢弃
            aun_ir_buffer[i - 100] = aun_ir_buffer[i];   // 将红外线传感器数据中前 100 组样本丢弃

            // 更新最小值和最大值
            if (un_min > aun_red_buffer[i])
                un_min = aun_red_buffer[i]; // 更新最小信号值
            if (un_max < aun_red_buffer[i])
                un_max = aun_red_buffer[i]; // 更新最大信号值
        }

        // 取出后 100 组样本，然后计算心率
        for (i = 400; i < 500; i++)
        {

            MAX30102_read_fifo((aun_red_buffer + i), (aun_ir_buffer + i)); // 从 MAX30102 FIFO 缓存区中读取数据

            if (aun_red_buffer[i] > un_prev_data) // 根据相邻两个 AD 数据的偏差确定 LED 亮度
            {
                f_temp = aun_red_buffer[i] - un_prev_data;
                f_temp /= (un_max - un_min);
                f_temp *= MAX_BRIGHTNESS;
                n_brightness -= (int)f_temp;
                if (n_brightness < 0)
                    n_brightness = 0;
            }
            else
            {
                f_temp = un_prev_data - aun_red_buffer[i];
                f_temp /= (un_max - un_min);
                f_temp *= MAX_BRIGHTNESS;
                n_brightness += (int)f_temp;
                if (n_brightness > MAX_BRIGHTNESS)
                    n_brightness = MAX_BRIGHTNESS;
            }
        }
        // 通过已经采集的数据计算心率和 SpO2
        maxim_heart_rate_and_oxygen_saturation(aun_ir_buffer, n_ir_buffer_length, aun_red_buffer, &n_sp02, &ch_spo2_valid, &n_heart_rate, &ch_hr_valid);
       
        if (n_heart_rate < 120 && n_heart_rate > 50)
            heart_rate = n_heart_rate;


        osal_printk("heart_rate=%d\n", heart_rate);
        osal_msleep(100);
    }
}