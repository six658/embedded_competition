/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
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

#include <stdio.h>
#include <unistd.h>
#include <iot_pwm.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_i2c.h"
#include "app_demo_multi_sample.h"

#include "app_demo_i2c_oled.h"

#include "app_demo_config.h"
#include "app_demo_traffic_sample.h"



#include <hi_stdlib.h>
#include <math.h>

#include "iot_gpio.h"
#include "ssd1306_oled.h"
#include "iot_adc.h"
#include "iot_gpio_ex.h"


//aht20
#include <hi_mux.h>
#include <hi_time.h>
#include <string.h>
#include "iot_errno.h"


#define  AHT_REG_ARRAY_LEN          (6)
#define  AHT_OC_ARRAY_LEN           (6)
#define  AHT_SNED_CMD_LEN           (3)
#define  AHT20_DEMO_TASK_STAK_SIZE  (1024*4)
#define  AHT20_DEMO_TASK_PRIORITY   (25)
#define  AHT_REG_ARRAY_INIT_LEN     (1)
#define  AHT_CALCULATION            (1048576)

#define  AHT_WRITE_COMMAND ((unsigned char)0x00)
#define  AHT_READ_COMMAND ((unsigned char)0x01)

#define IOT_BIT_1 (1)
#define IOT_BIT_4 (4)
#define IOT_BIT_8 (8)
#define IOT_BIT_12 (12)
#define IOT_BIT_16 (16)

#define BUFF_BIT_1 (1)
#define BUFF_BIT_2 (2)
#define BUFF_BIT_3 (3)
#define BUFF_BIT_4 (4)
#define BUFF_BIT_5 (5)

#define CONSTER_50 (50)
#define CONSTER_100 (100)
#define CONSTER_200 (200)

#define LOW_4_BIT ((unsigned char)0x0f)
#define HIGH_4_BIT ((unsigned char)0xf0)

AhtSersonValue sensorV = {0};

float GetAhtSensorValue(AhtSersonType type)
{
    float value = 0;

    switch (type) {
        case AHT_TEMPERATURE:
            value = sensorV.g_ahtTemper;
            break;
        case AHT_HUMIDITY:
            value = sensorV.g_ahtHumi;
            break;
        default:
            break;
    }
    return value;
}

/*
* Check whether the bit3 of the temperature and humidity sensor is initialized successfully,
* otherwise send the setting of 0xbe to set the sensor initialization
*/
static unsigned int Ath20CheckAndInit(unsigned char initCmd,
    unsigned char initHighByte, unsigned char initLowByte)
{
    unsigned int status = 0;

    IotI2cData aht20I2cWriteCmdAddrInit = {0};
    IotI2cData aht20I2cData = { 0 };
    unsigned char recvDataInit[AHT_REG_ARRAY_INIT_LEN] = { 0 };
    unsigned char initSendUserCmd[AHT_SNED_CMD_LEN] = {initCmd, initHighByte, initLowByte};

    (void)memset_s(&recvDataInit, sizeof(recvDataInit), 0x0, sizeof(recvDataInit));
    (void)memset_s(&aht20I2cData, sizeof(IotI2cData), 0x0, sizeof(IotI2cData));

    aht20I2cData.receiveBuf = recvDataInit;
    aht20I2cData.receiveLen = AHT_REG_ARRAY_INIT_LEN;
    aht20I2cWriteCmdAddrInit.sendBuf = initSendUserCmd;
    aht20I2cWriteCmdAddrInit.sendLen = AHT_SNED_CMD_LEN;

    status = IoTI2cRead(IOT_I2C_IDX_0, (AHT_DEVICE_ADDR << IOT_BIT_1) | AHT_READ_COMMAND,
        aht20I2cData.receiveBuf, aht20I2cData.receiveLen);
    if (((recvDataInit[0] != AHT_DEVICE_CALIBRATION_ERR) && (recvDataInit[0] != AHT_DEVICE_CALIBRATION_ERR_R)) ||
        (recvDataInit[0] == AHT_DEVICE_CALIBRATION)) {
        status = IoTI2cWrite(IOT_I2C_IDX_0, (AHT_DEVICE_ADDR << IOT_BIT_1) | AHT_WRITE_COMMAND,
            aht20I2cWriteCmdAddrInit.sendBuf, aht20I2cWriteCmdAddrInit.sendLen);
        TaskMsleep(AHT_SLEEP_1S);
        return IOT_FAILURE;
    }

    return IOT_SUCCESS;
}

