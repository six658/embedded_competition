/*
 * Copyright (C) 2021 HiHope Open Source Organization .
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
 *
 * limitations under the License.
 */

#include "aht20.h"

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <math.h>
#include "ads1115.h"


#define AHT20_STARTUP_TIME     (20 * 1000) // 上电启动时间
#define AHT20_CALIBRATION_TIME (40 * 1000) // 初始化（校准）时间
#define AHT20_MEASURE_TIME     (75 * 1000) // 测量时间

#define AHT20_DEVICE_ADDR   0x38
#define AHT20_READ_ADDR     ((0x38<<1)|0x1)
#define AHT20_WRITE_ADDR    ((0x38<<1)|0x0)

#define AHT20_CMD_CALIBRATION       0xBE // 初始化（校准）命令
#define AHT20_CMD_CALIBRATION_ARG0  0x08
#define AHT20_CMD_CALIBRATION_ARG1  0x00

/**
 * 传感器在采集时需要时间,主机发出测量指令（0xAC）后，延时75毫秒以上再读取转换后的数据并判断返回的状态位是否正常。
 * 若状态比特位[Bit7]为0代表数据可正常读取，为1时传感器为忙状态，主机需要等待数据处理完成。
 **/
#define AHT20_CMD_TRIGGER       0xAC // 触发测量命令
#define AHT20_CMD_TRIGGER_ARG0  0x33
#define AHT20_CMD_TRIGGER_ARG1  0x00

// 用于在无需关闭和再次打开电源的情况下，重新启动传感器系统，软复位所需时间不超过20 毫秒
#define AHT20_CMD_RESET      0xBA // 软复位命令

#define AHT20_CMD_STATUS     0x71 // 获取状态命令

/**
 * STATUS 命令回复：
 * 1. 初始化后触发测量之前，STATUS 只回复 1B 状态值；
 * 2. 触发测量之后，STATUS 回复6B： 1B 状态值 + 2B 湿度 + 4b湿度 + 4b温度 + 2B 温度
 *      RH = Srh / 2^20 * 100%
 *      T  = St  / 2^20 * 200 - 50
 **/
#define AHT20_STATUS_BUSY_SHIFT 7       // bit[7] Busy indication
#define AHT20_STATUS_BUSY_MASK  (0x1<<AHT20_STATUS_BUSY_SHIFT)
// #define AHT20_STATUS_BUSY(status) (((status) & AHT20_STATUS_BUSY_MASK) >> AHT20_STATUS_BUSY_SHIFT)
uint8_t aht20_status_busy(uint8_t status)
{
    return (((status) & AHT20_STATUS_BUSY_MASK) >> AHT20_STATUS_BUSY_SHIFT);
}

#define AHT20_STATUS_MODE_SHIFT 5       // bit[6:5] Mode Status
#define AHT20_STATUS_MODE_MASK  (0x3<<AHT20_STATUS_MODE_SHIFT)
// #define AHT20_STATUS_MODE(status) (((status) & AHT20_STATUS_MODE_MASK) >> AHT20_STATUS_MODE_SHIFT)
uint8_t aht20_status_mode(uint8_t status)
{
    return (((status) & AHT20_STATUS_MODE_MASK) >> AHT20_STATUS_MODE_SHIFT);
}
                                        // bit[4] Reserved
#define AHT20_STATUS_CALI_SHIFT 3       // bit[3] CAL Enable
#define AHT20_STATUS_CALI_MASK  (0x1<<AHT20_STATUS_CALI_SHIFT)
// #define AHT20_STATUS_CALI(status) (((status) & AHT20_STATUS_CALI_MASK) >> AHT20_STATUS_CALI_SHIFT)
                                        // bit[2:0] Reserved
uint8_t aht20_status_cali(uint8_t status)
{
    return (((status) & AHT20_STATUS_CALI_MASK) >> AHT20_STATUS_CALI_SHIFT);
}

#define AHT20_STATUS_RESPONSE_MAX 6

#define AHT20_RESOLUTION            (1<<20)  // 2^20

#define AHT20_MAX_RETRY 10

#define SHIFT_4BIT  (4)
#define SHIFT_8BIT  (8)
#define NUM_50      (50)
#define NUM_100     (100)
#define NUM_200     (200)

