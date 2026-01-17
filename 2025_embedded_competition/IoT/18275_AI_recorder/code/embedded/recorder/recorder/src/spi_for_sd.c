/**
 * @file spi_for_sd.c
 * @brief SD卡SPI通信接口实现文件
 * @details 实现SD卡与主控芯片之间的SPI通信功能，包括：
 *          - SPI引脚初始化和配置
 *          - SPI控制器参数设置
 *          - 数据发送、接收和全双工传输
 *          - 片选信号控制
 *          - 动态频率调整
 * @author SDK Team
 * @date 2024
 * @version 1.0
 */

/* ========================================================================== */
/*                             头文件包含                                    */
/* ========================================================================== */
#include "spi_for_sd.h"
#include "log.h"

/* ========================================================================== */
/*                             SPI初始化函数实现                             */
/* ========================================================================== */

/**
 * @brief 初始化SPI引脚配置
 * @details 配置SPI时钟、数据输入/输出和片选引脚的功能模式：
 *          - 初始化引脚控制和GPIO模块
 *          - 设置CS引脚为GPIO输出模式并置高(未选中状态)
 *          - 配置CLK、DI、DO引脚为SPI功能模式
 * @note 此函数必须在SPI控制器初始化之前调用
 */
void spi_pin_init(void)
{
    LOG_INFO("========================================");
    LOG_INFO("  Function: spi_pin_init");
    LOG_INFO("========================================");
    
    /* 初始化底层引脚控制模块 */
    uapi_pin_init();  /*!< 初始化引脚控制模块 */
    uapi_gpio_init(); /*!< 初始化GPIO模块 */

    /* 配置CS(片选)引脚为GPIO输出模式，默认置高(SD卡未选中状态) */
    uapi_gpio_set_dir(SPI_CS_PIN, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(SPI_CS_PIN, GPIO_LEVEL_HIGH);

    /* 配置SPI功能引脚：CLK(时钟)、DI(MISO)、DO(MOSI) */
    uapi_pin_set_mode(SPI_CLK_PIN, SPI_CLK_PIN_MODE);  /*!< 配置SPI时钟引脚 */
    uapi_pin_set_mode(SPI_DI_PIN, SPI_DI_PIN_MODE);    /*!< 配置SPI数据输入引脚(MISO) */
    uapi_pin_set_mode(SPI_DO_PIN, SPI_DO_PIN_MODE);    /*!< 配置SPI数据输出引脚(MOSI) */
    
    LOG_INFO("========================================");
    LOG_INFO("SPI pins configuration complete.");
    LOG_INFO("========================================");
}

/**
 * @brief 初始化SPI控制器
 * @details 配置SPI为主模式，设置通信参数：
 *          - 配置为SPI主模式，支持单个从设备
 *          - 设置SPI模式0(CPOL=0, CPHA=0)
 *          - 配置8位数据帧，全双工传输
 *          - 使用软件控制CS信号
 * @param freq_mhz SPI初始频率提示值(MHz)
 * @return errcode_t 成功返回ERRCODE_SUCC，失败返回相应错误码
 * @note 实际工作频率需要通过spi_set_actual_frequency_hz()函数精确设置
 */
errcode_t spi_init(uint32_t freq_mhz)
{
    LOG_INFO("========================================");
    LOG_INFO("  Function: spi_init_config");
    LOG_INFO("========================================");
    
    /* 初始化SPI配置结构体 */
    spi_attr_t config = {0};
    spi_extra_attr_t ext = {0};

    /* SPI主模式基本配置 */
    config.is_slave = false;                                 /*!< 设置为SPI主模式 */
    config.slave_num = SPI_SLAVE_NUM;                        /*!< 从设备数量(通常为1) */
    config.bus_clk = SPI_CLK_FREQ;                           /*!< SPI总线时钟频率(系统时钟) */
    config.freq_mhz = freq_mhz;                              /*!< 初始频率提示值(MHz) */
    
    /* SPI时序配置(模式0) */
    config.clk_polarity = SPI_CLK_POLARITY;                  /*!< 时钟极性(CPOL=0) */
    config.clk_phase = SPI_CLK_PHASE;                        /*!< 时钟相位(CPHA=0) */
    
    /* SPI数据格式配置 */
    config.frame_format = SPI_FRAME_FORMAT;                  /*!< 帧格式 */
    config.spi_frame_format = HAL_SPI_FRAME_FORMAT_STANDARD; /*!< 标准SPI帧格式 */
    config.frame_size = SPI_FRAME_SIZE;                      /*!< 数据帧大小(8位) */
    config.tmod = HAL_SPI_TRANS_MODE_TXRX;                   /*!< 传输模式：全双工(TX/RX) */
    config.sste = 0;                                         /*!< 软件CS控制：0表示手动CS控制 */

    /* 扩展配置参数 */
    ext.qspi_param.wait_cycles = SPI_WAIT_CYCLES;            /*!< QSPI模式等待周期 */

    /* 初始化SPI控制器 */
    errcode_t ret = uapi_spi_init(SPI_BUS_ID, &config, &ext);
    if (ret != ERRCODE_SUCC)
    {
        LOG_ERROR("SPI master module initialization failed! Error code: %d", ret);
        return ret;
    }
    LOG_INFO("SPI master basic configuration complete (initial freq hint: %u MHz).", freq_mhz);

    /*
     * DMA模式配置(可选)
     * 注意：启用DMA模式可以避免SPI传输超时问题，提高传输效率
     * 当前版本暂时禁用，如需启用请取消注释并确保DMA配置正确
     */
#if 0  /* DMA模式暂时禁用 */
#if defined(CONFIG_SPI_SUPPORT_DMA) && (CONFIG_SPI_SUPPORT_DMA == 1)
    spi_dma_config_t dma_cfg = {
        .src_width = 0,      /*!< 8位数据宽度(0: 1字节) */
        .dest_width = 0,     /*!< 8位数据宽度(0: 1字节) */
        .burst_length = 0,   /*!< 突发长度为1(0: burst长度是1) */
        .priority = 0        /*!< DMA通道优先级(0: 最低优先级) */
    };
    
    ret = uapi_spi_set_dma_mode(SPI_BUS_ID, true, &dma_cfg);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("SPI DMA mode enable failed! Error code: %d", ret);
        return ret;
    }
    LOG_INFO("SPI DMA mode enabled successfully.");
#endif
#endif
    
    LOG_INFO("========================================");
    return ERRCODE_SUCC;
}

