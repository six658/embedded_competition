/**
 * @file sd.h
 * @brief SD卡驱动程序头文件
 * @details 提供SD卡初始化、读写操作和状态管理的完整接口
 * @version 1.0
 * @date 2024
 */

#ifndef SD_H
#define SD_H

#include "spi_for_sd.h"


#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================== */
/*                             宏定义部分                                    */
/* ========================================================================== */

/**
 * @defgroup SD_Commands SD卡命令定义
 * @brief SD卡标准命令集
 * @{
 */
#define SD_CMD0     0x00    /**< 复位命令 (GO_IDLE_STATE) */
#define SD_CMD8     0x08    /**< 发送接口条件命令 */
#define SD_CMD9     0x09    /**< 读取CSD寄存器 */
#define SD_CMD10    0x0A    /**< 读取CID寄存器 */
#define SD_CMD12    0x0C    /**< 停止传输 */
#define SD_CMD17    0x11    /**< 读取单个数据块 */
#define SD_CMD18    0x12    /**< 读取多个数据块 */
#define SD_CMD24    0x18    /**< 写入单个数据块 */
#define SD_CMD25    0x19    /**< 写入多个数据块 */
#define SD_CMD55    0x37    /**< 应用特定命令前缀 */
#define SD_CMD58    0x3A    /**< 读取OCR寄存器 */
#define SD_ACMD41   0x29    /**< SD卡初始化命令 */
/** @} */

/**
 * @defgroup SD_Response_Types SD卡响应类型
 * @brief SD卡R1响应状态位定义
 * @{
 */
#define SD_R1_IDLE_STATE        0x01    /**< 空闲状态 */
#define SD_R1_ERASE_RESET       0x02    /**< 擦除复位 */
#define SD_R1_ILLEGAL_COMMAND   0x04    /**< 非法命令 */
#define SD_R1_COM_CRC_ERROR     0x08    /**< 通信CRC错误 */
#define SD_R1_ERASE_SEQ_ERROR   0x10    /**< 擦除序列错误 */
#define SD_R1_ADDRESS_ERROR     0x20    /**< 地址错误 */
#define SD_R1_PARAMETER_ERROR   0x40    /**< 参数错误 */
/** @} */

/**
 * @defgroup SD_Timeouts SD卡超时定义
 * @brief SD卡操作超时参数
 * @{
 */
#define SD_TIMEOUT_MS           1000        /**< 通用操作超时时间(ms) */
#define SD_INIT_TIMEOUT_MS      5000        /**< 初始化超时时间(ms) */
#define SD_WAIT_READY_TIMEOUT   0xFFFFFF    /**< 等待SD卡就绪超时计数 */
/** @} */

/**
 * @defgroup SD_SPI_Frequencies SPI频率定义
 * @brief SD卡SPI通信频率配置
 * @{
 */
#define SD_SPI_INIT_FREQUENCY   400000      /**< SD卡初始化频率 (400KHz) */
#define SD_SPI_HIGH_FREQUENCY   1000000     /**< SD卡高速传输频率 (1MHz) */
/** @} */

/**
 * @defgroup SD_Buffer_Sizes 缓冲区大小定义
 * @brief SD卡数据缓冲区大小配置
 * @{
 */
#define SD_MAX_DATA_BLOCK_SIZE  512         /**< SD卡数据块最大大小 */
#define SD_MAX_RESPONSE_SIZE    32          /**< SD卡响应最大大小 */
#define SD_STATIC_BUFFER_SIZE   (SD_MAX_DATA_BLOCK_SIZE + 2)  /**< 数据块 + 2字节CRC */
/** @} */

/**
 * @defgroup SD_Communication_Constants SD卡通信常量
 * @brief SD卡SPI通信协议常量定义
 * @{
 */
#define SD_DUMMY_BYTE           0xFF        /**< SPI通信中的虚拟字节 */
#define SD_DATA_TOKEN           0xFE        /**< 数据块开始标记 */
#define SD_WRITE_DATA_TOKEN     0xFE        /**< 写数据块开始标记 */
#define SD_WRITE_MULTIPLE_TOKEN 0xFC        /**< 多扇区写入数据令牌 */
#define SD_STOP_TRAN_TOKEN      0xFD        /**< 停止传输令牌 */
#define SD_WRITE_RESPONSE_MASK  0x1F        /**< 写响应掩码 */
#define SD_WRITE_RESPONSE_ACCEPTED 0x05     /**< 写数据被接受 */
#define SD_IDLE_RESPONSE        0x01        /**< 空闲状态响应 */
#define SD_SUCCESS_RESPONSE     0x00        /**< 成功响应 */
#define SD_ERROR_RESPONSE       0xFF        /**< 错误响应 */
/** @} */

