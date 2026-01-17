/**
 * @file diskio.c
 * @brief FatFs磁盘I/O接口层实现文件 - SD卡适配
 * @details 实现FatFs文件系统与SD卡存储设备之间的底层接口
 * @version 1.0
 * @date 2024-01-01
 * @author FatFs适配层
 * 
 * @copyright Copyright (c) 2024
 * 
 * @note 本文件基于FatFs R0.15a版本适配SD卡存储
 * @warning 确保SD卡驱动模块已正确初始化
 * 
 * @details 实现的主要功能:
 *          - SD卡状态查询和初始化
 *          - SD卡扇区读写操作(支持单扇区和多扇区)
 *          - SD卡控制命令处理(CTRL_SYNC, GET_SECTOR_COUNT等)
 *          - 文件时间戳支持(get_fattime函数)
 *          - 完整的错误处理和状态管理
 * 
 * @note 适配说明:
 *       - 基于FatFs R0.15a版本标准接口实现
 *       - 支持标准512字节扇区大小
 *       - 实现了FatFs要求的所有必需函数
 *       - 兼容SPI接口的SD卡驱动
 * 
 * @see http://elm-chan.org/fsw/ff/ FatFs官方文档
 * @see diskio.h 磁盘I/O接口声明
 */

/* ========================================================================== */
/*                             头文件包含                                    */
/* ========================================================================== */

#include "fatfs_ff.h"    /* FatFs API声明和类型定义 */
#include "diskio.h"      /* 磁盘I/O接口函数声明 */
#include "sd.h"          /* SD卡操作函数接口 */
#include "soc_osal.h"    /* 操作系统抽象层，用于延时等功能 */

/* ========================================================================== */
/*                             宏定义和常量                                  */
/* ========================================================================== */

/**
 * @defgroup DiskIO_Private_Defines 私有宏定义
 * @brief 磁盘I/O模块内部使用的宏定义
 * @{
 */
#define DEV_SD              0           /**< SD卡映射到物理驱动器0 */
#define SD_SECTOR_SIZE      512         /**< SD卡扇区大小(字节) */
#define SD_DEFAULT_SECTORS  8388608     /**< 默认扇区数量(4GB卡示例) */
/** @} */

/* ========================================================================== */
/*                             私有变量                                      */
/* ========================================================================== */

/**
 * @brief SD卡驱动器状态变量
 * @details 记录SD卡当前的初始化和就绪状态
 */
static DSTATUS g_sd_status = STA_NOINIT;

/* ========================================================================== */
/*                             公共函数实现                                  */
/* ========================================================================== */

/**
 * @brief 获取磁盘状态
 * @param pdrv 物理驱动器号
 * @return DSTATUS 磁盘状态标志
 * @retval 0 磁盘就绪
 * @retval STA_NOINIT 磁盘未初始化
 * @retval STA_NODISK 磁盘不存在
 * @retval STA_PROTECT 磁盘写保护
 * 
 * @details 此函数返回指定物理驱动器的当前状态。
 *          FatFs在执行磁盘操作前会调用此函数检查磁盘状态。
 * 
 * @note 支持的驱动器:
 *       - DEV_SD (0): SD卡驱动器
 * 
 * @warning 对于不支持的驱动器号，返回STA_NOINIT
 */
DSTATUS disk_status(
    BYTE pdrv       /**< [in] 物理驱动器号 (0..) */
)
{
    DSTATUS status;

    switch (pdrv) {
    case DEV_SD:
        /* 返回SD卡当前状态 */
        status = g_sd_status;
        return status;

    default:
        /* 不支持的驱动器 */
        break;
    }
    
    return STA_NOINIT;
}

/**
 * @brief 初始化磁盘驱动器
 * @param pdrv 物理驱动器号
 * @return DSTATUS 初始化结果状态
 * @retval 0 初始化成功
 * @retval STA_NOINIT 初始化失败
 * @retval STA_NODISK 磁盘不存在
 * 
 * @details 此函数初始化指定的物理驱动器。
 *          对于SD卡，执行以下初始化步骤:
 *          1. 调用SD卡底层初始化函数
 *          2. 检查初始化结果
 *          3. 更新驱动器状态
 * 
 * @note 初始化过程:
 *       - 配置SPI接口
 *       - 发送初始化命令序列
 *       - 检测卡类型和容量
 *       - 设置工作模式
 * 
 * @warning 初始化失败时，磁盘将保持STA_NOINIT状态
 */
