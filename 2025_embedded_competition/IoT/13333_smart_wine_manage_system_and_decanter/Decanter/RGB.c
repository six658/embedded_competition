#include "pinctrl.h"
#include "i2c.h"
#include "soc_osal.h"
#include "app_init.h"
#include "gpio.h"
#include "RGB.h"
#include "tcxo.h"

// 硬件I2C配置
#define I2C_MASTER_NUM          0    // I2C主机编号
#define I2C_MASTER_BAUDRATE     100000    // I2C波特率100KHz
#define I2C_MASTER_SCL_PIN      15       // SCL引脚
#define I2C_MASTER_SDA_PIN      16       // SDA引脚

/*
    硬件I2C接线方法
    VCC→3.3V/5V
    GND→GND
    SCL→PB10 (GPIO15)
    SDA→PB11 (GPIO16)
*/

uint32_t RGB888=0;        // 将原始数据转化为RGB888格式，这个值未读入
uint16_t RGB565=0;        // 将原始数据转化为RGB565格式
uint8_t R_Dat=127,G_Dat=23,B_Dat=52;
uint8_t Dis_Buf1[8];      // R
uint8_t Dis_Buf2[8];      // G
uint8_t Dis_Buf3[8];      // B

float INTEGRATION_CYCLES_MIN = 1.0f;
float INTEGRATION_CYCLES_MAX = 256.0f;
float INTEGRATION_TIME_MS_MIN= 2.4f;
float INTEGRATION_TIME_MS_MAX = 2.4 * 256.0f;

uint8_t C_Dat[8]={0};

/**
 * @brief 硬件I2C初始化
 * @return 0: 成功, 1: 失败
 */


/**
 * @brief 硬件I2C写入数据
 * @param addr 寄存器地址
 * @param data 要写入的数据
 * @return 0: 成功, 1: 失败
 */
uint8_t TCS34725_WriteByte(uint8_t addr, uint8_t data) 
{
    uint8_t tx_data[2];
    tx_data[0] = TCS34725_CMD_BIT | addr;
    tx_data[1] = data;
    
    i2c_data_t i2c_data = {
        .send_buf = tx_data,
        .send_len = 2,
        .receive_buf = NULL,
        .receive_len = 0
    };
    
    if (uapi_i2c_master_write(I2C_MASTER_NUM, TCS34725_ADDRESS >> 1, &i2c_data) != ERRCODE_SUCC) {
        return 1;
    }
    
    return 0;
}

/**
 * @brief 硬件I2C读取数据
 * @param pBuffer 数据缓冲区
 * @param ReadAddr 读取地址
 * @param NumByteToRead 读取字节数
 * @return 0: 成功, 1: 失败
 */
uint8_t TCS34725_ReadWord(uint8_t* pBuffer, uint8_t ReadAddr, uint16_t NumByteToRead)
{
    uint8_t reg_addr = TCS34725_CMD_BIT | ReadAddr;
    
    i2c_data_t i2c_data = {
        .send_buf = &reg_addr,
        .send_len = 1,
        .receive_buf = pBuffer,
        .receive_len = NumByteToRead
    };
    
    if (uapi_i2c_master_writeread(I2C_MASTER_NUM, TCS34725_ADDRESS >> 1, &i2c_data) != ERRCODE_SUCC) {
        return 1;
    }
    
    return 0;
}

/**
 * @brief TCS34725初始化
 * @return 0: 成功, 1: 失败
 */
uint8_t TCS34725_Init(void)  
{
    uint8_t ID = 0;
    
    // // 初始化硬件I2C
    // if (TCS34725_I2C_Init() != 0) {
    //     return 1;
    // }
    
    // 读取芯片ID
	TCS34725_ReadWord(&ID, TCS34725_ID, 1);

    
    // 验证芯片ID
    if (ID != 0x44 && ID != 0x4D) {
        return 1;
    }
    
    // 配置传感器
    if (TCS34725_WriteByte(TCS34725_CMD_Read_Byte, 
                          TCS34725_ENABLE_AIEN | TCS34725_ENABLE_AEN | TCS34725_ENABLE_PON) != 0) {
        return 1;
    }
    
    if (TCS34725_WriteByte(TCS34725_PERS, TCS34725_PERS_NONE) != 0) {
        return 1;
    }
    
    if (TCS34725_WriteByte(TCS34725_CONTROL, TCS34725_GAIN_60X) != 0) {
        return 1;
    }
    
    return 0;
}

/**
 * @brief 设置积分时间
 * @param ms 积分时间 (2.4 - 614.4 ms)
 */
void integrationTime(float ms)
{
    uint8_t data;
    if (ms < INTEGRATION_TIME_MS_MIN) ms = INTEGRATION_TIME_MS_MIN;
    if (ms > INTEGRATION_TIME_MS_MAX) ms = INTEGRATION_TIME_MS_MAX;
    
    data = (uint8_t)(256.0f - ms / INTEGRATION_TIME_MS_MIN);
    TCS34725_WriteByte(TCS34725_ATIME, data);
}

/**
 * @brief 获取RGB数据
 * @return RGB结构体
 */
