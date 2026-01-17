
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "hi_i2c.h"
#include "hi_errno.h"

#include <stdio.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "hi_gpio.h"
#include "hi_io.h"
#include "pwmlight.h"

#include "pid.h"


#define I2C_TASK_STACK_SIZE 1024 * 8
#define I2C_TASK_PRIO 25

#define WRITE_BIT           0x00
#define READ_BIT            0x01

#define BH1750_SLAVE_ADDR   0x23 // 从机地址
#define BH1750_PWR_DOWN     0x00 // 关闭模块
#define BH1750_PWR_ON       0x01 // 打开模块等待测量指令
#define BH1750_RST          0x07 // 重置数据寄存器值在PowerOn模式下有效
#define BH1750_CON_H        0x10 // 连续高分辨率模式，1lx，120ms
#define BH1750_CON_H2       0x11 // 连续高分辨率模式，0.5lx，120ms
#define BH1750_CON_L        0x13 // 连续低分辨率模式，4lx，16ms
#define BH1750_ONE_H        0x20 // 一次高分辨率模式，1lx，120ms，测量后模块转到PowerDown模式
#define BH1750_ONE_H2       0x21 // 一次高分辨率模式，0.5lx，120ms，测量后模块转到PowerDown模式
#define BH1750_ONE_L        0x23 // 一次低分辨率模式，4lx，16ms，测量后模块转到PowerDown模式

/**
 @brief I2C驱动初始化
 @param 无
 @return 无
*/
void I2C_Init(void)
{
    //GPIO_0复用为I2C1_SDA
    hi_io_set_func(HI_IO_NAME_GPIO_0, HI_IO_FUNC_GPIO_0_I2C1_SDA);

    //GPIO_1复用为I2C1_SCL
    hi_io_set_func(HI_IO_NAME_GPIO_1, HI_IO_FUNC_GPIO_1_I2C1_SCL);

    //baudrate: 400kbps
    hi_i2c_init(HI_I2C_IDX_1, 400*1000);
}

/**
 @brief I2C写数据函数
 @param slaveAddr -[in] 从设备地址
 @param regAddr -[in] 寄存器地址
 @param pData -[in] 写入数据
 @param dataLen -[in] 写入数据长度
 @return 错误码
*/
int I2C_WriteData(uint8_t slaveAddr, uint8_t regAddr, uint8_t *pData, uint16_t dataLen)
{
    int ret;
    hi_i2c_data i2c_data = {0};

    if(0 != regAddr)
    {
        i2c_data.send_buf = &regAddr;
        i2c_data.send_len = 1;
        ret = hi_i2c_write(HI_I2C_IDX_1, (slaveAddr << 1) | WRITE_BIT, &i2c_data);
        if(ret != 0)
        {
            printf("===== Error: I2C write status1 = 0x%x! =====\r\n", ret);
            return 0;
        }
    }

    i2c_data.send_buf = pData;
    i2c_data.send_len = dataLen;
    ret = hi_i2c_write(HI_I2C_IDX_1, (slaveAddr << 1) | WRITE_BIT, &i2c_data);
    if(ret != 0)
    {
        printf("===== Error: I2C write status1 = 0x%x! =====\r\n", ret);
        return 0;
    }

    return 1;
}

/**
 @brief I2C读数据函数
 @param slaveAddr -[in] 从设备地址
 @param regAddr -[in] 寄存器地址
 @param pData -[in] 读出数据
 @param dataLen -[in] 读出数据长度
 @return 错误码
*/
int I2C_ReadData(uint8_t slaveAddr, uint8_t regAddr, uint8_t *pData, uint16_t dataLen)
{
    int ret;
    hi_i2c_data i2c_data = {0};

    if(0 != regAddr)
    {
        i2c_data.send_buf = &regAddr;
        i2c_data.send_len = 1;
        ret = hi_i2c_write(HI_I2C_IDX_1, (slaveAddr << 1) | WRITE_BIT, &i2c_data);
        if(ret != 0)
        {
            printf("===== Error: I2C write status = 0x%x! =====\r\n", ret);
            return 0;
        }
    }

    i2c_data.receive_buf = pData;
    i2c_data.receive_len = dataLen;
    ret = hi_i2c_read(HI_I2C_IDX_1, (slaveAddr << 1) | READ_BIT, &i2c_data);
    if(ret != 0)
    {
        printf("===== Error: I2C read status = 0x%x! =====\r\n", ret);
        return 0;
    }

    return 1;
}