/* ========================================================================== */
/*                             SPI数据传输函数实现                           */
/* ========================================================================== */

/**
 * @brief SPI数据发送函数
 * @details 向SD卡发送指定长度的数据：
 *          - 配置发送数据缓冲区和长度
 *          - 调用底层SPI写接口进行数据传输
 *          - 提供详细的调试信息输出
 * @param bus SPI总线标识符
 * @param tx 指向发送数据缓冲区的指针
 * @param len 要发送的数据长度(字节)
 * @param to 超时时间(毫秒)
 * @return errcode_t 成功返回ERRCODE_SUCC，失败返回相应错误码
 * @note 发送过程中会输出调试信息，包括数据内容的十六进制显示
 */
errcode_t spi_transmit(spi_bus_t bus, uint8_t *tx, uint32_t len, uint32_t to)
{
    /* 配置SPI传输数据结构 */
    spi_xfer_data_t x = {0};
    x.tx_buff = tx;     /*!< 设置发送数据缓冲区 */
    x.tx_bytes = len;   /*!< 设置发送数据长度 */
    
    /* 执行SPI数据发送 */
    errcode_t r = uapi_spi_master_write(bus, &x, to);
    
    /* 处理发送结果 */
    if (r == ERRCODE_SUCC)
    {
        LOG_DEBUG("###[SPI TX] Sending data packet, length: %u bytes", len);
        debug_print_bytes("###[TX Data]", tx, len);
    }
    else
    {
        LOG_ERROR("SPI TX failed! Error code: %#x", r);
    }
    
    return r;
}

/**
 * @brief SPI数据接收函数
 * @details 从SD卡接收指定长度的数据：
 *          - 配置接收数据缓冲区和长度
 *          - 调用底层SPI读接口进行数据接收
 *          - 提供详细的调试信息输出
 * @param bus SPI总线标识符
 * @param rx 指向接收数据缓冲区的指针
 * @param len 要接收的数据长度(字节)
 * @param to 超时时间(毫秒)
 * @return errcode_t 成功返回ERRCODE_SUCC，失败返回相应错误码
 * @note 接收过程中会输出调试信息，包括接收数据内容的十六进制显示
 */
errcode_t spi_receive(spi_bus_t bus, uint8_t *rx, uint32_t len, uint32_t to)
{
    /* 配置SPI传输数据结构 */
    spi_xfer_data_t x = {0};
    x.rx_buff = rx;     /*!< 设置接收数据缓冲区 */
    x.rx_bytes = len;   /*!< 设置接收数据长度 */
    
    /* 执行SPI数据接收 */
    errcode_t r = uapi_spi_master_read(bus, &x, to);
    
    /* 处理接收结果 */
    if (r == ERRCODE_SUCC)
    {
        LOG_DEBUG("###[SPI RX] Received data packet, length: %u bytes", len);
        debug_print_bytes("###[RX Data]", rx, len);
    }
    else
    {
        LOG_ERROR("SPI RX failed! Error code: %#x", r);
    }
    
    return r;
}
/**
 * @brief SPI数据双向传输函数(全双工)
 * @details 同时向SD卡发送和接收数据，支持不同的发送和接收长度：
 *          - 配置发送和接收数据缓冲区及各自长度
 *          - 调用底层SPI全双工传输接口
 *          - 提供详细的调试信息输出
 * @param bus SPI总线标识符
 * @param tx 指向发送数据缓冲区的指针
 * @param rx 指向接收数据缓冲区的指针
 * @param txlen 要发送的数据长度(字节)
 * @param rxlen 要接收的数据长度(字节)
 * @param to 超时时间(毫秒)
 * @return errcode_t 成功返回ERRCODE_SUCC，失败返回相应错误码
 * @note 传输过程中会输出调试信息，包括发送和接收数据的十六进制显示
 */