unsigned int g_sensorStatus = 0;
float range_20 = 20.0f;
float range_35 = 35.0f;
float range_50 = 50.0f;

static uint32_t AHT20_Read(uint8_t* buffer, uint32_t buffLen)
{
    hi_i2c_data data = { 0 };
    data.receive_buf = buffer;
    data.receive_len = buffLen;
    uint32_t retval = hi_i2c_read(AHT20_I2C_IDX, AHT20_READ_ADDR, &data);
    if (retval != HI_ERR_SUCCESS) {
        printf("I2cRead() failed, %0X!\n", retval);
        return retval;
    }
    return HI_ERR_SUCCESS;
}

static uint32_t AHT20_Write(uint8_t* buffer, uint32_t buffLen)
{
    hi_i2c_data data = { 0 };
    data.send_buf = buffer;
    data.send_len = buffLen;
    uint32_t retval = hi_i2c_write(AHT20_I2C_IDX, AHT20_WRITE_ADDR, &data);
    if (retval != HI_ERR_SUCCESS) {
        printf("I2cWrite(%02X) failed, %0X!\n", buffer[0], retval);
        return retval;
    }
    return HI_ERR_SUCCESS;
}

// 发送获取状态命令
static uint32_t AHT20_StatusCommand(void)
{
    uint8_t statusCmd[] = { AHT20_CMD_STATUS };
    return AHT20_Write(statusCmd, sizeof(statusCmd));
}

// 发送软复位命令
static uint32_t AHT20_ResetCommand(void)
{
    uint8_t resetCmd[] = {AHT20_CMD_RESET};
    return AHT20_Write(resetCmd, sizeof(resetCmd));
}

// 发送初始化校准命令
static uint32_t AHT20_CalibrateCommand(void)
{
    uint8_t clibrateCmd[] = {AHT20_CMD_CALIBRATION, AHT20_CMD_CALIBRATION_ARG0, AHT20_CMD_CALIBRATION_ARG1};
    return AHT20_Write(clibrateCmd, sizeof(clibrateCmd));
}

// 读取温湿度值之前， 首先要看状态字的校准使能位Bit[3]是否为 1(通过发送0x71可以获取一个字节的状态字)，
// 如果不为1，要发送0xBE命令(初始化)，此命令参数有两个字节， 第一个字节为0x08，第二个字节为0x00。
uint32_t AHT20_Calibrate(void)
{
    uint32_t retval = 0;
    uint8_t buffer[AHT20_STATUS_RESPONSE_MAX];
    // memset(&buffer, 0x0, sizeof(buffer));
    memset_s(&buffer, sizeof(buffer), 0x0, sizeof(buffer));

    retval = AHT20_StatusCommand();
    if (retval != HI_ERR_SUCCESS) {
        return retval;
    }

    retval = AHT20_Read(buffer, sizeof(buffer));
    if (retval != HI_ERR_SUCCESS) {
        return retval;
    }

 // if (AHT20_STATUS_BUSY(buffer[0]) || !AHT20_STATUS_CALI(buffer[0])) {
    if (aht20_status_busy(buffer[0]) || !aht20_status_cali(buffer[0])) {
        retval = AHT20_ResetCommand();
        if (retval != HI_ERR_SUCCESS) {
            return retval;
        }
        usleep(AHT20_STARTUP_TIME);
        retval = AHT20_CalibrateCommand();
        usleep(AHT20_CALIBRATION_TIME);
        return retval;
    }

    return HI_ERR_SUCCESS;
}

// 发送 触发测量 命令，开始测量
uint32_t AHT20_StartMeasure(void)
{
    uint8_t triggerCmd[] = {AHT20_CMD_TRIGGER, AHT20_CMD_TRIGGER_ARG0, AHT20_CMD_TRIGGER_ARG1};
    return AHT20_Write(triggerCmd, sizeof(triggerCmd));
}

// #define IDX_0 (0)
// #define IDX_1 (1)
// #define IDX_2 (2)
// #define IDX_3 (3)
// #define IDX_4 (4)
// #define IDX_5 (5)

