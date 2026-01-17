#include "pinctrl.h"
#include "soc_osal.h"
#include "i2c.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "user_drone.h"
#include "stdio.h"
#include "math.h"  // 添加数学库用于校准计算
/* SPL06-001寄存器地址 */
#define SPL06_REG_PRES_BASE      0x00  // 气压数据寄存器基地址
#define SPL06_REG_TEMP_BASE      0x03  // 温度数据寄存器基地址
#define SPL06_REG_DEVICE_ID      0x0D  // 设备ID寄存器
#define SPL06_REG_CFG_REG        0x06  // 配置寄存器
#define SPL06_REG_CALIB_BASE     0x10  // 校准参数起始地址

/* I2C配置 */
#define I2C_BUS              1  // 使用I2C1总线
#define SPL06_I2C_ADDR       0x76     // SPL06-001默认地址(ADDR引脚接地)
#define I2C_BAUDRATE         400000   // I2C时钟频率400kHz
#define I2C_SCL_MASTER_PIN       16      
#define I2C_SDA_MASTER_PIN       15   
/* 校准系数结构体 */
typedef struct {
    int16_t c0, c1, c00, c01, c10, c11, c20, c21, c30;
} spl06_calib_coeff_t;

static spl06_calib_coeff_t calib_coeff;  // 存储校准系数

/**
 * @brief 初始化SPL06传感器
 * @return errcode_t 错误码
 */
errcode_t spl06_init(void) {
    // 初始化I2C主机
    app_i2c_init_pin();
    errcode_t ret = uapi_i2c_master_init(I2C_BUS, I2C_BAUDRATE, 0);
    if (ret != ERRCODE_SUCC) {
        osal_printk("I2C init failed: %d\n", ret);
        return ret;
    }

    // 检查设备ID
    uint8_t reg_addr = SPL06_REG_DEVICE_ID;
    uint8_t dev_id = 0;
    i2c_data_t id_data = {
        .send_buf = &reg_addr,
        .send_len = 1,
        .receive_buf = &dev_id,
        .receive_len = 1
    };
    
    ret = uapi_i2c_master_writeread(I2C_BUS, SPL06_I2C_ADDR, &id_data);
    if (ret != ERRCODE_SUCC || dev_id != 0x10) {
        osal_printk("Device ID error: %02X, ret=%d\n", dev_id, ret);
        return ERRCODE_FAIL;
    }

    // 配置传感器：连续测量模式，气压8倍采样，温度8倍采样
    uint8_t cfg_data[2] = {SPL06_REG_CFG_REG, 0x3F};
    i2c_data_t cfg_i2c_data = {
        .send_buf = cfg_data,
        .send_len = sizeof(cfg_data),
        .receive_buf = NULL,
        .receive_len = 0
    };
    ret = uapi_i2c_master_write(I2C_BUS, SPL06_I2C_ADDR, &cfg_i2c_data);
    if (ret != ERRCODE_SUCC) {
        osal_printk("Config failed: %d\n", ret);
        return ret;
    }

    // 读取校准参数
    uint8_t calib_reg = SPL06_REG_CALIB_BASE;
    uint8_t calib_buf[18] = {0};  // 18字节校准数据
    
    i2c_data_t calib_data = {
        .send_buf = &calib_reg,
        .send_len = 1,
        .receive_buf = calib_buf,
        .receive_len = sizeof(calib_buf)
    };
    
    ret = uapi_i2c_master_writeread(I2C_BUS, SPL06_I2C_ADDR, &calib_data);
    if (ret != ERRCODE_SUCC) {
        osal_printk("Calib read failed: %d\n", ret);
        return ret;
    }

    // 解析校准系数 [7](@ref)
    calib_coeff.c0 = (calib_buf[0] << 4) | (calib_buf[1] >> 4);
    if (calib_coeff.c0 > 0x7FF) calib_coeff.c0 -= 0x1000;
    
    calib_coeff.c1 = ((calib_buf[1] & 0x0F) << 8) | calib_buf[2];
    if (calib_coeff.c1 > 0x7FF) calib_coeff.c1 -= 0x1000;
    

    return ERRCODE_SUCC;
}

/**
 * @brief 读取原始气压和温度数据
 * @param raw_pressure 原始气压值输出
 * @param raw_temperature 原始温度值输出
 * @return errcode_t 错误码
 */
errcode_t spl06_read_raw(int32_t *raw_pressure, int32_t *raw_temperature) {
    uint8_t data_buf[6] = {0};
    
    // 读取气压数据 (3字节)
    uint8_t press_reg = SPL06_REG_PRES_BASE;
    i2c_data_t press_data = {
        .send_buf = &press_reg,
        .send_len = 1,
        .receive_buf = data_buf,
        .receive_len = 3
    };
    
    errcode_t ret = uapi_i2c_master_writeread(I2C_BUS, SPL06_I2C_ADDR, &press_data);
    if (ret != ERRCODE_SUCC) return ret;
    
    // 组合24位有符号整数 [5](@ref)
    *raw_pressure = (data_buf[0] << 16) | (data_buf[1] << 8) | data_buf[2];
    if (*raw_pressure & 0x800000) *raw_pressure -= 0x1000000;
    
    // 读取温度数据 (3字节)
    uint8_t temp_reg = SPL06_REG_TEMP_BASE;
    i2c_data_t temp_data = {
        .send_buf = &temp_reg,
        .send_len = 1,
        .receive_buf = data_buf,
        .receive_len = 3
    };
    
    ret = uapi_i2c_master_writeread(I2C_BUS, SPL06_I2C_ADDR, &temp_data);
    if (ret != ERRCODE_SUCC) return ret;
    
    // 组合24位有符号整数
    *raw_temperature = (data_buf[0] << 16) | (data_buf[1] << 8) | data_buf[2];
    if (*raw_temperature & 0x800000) *raw_temperature -= 0x1000000;
    
    return ERRCODE_SUCC;
}

/**
 * @brief 计算补偿后的气压值
 * @param raw_pressure 原始气压值
 * @param raw_temperature 原始温度值
 * @return float 补偿后的气压值(hPa)
 */
float spl06_calculate_pressure(int32_t raw_pressure, int32_t raw_temperature) {
    // 简化的补偿计算示例 [5,7](@ref)
    // 实际实现需要根据SPL06-001手册使用完整的校准系数
    float scaled_temp = raw_temperature / 100.0f;
    float pressure = raw_pressure / 100.0f;
    
    // 温度补偿
    pressure = pressure / (1 + 0.0002 * scaled_temp);
    
    return pressure;  // 单位hPa
}

// 主应用逻辑
void spl06_demo_task(void) {
    if (spl06_init() != ERRCODE_SUCC) {
        osal_printk("SPL06 initialization failed\n");
        return;
    }
    
    while (1) {
        int32_t raw_pressure, raw_temperature;
        
        // 读取原始数据
        if (spl06_read_raw(&raw_pressure, &raw_temperature) != ERRCODE_SUCC) {
            osal_printk("Read error\n");
            osal_msleep(50);  // 等待500ms
            continue;
        }
        
        // 计算补偿气压
        float pressure = spl06_calculate_pressure(raw_pressure, raw_temperature);
        
        osal_printk("Pressure: %.2f hPa\n", pressure);
        osal_msleep(1000);  // 每秒读取一次
    }
}