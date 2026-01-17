
#include <stdio.h>
#include "ohos_types.h"
#include "iot_errno.h"
#include "iot_i2c.h"
#include "sgp30.h"

#define SGP30_I2C_ADDR 0x58
#define SGP30_WRITE_ADDR (SGP30_I2C_ADDR << 1)
#define SGP30_READ_ADDR ((SGP30_I2C_ADDR << 1) | 0x01)

#define SGP30_I2C_IDX 0
static uint8_t CalculateCrc8(const uint8_t *data, uint8_t len);
typedef struct
{
    unsigned char *sendBuf;
    unsigned int sendLen;
    unsigned char *receiveBuf;
    unsigned int receiveLen;
} IotI2cData;

static uint32_t Sgp30WriteBytes(uint8_t *data, uint16_t len)
{
    uint32_t ret;
    ret = IoTI2cWrite(SGP30_I2C_IDX, SGP30_WRITE_ADDR, data, len);
    if (ret == IOT_SUCCESS)
    {
        return IOT_SUCCESS;
    }

    printf("I2C write failed ret: %u\n", ret);
    return ret;
}

static uint32_t Sgp30ReadBytes(uint8_t *buf, uint16_t len)
{

    uint32_t ret = IoTI2cRead(SGP30_I2C_IDX, SGP30_READ_ADDR, buf, len);
    if (ret == IOT_SUCCESS)
    {
        return IOT_SUCCESS;
    }

    printf("I2C read failed, ret: %u\n", ret);
    return ret;
}

uint32_t Sgp30Init(void)
{

    uint8_t initCmd[] = {0x20, 0x03};
    uint32_t ret = Sgp30WriteBytes(initCmd, 2);
    if (ret != IOT_SUCCESS)
    {
        printf("Sgp30Init failed, ret: %u\n", ret);
        return ret;
    }
    printf("Sgp30Init success\n");
    return IOT_SUCCESS;
}

uint32_t Sgp30MeasureAirQuality(uint16_t *co2, uint16_t *tvoc)
{
    uint8_t cmd[] = {0x20, 0x08}; // Measure air quality command
    uint8_t buf[6] = {0};
    uint32_t ret;

    // Send measure command
    ret = Sgp30WriteBytes(cmd, 2);
    if (ret != IOT_SUCCESS)
    {
        printf("Sgp30MeasureAirQuality write command failed, ret: %u\n", ret);
        return ret;
    }
    usleep(150000);
    // Read 6 bytes (2 bytes CO2, 1 byte CRC, 2 bytes TVOC, 1 byte CRC)
    ret = Sgp30ReadBytes(buf, 6);
    // printf("buffer:%02X %02X %02X %02X %02X %02X\n", buf[0], buf[1], buf[2], buf[3], buf[4], buf[5]);
    *co2 = (buf[0] << 8) | buf[1];
    *tvoc = (buf[3] << 8) | buf[4];
    // Verify CRC for CO2 data
    if (CalculateCrc8(buf, 2) != buf[2])
    {
        printf("CO2 CRC check failed\n");
        return IOT_FAILURE;
    }

    // Verify CRC for TVOC data
    if (CalculateCrc8(buf + 3, 2) != buf[5])
    {
        printf("TVOC CRC check failed\n");
        return IOT_FAILURE;
    }

    return IOT_SUCCESS;
}
uint32_t Preheating(uint16_t *co2, uint16_t *tvoc)
{
    static uint32_t lastPreheatTime = 0;
    if (hi_get_tick() - lastPreheatTime > 16 * 1000)
    {
        return IOT_SUCCESS;
    }
    lastPreheatTime = hi_get_tick();

    printf("Preheating SGP30...\n");
    return IOT_FAILURE;
}
// CRC-8 calculation for SGP30 (polynomial 0x31, init 0xFF)
static uint8_t CalculateCrc8(const uint8_t *data, uint8_t len)
{
    uint8_t crc = 0xFF;

    for (uint8_t i = 0; i < len; i++)
    {
        crc ^= data[i];
        for (uint8_t bit = 0; bit < 8; bit++)
        {
            if (crc & 0x80)
            {
                crc = (crc << 1) ^ 0x31;
            }
            else
            {
                crc <<= 1;
            }
        }
    }

    return crc;
}
