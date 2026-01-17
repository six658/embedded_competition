/**
 * @file spi_for_sd.h
 * @brief SD卡SPI通信接口头文件
 * @details 提供SD卡与主控芯片之间的SPI通信接口，包括引脚配置、
 *          SPI控制器初始化、数据传输和频率控制等功能
 * @author SDK Team
 * @date 2024
 * @version 1.0
 */

#ifndef SPI_FOR_SD_H
#define SPI_FOR_SD_H

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================== */
/*                             头文件包含                                    */
/* ========================================================================== */
#include "main.h"
#include "spi.h"
#include "gpio.h"
#include "log.h"
#include "dma.h"

/**
 * @brief SPI硬件抽象层(HAL)寄存器定义和操作接口
 * @details 用于直接硬件控制的底层接口
 */
#include "hal_spi_v151_regs_def.h"
#include "hal_spi_v151_regs_op.h"

/**
 * @brief SPI引脚功能映射说明
 * @details 芯片SPI引脚功能对应关系：
 *          1. SPI0_RXD   2. SPI0_TXD   3. SPI0_SCLK（M32MHz/S16MHz）
 *          4. SPI0_CS0   5. SPI0_CS1   6. SPI1_RXD   7. SPI1_TXD
 *          8. SPI1_CS0   9. SPI1_CS1  10. SPI1_CLK  11. SPI2_RXD
 *         12. SPI2_TXD  13. SPI2_CS0  14. SPI2_CS1  15. SPI2_CLK
 */

/* ========================================================================== */
/*                             宏定义                                        */
/* ========================================================================== */

/**
 * @defgroup SPI_Hardware_Config SPI硬件配置
 * @brief SD卡SPI硬件相关配置参数
 * @{
 */

/** @brief SPI总线标识符 */
#define SPI_BUS_ID          1           /*!< 使用SPI1总线与SD卡通信 */

/** @brief SPI引脚配置 */
#define SPI_DI_PIN          13          /*!< SPI数据输入引脚(MISO) - 从SD卡接收数据 */
#define SPI_DI_PIN_MODE     6           /*!< SPI数据输入引脚功能模式 */

#define SPI_DO_PIN          14          /*!< SPI数据输出引脚(MOSI) - 向SD卡发送数据 */
#define SPI_DO_PIN_MODE     7           /*!< SPI数据输出引脚功能模式 */

#define SPI_CLK_PIN         15          /*!< SPI时钟引脚(SCLK) - 提供同步时钟 */
#define SPI_CLK_PIN_MODE    10          /*!< SPI时钟引脚功能模式 */

#define SPI_CS_PIN          16          /*!< SPI片选引脚(CS) - 选择SD卡设备 */
/* 注意：CS引脚使用GPIO模式，不使用SPI硬件CS功能 */
/* #define SPI_CS_PIN_MODE     4        // SPI片选引脚模式(未使用) */

/** @} */

/**
 * @defgroup SPI_Frequency_Config SPI频率配置
 * @brief SD卡不同工作阶段的SPI频率设置
 * @details SD卡初始化时需要使用低频率(≤400KHz)，初始化完成后可提高频率
 * @{
 */

/** @brief SD卡初始化阶段频率 */
#define SPI_INIT_FREQUENCY_KHZ  400     /*!< 初始化阶段目标频率：400KHz(符合SD卡规范) */

/** @brief SD卡正常工作阶段频率 */
#define SPI_RUN_FREQUENCY_MHZ   1       /*!< 正常工作阶段目标频率：1MHz(可根据需要调整) */

/** @} */

/**
 * @defgroup SPI_Protocol_Config SPI协议配置
 * @brief SPI通信协议相关参数配置
 * @details 配置SPI模式0(CPOL=0, CPHA=0)，这是SD卡标准要求的SPI模式
 * @{
 */

/** @brief SPI主从设备配置 */
#define SPI_SLAVE_NUM       1           /*!< 主模式下连接的从设备数量 */

/** @brief SPI时序配置(模式0) */
#define SPI_CLK_POLARITY    0           /*!< 时钟极性(CPOL=0)：空闲时时钟为低电平 */
#define SPI_CLK_PHASE       0           /*!< 时钟相位(CPHA=0)：第一个时钟边沿采样数据 */

/** @brief SPI数据格式配置 */
#define SPI_FRAME_FORMAT    0           /*!< 标准SPI帧格式 */
#define SPI_FRAME_SIZE      0x07        /*!< 数据帧大小：0x07表示8位数据传输 */

/** @brief 扩展配置参数 */
#define SPI_WAIT_CYCLES     0x10        /*!< QSPI模式等待周期(标准SPI中保留) */