/* 发送触犯测量命令 */
unsigned int Aht20Write(unsigned char triggerCmd, unsigned char highByteCmd, unsigned char lowByteCmd)
{
    unsigned int status = 0;

    IotI2cData aht20I2cWriteCmdAddr = {0};
    unsigned char sendUserCmd[AHT_SNED_CMD_LEN] = {triggerCmd, highByteCmd, lowByteCmd};

    aht20I2cWriteCmdAddr.sendBuf = sendUserCmd;
    aht20I2cWriteCmdAddr.sendLen = AHT_SNED_CMD_LEN;

    status = IoTI2cWrite(IOT_I2C_IDX_0, (AHT_DEVICE_ADDR << IOT_BIT_1) | AHT_WRITE_COMMAND,
        aht20I2cWriteCmdAddr.sendBuf, aht20I2cWriteCmdAddr.sendLen);

    return IOT_SUCCESS;
}

/* 读取 aht20 serson 数据 */
unsigned int Aht20Read(unsigned int recvLen, unsigned char type)
{
    unsigned int status = 0;

    unsigned char recvData[AHT_REG_ARRAY_LEN] = { 0 };
    IotI2cData aht20I2cData = { 0 };
    float temper = 0;
    float temperT = 0;
    float humi = 0;
    float humiH = 0;
    /* Request memory space */
    (void)memset_s(&recvData, sizeof(recvData), 0x0, sizeof(recvData));
    (void)memset_s(&aht20I2cData, sizeof(IotI2cData), 0x0, sizeof(IotI2cData));
    aht20I2cData.receiveBuf = recvData;
    aht20I2cData.receiveLen = recvLen;
    
    status = IoTI2cRead(IOT_I2C_IDX_0, (AHT_DEVICE_ADDR << IOT_BIT_1) | AHT_READ_COMMAND,
                        aht20I2cData.receiveBuf, aht20I2cData.receiveLen);
    if (type == AHT_TEMPERATURE) {
        temper = (float)(((recvData[BUFF_BIT_3] & LOW_4_BIT) << IOT_BIT_16) |
            (recvData[BUFF_BIT_4] << IOT_BIT_8) |
            recvData[BUFF_BIT_5]); // 温度拼接
        temperT = (temper / AHT_CALCULATION) * CONSTER_200 - CONSTER_50;  // T = (S_t/2^20)*200-50
        sensorV.g_ahtTemper = temperT;
        return IOT_SUCCESS;
    }
    if (type == AHT_HUMIDITY) {
        humi = (float)((recvData[BUFF_BIT_1] << IOT_BIT_12 | recvData[BUFF_BIT_2] << IOT_BIT_4) |
            ((recvData[BUFF_BIT_3] & HIGH_4_BIT) >> IOT_BIT_4)); // 湿度拼接
        humiH = humi / AHT_CALCULATION * CONSTER_100;
        sensorV.g_ahtHumi = humiH;
        return IOT_SUCCESS;
    }
}