// 接收测量结果，拼接转换为标准值
uint32_t AHT20_GetMeasureResult(float* temp, float* humi)
{
    uint32_t retval = 0, i = 0;
    if (temp == NULL || humi == NULL) {
        return HI_ERR_FAILURE;
    }

    uint8_t buffer[AHT20_STATUS_RESPONSE_MAX];
    // memset(&buffer, 0x0, sizeof(buffer));
    memset_s(&buffer, sizeof(buffer), 0x0, sizeof(buffer));
    retval = AHT20_Read(buffer, sizeof(buffer));  // recv status command result
    if (retval != HI_ERR_SUCCESS) {
        return retval;
    }

 // for (i = 0; AHT20_STATUS_BUSY(buffer[IDX_0]) && i < AHT20_MAX_RETRY; i++) {
    for (i = 0; aht20_status_busy(buffer[IDX_0]) && i < AHT20_MAX_RETRY; i++) {
        // printf("AHT20 device busy, retry %d/%d!\r\n", i, AHT20_MAX_RETRY);
        usleep(AHT20_MEASURE_TIME);
        retval = AHT20_Read(buffer, sizeof(buffer));  // recv status command result
        if (retval != HI_ERR_SUCCESS) {
            return retval;
        }
    }
    if (i >= AHT20_MAX_RETRY) {
        printf("AHT20 device always busy!\r\n");
        return HI_ERR_SUCCESS;
    }

    uint32_t humiRaw = buffer[IDX_1];
    humiRaw = (humiRaw << SHIFT_8BIT) | buffer[IDX_2];
    humiRaw = (humiRaw << SHIFT_4BIT) | ((buffer[IDX_3] & 0xF0) >> SHIFT_4BIT);
    *humi = humiRaw / (float)AHT20_RESOLUTION * NUM_100;

    uint32_t tempRaw = buffer[IDX_3] & 0x0F;
    tempRaw = (tempRaw << SHIFT_8BIT) | buffer[IDX_4];
    tempRaw = (tempRaw << SHIFT_8BIT) | buffer[IDX_5];
    *temp = tempRaw / (float)AHT20_RESOLUTION * NUM_200 - NUM_50;
    // printf("humi = %05X, %f, temp= %05X, %f\r\n", humiRaw, *humi, tempRaw, *temp);
    return HI_ERR_SUCCESS;
}


float ConvertToVoltage(unsigned short data)
{
    return (float)data * 1.8 * 4 / 4096;
}

//bee mq2 aht20 
void get_mq2_aht20(E53ST1Data* get_data)
{
    int ret = 0;
    uint32_t retval = 0;
    float humidity = 0.0f;
    float temperature = 0.0f;
    float gasSensorResistance = 0.0f;

    while (IOT_SUCCESS != AHT20_Calibrate()) {
        printf("AHT20 sensor init failed!\r\n");
        usleep(MS_PER_S);
    }

    retval = AHT20_StartMeasure();
    if (retval != IOT_SUCCESS) {
        printf("trigger measure failed!\r\n");
    }

    retval = AHT20_GetMeasureResult(&temperature, &humidity);
    if (retval != IOT_SUCCESS) {
        printf("get humidity data failed!\r\n");
    }

    get_data->hum = humidity;
    get_data->tmp = temperature;

    unsigned short data = 0;
    ret = hi_adc_read(GAS_SENSOR_CHAN_NAME, &data, HI_ADC_EQU_MODEL_4, HI_ADC_CUR_BAIS_DEFAULT, 0);
    if (ret == IOT_SUCCESS) {
        float Vx = ConvertToVoltage(data);
            // Vcc            ADC            GND
            //  |    ______   |     ______   |
            //  +---| MG-2 |---+---| 1kom |---+
            //       ------         ------
            // 查阅原理图，ADC 引脚位于 1K 电阻和燃气传感器之间，燃气传感器另一端接在 5V 电源正极上
            // 串联电路电压和阻止成正比：
            // Vx / 5 == 1kom / (1kom + Rx)
            //   => Rx + 1 == 5/Vx
            //   =>  Rx = 5/Vx - 1
        if (abs(Vx) > EPS) {
            gasSensorResistance = VOLTAGE_5V / Vx - 1;
            printf("\r\n hi_adc_read ok, data=%hu, vx=%f, gasSensorResistance=%f", data, Vx, gasSensorResistance);
        }
    } else {
        printf("\r\n hi_adc_read fail, ret=%d", ret);
    }

    mq2_ppm_calibration();
    get_data->mq2 = get_mq2_ppm();
}