/**
 * @defgroup SD_Init_Parameters SD卡初始化参数
 * @brief SD卡初始化过程中使用的参数定义
 * @{
 */
#define SD_VOLTAGE_RANGE_STD    0x00FF8000  /**< 标准电压范围 (2.7-3.6V) */
#define SD_HCS_BIT              0x40000000  /**< 主机容量支持位 */
#define SD_VOLTAGE_CHECK_MASK   0x0F        /**< 电压检查掩码 */
#define SD_OCR_POWER_UP_BIT     0x80000000  /**< OCR电源启动位 */
#define SD_OCR_CCS_BIT          0x40000000  /**< OCR卡容量状态位 */
/** @} */

/**
 * @defgroup SD_Command_Parameters SD卡命令参数和CRC
 * @brief SD卡各命令的参数和CRC校验值
 * @{
 */
#define SD_CMD0_ARG             0x00000000  /**< CMD0参数 */
#define SD_CMD0_CRC             0x4A        /**< CMD0 CRC值 */
#define SD_CMD8_STD_ARG         0x000001AA  /**< CMD8标准参数 */
#define SD_CMD8_CRC             0x43        /**< CMD8 CRC值 (标准参数) */
#define SD_CMD8_VOLTAGE_RANGE   0x01        /**< CMD8电压范围 */
#define SD_CMD8_CHECK_PATTERN   0xAA        /**< CMD8检查模式 */
#define SD_CMD55_ARG            0x00000000  /**< CMD55参数 */
#define SD_CMD58_ARG            0x00000000  /**< CMD58参数 */
#define SD_CMD9_ARG             0x00000000  /**< CMD9参数 */
#define SD_CMD10_ARG            0x00000000  /**< CMD10参数 */
#define SD_CMD17_CRC            0x00        /**< CMD17 CRC值 */
#define SD_CMD18_CRC            0xFF        /**< CMD18 CRC值 */
#define SD_CMD12_CRC            0xFF        /**< CMD12 CRC值 */
#define SD_CMD24_CRC            0x00        /**< CMD24 CRC值 */
#define SD_CMD25_CRC            0xFF        /**< CMD25 CRC值 */
#define SD_GENERIC_CRC          0x00        /**< 通用CRC值 (大多数命令) */
/** @} */

/**
 * @defgroup SD_CSD_Register_Masks CSD寄存器位掩码
 * @brief CSD寄存器各字段的位掩码定义
 * @{
 */
#define SD_CSD_STRUCTURE_MASK   0x03        /**< CSD结构版本掩码 */
#define SD_CSD_V1_C_SIZE_MASK_H 0x03        /**< CSD v1.0 C_SIZE高位掩码 */
#define SD_CSD_V1_C_SIZE_MASK_L 0x03        /**< CSD v1.0 C_SIZE低位掩码 */
#define SD_CSD_V1_C_SIZE_MULT_MASK_H 0x03   /**< CSD v1.0 C_SIZE_MULT高位掩码 */
#define SD_CSD_V1_C_SIZE_MULT_MASK_L 0x01   /**< CSD v1.0 C_SIZE_MULT低位掩码 */
#define SD_CSD_READ_BL_LEN_MASK 0x0F        /**< 读块长度掩码 */
#define SD_CSD_V2_C_SIZE_MASK   0x3F        /**< CSD v2.0 C_SIZE掩码 */
#define SD_CSD_WP_GRP_ENABLE_MASK 0x01      /**< 写保护组使能掩码 */
#define SD_CSD_PERM_WP_MASK     0x01        /**< 永久写保护掩码 */
#define SD_CSD_TMP_WP_MASK      0x01        /**< 临时写保护掩码 */
/** @} */

/**
 * @defgroup SD_CID_Register_Masks CID寄存器位掩码和偏移
 * @brief CID寄存器各字段的位掩码定义
 * @{
 */