/**
 @brief BH1750初始化函数
 @param 无
 @return 无
*/
void BH1750_Init(void)
{
    uint8_t data;
    data = BH1750_PWR_ON;              // 发送启动命令
    I2C_WriteData(BH1750_SLAVE_ADDR, 0, &data, 1);
    data = BH1750_CON_H;               // 设置连续高分辨率模式，1lx，120ms
    I2C_WriteData(BH1750_SLAVE_ADDR, 0, &data, 1);
}

/**
 @brief BH1750获取光强度
 @param 无
 @return 光强度
*/
float BH1750_ReadLightIntensity(void)
{
    float lux = 0.0;
    uint8_t sensorData[2] = {0};
    I2C_ReadData(BH1750_SLAVE_ADDR, 0, sensorData, 2);
    lux = (sensorData[0] << 8 | sensorData[1]) / 1.2;
    return lux;
}

static void I2CTask(void)
{
    int cnt = 0;
    int i=1;

    float lux;
    PID_State state;
    state.target = 100.0;
    state.time_delta = 0.15;
    PID_Calibration calibration;
    calibration.kp = 20;
    calibration.kd = 0.05;
    calibration.ki = 0.1;

    double previous_derivative = 0;

    I2C_Init();
    BH1750_Init();
    usleep(180000); 
    while(1)
    {  
        lux = BH1750_ReadLightIntensity();
        if(lux == 100)
        {
            state.integral = 0;
        }
        else
        {
            state.actual = (double)lux;

            // calculate difference between desired and actual values (the error)   计算期望值和实际值之间的差值(误差)
            double error = state.target - state.actual;
            // calculate and update integral    计算和更新积分
            state.integral += (error * state.time_delta);
            // calculate derivative    计算导数
            double derivative = (error - state.previous_error) / state.time_delta;
            // calculate output value according to algorithm    根据算法计算输出值
            state.output = ((calibration.kp * error) + (calibration.ki * state.integral) + (calibration.kd * derivative));
            // update state.previous_error to the error value calculated on this iteration    更新状态。Previous_error设置为在此迭代中计算的错误值
            state.previous_error = error;

            printf("error: %.02f\n", error);
            
            if(error>100)
            {
                PWMLight(i);
                i+=5;
                if(i>=99)
                {
                    i=99;
                }
            }
            else if(error>50 && error<=100)
            {
                PWMLight(i);
                i+=4;
                if(i>=99)
                {
                    i=99;
                }
            }
            else if(error>20 && error<=50)
            {
                PWMLight(i);
                i+=2;
                if(i>=99)
                {
                    i=99;
                }
            }
            else if(error>10 && error<=20)
            {
                PWMLight(i);
                i++;
                if(i>=99)
                {
                    i=99;
                }
            }
            else if(error>1 && error<=10)
            {
                PWMLight(i);
                i+0.5;
                if(i>=99)
                {
                    i=99;
                }
            }
            else if(error>0 && error<=1)
            {
                PWMLight(i);
                i+0.1;
                if(i>=99)
                {
                    i=99;
                }
            }
            else if(error<-100)
            {
                PWMLight(i);
                i-=5;
                if(i<=0)
                {
                    i=0;
                }
            }
            else if(error>=-100 && error<-50)
            {
                PWMLight(i);
                i-=4;
                if(i<=0)
                {
                    i=0;
                }
            }
            else if(error<-20 && error>=-50)
            {
                PWMLight(i);
                i-=2;
                if(i<=0)
                {
                    i=0;
                }
            }
            else if(error<-10 && error>=-20)
            {
                PWMLight(i);
                i--;
                if(i<=0)
                {
                    i=0;
                }
            }
            else if(error<-1 && error>=-10)
            {
                PWMLight(i);
                i-=0.5;
                if(i<=0)
                {
                    i=0;
                }
            }
            else if(error<0 && error>=-1)
            {
                PWMLight(i);
                i-=0.1;
                if(i<=0)
                {
                    i=0;
                }
            }
        }
        printf("sensor val: %.02f [Lux]\n", lux);
        usleep(100000);
    }
    // 设置完成后要有一段延迟
    // usleep(1000000)usleep(1000000);
}