void judge_danger(E53ST1Data* Data){
    if (Data->tmp > range_35 || Data->tmp < 0) {
        g_sensorStatus++;
        // OledShowString(0, IDX_5, "temp abnormal!!", 1);
    }

    if (Data->hum < range_20 || Data->hum > range_50) {
        g_sensorStatus++;
    }

    if (g_sensorStatus > 0) {   //间断式报警
        BeepStatusSet(ON); 
        usleep(DELAY_500MS);
        BeepStatusSet(OFF);
        g_sensorStatus = 0;
    }
}

void BeepStatusSet(E53ST1Status status)
{
    if (status == ON) {
        IoTPwmStart(WIFI_IOT_PWM_PORT_PWM0, PWM_DUTY, PWM_FREQ); // 输出不同占空比的PWM波
    }

    if (status == OFF) {
        IoTPwmStop(WIFI_IOT_PWM_PORT_PWM0);
    }
}

void mq2_ppm_calibration(void)
{
    unsigned short data = 0;
    int ret = 0;
    float Vx = 0;
    ret = hi_adc_read(GAS_SENSOR_CHAN_NAME, &data, HI_ADC_EQU_MODEL_4, HI_ADC_CUR_BAIS_DEFAULT, 0);
    if (ret == IOT_SUCCESS) {
        Vx = ConvertToVoltage(data);
    }

    float rs = (5.0f - Vx) / Vx * RL;
    
    m_r0_mq2 = rs / pow(CAL_PPM / 613.9f, 1.0f / -2.074f);
}


float get_mq2_ppm(void)
{
    unsigned short data = 0;
    float voltage, rs, ppm;
    int ret = 0;
    float Vx = 0;
    ret = hi_adc_read(GAS_SENSOR_CHAN_NAME, &data, HI_ADC_EQU_MODEL_4, HI_ADC_CUR_BAIS_DEFAULT, 0);
    if (ret == IOT_SUCCESS) {
        Vx = ConvertToVoltage(data);
    }
    rs = (5.0f - Vx) / Vx * RL; //计算rs
    ppm = 613.9f * pow(rs / m_r0_mq2, -2.074f); //计算ppm
    return ppm;
}

// 以下的要修改
void init_sht30() // 初始化sht30
{
    uint8_t send_data[2] = {0x22, 0x36};
    uint32_t send_len = 2;

    hi_i2c_data data = { 0 };
    data.send_buf = send_data;
    data.send_len = send_len;
    uint32_t retval = hi_i2c_write(HI_I2C_IDX_0, SHT30_WRITE_ADDR, &data);
    if (retval != HI_ERR_SUCCESS) {
        printf("wrong at init_sht30!\n");
    }
}