/** @} */

/* ========================================================================== */
/*                             函数声明                                      */
/* ========================================================================== */

/**
 * @defgroup SPI_Init_Functions SPI初始化函数
 * @brief SPI硬件和引脚初始化相关函数
 * @{
 */

/**
 * @brief 初始化与SD卡通信所需的SPI引脚
 * @details 配置SPI时钟、数据输入/输出和片选引脚的功能模式，
 *          并设置CS引脚为GPIO输出模式
 * @note 必须在SPI控制器初始化之前调用
 */
void spi_pin_init(void);

/**
 * @brief 初始化SPI控制器配置
 * @details 配置SPI为主模式，设置时钟极性、相位、数据帧大小等参数
 * @param freq_mhz SPI初始频率提示值(MHz)
 * @return errcode_t 成功返回ERRCODE_SUCC，失败返回相应错误码
 * @note 实际频率可能与提示值不同，需要后续调用频率设置函数精确控制
 */
errcode_t spi_init(uint32_t freq_mhz);

/** @} */

/**
 * @defgroup SPI_Data_Transfer_Functions SPI数据传输函数
 * @brief SPI数据发送、接收和全双工传输函数
 * @{
 */

/**
 * @brief 通过SPI发送数据
 * @details 向SD卡发送指定长度的数据，支持超时控制
 * @param bus SPI总线标识符
 * @param tx 指向发送数据缓冲区的指针
 * @param len 要发送的数据长度(字节)
 * @param to 超时时间(毫秒)
 * @return errcode_t 成功返回ERRCODE_SUCC，失败返回相应错误码
 * @note 发送过程中会输出调试信息，包括数据内容的十六进制显示
 */
errcode_t spi_transmit(spi_bus_t bus, uint8_t *tx, uint32_t len, uint32_t to);

/**
 * @brief 通过SPI接收数据
 * @details 从SD卡接收指定长度的数据，支持超时控制
 * @param bus SPI总线标识符
 * @param rx 指向接收数据缓冲区的指针
 * @param len 要接收的数据长度(字节)
 * @param to 超时时间(毫秒)
 * @return errcode_t 成功返回ERRCODE_SUCC，失败返回相应错误码
 * @note 接收过程中会输出调试信息，包括数据内容的十六进制显示
 */
errcode_t spi_receive(spi_bus_t bus, uint8_t *rx, uint32_t len, uint32_t to);

/**
 * @brief 通过SPI同时发送和接收数据(全双工模式)
 * @details 在一次SPI事务中同时发送和接收数据，适用于SD卡命令响应交互
 * @param bus SPI总线标识符
 * @param tx 指向发送数据缓冲区的指针
 * @param rx 指向接收数据缓冲区的指针
 * @param txlen 要发送的数据长度(字节)
 * @param rxlen 要接收的数据长度(字节)
 * @param to 超时时间(毫秒)
 * @return errcode_t 成功返回ERRCODE_SUCC，失败返回相应错误码
 * @note 发送和接收长度可以不同，适应不同的SD卡通信需求
 */
errcode_t spi_transmit_receive(spi_bus_t bus, uint8_t *tx, uint8_t *rx, 
                               uint32_t txlen, uint32_t rxlen, uint32_t to);

/** @} */

/**
 * @defgroup SPI_Control_Functions SPI控制函数
 * @brief SPI片选控制和频率设置函数
 * @{
 */

/**
 * @brief 拉低CS(片选)引脚
 * @details 选中SD卡设备，开始SPI通信事务
 * @note 在发送SD卡命令前必须先调用此函数选中设备
 */
void cs_low(void);

/**
 * @brief 拉高CS(片选)引脚
 * @details 取消选中SD卡设备，结束SPI通信事务
 * @note 在完成SD卡命令交互后必须调用此函数释放设备
 */
void cs_high(void);

/**
 * @brief 设置SPI时钟频率
 * @details 通过调整波特率分频器精确控制SPI时钟频率，
 *          支持SD卡初始化和正常工作阶段的频率切换
 * @param target_freq_hz 目标频率(Hz)
 * @return errcode_t 成功返回ERRCODE_SUCC，失败返回相应错误码
 * @note 实际频率可能略低于目标频率，以确保不超过SD卡规格要求
 * @warning 修改频率时会暂时禁用SPI模块，请确保没有正在进行的传输
 */
errcode_t spi_set_actual_frequency_hz(uint32_t target_freq_hz);

/** @} */

#ifdef __cplusplus
}
#endif

#endif /* SPI_FOR_SD_H */