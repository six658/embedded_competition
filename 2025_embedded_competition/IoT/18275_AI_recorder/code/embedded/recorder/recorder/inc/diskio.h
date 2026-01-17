/**
 * @file diskio.h
 * @brief FatFs磁盘I/O接口层头文件
 * @details 定义FatFs文件系统与底层存储设备之间的接口
 * @version 1.0
 * @date 2024-01-01
 * @author FatFs适配层
 * 
 * @copyright Copyright (c) 2024
 * 
 * @note 本文件基于FatFs R0.15a版本适配
 * @warning 确保底层SD卡驱动已正确初始化
 */

#ifndef _DISKIO_DEFINED
#define _DISKIO_DEFINED

#ifdef __cplusplus
extern "C" {
#endif

#include "fatfs_ff.h"  /* 获取FatFs基本类型定义 */

/**
 * @defgroup DiskIO_Types 磁盘I/O类型定义
 * @brief FatFs磁盘I/O接口相关类型定义
 * @{
 */

/**
 * @brief 磁盘状态类型定义
 * @details 用于表示磁盘驱动器的当前状态
 */
typedef BYTE DSTATUS;

/**
 * @brief 磁盘操作结果枚举
 * @details 定义磁盘I/O操作的返回结果代码
 */
typedef enum {
    RES_OK = 0,     /**< 0: 操作成功 */
    RES_ERROR,      /**< 1: 读写错误 */
    RES_WRPRT,      /**< 2: 写保护 */
    RES_NOTRDY,     /**< 3: 设备未就绪 */
    RES_PARERR      /**< 4: 参数错误 */
} DRESULT;

/** @} */


/**
 * @defgroup DiskIO_Status_Bits 磁盘状态位定义
 * @brief 磁盘驱动器状态位掩码定义
 * @{
 */
#define STA_NOINIT      0x01    /**< 驱动器未初始化 */
#define STA_NODISK      0x02    /**< 驱动器中无介质 */
#define STA_PROTECT     0x04    /**< 写保护状态 */
/** @} */

/**
 * @defgroup DiskIO_Functions 磁盘I/O接口函数
 * @brief FatFs磁盘I/O接口函数声明
 * @{
 */

/**
 * @brief 初始化磁盘驱动器
 * @param pdrv 物理驱动器号 (0-9)
 * @return DSTATUS 驱动器状态
 * @retval 0 初始化成功
 * @retval STA_NOINIT 初始化失败
 * @retval STA_NODISK 无存储介质
 * @retval STA_PROTECT 写保护
 * 
 * @note 此函数在文件系统挂载时被调用
 * @warning 确保底层硬件已正确配置
 */
DSTATUS disk_initialize(BYTE pdrv);

/**
 * @brief 获取磁盘驱动器状态
 * @param pdrv 物理驱动器号 (0-9)
 * @return DSTATUS 当前驱动器状态
 * @retval 0 驱动器就绪
 * @retval STA_NOINIT 驱动器未初始化
 * @retval STA_NODISK 无存储介质
 * @retval STA_PROTECT 写保护
 * 
 * @note 此函数用于检查驱动器当前状态
 */
DSTATUS disk_status(BYTE pdrv);

/**
 * @brief 从磁盘读取扇区数据
 * @param pdrv 物理驱动器号 (0-9)
 * @param buff 数据缓冲区指针
 * @param sector 起始扇区号 (LBA)
 * @param count 要读取的扇区数量 (1-128)
 * @return DRESULT 操作结果
 * @retval RES_OK 读取成功
 * @retval RES_ERROR 读取错误
 * @retval RES_NOTRDY 驱动器未就绪
 * @retval RES_PARERR 参数错误
 * 
 * @note 缓冲区大小必须至少为 count * 512 字节
 * @warning 确保缓冲区地址对齐且有效
 */
DRESULT disk_read(BYTE pdrv, BYTE* buff, LBA_t sector, UINT count);

/**
 * @brief 向磁盘写入扇区数据
 * @param pdrv 物理驱动器号 (0-9)
 * @param buff 数据缓冲区指针
 * @param sector 起始扇区号 (LBA)
 * @param count 要写入的扇区数量 (1-128)
 * @return DRESULT 操作结果
 * @retval RES_OK 写入成功
 * @retval RES_ERROR 写入错误
 * @retval RES_WRPRT 写保护
 * @retval RES_NOTRDY 驱动器未就绪
 * @retval RES_PARERR 参数错误
 * 
 * @note 仅在 FF_FS_READONLY == 0 时可用
 * @warning 写入操作会修改存储介质内容
 */
DRESULT disk_write(BYTE pdrv, const BYTE* buff, LBA_t sector, UINT count);

/**
 * @brief 磁盘I/O控制操作
 * @param pdrv 物理驱动器号 (0-9)
 * @param cmd 控制命令代码
 * @param buff 控制数据缓冲区指针
 * @return DRESULT 操作结果
 * @retval RES_OK 操作成功
 * @retval RES_ERROR 操作错误
 * @retval RES_NOTRDY 驱动器未就绪
 * @retval RES_PARERR 参数错误
 * 
 * @note 支持的控制命令请参考控制命令定义
 */
DRESULT disk_ioctl(BYTE pdrv, BYTE cmd, void* buff);

/** @} */


/**
 * @defgroup DiskIO_Control_Commands 磁盘I/O控制命令
 * @brief disk_ioctl函数使用的控制命令代码定义
 * @{
 */

/**
 * @defgroup DiskIO_Generic_Commands 通用控制命令
 * @brief FatFs使用的通用磁盘控制命令
 * @{
 */
#define CTRL_SYNC           0   /**< 完成挂起的写入过程 (FF_FS_READONLY == 0时需要) */
#define GET_SECTOR_COUNT    1   /**< 获取介质大小 (FF_USE_MKFS == 1时需要) */
#define GET_SECTOR_SIZE     2   /**< 获取扇区大小 (FF_MAX_SS != FF_MIN_SS时需要) */
#define GET_BLOCK_SIZE      3   /**< 获取擦除块大小 (FF_USE_MKFS == 1时需要) */
#define CTRL_TRIM           4   /**< 通知设备扇区块上的数据不再使用 (FF_USE_TRIM == 1时需要) */
/** @} */

/**
 * @defgroup DiskIO_Extended_Commands 扩展控制命令
 * @brief FatFs未使用的通用磁盘控制命令
 * @{
 */
#define CTRL_POWER          5   /**< 获取/设置电源状态 */
#define CTRL_LOCK           6   /**< 锁定/解锁介质移除 */
#define CTRL_EJECT          7   /**< 弹出介质 */
#define CTRL_FORMAT         8   /**< 在介质上创建物理格式 */
/** @} */

/**
 * @defgroup DiskIO_MMC_SDC_Commands MMC/SDC特定控制命令
 * @brief MMC/SD卡特定的I/O控制命令
 * @{
 */
#define MMC_GET_TYPE        10  /**< 获取卡类型 */
#define MMC_GET_CSD         11  /**< 获取CSD寄存器 */
#define MMC_GET_CID         12  /**< 获取CID寄存器 */
#define MMC_GET_OCR         13  /**< 获取OCR寄存器 */
#define MMC_GET_SDSTAT      14  /**< 获取SD状态 */
#define ISDIO_READ          55  /**< 从SD iSDIO寄存器读取数据 */
#define ISDIO_WRITE         56  /**< 向SD iSDIO寄存器写入数据 */
#define ISDIO_MRITE         57  /**< 向SD iSDIO寄存器掩码写入数据 */
/** @} */

/** @} */

/**
 * @defgroup DiskIO_ATA_CF_Commands ATA/CF特定控制命令
 * @brief ATA/CF存储设备特定的I/O控制命令
 * @{
 */
#define ATA_GET_REV         20  /**< 获取固件版本 */
#define ATA_GET_MODEL       21  /**< 获取型号名称 */
#define ATA_GET_SN          22  /**< 获取序列号 */
/** @} */

/**
 * @defgroup DiskIO_Timestamp_Functions 时间戳函数
 * @brief FatFs文件时间戳相关函数
 * @{
 */

/**
 * @brief 获取当前时间用于文件时间戳
 * @return DWORD 打包的时间戳
 * @details 返回值格式:
 *          - bit31:25: 年份(0..127 + 1980, 即 1980..2107年)
 *          - bit24:21: 月份(1..12)
 *          - bit20:16: 日(1..31)
 *          - bit15:11: 小时(0..23)
 *          - bit10:5:  分钟(0..59)
 *          - bit4:0:   秒/2(0..29)
 * 
 * @note 此函数由FatFs在创建或修改文件时调用
 * @warning 如果系统没有实时时钟，应返回固定值
 */
DWORD get_fattime(void);

/** @} */

#ifdef __cplusplus
}
#endif

#endif /* _DISKIO_DEFINED */