void e53_ia_read_data(E53ST1Data *pData)
{
//     uint8_t recv_data[2] = {0};
    uint32_t receive_len = 6;
    uint8_t rc;
	short int adc;
	double ret = 0;
    double ppm = 0;
    uint8_t SHT30_Data_Buffer[6];
    /*checksum verification*/
    uint8_t Data[3];
    uint16_t tmp;
    float temperature = 0;
    e53_tm_read_data(&temperature);
    pData->hu_tmp = temperature;

    /*byte 0,1 is temperature byte 4,5 is humidity*/
    memset(SHT30_Data_Buffer, 0, 6);
    uint8_t send_data[2] = {0xE0, 0x00};
    uint32_t send_len = 2;

    hi_i2c_data data = { 0 };
    data.send_buf = send_data;
    data.send_len = send_len;
    uint32_t retval = hi_i2c_write(HI_I2C_IDX_0, SHT30_WRITE_ADDR, &data);
    if (retval != HI_ERR_SUCCESS) {
        printf("wrong at e53_ia_read_data\n");
        // return retval;
    }


    hi_i2c_data data1 = { 0 };
    data1.receive_buf = SHT30_Data_Buffer;
    data1.receive_len = receive_len;
    retval = hi_i2c_read(HI_I2C_IDX_0, SHT30_READ_ADDR, &data1);
    if (retval != HI_ERR_SUCCESS) {
        printf("I2cRead() failed, %0X!\n", retval);
        // return retval;
    }



    /*check temperature*/
    Data[0] = SHT30_Data_Buffer[0];
    Data[1] = SHT30_Data_Buffer[1];
    Data[2] = SHT30_Data_Buffer[2];
    // printf("Data[0]: %d, Data[1]: %d, Data[2]: %d\n", SHT30_Data_Buffer[0], SHT30_Data_Buffer[1], SHT30_Data_Buffer[2]);
    rc = sht30_check_crc(Data, 2, Data[2]);
    if(!rc)
    {
        tmp = ((uint16_t)Data[0] << 8) | Data[1];
        pData->tmp = sht30_calc_temperature(tmp);
    }
    
    /*check humidity*/
    Data[0] = SHT30_Data_Buffer[3];
    Data[1] = SHT30_Data_Buffer[4];
    Data[2] = SHT30_Data_Buffer[5];
    rc = sht30_check_crc(Data, 2, Data[2]);
    if(!rc)
    {
        tmp = ((uint16_t)Data[0] << 8) | Data[1];
        pData->hum = sht30_calc_RH(tmp);
    }

    adc = Read_ADS1115(BASE| MUX_A0|SPS128|PGA_6144);  //读取A0 通道,单端模式,速率 128，PGA +-6.144V  //mq2
    ret = adc*187.5/1000000.0;
    // printf("mq2 V:%lf,\n", ret);
    ppm = pow(11.5428*35.904*ret/(25.5-5.1*ret),0.6549);
    pData->mq2 = ppm;


    adc = Read_ADS1115(BASE| MUX_A1|SPS128|PGA_6144);//读取A1 通道,单端模式,速率 128，PGA +-6.144V   //mq7
    ret = adc*187.5/1000000.0;
    // printf("mq7 V:%lf,\n", ret);
    ppm = pow(11.5428*35.904*ret/(25.5-5.1*ret),0.6549);
    pData->mq7 = ppm;


    adc = Read_ADS1115(BASE| MUX_A2|SPS128|PGA_6144);//读取A2 通道,单端模式,速率 128，PGA +-6.144V  //mq4
    ret = adc*187.5/1000000.0;
    // printf("mq4 V:%lf,\n", ret);
    ppm = pow(11.5428*35.904*ret/(25.5-5.1*ret),0.6549);
    pData->mq4 = ppm;


    adc = Read_ADS1115(BASE| MUX_A0A3||SPS128|PGA_6144);//读取A3 通道,单端模式,速率 128，PGA +-6.144V 

}


uint8_t sht30_check_crc(uint8_t *data, uint8_t nbrOfBytes, uint8_t checksum)
{
    uint8_t crc = 0xFF;
    uint8_t bit = 0;
    uint8_t byteCtr ;
    const int16_t POLYNOMIAL = 0x131;

    /*calculates 8-Bit checksum with given polynomial*/
    for(byteCtr = 0; byteCtr < nbrOfBytes; ++byteCtr)
    {
        crc ^= (data[byteCtr]);
        for ( bit = 8; bit > 0; --bit)
        {
            if (crc & 0x80) crc = (crc << 1) ^ POLYNOMIAL;
            else crc = (crc << 1);
        }
    }

    if(crc != checksum)
        return 1;
    else
        return 0;
}

void PointRegister(void)
{
	uint8_t Regs[1] = {0x00};
    uint32_t reg_len = 1;

    hi_i2c_data data = { 0 };
    data.send_buf = Regs;
    data.send_len = reg_len;
    uint32_t retval = hi_i2c_write(HI_I2C_IDX_0, ADS1115_WRITE_ADDR, &data);
    if (retval != HI_ERR_SUCCESS) {
        printf("wrong at PointRegister!!\n");
        // return retval;
    }

    LOS_Msleep(500);
}

uint16_t ReadConversionRegs(void)
{
    uint16_t  Result;
    uint8_t Ads1115_Data_Buffer[2];
    uint32_t len = 2;

    hi_i2c_data data = { 0 };
    data.receive_buf = Ads1115_Data_Buffer;
    data.receive_len = len;
    uint32_t retval = hi_i2c_read(HI_I2C_IDX_0, ADS1115_READ_ADDR, &data);
    if (retval != HI_ERR_SUCCESS) {
        printf("wrong at ReadConversionRegs\n");
    }

    Result= ((uint16_t)Ads1115_Data_Buffer[0] << 8)|Ads1115_Data_Buffer[1];
    LOS_Msleep(500);
    return  Result;
}