void *AppDemoAht20(char *param)
{
    unsigned int status = 0;
    unsigned int ret = 0;

    /* init oled i2c */
    IoTGpioInit(HI_GPIO_13); /* GPIO13 */
    IoSetFunc(HI_GPIO_13, HI_I2C_SDA_SCL); /* GPIO13,  SDA */
    IoTGpioInit(HI_GPIO_14); /* GPIO 14 */
    IoSetFunc(HI_GPIO_14, HI_I2C_SDA_SCL); /* GPIO14  SCL */

    IoTI2cInit(IOT_I2C_IDX_0, BAUDRATE_INIT); /* baudrate: 400000 */
    /* 上电等待40ms */
    hi_udelay(AHT_DELAY_40MS); // 40ms
    while (1) {
        if (ret == IOT_SUCCESS) {
        /* check whethe the sensor  calibration */
            while (IOT_SUCCESS != Ath20CheckAndInit(AHT_DEVICE_INIT_CMD,
                AHT_DEVICE_PARAM_INIT_HIGH, AHT_DEVICE_PARAM_LOW_BYTE)) {
                printf("aht20 sensor check init failed!\r\n");
                TaskMsleep(AHT_SLEEP_50MS);
            }
            /* on hold master mode */
            status = Aht20Write(AHT_DEVICE_TEST_CMD, AHT_DEVICE_PARAM_HIGH_BYTE,
                                AHT_DEVICE_PARAM_LOW_BYTE); // tempwerature
            if (status != IOT_SUCCESS) {
                printf("get tempwerature data error!\r\n");
            }
            hi_udelay(AHT_DELAY_100MS); // 100ms等待测量完成
            status = Aht20Read(AHT_REG_ARRAY_LEN, AHT_TEMPERATURE);
            if (status != IOT_SUCCESS) {
                printf("get tempwerature data error!\r\n");
            }
            status = Aht20Read(AHT_REG_ARRAY_LEN, AHT_HUMIDITY);
            if (status != IOT_SUCCESS) {
                printf("get humidity data error!\r\n");
            }
        }
        TaskMsleep(AHT_TASK_SLEEP_TIME); // 20ms
    }
}

/* get aht20 sensor data */
void GetAht20SensorData(void)
{
    unsigned int status = 0;

    /* on hold master mode */
    status = Aht20Write(AHT_DEVICE_TEST_CMD, AHT_DEVICE_PARAM_HIGH_BYTE,
                        AHT_DEVICE_PARAM_LOW_BYTE); // tempwerature
    hi_udelay(AHT_DELAY_100MS); // 100ms等待测量完成
    status = Aht20Read(AHT_REG_ARRAY_LEN, AHT_TEMPERATURE);
    status = Aht20Read(AHT_REG_ARRAY_LEN, AHT_HUMIDITY);
}

static void StartAht20Task(void)
{
    osThreadAttr_t attr = {0};

    attr.stack_size = AHT20_DEMO_TASK_STAK_SIZE;
    attr.priority = AHT20_DEMO_TASK_PRIORITY;
    attr.name = (hi_char*)"app_demo_aht20_task";

    if (osThreadNew((osThreadFunc_t)AppDemoAht20, NULL, &attr) == NULL) {
        printf("[LedExample] Falied to create app_demo_aht20!\n");
    }
}

SYS_RUN(StartAht20Task);




//mq2



#define MQ2_DEMO_TASK_STAK_SIZE    (1024 * 8)
#define MQ2_DEMO_TASK_PRIORITY    (25)
#define ADC_TEST_LENGTH    (20)
#define VLT_MIN    (100)
#define CAL_PPM    (25) // 校准环境中PPM值
#define RL    (1) // RL阻值
#define MQ2_RATIO    (1111)

#define X_CONSTANT  (613.9f)
#define Y_CONSTANT  (-2.074f)
#define X_CONSTANT_2 (11.5428 * 22)
#define Y_CONSTANT_2 (0.6549)
#define VOILTAGE_5_V (5)

#define PPM_THRESHOLD_300 (300)
#define PPM_THRESHOLD_3000 (3000)
#define SAMPLING_TIME (0xff)