errcode_t spi_transmit_receive(spi_bus_t bus,
                               uint8_t *tx,
                               uint8_t *rx,
                               uint32_t txlen,
                               uint32_t rxlen,
                               uint32_t to)
{
    /* 配置SPI传输数据结构 */
    spi_xfer_data_t x = {0};
    x.tx_buff = tx;      /*!< 设置发送数据缓冲区 */
    x.tx_bytes = txlen;  /*!< 设置发送数据长度 */
    x.rx_buff = rx;      /*!< 设置接收数据缓冲区 */
    x.rx_bytes = rxlen;  /*!< 设置接收数据长度 */
    
    /* 执行SPI全双工数据传输 */
    errcode_t r = uapi_spi_master_writeread(bus, &x, to);
    
    /* 处理传输结果 */
    if (r == ERRCODE_SUCC)
    {
        LOG_DEBUG("###[SPI TXRX] Full-duplex transfer complete - TX: %u bytes, RX: %u bytes", txlen, rxlen);
        debug_print_bytes("###[TX Data]", tx, txlen);
        debug_print_bytes("###[RX Data]", rx, rxlen);
    }
    else
    {
        LOG_ERROR("SPI TXRX failed! Error code: %#x", r);
    }

    return r;
}

/* ========================================================================== */
/*                             SPI控制函数实现                               */
/* ========================================================================== */

/**
 * @brief 拉低CS(片选)引脚
 * @details 将SD卡的片选信号设置为低电平，选中SD卡进行通信：
 *          - 设置CS引脚为低电平
 *          - 使SD卡进入激活状态
 * @note 在开始SPI通信前必须调用此函数选中SD卡
 */
void cs_low(void)
{
    /* 设置CS引脚为低电平，选中SD卡 */
    uapi_gpio_set_val(SPI_CS_PIN, GPIO_LEVEL_LOW);
}

/**
 * @brief 拉高CS(片选)引脚
 * @details 将SD卡的片选信号设置为高电平，取消选中SD卡：
 *          - 设置CS引脚为高电平
 *          - 使SD卡进入非激活状态
 * @note 在完成SPI通信后必须调用此函数取消选中SD卡
 */
void cs_high(void)
{
    /* 设置CS引脚为高电平，取消选中SD卡 */
    uapi_gpio_set_val(SPI_CS_PIN, GPIO_LEVEL_HIGH);
}

/**
 * @brief 设置SPI实际工作频率
 * @details 通过调整波特率分频器动态设置SPI总线工作频率：
 *          - 临时禁用SPI模块以安全修改分频器
 *          - 计算合适的分频器值(必须为偶数，范围2-65534)
 *          - 设置波特率分频器寄存器
 *          - 重新启用SPI模块并验证设置结果
 * @param target_freq_hz 目标工作频率(Hz)
 * @return errcode_t 成功返回ERRCODE_SUCC，失败返回相应错误码
 * @note 频率设置会影响SD卡通信稳定性，建议根据SD卡规格和系统时钟选择合适频率
 */
errcode_t spi_set_actual_frequency_hz(uint32_t target_freq_hz)
{
    LOG_INFO("========================================");
    LOG_INFO("  Function: spi_set_actual_frequency_hz");
    LOG_INFO("========================================");
    
    /* 在修改分频器寄存器之前必须禁用SPI模块 */
    hal_spi_ssienr_set_ssi_en(SPI_BUS_ID, 0);

    /* 计算波特率分频器值(sckdv) */
    /* 根据硬件手册，sckdv必须是偶数，且最小值为2 */
    /* 公式：sckdv = SPI_CLK_FREQ / target_freq_hz */
    uint32_t dv = SPI_CLK_FREQ / target_freq_hz;
    dv = (dv + 1) & ~1;                            /*!< 确保结果为偶数，向上取整以确保频率不高于目标频率 */
    dv = (dv < 2 ? 2 : (dv > 65534 ? 65534 : dv)); /*!< 将分频器值限制在有效范围[2, 65534] */

    /* 设置SPI波特率分频器寄存器 */
    hal_spi_baudr_set_sckdv(SPI_BUS_ID, dv);

    /* 重新启用SPI模块 */
    hal_spi_ssienr_set_ssi_en(SPI_BUS_ID, 1);

    /* 计算并打印实际设置的频率以进行验证 */
#if LOG_LEVEL >= LOG_LEVEL_INFO
    uint32_t actual_freq = SPI_CLK_FREQ / dv;
    LOG_INFO("SPI clock frequency adjusted to %u Hz (divider: %u). Target frequency: %u Hz",
             actual_freq, dv, target_freq_hz);
#else
    LOG_INFO("SPI clock frequency adjusted (divider: %u). Target frequency: %u Hz",
             dv, target_freq_hz);
#endif

    LOG_INFO("========================================");
    return ERRCODE_SUCC;
}