RGB TCS34725_Get_RGBData(void)
{
    RGB temp;
    uint8_t STATUS_AINT = 0;

    // 等待数据准备就绪
    while (STATUS_AINT != (TCS34725_STATUS_AINT | TCS34725_STATUS_AVALID)) {
        if (TCS34725_ReadWord(&STATUS_AINT, TCS34725_STATUS, 1) != 0) {
            // 读取失败，返回空数据
            temp.C = temp.R = temp.G = temp.B = 0;
            return temp;
        }
    }

    // 读取RGBC数据
    if (TCS34725_ReadWord(C_Dat, TCS34725_CDATAL | TCS34725_CMD_Read_Word, 8) != 0) {
        // 读取失败，返回空数据
        temp.C = temp.R = temp.G = temp.B = 0;
        return temp;
    }

    // 组合16位数据
    temp.C = (uint16_t)C_Dat[1] << 8 | C_Dat[0];
    temp.R = (uint16_t)C_Dat[3] << 8 | C_Dat[2];
    temp.G = (uint16_t)C_Dat[5] << 8 | C_Dat[4];
    temp.B = (uint16_t)C_Dat[7] << 8 | C_Dat[6];

// 	printf("STATUS: 0x%02X\n", STATUS_AINT);
// for (int i = 0; i < 8; i++) {
//     printf("C_Dat[%d] = 0x%02X\n", i, C_Dat[i]);
// }

    return temp;
}

/**
 * @brief 将原始RGB值转换为RGB888格式
 * @param rgb RGB数值
 * @return RGB888格式的颜色值
 */
uint32_t TCS34725_GetRGB888(RGB rgb)
{
    float i = 1;
    
    // 限制数据范围
    if (rgb.R >= rgb.G && rgb.R >= rgb.B) { 
        i = rgb.R / 255.0f + 1;
    }
    else if (rgb.G >= rgb.R && rgb.G >= rgb.B) { 
        i = rgb.G / 255.0f + 1;
    }
    else if (rgb.B >= rgb.G && rgb.B >= rgb.R) { 
        i = rgb.B / 255.0f + 1;  
    }
    
    if (i != 0) {
        rgb.R = (uint16_t)(rgb.R / i);
        rgb.G = (uint16_t)(rgb.G / i);
        rgb.B = (uint16_t)(rgb.B / i);
    }
    
    // 放大数据差异
    if (rgb.R > 30) rgb.R = rgb.R - 30;
    if (rgb.G > 30) rgb.G = rgb.G - 30;
    if (rgb.B > 30) rgb.B = rgb.B - 30;
    
    rgb.R = rgb.R * 255 / 225;
    rgb.G = rgb.G * 255 / 225;
    rgb.B = rgb.B * 255 / 225;
    
    if (rgb.R > 255) rgb.R = 255;
    if (rgb.G > 255) rgb.G = 255;
    if (rgb.B > 255) rgb.B = 255;
    
    return (rgb.R << 16) | (rgb.G << 8) | (rgb.B);
}

/**
 * @brief 将原始RGB值转换为RGB565格式
 * @param rgb RGB数值
 * @return RGB565格式的颜色值
 */
uint16_t TCS34725_GetRGB565(RGB rgb)
{
    float i = 1;
    
    // 限制数据范围
    if (rgb.R >= rgb.G && rgb.R >= rgb.B) { 
        i = rgb.R / 255.0f + 1;
    }
    else if (rgb.G >= rgb.R && rgb.G >= rgb.B) { 
        i = rgb.G / 255.0f + 1;
    }
    else if (rgb.B >= rgb.G && rgb.B >= rgb.R) { 
        i = rgb.B / 255.0f + 1;  
    }
    
    if (i != 0) {
        rgb.R = (uint16_t)(rgb.R / i);
        rgb.G = (uint16_t)(rgb.G / i);
        rgb.B = (uint16_t)(rgb.B / i);
    }
    
    if (rgb.R > 30) rgb.R = rgb.R - 30;
    if (rgb.G > 30) rgb.G = rgb.G - 30;
    if (rgb.B > 30) rgb.B = rgb.B - 30;
    
    rgb.R = rgb.R * 255 / 225;
    rgb.G = rgb.G * 255 / 225;
    rgb.B = rgb.B * 255 / 225;
    
    if (rgb.R > 255) rgb.R = 255;
    if (rgb.G > 255) rgb.G = 255;
    if (rgb.B > 255) rgb.B = 255;
    
    // 转换为RGB565格式
    return ((rgb.R >> 3) << 11) | ((rgb.G >> 2) << 5) | (rgb.B >> 3);
}

/**
 * @brief 距离数据填到Dis_Buf中
 * @param P_data 存放数组
 * @param Location 在数组中存放开始位数
 * @param temp_data 需要转换的数据
 * @param Length 数据位数长度
 */
void OLED_printf(uint8_t *P_data, uint8_t Location, uint16_t temp_data, uint8_t Length)
{
    uint8_t i;
    uint32_t Remainder = 0;
    uint32_t Divisor = 0;
    
    Remainder = 1;
    Divisor = 1;
    
    for (i = 0; i < Length; i++) {
        Remainder = Remainder * 10;
    }
    
    for (i = 0; i < Length - 1; i++) {
        Divisor = Divisor * 10;
    }
    
    for (i = 0; i < Length; i++) {
        P_data[Location + i] = temp_data % Remainder / Divisor + 0x30;
        Remainder = Remainder / 10;
        Divisor = Remainder / 10;
    }
}

/**
 * @brief 转化为可读颜色数据
 */
void Dis_Temp(void)
{
    R_Dat = (RGB888 >> 16);
    G_Dat = (RGB888 >> 8) & 0xff;
    B_Dat = (RGB888) & 0xff;
    
    OLED_printf(Dis_Buf1, 0, R_Dat, 3);
    OLED_printf(Dis_Buf2, 0, G_Dat, 3);
    OLED_printf(Dis_Buf3, 0, B_Dat, 3);
}