#define SD_CID_OEM_ID_MASK      0xFF        /**< OEM ID掩码 */
#define SD_CID_PRV_MAJOR_MASK   0x0F        /**< 产品版本主版本号掩码 */
#define SD_CID_PRV_MINOR_MASK   0x0F        /**< 产品版本次版本号掩码 */
#define SD_CID_MDT_MONTH_MASK   0x0F        /**< 制造日期月份掩码 */
#define SD_CID_MDT_YEAR_MASK    0xFF        /**< 制造日期年份掩码 */
#define SD_CID_CRC_MASK         0x7F        /**< CRC掩码 */
#define SD_ASCII_PRINTABLE_MIN  0x20        /**< 可打印ASCII字符最小值 */
#define SD_ASCII_PRINTABLE_MAX  0x7E        /**< 可打印ASCII字符最大值 */
/** @} */

/**
 * @defgroup SD_Bit_Operations 位操作常量
 * @brief SD卡寄存器位操作相关的移位和掩码常量
 * @{
 */
#define SD_RESPONSE_BUSY_BIT    0x80        /**< 响应忙位 */
#define SD_CSD_STRUCTURE_SHIFT  6           /**< CSD结构位移位数 */
#define SD_CSD_V1_C_SIZE_SHIFT_H 10         /**< CSD v1.0 C_SIZE高位移位数 */
#define SD_CSD_V1_C_SIZE_SHIFT_L 2          /**< CSD v1.0 C_SIZE低位移位数 */
#define SD_CSD_V1_C_SIZE_MULT_SHIFT 1       /**< CSD v1.0 C_SIZE_MULT移位数 */
#define SD_CSD_V2_C_SIZE_SHIFT  16          /**< CSD v2.0 C_SIZE移位数 */
#define SD_CID_PRV_MAJOR_SHIFT  4           /**< 产品版本主版本号移位数 */
#define SD_CID_MDT_YEAR_SHIFT   4           /**< 制造日期年份移位数 */
#define SD_CID_CRC_SHIFT        1           /**< CRC移位数 */
#define SD_CSD_WP_GRP_SHIFT     7           /**< 写保护组移位数 */
#define SD_CSD_PERM_WP_SHIFT    5           /**< 永久写保护移位数 */
#define SD_CSD_TMP_WP_SHIFT     4           /**< 临时写保护移位数 */
/** @} */

/**
 * @defgroup SD_Manufacturer_IDs SD卡制造商ID定义
 * @brief SD卡制造商标识符定义
 * @{
 */
#define SD_MFG_ID_PANASONIC     0x01        /**< 松下 */
#define SD_MFG_ID_TOSHIBA       0x02        /**< 东芝 */
#define SD_MFG_ID_SANDISK       0x03        /**< 闪迪 */
#define SD_MFG_ID_RITEK         0x06        /**< 铼德 */
#define SD_MFG_ID_GENERIC_OEM   0x11        /**< 通用/OEM */
#define SD_MFG_ID_KINGMAX       0x13        /**< 胜创 */
#define SD_MFG_ID_SAMSUNG       0x1B        /**< 三星 */
#define SD_MFG_ID_TRANSCEND     0x1C        /**< 创见 */
#define SD_MFG_ID_CORSAIR       0x1D        /**< 海盗船 */
#define SD_MFG_ID_PHISON        0x27        /**< 群联 */
#define SD_MFG_ID_LEXAR         0x28        /**< 雷克沙 */
#define SD_MFG_ID_KINGSTON      0x41        /**< 金士顿 */
#define SD_MFG_ID_STMICRO       0x6F        /**< 意法半导体 */
#define SD_MFG_ID_TRANSCEND_ALT 0x74        /**< 创见(备用ID) */
#define SD_MFG_ID_PATRIOT       0x76        /**< 爱国者 */
#define SD_MFG_ID_GOBE_SONY     0x82        /**< Gobe/索尼 */
#define SD_MFG_ID_UNKNOWN       0x89        /**< 未知 */
/** @} */

/* ========================================================================== */
/*                             类型定义部分                                  */
/* ========================================================================== */

/**
 * @brief SD卡响应类型枚举
 * @details 定义SD卡各种响应类型的长度
 */
typedef enum {
    SD_RESPONSE_R1 = 1,     /**< 标准响应 */
    SD_RESPONSE_R1B = 1,    /**< 标准响应 + 忙信号 */
    SD_RESPONSE_R2 = 2,     /**< 状态响应 */
    SD_RESPONSE_R3 = 5,     /**< OCR响应 */
    SD_RESPONSE_R7 = 5,     /**< 接口条件响应 */
    SD_RESPONSE_DATA = 17   /**< 数据块响应 (R1 + 16字节数据) */
} sd_response_type_t;

/**
 * @brief SD卡命令描述符结构体
 * @details 封装SD卡命令的所有相关信息
 */