DSTATUS disk_initialize(
    BYTE pdrv       /**< [in] 物理驱动器号 (0..) */
)
{
    DSTATUS status;
    errcode_t result;

    switch (pdrv) {
    case DEV_SD:
        /* 初始化SD卡 */
        result = sd_init();
        if (result == ERRCODE_SUCC) {
            /* 初始化成功，清除未初始化标志 */
            g_sd_status &= ~STA_NOINIT;
        } else {
            /* 初始化失败，设置未初始化状态 */
            g_sd_status = STA_NOINIT;
        }
        status = g_sd_status;
        return status;

    default:
        /* 不支持的驱动器 */
        break;
    }
    
    return STA_NOINIT;
}

/**
 * @brief 读取磁盘扇区
 * @param pdrv 物理驱动器号
 * @param buff 数据缓冲区指针，用于存储读取的数据
 * @param sector 起始扇区号(LBA)
 * @param count 要读取的扇区数量
 * @return DRESULT 读取操作结果
 * @retval RES_OK 读取成功
 * @retval RES_ERROR 读取错误
 * @retval RES_WRPRT 写保护错误(不适用于读操作)
 * @retval RES_NOTRDY 驱动器未就绪
 * @retval RES_PARERR 参数错误
 * 
 * @details 此函数从指定的磁盘扇区读取数据到缓冲区。
 *          支持单扇区和多扇区读取操作。
 * 
 * @note 读取要求:
 *       - 缓冲区必须足够大(count * 512字节)
 *       - 扇区号必须在有效范围内
 *       - 驱动器必须已初始化
 * 
 * @warning 确保缓冲区地址有效且大小足够
 */
DRESULT disk_read(
    BYTE pdrv,      /**< [in] 物理驱动器号 (0..) */
    BYTE *buff,     /**< [out] 数据缓冲区指针 */
    LBA_t sector,   /**< [in] 起始扇区号 (LBA) */
    UINT count      /**< [in] 扇区数量 (1..) */
)
{
    errcode_t err;
    
    /* 参数检查 */
    if (pdrv != DEV_SD || !count) {
        return RES_PARERR;
    }
    
    /* 检查驱动器状态 */
    if (g_sd_status & STA_NOINIT) {
        return RES_NOTRDY;
    }
    
    /* 根据扇区数量选择读取方式 */
     if (count == 1) {
         /* 单扇区读取 */
         err = sd_read_single_sector((uint32_t)sector, buff);
         if (err != ERRCODE_SUCC) {
             return RES_ERROR;
         }
     } else {
         /* 多扇区读取 */
         err = sd_read_multiple_sectors((uint32_t)sector, count, buff);
         if (err != ERRCODE_SUCC) {
             return RES_ERROR;
         }
     }
     
     return RES_OK;
}

/**
 * @brief 写入磁盘扇区
 * @param pdrv 物理驱动器号
 * @param buff 要写入的数据缓冲区指针
 * @param sector 起始扇区号(LBA)
 * @param count 要写入的扇区数量
 * @return DRESULT 写入操作结果
 * @retval RES_OK 写入成功
 * @retval RES_ERROR 写入错误
 * @retval RES_WRPRT 写保护错误
 * @retval RES_NOTRDY 驱动器未就绪
 * @retval RES_PARERR 参数错误
 * 
 * @details 此函数将缓冲区中的数据写入到指定的磁盘扇区。
 *          支持单扇区和多扇区写入操作。
 * 
 * @note 写入要求:
 *       - 缓冲区包含有效数据(count * 512字节)
 *       - 扇区号必须在有效范围内
 *       - 驱动器必须已初始化且无写保护
 * 
 * @warning 写入操作会覆盖目标扇区的原有数据
 */
#if FF_FS_READONLY == 0

