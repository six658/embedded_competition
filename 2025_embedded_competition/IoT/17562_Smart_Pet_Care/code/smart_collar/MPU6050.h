#ifndef _MPU6050_H_
#define _MPU6050_H_

#include <Arduino.h>
#include <Wire.h>
#include <SoftwareWire.h>

#define MPU6050_DEFAULT_ADDRESS 0x68

class MPU6050 {
public:
    MPU6050();
    MPU6050(uint8_t address);
    MPU6050(SoftwareWire &wire);
    MPU6050(uint8_t address, SoftwareWire &wire);
    
    void initialize();
    bool testConnection();
    
    // I2C通信方法
    uint8_t getDeviceID();
    void setClockSource(uint8_t source);
    void setFullScaleGyroRange(uint8_t range);
    void setFullScaleAccelRange(uint8_t range);
    void setSleepEnabled(bool enabled);
    void getMotion6(int16_t* ax, int16_t* ay, int16_t* az, int16_t* gx, int16_t* gy, int16_t* gz);
    
private:
    uint8_t devAddr;
    SoftwareWire* softwareWire;
    bool useSoftwareWire;
    uint8_t buffer[14];
    
    // I2C通信辅助方法
    int8_t readBit(uint8_t devAddr, uint8_t regAddr, uint8_t bitNum, uint8_t *data);
    int8_t readBits(uint8_t devAddr, uint8_t regAddr, uint8_t bitStart, uint8_t length, uint8_t *data);
    int8_t readByte(uint8_t devAddr, uint8_t regAddr, uint8_t *data);
    int8_t readBytes(uint8_t devAddr, uint8_t regAddr, uint8_t length, uint8_t *data);
    
    bool writeBit(uint8_t devAddr, uint8_t regAddr, uint8_t bitNum, uint8_t data);
    bool writeBits(uint8_t devAddr, uint8_t regAddr, uint8_t bitStart, uint8_t length, uint8_t data);
    bool writeByte(uint8_t devAddr, uint8_t regAddr, uint8_t data);
    bool writeBytes(uint8_t devAddr, uint8_t regAddr, uint8_t length, uint8_t *data);
    
    // 寄存器定义
    static const uint8_t MPU6050_RA_WHO_AM_I = 0x75;
    static const uint8_t MPU6050_WHO_AM_I_BIT = 6;
    static const uint8_t MPU6050_WHO_AM_I_LENGTH = 6;
    
    static const uint8_t MPU6050_RA_PWR_MGMT_1 = 0x6B;
    static const uint8_t MPU6050_PWR1_CLKSEL_BIT = 2;
    static const uint8_t MPU6050_PWR1_CLKSEL_LENGTH = 3;
    static const uint8_t MPU6050_PWR1_SLEEP_BIT = 6;
    static const uint8_t MPU6050_CLOCK_PLL_XGYRO = 0x01;
    
    static const uint8_t MPU6050_RA_GYRO_CONFIG = 0x1B;
    static const uint8_t MPU6050_GCONFIG_FS_SEL_BIT = 4;
    static const uint8_t MPU6050_GCONFIG_FS_SEL_LENGTH = 2;
    static const uint8_t MPU6050_GYRO_FS_250 = 0x00;
    
    static const uint8_t MPU6050_RA_ACCEL_CONFIG = 0x1C;
    static const uint8_t MPU6050_ACONFIG_AFS_SEL_BIT = 4;
    static const uint8_t MPU6050_ACONFIG_AFS_SEL_LENGTH = 2;
    static const uint8_t MPU6050_ACCEL_FS_2 = 0x00;
    
    static const uint8_t MPU6050_RA_ACCEL_XOUT_H = 0x3B;
};

#endif /* _MPU6050_H_ */