#define ADC_RANGE_MAX ((float)4096.0)
#define ADC_VOLTAGE_1_8_V  ((float)1.8)
#define ADC_VOLTAGE_4_TIMES (4)

Mq2SensorDef combGas = {0};
float g_r0 = 22; /* R0 c初始值 */
void SetCombuSensorValue(void)
{
    combGas.g_combustibleGasValue = 0.0;
}

float GetCombuSensorValue(void)
{
    return combGas.g_combustibleGasValue;
}

/*
 *  ppm：为可燃气体的浓度
 *  VRL：电压输出值
 *  Rs：器件在不同气体，不同浓度下的电阻值
 *  R0：器件在洁净空气中的电阻值
 *  RL：负载电阻阻值
 */
void Mq2PpmCalibration(float rS)
{
    g_r0 = rS / pow(CAL_PPM / X_CONSTANT, 1 / Y_CONSTANT);
    printf("R0:%f\r\n", g_r0);
}

/* MQ2传感器数据处理 */
float Mq2GetPpm(float voltage)
{
    float vol = voltage;
    double ppm = 0;
    static unsigned char flag = HI_TRUE;
    static unsigned char count = 0;

    float VolDif = (VOILTAGE_5_V - vol);
    float SeekModule = VolDif / vol;
    float rS = SeekModule * RL; /* 计算 RS值 */
    (void)memset_s(&ppm, sizeof(ppm), 0x0, sizeof(ppm));
    if (flag) {
        flag = 0;
        IoTPwmInit(0);
        IoSetFunc(HI_GPIO_9, HI_PWM_OUT); // gpio9 pwm
        IoTGpioSetDir(HI_GPIO_9, IOT_GPIO_DIR_OUT);
    }
    ppm = pow(X_CONSTANT_2 * vol / (VOILTAGE_5_V - vol), 1.0 / Y_CONSTANT_2); /* 计算ppm */
    if (ppm < PPM_THRESHOLD_300) { /* 排除空气中其他气体的干扰 */
        ppm = 0;
    }

    if (ppm > PPM_THRESHOLD_3000) { /* 当ppm 大于3000时，蜂鸣器报警 */
        if (count < 1) {
            count++;
            IoTPwmStart(0, PWM_DUTY, PWM_SMALL_DUTY);
        } else {
            count = 0;
            IoTPwmStop(0);
        }
    } else {
        count = 0;
        IoTPwmStop(0);
    }
    FlaotToString(ppm, combGas.g_ahu20GasBuff);
    return ppm;
}

/* mq2 sesor get data from adc change */
void Mq2GetData(void)
{
    unsigned short data = 0; /* 0 */
    float voltage;
    // ADC_Channal_2(gpio5)  自动识别模式  CNcomment:4次平均算法模式 CNend
    unsigned int ret = AdcRead(IOT_ADC_CHANNEL_5, &data,
                               IOT_ADC_EQU_MODEL_4, IOT_ADC_CUR_BAIS_DEFAULT, SAMPLING_TIME);
    if (ret != HI_ERR_SUCCESS) {
        printf("ADC Read Fail\n");
        return HI_NULL;
    }
    voltage = (float)(data * ADC_VOLTAGE_1_8_V *
        ADC_VOLTAGE_4_TIMES / ADC_RANGE_MAX); /* vlt * 1.8* 4 / 4096.0为将码字转换为电压 */
    combGas.g_combustibleGasValue = Mq2GetPpm(voltage);
    // printf("g_combustibleGasValue is %lf\r\n", combGas.g_combustibleGasValue);
}