typedef struct {
    uint8_t cmd;                    /**< 命令索引 */
    uint32_t arg;                   /**< 命令参数 */
    uint8_t crc;                    /**< CRC校验值 */
    sd_response_type_t resp_type;   /**< 响应类型 */
    bool needs_data_token;          /**< 是否需要等待数据令牌 */
} sd_command_t;

/* ========================================================================== */
/*                             函数声明部分                                  */
/* ========================================================================== */

/**
 * @defgroup SD_Basic_Functions 基础操作函数
 * @brief SD卡基础操作相关函数
 * @{
 */
/**
 * @brief 等待SD卡准备就绪
 * @return errcode_t ERRCODE_SUCC准备就绪，ERRCODE_FAIL超时或错误
 */
errcode_t sd_wait_ready(void);

/**
 * @brief 选择SD卡并等待卡准备就绪
 * @return errcode_t ERRCODE_SUCC成功，ERRCODE_FAIL失败
 */
errcode_t sd_select(void);

/**
 * @brief 取消选择SD卡，释放SPI总线
 */
void sd_deselect(void);
/** @} */

/**
 * @defgroup SD_Command_Functions 命令操作函数
 * @brief SD卡命令发送和处理相关函数
 * @{
 */
/**
 * @brief 发送SD卡命令的通用函数
 * @param cmd 命令索引
 * @param arg 命令参数
 * @param crc CRC校验值
 * @param response 响应缓冲区
 * @param response_len 响应长度
 * @return errcode_t ERRCODE_SUCC成功，否则返回错误码
 */
errcode_t sd_send_command(uint8_t cmd, uint32_t arg, uint8_t crc, uint8_t *response, uint32_t response_len);

/**
 * @brief 发送SD卡CMD0命令（复位命令）
 * @return errcode_t ERRCODE_SUCC成功，否则返回错误码
 */
errcode_t sd_send_cmd0(void);

/**
 * @brief 发送SD卡CMD8命令（发送接口条件命令）
 * @param voltage_range 电压范围（通常为0x01表示2.7-3.6V）
 * @param check_pattern 检查模式（通常为0xAA）
 * @param response 响应缓冲区，至少5字节
 * @return errcode_t ERRCODE_SUCC成功，否则返回错误码
 */
errcode_t sd_send_cmd8(uint8_t voltage_range, uint8_t check_pattern, uint8_t *response);

/**
 * @brief 发送SD卡CMD55命令（应用特定命令前缀）
 * @return errcode_t ERRCODE_SUCC成功，否则返回错误码
 */
errcode_t sd_send_cmd55(void);

/**
 * @brief 发送SD卡ACMD41命令（SD卡初始化命令）
 * @param hcs 主机容量支持位（1=支持SDHC/SDXC，0=仅支持SDSC）
 * @param response 响应缓冲区，至少1字节
 * @return errcode_t ERRCODE_SUCC成功，否则返回错误码
 */
errcode_t sd_send_acmd41(uint8_t hcs, uint8_t *response);

/**
 * @brief 发送SD卡CMD58命令（读取OCR寄存器）
 * @param response 响应缓冲区，至少5字节（R3响应）
 * @return errcode_t ERRCODE_SUCC成功，否则返回错误码
 */
errcode_t sd_send_cmd58(uint8_t *response);

/**
 * @brief 发送SD卡CMD9命令（读取CSD寄存器）
 * @param response 响应缓冲区，16字节（CSD数据）
 * @return errcode_t ERRCODE_SUCC成功，否则返回错误码
 */
errcode_t sd_send_cmd9(uint8_t *response);

/**
 * @brief 发送SD卡CMD10命令（读取CID寄存器）
 * @param response 响应缓冲区，16字节（CID数据）
 * @return errcode_t ERRCODE_SUCC成功，否则返回错误码
 */
errcode_t sd_send_cmd10(uint8_t *response);

/**
 * @brief 发送SD卡CMD17命令（读取单个数据块）
 * @param sector_address 扇区地址（对于SDHC/SDXC是扇区号，对于SDSC是字节地址）
 * @param buffer 数据缓冲区，至少512字节
 * @return errcode_t ERRCODE_SUCC成功，否则返回错误码
 */
errcode_t sd_send_cmd17(uint32_t sector_address, uint8_t *buffer);

/**
 * @brief 发送SD卡CMD18命令（读取多个数据块）
 * @param start_sector_address 起始扇区地址
 * @param sector_count 要读取的扇区数量
 * @param buffer 数据缓冲区，至少sector_count*512字节
 * @return errcode_t ERRCODE_SUCC成功，否则返回错误码
 */
