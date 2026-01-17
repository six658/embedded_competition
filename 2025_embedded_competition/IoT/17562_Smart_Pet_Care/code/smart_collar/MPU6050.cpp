#include "MPU6050.h"

MPU6050::MPU6050() {
    devAddr = MPU6050_DEFAULT_ADDRESS;
    useSoftwareWire = false;
}

MPU6050::MPU6050(uint8_t address) {
    devAddr = address;
    useSoftwareWire = false;
}

MPU6050::MPU6050(SoftwareWire &wire) {
    devAddr = MPU6050_DEFAULT_ADDRESS;
    softwareWire = &wire;
    useSoftwareWire = true;
}

MPU6050::MPU6050(uint8_t address, SoftwareWire &wire) {
    devAddr = address;
    softwareWire = &wire;
    useSoftwareWire = true;
}

void MPU6050::initialize() {
    setClockSource(MPU6050_CLOCK_PLL_XGYRO);
    setFullScaleGyroRange(MPU6050_GYRO_FS_250);
    setFullScaleAccelRange(MPU6050_ACCEL_FS_2);
    setSleepEnabled(false);
}

bool MPU6050::testConnection() {
    return getDeviceID() == 0x34;
}

uint8_t MPU6050::getDeviceID() {
    readBits(devAddr, MPU6050_RA_WHO_AM_I, MPU6050_WHO_AM_I_BIT, MPU6050_WHO_AM_I_LENGTH, buffer);
    return buffer[0];
}

void MPU6050::setClockSource(uint8_t source) {
    writeBits(devAddr, MPU6050_RA_PWR_MGMT_1, MPU6050_PWR1_CLKSEL_BIT, MPU6050_PWR1_CLKSEL_LENGTH, source);
}

void MPU6050::setFullScaleGyroRange(uint8_t range) {
    writeBits(devAddr, MPU6050_RA_GYRO_CONFIG, MPU6050_GCONFIG_FS_SEL_BIT, MPU6050_GCONFIG_FS_SEL_LENGTH, range);
}

void MPU6050::setFullScaleAccelRange(uint8_t range) {
    writeBits(devAddr, MPU6050_RA_ACCEL_CONFIG, MPU6050_ACONFIG_AFS_SEL_BIT, MPU6050_ACONFIG_AFS_SEL_LENGTH, range);
}

void MPU6050::setSleepEnabled(bool enabled) {
    writeBit(devAddr, MPU6050_RA_PWR_MGMT_1, MPU6050_PWR1_SLEEP_BIT, enabled);
}

void MPU6050::getMotion6(int16_t* ax, int16_t* ay, int16_t* az, int16_t* gx, int16_t* gy, int16_t* gz) {
    readBytes(devAddr, MPU6050_RA_ACCEL_XOUT_H, 14, buffer);
    *ax = (((int16_t)buffer[0]) << 8) | buffer[1];
    *ay = (((int16_t)buffer[2]) << 8) | buffer[3];
    *az = (((int16_t)buffer[4]) << 8) | buffer[5];
    *gx = (((int16_t)buffer[8]) << 8) | buffer[9];
    *gy = (((int16_t)buffer[10]) << 8) | buffer[11];
    *gz = (((int16_t)buffer[12]) << 8) | buffer[13];
}

// I2C通信辅助方法实现
int8_t MPU6050::readBit(uint8_t devAddr, uint8_t regAddr, uint8_t bitNum, uint8_t *data) {
    uint8_t b;
    uint8_t count = readByte(devAddr, regAddr, &b);
    *data = b & (1 << bitNum);
    return count;
}