/* temperature menu display */
void ShowTemperatureValue(void)
{
    static unsigned short currentMode = 0;
    unsigned short temperatureStr[6] = {0};
    IoTI2cInit(0, HI_I2C_IDX_BAUDRATE); /* baudrate: 400000 */
    IoTI2cSetBaudrate(0, HI_I2C_IDX_BAUDRATE);

    currentMode = GetKeyStatus(CURRENT_MODE);

    while (1) {
        hi_udelay(DELAY_10_MS); // delay 10ms
        GetAht20SensorData();
        (void*)FlaotToString(GetAhtSensorValue(AHT_TEMPERATURE), temperatureStr);
        OledShowStr(OLED_X_POSITION_40, OLED_Y_POSITION_5,
                    temperatureStr, OLED_DISPLAY_STRING_TYPE_1); /* 40, 5, x.xx, 1 */
        if (currentMode != GetKeyStatus(CURRENT_MODE)) {
            currentMode = GetKeyStatus(CURRENT_MODE);
            break;
        }
        TaskMsleep(SLEEP_10_MS); // 10ms
    }
}

/* humidity value display */
void ShowHumidityValue(void)
{
    static unsigned short currentMode = 0;
    unsigned short humidityStr[6] = {0};
    IoTI2cInit(0, HI_I2C_IDX_BAUDRATE); /* baudrate: 400000 */
    IoTI2cSetBaudrate(0, HI_I2C_IDX_BAUDRATE);

    currentMode = GetKeyStatus(CURRENT_MODE);
    while (1) {
        hi_udelay(DELAY_10_MS); // delay 10ms
        GetAht20SensorData();
        (void*)FlaotToString(GetAhtSensorValue(AHT_HUMIDITY), humidityStr);
        OledShowStr(OLED_X_POSITION_56, OLED_Y_POSITION_5,
                    humidityStr,        OLED_DISPLAY_STRING_TYPE_1); /* 56, 5, x.xx, 1 */
        if (currentMode != GetKeyStatus(CURRENT_MODE)) {
            break;
        }
        TaskMsleep(SLEEP_10_MS); // 10ms
    }
}

/* combustible gas value display */
void ShowCombustibleGasValue(void)
{
    unsigned short combustibleGasValueStr[10] = {0};
    unsigned short currentMode = 0;
    IoTI2cInit(0, HI_I2C_IDX_BAUDRATE); /* baudrate: 400000 */
    IoTI2cSetBaudrate(0, HI_I2C_IDX_BAUDRATE);
    currentMode = GetKeyStatus(CURRENT_MODE);

    while (1) {
        SetCombuSensorValue();
        Mq2GetData();
        (void*)FlaotToString(GetCombuSensorValue(), combustibleGasValueStr);
        if (!GetCombuSensorValue()) {
            OledShowStr(OLED_X_POSITION_60, OLED_Y_POSITION_5,
                        "0.00    ", OLED_DISPLAY_STRING_TYPE_1); /* 60, 5, x.xx, 1 */
        } else {
            OledShowStr(OLED_X_POSITION_60, OLED_Y_POSITION_5,
                        combustibleGasValueStr, OLED_DISPLAY_STRING_TYPE_1); /* 60, 5, x.xx, 1 */
        }
        if (currentMode != GetKeyStatus(CURRENT_MODE)) {
            currentMode = GetKeyStatus(CURRENT_MODE);
            break;
        }
        TaskMsleep(SLEEP_10_MS); // 10ms
    }
}

/* environment function hamdle and display */
void EnvironmentFunc(void)
{
    /* 初始化时屏幕 i2c baudrate setting */
    IoTI2cInit(0, HI_I2C_IDX_BAUDRATE); /* baudrate: 400kbps */
    IoTI2cSetBaudrate(0, HI_I2C_IDX_BAUDRATE); /* 0, 400kbps */
    /* init oled i2c */
    IoTGpioInit(HI_GPIO_13); /* GPIO13 */
    IoSetFunc(HI_GPIO_13, HI_I2C_SDA_SCL); /* GPIO13,  SDA */
    IoTGpioInit(HI_GPIO_14); /* GPIO 14 */
    IoSetFunc(HI_GPIO_14, HI_I2C_SDA_SCL); /* GPIO14  SCL */
    EnvironmentDisplay();
}