DRESULT disk_write(
    BYTE pdrv,          /**< [in] 物理驱动器号 (0..) */
    const BYTE *buff,   /**< [in] 要写入的数据缓冲区指针 */
    LBA_t sector,       /**< [in] 起始扇区号 (LBA) */
    UINT count          /**< [in] 扇区数量 (1..) */
)
{
    errcode_t err;
    
    /* 参数检查 */
    if (pdrv != DEV_SD || !count || buff == NULL) {
        return RES_PARERR;
    }
    
    /* 检查驱动器状态 */
    if (g_sd_status & STA_NOINIT) {
        return RES_NOTRDY;
    }
    
    /* 检查写保护状态 */
    if (g_sd_status & STA_PROTECT) {
        return RES_WRPRT;
    }
    
    /* 根据扇区数量选择写入方式 */
    if (count == 1) {
        /* 单扇区写入 */
        err = sd_write_single_sector((uint32_t)sector, buff);
        if (err != ERRCODE_SUCC) {
            return RES_ERROR;
        }
    } else {
         /* 多扇区写入 */
         err = sd_write_multiple_sectors((uint32_t)sector, count, buff);
         if (err != ERRCODE_SUCC) {
             return RES_ERROR;
         }
     }
    
    return RES_OK;
}

#endif /* FF_FS_READONLY == 0 */

/**
 * @brief 磁盘I/O控制函数
 * @param pdrv 物理驱动器号
 * @param cmd 控制命令
 * @param buff 发送/接收控制数据的缓冲区
 * @return DRESULT 控制操作结果
 * @retval RES_OK 操作成功
 * @retval RES_ERROR 操作错误
 * @retval RES_NOTRDY 驱动器未就绪
 * @retval RES_PARERR 参数错误
 * 
 * @details 此函数执行各种磁盘控制操作，包括:
 *          - CTRL_SYNC: 同步缓存数据
 *          - GET_SECTOR_COUNT: 获取总扇区数
 *          - GET_SECTOR_SIZE: 获取扇区大小
 *          - GET_BLOCK_SIZE: 获取擦除块大小
 *          - CTRL_TRIM: 通知未使用的扇区
 * 
 * @note 支持的控制命令:
 *       - 通用命令: CTRL_SYNC, GET_SECTOR_COUNT, GET_SECTOR_SIZE, GET_BLOCK_SIZE
 *       - 扩展命令: CTRL_TRIM
 *       - MMC/SDC命令: MMC_GET_TYPE, MMC_GET_CSD, MMC_GET_CID, MMC_GET_OCR, MMC_GET_SDSTAT
 * 
 * @warning 确保缓冲区指针有效且大小足够
 */
DRESULT disk_ioctl(
    BYTE pdrv,      /**< [in] 物理驱动器号 (0..) */
    BYTE cmd,       /**< [in] 控制命令 */
    void *buff      /**< [in,out] 发送/接收控制数据的缓冲区 */
)
{
    DRESULT result = RES_ERROR;
    // errcode_t sd_result;

    switch (pdrv) {
    case DEV_SD:
        /* 检查驱动器状态 */
        if (g_sd_status & STA_NOINIT) {
            return RES_NOTRDY;
        }

        switch (cmd) {
        case CTRL_SYNC:
            /* 同步操作 - SD卡通常不需要特殊处理 */
            result = RES_OK;
            break;

        case GET_SECTOR_COUNT:
            /* 获取总扇区数量 */
            if (buff != NULL) {
                /* 这里应该从SD卡CSD寄存器读取实际容量 */
                /* 示例：假设4GB SD卡 (4 * 1024 * 1024 * 1024 / 512 = 8388608扇区) */
                *(LBA_t*)buff = SD_DEFAULT_SECTORS;
                result = RES_OK;
            } else {
                result = RES_PARERR;
            }
            break;

        case GET_SECTOR_SIZE:
            /* 获取扇区大小 */
            if (buff != NULL) {
                *(WORD*)buff = SD_SECTOR_SIZE;
                result = RES_OK;
            } else {
                result = RES_PARERR;
            }
            break;

        case GET_BLOCK_SIZE:
            /* 获取擦除块大小(扇区数) */
            if (buff != NULL) {
                *(DWORD*)buff = 1;  /* SD卡支持单扇区擦除 */
                result = RES_OK;
            } else {
                result = RES_PARERR;
            }
            break;

        case CTRL_TRIM:
            /* 通知未使用的扇区(可选实现) */
            result = RES_OK;  /* SD卡通常不需要特殊TRIM处理 */
            break;

        /* MMC/SDC特定命令 */
        case MMC_GET_TYPE:
            /* 获取卡类型 */
            if (buff != NULL) {
                *(BYTE*)buff = 0;  /* 0:MMC, 1:SDC, 2:Block addressing */
                result = RES_OK;
            } else {
                result = RES_PARERR;
            }
            break;

        case MMC_GET_CSD:
            /* 获取CSD寄存器 */
            if (buff != NULL) {
                /* 这里应该调用SD卡驱动函数读取CSD */
                result = RES_ERROR;  /* 暂未实现 */
            } else {
                result = RES_PARERR;
            }
            break;

        case MMC_GET_CID:
            /* 获取CID寄存器 */
            if (buff != NULL) {
                /* 这里应该调用SD卡驱动函数读取CID */
                result = RES_ERROR;  /* 暂未实现 */
            } else {
                result = RES_PARERR;
            }
            break;

        case MMC_GET_OCR:
            /* 获取OCR寄存器 */
            if (buff != NULL) {
                /* 这里应该调用SD卡驱动函数读取OCR */
                result = RES_ERROR;  /* 暂未实现 */
            } else {
                result = RES_PARERR;
            }
            break;

        case MMC_GET_SDSTAT:
            /* 获取SD状态 */
            if (buff != NULL) {
                /* 这里应该调用SD卡驱动函数读取SD状态 */
                result = RES_ERROR;  /* 暂未实现 */
            } else {
                result = RES_PARERR;
            }
            break;

        default:
            result = RES_PARERR;
            break;
        }
        return result;

    default:
        /* 不支持的驱动器 */
        break;
    }

    return RES_PARERR;
}