errcode_t sd_send_cmd18(uint32_t start_sector_address, uint32_t sector_count, uint8_t *buffer);

/**
 * @brief 发送SD卡CMD12命令（停止传输）
 * @return errcode_t ERRCODE_SUCC成功，否则返回错误码
 */
errcode_t sd_send_cmd12(void);

/**
 * @brief 发送SD卡CMD24命令（写入单个数据块）
 * @param sector_address 扇区地址（对于SDHC/SDXC是扇区号，对于SDSC是字节地址）
 * @param buffer 数据缓冲区，512字节
 * @return errcode_t ERRCODE_SUCC成功，否则返回错误码
 */
errcode_t sd_send_cmd24(uint32_t sector_address, const uint8_t *buffer);

/**
 * @brief 发送SD卡CMD25命令（写入多个数据块）
 * @param start_sector_address 起始扇区地址
 * @param sector_count 要写入的扇区数量
 * @param buffer 数据缓冲区，至少sector_count*512字节
 * @return errcode_t ERRCODE_SUCC成功，否则返回错误码
 */
errcode_t sd_send_cmd25(uint32_t start_sector_address, uint32_t sector_count, const uint8_t *buffer);
/** @} */

/**
 * @defgroup SD_Data_Parse_Functions 数据解析函数
 * @brief SD卡寄存器数据解析相关函数
 * @{
 */
/**
 * @brief 解析CSD寄存器数据
 * @param csd_data CSD数据（16字节纯CSD数据）
 * @return errcode_t ERRCODE_SUCC成功，否则返回错误码
 */
errcode_t sd_parse_csd_data(uint8_t *csd_data);

/**
 * @brief 解析CID寄存器数据
 * @param cid_data CID数据（16字节纯CID数据）
 * @return errcode_t ERRCODE_SUCC成功，否则返回错误码
 */
errcode_t sd_parse_cid_data(uint8_t *cid_data);
/** @} */

/**
 * @defgroup SD_High_Level_Functions 高级接口函数
 * @brief SD卡高级操作接口函数
 * @{
 */
/**
 * @brief SD卡初始化
 * @return errcode_t ERRCODE_SUCC成功，否则返回错误码
 */
errcode_t sd_init(void);

/**
 * @brief 读取SD卡信息（CSD和CID寄存器）
 * 执行CMD9和CMD10命令来获取SD卡的详细信息
 * @return errcode_t ERRCODE_SUCC成功，否则返回错误码
 */
errcode_t sd_read_card_info(void);

/**
 * @brief 读取SD卡单个扇区数据
 * 从指定扇区读取512字节数据
 * @param sector_number 扇区号（从0开始）
 * @param buffer 数据缓冲区，至少512字节
 * @return errcode_t ERRCODE_SUCC成功，否则返回错误码
 */
errcode_t sd_read_single_sector(uint32_t sector_number, uint8_t *buffer);

/**
 * @brief 读取SD卡多个连续扇区数据
 * 从指定起始扇区开始连续读取多个扇区的数据
 * @param start_sector 起始扇区号（从0开始）
 * @param sector_count 要读取的扇区数量
 * @param buffer 数据缓冲区，至少sector_count*512字节
 * @return errcode_t ERRCODE_SUCC成功，否则返回错误码
 */
errcode_t sd_read_multiple_sectors(uint32_t start_sector, uint32_t sector_count, uint8_t *buffer);

/**
 * @brief 写入SD卡单个扇区数据
 * 向指定扇区写入512字节数据
 * @param sector_number 扇区号（从0开始）
 * @param buffer 数据缓冲区，512字节
 * @return errcode_t ERRCODE_SUCC成功，否则返回错误码
 */
errcode_t sd_write_single_sector(uint32_t sector_number, const uint8_t *buffer);

/**
 * @brief 写入SD卡多个连续扇区数据
 * 向指定起始扇区开始连续写入多个扇区的数据
 * @param start_sector 起始扇区号（从0开始）
 * @param sector_count 要写入的扇区数量
 * @param buffer 数据缓冲区，至少sector_count*512字节
 * @return errcode_t ERRCODE_SUCC成功，否则返回错误码
 */
errcode_t sd_write_multiple_sectors(uint32_t start_sector, uint32_t sector_count, const uint8_t *buffer);
/** @} */

#ifdef __cplusplus
}
#endif

#endif /* SD_H */