int8_t MPU6050::readBits(uint8_t devAddr, uint8_t regAddr, uint8_t bitStart, uint8_t length, uint8_t *data) {
    uint8_t b;
    if (useSoftwareWire) {
        softwareWire->beginTransmission(devAddr);
        softwareWire->write(regAddr);
        softwareWire->endTransmission();
        softwareWire->requestFrom(devAddr, (uint8_t)1);
        b = softwareWire->read();
    } else {
        Wire.beginTransmission(devAddr);
        Wire.write(regAddr);
        Wire.endTransmission();
        Wire.requestFrom(devAddr, (uint8_t)1);
        b = Wire.read();
    }
    
    uint8_t mask = ((1 << length) - 1) << (bitStart - length + 1);
    b &= mask;
    b >>= (bitStart - length + 1);
    *data = b;
    return 1;
}

int8_t MPU6050::readByte(uint8_t devAddr, uint8_t regAddr, uint8_t *data) {
    if (useSoftwareWire) {
        softwareWire->beginTransmission(devAddr);
        softwareWire->write(regAddr);
        softwareWire->endTransmission();
        softwareWire->requestFrom(devAddr, (uint8_t)1);
        *data = softwareWire->read();
    } else {
        Wire.beginTransmission(devAddr);
        Wire.write(regAddr);
        Wire.endTransmission();
        Wire.requestFrom(devAddr, (uint8_t)1);
        *data = Wire.read();
    }
    return 1;
}

int8_t MPU6050::readBytes(uint8_t devAddr, uint8_t regAddr, uint8_t length, uint8_t *data) {
    if (useSoftwareWire) {
        softwareWire->beginTransmission(devAddr);
        softwareWire->write(regAddr);
        if (softwareWire->endTransmission() != 0) {
            return -1;
        }
        
        softwareWire->requestFrom(devAddr, length);
        for (uint8_t i = 0; i < length; i++) {
            data[i] = softwareWire->read();
        }
        return 1;
    } else {
        Wire.beginTransmission(devAddr);
        Wire.write(regAddr);
        if (Wire.endTransmission() != 0) {
            return -1;
        }
        
        Wire.requestFrom(devAddr, length);
        for (uint8_t i = 0; i < length; i++) {
            data[i] = Wire.read();
        }
        return 1;
    }
}

bool MPU6050::writeBit(uint8_t devAddr, uint8_t regAddr, uint8_t bitNum, uint8_t data) {
    uint8_t b;
    readByte(devAddr, regAddr, &b);
    b = (data != 0) ? (b | (1 << bitNum)) : (b & ~(1 << bitNum));
    return writeByte(devAddr, regAddr, b);
}

bool MPU6050::writeBits(uint8_t devAddr, uint8_t regAddr, uint8_t bitStart, uint8_t length, uint8_t data) {
    uint8_t b;
    if (readByte(devAddr, regAddr, &b) != 1) {
        return false;
    }
    
    uint8_t mask = ((1 << length) - 1) << (bitStart - length + 1);
    data <<= (bitStart - length + 1);
    data &= mask;
    b &= ~(mask);
    b |= data;
    
    return writeByte(devAddr, regAddr, b);
}

bool MPU6050::writeByte(uint8_t devAddr, uint8_t regAddr, uint8_t data) {
    if (useSoftwareWire) {
        softwareWire->beginTransmission(devAddr);
        softwareWire->write(regAddr);
        softwareWire->write(data);
        return softwareWire->endTransmission() == 0;
    } else {
        Wire.beginTransmission(devAddr);
        Wire.write(regAddr);
        Wire.write(data);
        return Wire.endTransmission() == 0;
    }
}

bool MPU6050::writeBytes(uint8_t devAddr, uint8_t regAddr, uint8_t length, uint8_t *data) {
    if (useSoftwareWire) {
        softwareWire->beginTransmission(devAddr);
        softwareWire->write(regAddr);
        for (uint8_t i = 0; i < length; i++) {
            softwareWire->write(data[i]);
        }
        return softwareWire->endTransmission() == 0;
    } else {
        Wire.beginTransmission(devAddr);
        Wire.write(regAddr);
        for (uint8_t i = 0; i < length; i++) {
            Wire.write(data[i]);
        }
        return Wire.endTransmission() == 0;
    }
}