/* ========================================================================== */
/*                             时间戳函数实现                                */
/* ========================================================================== */

/**
 * @brief 获取当前时间用于FatFs文件时间戳
 * @return DWORD 打包的时间戳，格式符合FAT文件系统要求
 * 
 * @details 返回值的位字段格式:
 *          - bit31:25: 年份 (0..127, 表示1980..2107年)
 *          - bit24:21: 月份 (1..12)
 *          - bit20:16: 日期 (1..31)
 *          - bit15:11: 小时 (0..23)
 *          - bit10:5:  分钟 (0..59)
 *          - bit4:0:   秒/2 (0..29, 表示0..58秒，偶数秒)
 * 
 * @note 实现说明:
 *       - 如果系统有RTC(实时时钟)，应该读取实际时间
 *       - 如果没有RTC，可以返回固定的时间戳
 *       - 此函数在文件创建、修改时被FatFs调用
 * 
 * @warning 时间戳格式必须严格按照FAT文件系统规范
 * 
 * @example
 * @code
 * // 表示2024年1月1日 12:00:00的时间戳
 * DWORD timestamp = ((2024-1980) << 25) | (1 << 21) | (1 << 16) | (12 << 11) | (0 << 5) | (0 >> 1);
 * @endcode
 */
DWORD get_fattime(void)
{
    /* TODO: 如果系统有RTC，应该在这里读取实际时间 */
    /* 示例代码：
     * struct tm current_time;
     * if (rtc_get_time(&current_time) == SUCCESS) {
     *     return ((DWORD)(current_time.tm_year + 1900 - 1980) << 25)
     *          | ((DWORD)(current_time.tm_mon + 1) << 21)
     *          | ((DWORD)current_time.tm_mday << 16)
     *          | ((DWORD)current_time.tm_hour << 11)
     *          | ((DWORD)current_time.tm_min << 5)
     *          | ((DWORD)current_time.tm_sec >> 1);
     * }
     */
    
    /* 如果没有实时时钟，返回固定时间戳 */
    /* 示例：2024年1月1日 12:00:00 */
    return ((DWORD)(2024 - 1980) << 25)    /* 年份: 2024 */
         | ((DWORD)1 << 21)                /* 月份: 1月 */
         | ((DWORD)1 << 16)                /* 日期: 1日 */
         | ((DWORD)12 << 11)               /* 小时: 12时 */
         | ((DWORD)0 << 5)                 /* 分钟: 0分 */
         | ((DWORD)0 >> 1);                /* 秒: 0秒 */
}