void WriteConfigurationWord(uint16_t config)
{
	
    uint8_t Regs[3];
    Regs[0] = 0x01;
    Regs[1] =(uint8_t)(config>>8);//配置字高字节
	Regs[2] =(uint8_t)config;//配置字低字节

    hi_i2c_data data = { 0 };
    data.send_buf = Regs;
    data.send_len = 3;
    uint32_t retval = hi_i2c_write(HI_I2C_IDX_0, ADS1115_WRITE_ADDR, &data);

    if(retval != HI_ERR_SUCCESS){
        printf("wrong set\n");
    }
    LOS_Msleep(500);
}

uint16_t Read_ADS1115(uint16_t config)
{
	WriteConfigurationWord(config);  //写配置字
    PointRegister();				 //指向转换结果寄存器
    return 	ReadConversionRegs();	 //读AD值
 }

float sht30_calc_temperature(uint16_t u16sT)
{
    float temperature = 0;

    /*clear bits [1..0] (status bits)*/
    u16sT &= ~0x0003;
    /*calculate temperature [℃]*/
    /*T = -45 + 175 * rawValue / (2^16-1)*/
    temperature = (175 * (float)u16sT / 65535 - 45);

    return temperature;
}

float sht30_calc_RH(uint16_t u16sRH)
{
    float humidityRH = 0;

    /*clear bits [1..0] (status bits)*/
    u16sRH &= ~0x0003;
    /*calculate relative humidity [%RH]*/
    /*RH = rawValue / (2^16-1) * 10*/
    humidityRH = (100 * (float)u16sRH / 65535);

    return humidityRH;
}



float calculate_temperature(float ta, float to)
{
    float temperature = 0;
    float to_low = 0, to_high = 0;

    if (ta <= TA_LEVEL) {
        to_low = 32.66 + 0.186*(ta - TA_LEVEL);
        to_high = 34.84 + 0.148*(ta - TA_LEVEL);
    } else {
        to_low = 32.66 + 0.086*(ta - TA_LEVEL);
        to_high = 34.84 + 0.1*(ta - TA_LEVEL);
    }

    if ((to_low <= to) && (to <= to_high)) {
        temperature = 36.3 + 0.5/(to_high - to_low)*(to - to_low);
    } else if (to > to_high) {
        temperature = 36.8 + (0.829321 + 0.002364*to)*(to - to_high);
    } else if (to < to_low) {
        temperature = 36.3 + (0.551658 + 0.021525*to)*(to - to_low);
    }
    return temperature;
}

void smbus_read_memory(unsigned char *cmd, unsigned int *temp)
{
    unsigned char Data[3];


    hi_i2c_data data = { 0 };
    data.send_buf = cmd;
    data.send_len = 1;
    data.receive_buf = Data;
    data.receive_len = 3;
    uint32_t retval = hi_i2c_writeread(HI_I2C_IDX_0, TM_WRITE_ADDRESS, &data);
    if (retval != HI_ERR_SUCCESS) {
        printf("smbus_read_memory() failed, %0X!\n", retval);
        // return retval;
    }

    // i2c_write_read(TM_I2C0, TM_I2C_ADDRESS, cmd, data, 3);
    *temp = Data[1] << 8 | Data[0];
    //printf("data:0x%x %x %u\n", data[0], data[1], *temp);
}

unsigned int e53_tm_read_data(float *temperature)
{
    unsigned char ta_cmd[] = {0x6};
    unsigned char to_cmd[] = {0x7};
    unsigned int data_ta, data_to;
    float ta, to;

    smbus_read_memory(ta_cmd, &data_ta);
    /*延时5ms，如果两次操作间隔太短，传感器无响应*/
    LOS_Msleep(5);
    smbus_read_memory(to_cmd, &data_to);

    ta = (float)data_ta * 0.02 - 273.15;
    to = (float)data_to * 0.02 - 273.15;

    if ((ta < 0) || (to < 0)) {
        return 0;
    }

    *temperature = calculate_temperature(ta, to);
    //printf("ta:%f to:%f temperature:%f\n", ta, to, *temperature);

    if (*temperature < 0) {
        return 0;
    }

    return 1;
}
