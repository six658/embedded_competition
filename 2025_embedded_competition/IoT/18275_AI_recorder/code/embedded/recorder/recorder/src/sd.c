#include "sd.h"
#include "log.h"

// ============================================================================
// 基础操作函数
// ============================================================================

/****************************************************************************
 * @brief       等待SD卡准备就绪
 * @param       None
 * @return      errcode_t:
 *              - ERRCODE_SUCC: SD卡已准备就绪，可以接收下一个命令
 *              - ERRCODE_FAIL: SPI通信失败或等待超时
 * @note        - 本函数通过持续发送虚拟字节(0xFF)并检查响应，来等待SD卡完成
 *                内部操作并进入空闲状态。
 *              - 在SPI模式下，当SD卡忙碌时(例如正在进行内部写入)，其MISO线
 *                会保持低电平(返回0x00)；当其准备就绪时，会返回0xFF。
 *              - 设置了超时机制(SD_WAIT_READY_TIMEOUT)，以防止在SD卡无响应
 *                时陷入无限等待，从而增强系统的健壮性。
 ****************************************************************************/
errcode_t sd_wait_ready(void)
{
    uint32_t timeout_count = 0;
    uint8_t response;
    errcode_t ret;

    do
    {
        /* ========================================
         * 发送虚拟字节并读取SD卡响应
         * ======================================== */
        uint8_t dummy = SD_DUMMY_BYTE;  // 0xFF虚拟字节，用于时钟同步

        // 通过SPI发送虚拟字节并接收SD卡响应
        ret = spi_transmit_receive(SPI_BUS_ID, &dummy, &response, 1, 1, SD_TIMEOUT_MS);
        if (ret != ERRCODE_SUCC)
        {
            LOG_ERROR("SPI communication failed while waiting for SD card ready");
            return ERRCODE_FAIL;
        }

        /* ========================================
         * 检查SD卡是否准备就绪
         * ======================================== */
        if (response == SD_DUMMY_BYTE)  // 0xFF表示SD卡准备就绪
        {
            LOG_DEBUG("SD card is ready (response: 0x%02X)", response);
            return ERRCODE_SUCC;  // SD卡准备就绪，可以接收命令
        }

        // SD卡仍在忙碌状态(通常返回0x00)，继续等待
        timeout_count++;

    } while (timeout_count < SD_WAIT_READY_TIMEOUT);  // 检查是否超时

    /* ========================================
     * 超时处理
     * ======================================== */
    LOG_ERROR("Timeout waiting for SD card ready (last response: 0x%02X)", response);
    return ERRCODE_FAIL;  // 等待超时，SD卡可能存在问题
}

/****************************************************************************
 * @brief       选择SD卡并等待其准备就绪
 * @param       None
 * @return      errcode_t:
 *              - ERRCODE_SUCC: SD卡已成功选中且准备就绪
 *              - ERRCODE_FAIL: 选择失败（可能是卡忙或通信错误）
 * @note        - 在通过SPI与SD卡通信之前，必须先调用此函数来选中目标卡。
 *              - 函数首先拉低CS引脚以激活SD卡，然后调用 sd_wait_ready() 
 *                来确保卡片已准备好接收命令。
 *              - 包含了自动错误恢复机制：如果等待超时，会自动调用 
 *                sd_deselect() 来释放总线，防止影响其他SPI设备。
 ****************************************************************************/
errcode_t sd_select(void)
{
    /* ========================================
     * 选中SD卡
     * ======================================== */
    cs_low(); // 拉低CS线，激活SD卡

    /* ========================================
     * 等待卡就绪
     * ======================================== */
    if (sd_wait_ready() == ERRCODE_SUCC) {
        LOG_DEBUG("SD card selected and ready");
        return ERRCODE_SUCC; // 成功选中并准备就绪
    }

    /* ========================================
     * 错误处理：若等待超时则取消选择
     * ======================================== */
    sd_deselect(); // 释放总线
    LOG_ERROR("Failed to select SD card - card not ready");
    return ERRCODE_FAIL;
}

/****************************************************************************
 * @brief       取消选择SD卡，释放SPI总线
 * @param       None
 * @return      None
 * @note        - 此函数通过拉高CS引脚来取消对SD卡的选择，使其进入非活动状态。
 *              - 根据SD卡SPI模式规范，取消选择后需要发送至少8个时钟脉冲
 *                (即一个虚拟字节0xFF)，以确保SD卡完全释放MISO线，让其他
 *                设备可以使用SPI总线。
 *              - 通常在一次完整的SD卡操作（如读/写）结束或发生错误后调用。
 ****************************************************************************/
void sd_deselect(void)
{
    /* ========================================
     * 取消选中SD卡
     * ======================================== */
    cs_high(); // 拉高CS线，使SD卡进入非活动状态

    /* ========================================
     * 发送额外时钟以释放总线
     * ======================================== */
    // 发送一个虚拟字节(8个时钟脉冲)确保MISO线被释放
    uint8_t dummy_tx = SD_DUMMY_BYTE;
    uint8_t dummy_rx;
    spi_transmit_receive(SPI_BUS_ID, &dummy_tx, &dummy_rx, 1, 1, SD_TIMEOUT_MS);

    LOG_DEBUG("SD card deselected and SPI bus released");
}

// ============================================================================
// 命令操作函数
// ============================================================================

/****************************************************************************
 * @brief       发送一个基础SD命令并接收R1响应
 * @param[in]   cmd:  要发送的命令索引 (0-63)，如 SD_CMD0。
 * @param[in]   arg:  32位命令参数，其含义由具体命令定义。
 * @param[in]   crc:  7位CRC校验码。对于CMD0和CMD8等关键命令，需提供准确的
 *                    CRC值；若CRC功能禁用，可为任意值。
 * @return      uint8_t: 返回SD卡的R1响应字节。
 *              - 正常响应时，最高位(bit 7)为0。
 *              - 若发生SPI通信错误或等待响应超时，返回0xFF。
 * @note        - 构造一个标准的6字节SD卡命令帧: 
 *                [1B:Start+CMD] [4B:Argument] [1B:CRC+End]。
 *              - 发送命令后，会循环等待直到收到一个有效的R1响应（非0xFF）。
 *              - 包含重试机制以处理卡片短暂忙碌的情况。
 ****************************************************************************/
static uint8_t sd_send_basic_command(uint8_t cmd, uint32_t arg, uint8_t crc)
{
    /* ========================================
     * 1. 构造并发送6字节命令帧
     * ======================================== */
    uint8_t cmd_frame[6] = {
        0x40 | cmd,           // Byte 0: 起始位(01) + 命令索引
        (uint8_t)(arg >> 24), // Byte 1: 参数 [31:24]
        (uint8_t)(arg >> 16), // Byte 2: 参数 [23:16]
        (uint8_t)(arg >> 8),  // Byte 3: 参数 [15:8]
        (uint8_t)(arg),       // Byte 4: 参数 [7:0]
        (crc << 1) | 0x01     // Byte 5: CRC + 结束位(1)
    };
    LOG_INFO("Sending CMD%d, arg=0x%08X, crc=0x%02X", cmd, arg, crc);
    uint8_t dummy_response[6];
    errcode_t ret = spi_transmit_receive(SPI_BUS_ID, cmd_frame, dummy_response, 6, 6, SD_TIMEOUT_MS);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to send command frame, error: %#x", ret);
        return SD_ERROR_RESPONSE;
    }

    /* ========================================
     * 2. 等待并接收R1响应
     * ======================================== */
    uint8_t response;
    uint8_t dummy = SD_DUMMY_BYTE;
    uint32_t retry_count = 0;
    const uint32_t max_retries = 64; // 最大重试次数，防止无限等待

    // 循环读取，直到收到一个非0xFF的有效响应
    do {
        ret = spi_transmit_receive(SPI_BUS_ID, &dummy, &response, 1, 1, SD_TIMEOUT_MS);
        if (ret != ERRCODE_SUCC) {
            LOG_ERROR("Failed to receive response, error: %#x", ret);
            return SD_ERROR_RESPONSE;
        }
        retry_count++;
    } while ((response & SD_RESPONSE_BUSY_BIT) && retry_count < max_retries);

    /* ========================================
     * 3. 检查响应是否超时
     * ======================================== */
    if (retry_count >= max_retries) {
        LOG_ERROR("Timeout waiting for valid response");
        return SD_ERROR_RESPONSE;
    }

    LOG_INFO("R1 response: 0x%02X", response);
    return response;
}

/****************************************************************************
 * @brief       接收一个数据块
 * @param[out]  buffer: 用于存储接收数据的缓冲区指针。
 * @param[in]   length: 要接收的数据字节数。
 * @return      errcode_t:
 *              - ERRCODE_SUCC: 成功接收指定长度的数据块。
 *              - ERRCODE_FAIL: 参数无效、等待数据起始令牌超时或SPI通信失败。
 * @note        - 此函数首先会循环等待SD卡发送数据起始令牌(0xFE)。
 *              - 收到令牌后，接着接收指定长度的数据，并附加2字节的CRC校验码。
 *              - 为了优化性能和避免动态内存分配，函数内部使用了静态缓冲区。
 *                因此，接收的数据总长度(length + 2)不能超过预设的
 *                `SD_STATIC_BUFFER_SIZE`。
 *              - 接收到的CRC值仅用于日志记录，本函数不进行CRC校验。
 ****************************************************************************/
static errcode_t sd_receive_data_block(uint8_t *buffer, uint32_t length)
{
    if (buffer == NULL || length == 0) {
        return ERRCODE_FAIL;
    }

    /* ========================================
     * 1. 等待数据起始令牌 (0xFE)
     * ======================================== */
    uint8_t data_token;
    uint8_t dummy = SD_DUMMY_BYTE;
    uint32_t token_retry = 0;
    const uint32_t max_token_retries = 100;

    do {
        errcode_t ret = spi_transmit_receive(SPI_BUS_ID, &dummy, &data_token, 1, 1, SD_TIMEOUT_MS);
        if (ret != ERRCODE_SUCC) {
            LOG_ERROR("Failed to receive data token, error: %#x", ret);
            return ret;
        }
        token_retry++;
    } while (data_token != SD_DATA_TOKEN && token_retry < max_token_retries);

    if (token_retry >= max_token_retries) {
        LOG_ERROR("Timeout waiting for data token (0xFE)");
        return ERRCODE_FAIL;
    }
    LOG_INFO("Data token received: 0x%02X", data_token);

    /* ========================================
     * 2. 接收数据和CRC
     * ======================================== */
    uint32_t total_length = length + 2; // 数据长度 + 2字节CRC
    if (total_length > SD_STATIC_BUFFER_SIZE) {
        LOG_ERROR("Data length %#x exceeds maximum buffer size %#x", total_length, SD_STATIC_BUFFER_SIZE);
        return ERRCODE_FAIL;
    }

    // 使用静态缓冲区避免动态内存分配
    static uint8_t dummy_tx_buffer[SD_STATIC_BUFFER_SIZE];
    static uint8_t temp_buffer[SD_STATIC_BUFFER_SIZE];
    memset(dummy_tx_buffer, SD_DUMMY_BYTE, total_length);

    errcode_t ret = spi_transmit_receive(SPI_BUS_ID, dummy_tx_buffer, temp_buffer, total_length, total_length, SD_TIMEOUT_MS);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to receive data block with CRC, error: %#x", ret);
        return ret;
    }

    /* ========================================
     * 3. 复制数据并记录CRC
     * ======================================== */
    memcpy(buffer, temp_buffer, length);

    // 提取CRC字节用于日志记录 (不进行校验)
    uint8_t crc_bytes[2] __attribute__((unused)) = {temp_buffer[length], temp_buffer[length + 1]};
    LOG_INFO("CRC bytes: 0x%02X 0x%02X", crc_bytes[0], crc_bytes[1]);

    return ERRCODE_SUCC;
}

/****************************************************************************
 * @brief       接收一个扩展响应 (如R3, R7)
 * @param[out]  buffer: 用于存储响应数据的缓冲区指针。
 * @param[in]   length: 要接收的响应字节数。
 * @return      errcode_t:
 *              - ERRCODE_SUCC: 成功接收响应或无需接收额外数据。
 *              - ERRCODE_FAIL: 响应长度超出限制或SPI通信失败。
 * @note        - 本函数用于接收跟在R1响应之后的多字节响应数据。
 *              - 如果 `length` 为0，函数将直接返回成功，不执行任何操作。
 *              - 为了安全和效率，响应长度被限制在 `SD_MAX_RESPONSE_SIZE` 以内，
 *                并使用静态缓冲区进行数据接收。
 ****************************************************************************/
static errcode_t sd_receive_extended_response(uint8_t *buffer, uint32_t length)
{
    if (buffer == NULL || length == 0) {
        return ERRCODE_SUCC; // 无需接收额外数据
    }

    /* ========================================
     * 1. 校验响应长度
     * ======================================== */
    if (length > SD_MAX_RESPONSE_SIZE) {
        LOG_ERROR("Response length %d exceeds maximum response size %d", length, SD_MAX_RESPONSE_SIZE);
        return ERRCODE_FAIL;
    }

    /* ========================================
     * 2. 接收响应数据
     * ======================================== */
    // 使用静态缓冲区避免动态内存分配
    static uint8_t dummy_tx_buffer[SD_MAX_RESPONSE_SIZE];
    memset(dummy_tx_buffer, SD_DUMMY_BYTE, length);

    errcode_t ret = spi_transmit_receive(SPI_BUS_ID, dummy_tx_buffer, buffer, length, length, SD_TIMEOUT_MS);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to receive extended response, error: %#x", ret);
        return ret;
    }

    return ERRCODE_SUCC;
}

/****************************************************************************
 * @brief       发送SD命令并处理其完整响应 (主命令函数)
 * @param[in]   cmd:          要发送的命令索引 (0-63)。
 * @param[in]   arg:          32位命令参数。
 * @param[in]   crc:          7位CRC校验码。
 * @param[out]  response:     用于存储完整响应的缓冲区指针。
 * @param[in]   response_len: 期望接收的响应总长度(字节)。
 * @return      errcode_t:
 *              - ERRCODE_SUCC: 命令成功发送且响应成功接收。
 *              - ERRCODE_FAIL: 参数无效、发送失败或接收响应失败。
 * @note        - 这是一个高级封装函数，管理了从选中SD卡到取消选择的完整流程。
 *              - 首先调用 `sd_send_basic_command` 发送命令并获取R1响应。
 *              - 根据 `response_len` 和命令类型，自动判断并调用相应的函数
 *                来接收数据块 (如CMD9/10) 或扩展响应 (如R3/R7)。
 *              - 操作完成后，无论成功与否，都会调用 `sd_deselect` 来释放总线。
 ****************************************************************************/
errcode_t sd_send_command(uint8_t cmd, uint32_t arg, uint8_t crc, uint8_t *response, uint32_t response_len)
{
    LOG_INFO_DOUBLE_SEP();
    LOG_INFO("Executing sd_send_command: CMD%d", cmd);

    if (response == NULL || response_len == 0) {
        LOG_ERROR("Invalid response buffer or length");
        return ERRCODE_FAIL;
    }

    /* ========================================
     * 1. 选中SD卡并发送基础命令
     * ======================================== */
    sd_select();
    uint8_t r1_response = sd_send_basic_command(cmd, arg, crc);
    if (r1_response == SD_ERROR_RESPONSE) {
        sd_deselect();
        return ERRCODE_FAIL;
    }
    response[0] = r1_response;

    /* ========================================
     * 2. 处理多字节响应或数据块
     * ======================================== */
    errcode_t ret = ERRCODE_SUCC;
    if (response_len > 1) {
        if (response_len == 17 && (cmd == 9 || cmd == 10)) {
            // CMD9/CMD10 (CSD/CID) 需要接收16字节数据块
            ret = sd_receive_data_block(&response[1], 16);
        } else {
            // 其他多字节响应 (如R3/R7)
            ret = sd_receive_extended_response(&response[1], response_len - 1);
        }

        if (ret == ERRCODE_SUCC) {
            recorder_info_print_bytes("Full command response", response, response_len);
        }
    }

    /* ========================================
     * 3. 取消选中SD卡并返回结果
     * ======================================== */
    sd_deselect();
    LOG_INFO("sd_send_command: CMD%d finished", cmd);
    LOG_INFO_DOUBLE_SEP();
    return ret;
}

/****************************************************************************
 * @brief       发送 CMD0 (GO_IDLE_STATE) 命令，将SD卡复位至空闲状态。
 * @param       None
 * @return      errcode_t:
 *              - ERRCODE_SUCC: 命令成功发送且卡已进入空闲状态。
 *              - ERRCODE_FAIL: 发送唤醒时钟或命令失败。
 * @note        - 这是SD卡初始化的关键第一步。
 *              - 在发送CMD0之前，规范要求先发送至少74个SPI时钟脉冲来唤醒卡片，
 *                同时确保CS线为高电平。本函数通过发送10个虚拟字节(80个时钟)
 *                来满足此要求。
 *              - CMD0的参数和CRC值都是固定的。
 ****************************************************************************/
errcode_t sd_send_cmd0(void)
{
    LOG_INFO_DOUBLE_SEP();
    LOG_INFO("Executing sd_send_cmd0: Resetting SD card");

    /* ========================================
     * 1. 发送唤醒时钟 (至少74个脉冲)
     * ======================================== */
    LOG_INFO("Sending wake-up clock pulses...");
    sd_deselect(); // 确保CS为高电平

    // 发送10个虚拟字节 (80个时钟脉冲) 来唤醒卡
    uint8_t dummy_data[10];
    memset(dummy_data, SD_DUMMY_BYTE, sizeof(dummy_data));
    uint8_t dummy_response[10];
    errcode_t ret = spi_transmit_receive(SPI_BUS_ID, dummy_data, dummy_response, 10, 10, 50000);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to send wake-up pulse, error: %#x", ret);
        return ret;
    }

    /* ========================================
     * 2. 发送 CMD0 命令
     * ======================================== */
    uint8_t response;
    ret = sd_send_command(SD_CMD0, SD_CMD0_ARG, SD_CMD0_CRC, &response, 1);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to send CMD0, error: %#x", ret);
        return ret;
    }

    /* ========================================
     * 3. 校验响应结果
     * ======================================== */
    if (response == SD_R1_IDLE_STATE) {
        LOG_INFO("CMD0 successful: SD card is in idle state (R1=0x%02X)", response);
    } else {
        LOG_INFO("CMD0 response unexpected: R1=0x%02X (expected 0x01)", response);
        // 注意：某些卡在第一次尝试时可能不会立即返回0x01，这可能是正常的。
    }

    LOG_INFO_DOUBLE_SEP();
    return ERRCODE_SUCC;
}

/****************************************************************************
 * @brief       发送 CMD8 (SEND_IF_COND) 命令，用于验证SD卡版本和电压范围。
 * @param[in]   voltage_range: 电压范围标识，通常为0x01 (2.7-3.6V)。
 * @param[in]   check_pattern: 一个由主机发送的8位检查模式，卡会原样返回。
 * @param[out]  response:      用于存储5字节R7响应的缓冲区指针。
 * @return      errcode_t:
 *              - ERRCODE_SUCC: 命令成功发送且响应有效。
 *              - ERRCODE_FAIL: 参数无效或命令发送失败。
 * @note        - 此命令是识别SDHC/SDXC卡的关键步骤。
 *              - 如果卡不支持此命令（如SDSC卡），它将不会响应，导致超时。
 *              - 成功的R7响应包含R1响应，后跟4字节的扩展数据，其中包括
 *                卡回显的电压范围和检查模式。
 ****************************************************************************/
errcode_t sd_send_cmd8(uint8_t voltage_range, uint8_t check_pattern, uint8_t *response)
{
    LOG_INFO_DOUBLE_SEP();
    LOG_INFO("Executing sd_send_cmd8: Checking card version and voltage");

    if (response == NULL) {
        LOG_ERROR("Invalid response buffer for CMD8");
        return ERRCODE_FAIL;
    }

    /* ========================================
     * 1. 构造CMD8参数并发送命令
     * ======================================== */
    // 参数格式: [31:12]保留位, [11:8]电压范围, [7:0]检查模式
    uint32_t cmd8_arg = ((uint32_t)voltage_range << 8) | check_pattern;

    LOG_INFO("Sending CMD8 with voltage_range=0x%02X, check_pattern=0x%02X",
             voltage_range, check_pattern);

    /* ========================================
     * 2. 发送 CMD8 命令
     * ======================================== */
    // 根据参数选择合适的CRC值
    uint8_t crc = (cmd8_arg == SD_CMD8_STD_ARG) ? SD_CMD8_CRC : SD_GENERIC_CRC;
    errcode_t ret = sd_send_command(SD_CMD8, cmd8_arg, crc, response, 5);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to send CMD8, error: %#x", ret);
        return ret;
    }

    /* ========================================
     * 3. 分析R1响应状态
     * ======================================== */
    uint8_t r1_response = response[0];
    if (r1_response & SD_R1_ILLEGAL_COMMAND) {
        LOG_INFO("CMD8 not supported - this is likely an SD v1.x card (R1=0x%02X)", r1_response);
        return ERRCODE_SUCC; // SD v1.x卡不支持CMD8，这是正常的
    }

    if (r1_response != SD_R1_IDLE_STATE) {
        LOG_ERROR("CMD8 failed with unexpected R1 response: 0x%02X", r1_response);
        return ERRCODE_FAIL;
    }

    /* ========================================
     * 4. 解析R7响应数据
     * ======================================== */
    // R7响应格式：[R1][32位响应数据]
    // 32位响应数据格式：[保留位31:12][电压范围11:8][检查模式7:0]
    uint32_t r7_data __attribute__((unused)) = ((uint32_t)response[1] << 24) |
                                               ((uint32_t)response[2] << 16) |
                                               ((uint32_t)response[3] << 8) |
                                               response[4];

    // 从R7响应中提取电压范围和检查模式
    uint8_t returned_voltage = response[3] & SD_VOLTAGE_CHECK_MASK;
    uint8_t returned_pattern = response[4];

    LOG_INFO("CMD8 R7 response: 0x%08X", r7_data);
    LOG_INFO("Returned voltage range: 0x%02X, pattern: 0x%02X",
             returned_voltage, returned_pattern);

    /* ========================================
     * 5. 验证响应数据
     * ======================================== */
    // 验证检查模式是否匹配
    if (returned_pattern != check_pattern) {
        LOG_ERROR("CMD8 check pattern mismatch: sent=0x%02X, received=0x%02X",
                  check_pattern, returned_pattern);
        return ERRCODE_FAIL;
    }

    // 验证电压范围 (某些卡可能返回0x00表示支持所有电压范围)
    if (returned_voltage != voltage_range && returned_voltage != SD_SUCCESS_RESPONSE) {
        LOG_INFO("CMD8 voltage range mismatch: sent=0x%02X, received=0x%02X",
                 voltage_range, returned_voltage);
        LOG_INFO("Continuing initialization - some cards return 0x00 for voltage range");
    }

    LOG_INFO("CMD8 successful: SD v2.0+ card detected with compatible voltage range");
    LOG_INFO_DOUBLE_SEP();
    return ERRCODE_SUCC;
}

/****************************************************************************
 * @brief       发送SD卡CMD55命令（应用特定命令前缀）
 * @param       无
 * @return      errcode_t:
 *              - ERRCODE_SUCC: 命令成功发送且响应正常。
 *              - ERRCODE_FAIL: 发送失败或响应异常。
 * @note        - CMD55必须在所有ACMD命令之前发送，用于告知SD卡下一个命令是应用特定命令。
 *              - 此函数会检查R1响应状态，确保SD卡准备好接收ACMD命令。
 *              - 成功执行后，SD卡将进入应用特定命令模式，可以接收ACMD命令。
 ****************************************************************************/
errcode_t sd_send_cmd55(void) {
    LOG_INFO("========================================");
    LOG_INFO("  Function: sd_send_cmd55");
    LOG_INFO("========================================");

    uint8_t response;
    errcode_t ret;

    /* ========================================
     * 1. 发送CMD55命令
     * ======================================== */
    // CMD55: 命令索引=55, 参数=0x00000000, CRC=0x00 (通常不需要CRC)
    ret = sd_send_command(SD_CMD55, SD_CMD55_ARG, SD_GENERIC_CRC, &response, 1);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to send CMD55, error: %#x", ret);
        return ret;
    }

    /* ========================================
     * 2. 检查响应状态
     * ======================================== */
    if (response & SD_R1_ILLEGAL_COMMAND) {
        LOG_ERROR("CMD55 not supported (R1=0x%02X)", response);
        return ERRCODE_FAIL;
    }

    /* ========================================
     * 3. 分析响应结果
     * ======================================== */
    if (response == SD_R1_IDLE_STATE) {
        LOG_INFO("CMD55 successful: Ready for ACMD command (R1=0x%02X)", response);
    } else {
        LOG_INFO("CMD55 response: R1=0x%02X", response);
    }

    LOG_INFO("========================================");
    return ERRCODE_SUCC;
}

/****************************************************************************
 * @brief       发送SD卡ACMD41命令（SD卡初始化命令）
 * @param[in]   hcs:      主机容量支持位（1=支持SDHC/SDXC，0=仅支持SDSC）。
 * @param[out]  response: 响应缓冲区指针，至少1字节用于存储R1响应。
 * @return      errcode_t:
 *              - ERRCODE_SUCC: 命令成功发送且响应正常。
 *              - ERRCODE_FAIL: 参数无效、发送失败或响应异常。
 * @note        - 用于启动SD卡的初始化过程，必须在CMD55之后发送。
 *              - 此函数会构造ACMD41参数，包含HCS位和电压范围信息。
 *              - 成功执行后，SD卡将完成或继续初始化过程。
 ****************************************************************************/
errcode_t sd_send_acmd41(uint8_t hcs, uint8_t *response) {
    LOG_INFO("========================================");
    LOG_INFO("  Function: sd_send_acmd41");
    LOG_INFO("========================================");

    /* ========================================
     * 1. 参数验证
     * ======================================== */
    if (response == NULL) {
        LOG_ERROR("Invalid response buffer");
        return ERRCODE_FAIL;
    }

    /* ========================================
     * 2. 构造ACMD41参数
     * ======================================== */
    // 构造ACMD41的参数
    // 位[31]: 保留位，设为0
    // 位[30]: HCS (Host Capacity Support) - 主机容量支持
    // 位[29:24]: 保留位，设为0
    // 位[23:0]: VDD电压窗口 (通常设为0x00FF8000表示2.7-3.6V)
    uint32_t acmd41_arg = SD_VOLTAGE_RANGE_STD; // 标准电压范围
    if (hcs) {
        acmd41_arg |= SD_HCS_BIT; // 设置HCS位
    }

    LOG_INFO("Sending ACMD41 with HCS=%d, arg=0x%08X", hcs, acmd41_arg);

    /* ========================================
     * 3. 发送ACMD41命令
     * ======================================== */
    errcode_t ret;
    // ACMD41: 命令索引=41, 参数=构造的参数, CRC=0x00 (通常不需要CRC)
    ret = sd_send_command(SD_ACMD41, acmd41_arg, SD_GENERIC_CRC, response, 1);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to send ACMD41, error: %#x", ret);
        return ret;
    }

    /* ========================================
     * 4. 分析R1响应
     * ======================================== */
    uint8_t r1_response = response[0];

    if (r1_response & SD_R1_ILLEGAL_COMMAND) {
        LOG_ERROR("ACMD41 not supported (R1=0x%02X)", r1_response);
        return ERRCODE_FAIL;
    }

    /* ========================================
     * 5. 检查初始化状态
     * ======================================== */
    if (r1_response == SD_SUCCESS_RESPONSE) {
        LOG_INFO("ACMD41 successful: SD card initialization completed (R1=0x%02X)", r1_response);
    } else if (r1_response == SD_R1_IDLE_STATE) {
        LOG_INFO("ACMD41 in progress: SD card still initializing (R1=0x%02X)", r1_response);
    } else {
        LOG_ERROR("ACMD41 failed with unexpected response: R1=0x%02X", r1_response);
        return ERRCODE_FAIL;
    }

    LOG_INFO("========================================");
    return ERRCODE_SUCC;
}

/****************************************************************************
 * @brief       发送SD卡CMD58命令（读取OCR寄存器）
 * @param[out]  response: 响应缓冲区指针，至少5字节用于存储R3响应。
 * @return      errcode_t:
 *              - ERRCODE_SUCC: 命令成功发送且响应正常。
 *              - ERRCODE_FAIL: 参数无效、发送失败或响应异常。
 * @note        - 读取SD卡的操作条件寄存器，获取电压范围和容量信息。
 *              - 响应包含R1状态字节和32位OCR数据。
 *              - 此函数会解析OCR寄存器中的电源状态位和卡容量状态位。
 ****************************************************************************/
errcode_t sd_send_cmd58(uint8_t *response) {
    LOG_INFO("========================================");
    LOG_INFO("  Function: sd_send_cmd58");
    LOG_INFO("========================================");

    /* ========================================
     * 1. 参数验证
     * ======================================== */
    if (response == NULL) {
        LOG_ERROR("Invalid response buffer");
        return ERRCODE_FAIL;
    }

    /* ========================================
     * 2. 发送CMD58命令
     * ======================================== */
    errcode_t ret;
    // CMD58: 命令索引=58, 参数=0x00000000, CRC=0x00 (通常不需要CRC)
    ret = sd_send_command(SD_CMD58, SD_CMD58_ARG, SD_GENERIC_CRC, response, 5);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to send CMD58, error: %#x", ret);
        return ret;
    }

    /* ========================================
     * 3. 分析R3响应
     * ======================================== */
    uint8_t r1_response = response[0];

    if (r1_response & SD_R1_ILLEGAL_COMMAND) {
        LOG_ERROR("CMD58 not supported (R1=0x%02X)", r1_response);
        return ERRCODE_FAIL;
    }

    /* ========================================
     * 4. 提取OCR寄存器值
     * ======================================== */
    // 提取OCR寄存器值（32位，大端序）
    uint32_t ocr = ((uint32_t)response[1] << 24) |
                   ((uint32_t)response[2] << 16) |
                   ((uint32_t)response[3] << 8) |
                   response[4];

    LOG_INFO("CMD58 R3 response: R1=0x%02X, OCR=0x%08X", r1_response, ocr);

    /* ========================================
     * 5. 检查电源状态位
     * ======================================== */
    // 检查电源状态位（bit 31）
    if (ocr & SD_OCR_POWER_UP_BIT) {
        LOG_INFO("Card power up complete");
    } else {
        LOG_INFO("Card still powering up");
    }

    /* ========================================
     * 6. 检查卡容量状态位
     * ======================================== */
    // 检查卡容量状态位（bit 30，仅对SDHC/SDXC有效）
    if (ocr & SD_OCR_CCS_BIT) {
        LOG_INFO("High capacity card (SDHC/SDXC) detected");
    } else {
        LOG_INFO("Standard capacity card (SDSC) detected");
    }

    /* ========================================
     * 7. 检查电压范围支持
     * ======================================== */
    // 检查电压范围支持
    uint32_t voltage_range __attribute__((unused)) = ocr & SD_VOLTAGE_RANGE_STD; // 提取电压窗口位
    LOG_INFO("Supported voltage range: 0x%06X", voltage_range);

    LOG_INFO("CMD58 successful: OCR register read completed");
    LOG_INFO("========================================");
    return ERRCODE_SUCC;
}

/****************************************************************************
 * @brief       解析CSD寄存器数据
 * @param[in]   csd_data: CSD数据缓冲区指针，包含16字节纯CSD数据。
 * @return      errcode_t:
 *              - ERRCODE_SUCC: 解析成功。
 *              - ERRCODE_FAIL: 参数无效或解析失败。
 * @note        - 解析SD卡配置数据寄存器，获取容量、速度等信息。
 *              - CSD结构版本不同，解析方法也不同（Version 1.0用于SDSC，Version 2.0用于SDHC/SDXC）。
 *              - 此函数会自动识别CSD版本并采用相应的解析算法。
 ****************************************************************************/
errcode_t sd_parse_csd_data(uint8_t *csd_data) {
    /* ========================================
     * 1. 参数验证
     * ======================================== */
    if (csd_data == NULL) {
        LOG_ERROR("Invalid CSD data buffer");
        return ERRCODE_FAIL;
    }

    /* ========================================
     * 2. 解析CSD结构版本
     * ======================================== */
    // CSD结构版本（位126-127）
    uint8_t csd_structure = (csd_data[0] >> SD_CSD_STRUCTURE_SHIFT) & SD_CSD_STRUCTURE_MASK;
    LOG_INFO("CSD Structure Version: %d", csd_structure);

    /* ========================================
     * 3. 根据版本解析容量信息
     * ======================================== */
    if (csd_structure == 0) {
        // CSD Version 1.0 (SDSC)
        LOG_INFO("CSD Version 1.0 (SDSC card)");

        // 提取容量信息
        uint16_t c_size = ((csd_data[6] & SD_CSD_V1_C_SIZE_MASK_H) << SD_CSD_V1_C_SIZE_SHIFT_H) | 
                          (csd_data[7] << SD_CSD_V1_C_SIZE_SHIFT_L) | 
                          ((csd_data[8] >> 6) & SD_CSD_V1_C_SIZE_MASK_L);
        uint8_t c_size_mult = ((csd_data[9] & SD_CSD_V1_C_SIZE_MULT_MASK_H) << SD_CSD_V1_C_SIZE_MULT_SHIFT) | 
                              ((csd_data[10] >> 7) & SD_CSD_V1_C_SIZE_MULT_MASK_L);
        uint8_t read_bl_len = csd_data[5] & SD_CSD_READ_BL_LEN_MASK;

        uint32_t block_len = 1 << read_bl_len;
        uint32_t mult = 1 << (c_size_mult + 2);
        uint32_t blocknr = (c_size + 1) * mult;
        uint32_t capacity __attribute__((unused)) = blocknr * block_len;

        LOG_INFO("Card capacity: %u bytes", capacity);
        LOG_INFO("Card capacity: %u MB", capacity / (1024 * 1024));
    } else if (csd_structure == 1) {
        // CSD Version 2.0 (SDHC/SDXC)
        LOG_INFO("CSD Version 2.0 (SDHC/SDXC card)");

        // 提取容量信息
        uint32_t c_size = ((csd_data[7] & SD_CSD_V2_C_SIZE_MASK) << SD_CSD_V2_C_SIZE_SHIFT) | 
                          (csd_data[8] << 8) | 
                          csd_data[9];
        uint64_t capacity __attribute__((unused)) = (uint64_t)(c_size + 1) * 512 * 1024;

        LOG_INFO("Card capacity: %u bytes", (uint32_t)capacity);
        LOG_INFO("Card capacity: %u MB", (uint32_t)capacity / (1024 * 1024));
    } else {
        LOG_ERROR("Unknown CSD structure version: %d", csd_structure);
        return ERRCODE_FAIL;
    }

    /* ========================================
     * 4. 提取传输速度信息
     * ======================================== */
    uint8_t taac __attribute__((unused)) = csd_data[1];
    uint8_t nsac __attribute__((unused)) = csd_data[2];
    uint8_t tran_speed __attribute__((unused)) = csd_data[3];

    LOG_INFO("Data access time: TAAC=0x%02X, NSAC=0x%02X", taac, nsac);
    LOG_INFO("Max data transfer rate: 0x%02X", tran_speed);

    /* ========================================
     * 5. 检查写保护状态
     * ======================================== */
    uint8_t wp_grp_enable = (csd_data[12] >> SD_CSD_WP_GRP_SHIFT) & SD_CSD_WP_GRP_ENABLE_MASK;
    uint8_t perm_write_protect = (csd_data[14] >> SD_CSD_PERM_WP_SHIFT) & SD_CSD_PERM_WP_MASK;
    uint8_t tmp_write_protect = (csd_data[14] >> SD_CSD_TMP_WP_SHIFT) & SD_CSD_TMP_WP_MASK;

    if (perm_write_protect) {
        LOG_INFO("Card is permanently write protected");
    }
    if (tmp_write_protect) {
        LOG_INFO("Card is temporarily write protected");
    }
    if (wp_grp_enable) {
        LOG_INFO("Write protect group is enabled");
    }

    return ERRCODE_SUCC;
}

/****************************************************************************
 * @brief       发送SD卡CMD9命令（读取CSD寄存器）
 * @param[out]  response: 响应缓冲区指针，至少17字节用于存储R2响应。
 * @return      errcode_t:
 *              - ERRCODE_SUCC: 命令成功发送且响应正常。
 *              - ERRCODE_FAIL: 参数无效、发送失败或响应异常。
 * @note        - 读取SD卡配置数据寄存器，获取卡的配置信息。
 *              - 返回R2响应，包含16字节CSD数据。
 *              - 此函数会自动处理响应数据，将CSD数据复制到响应缓冲区。
 ****************************************************************************/
errcode_t sd_send_cmd9(uint8_t *response) {
    LOG_INFO("========================================");
    LOG_INFO("  Function: sd_send_cmd9");
    LOG_INFO("========================================");

    /* ========================================
     * 1. 参数验证
     * ======================================== */
    if (response == NULL) {
        LOG_ERROR("Invalid response buffer");
        return ERRCODE_FAIL;
    }

    /* ========================================
     * 2. 发送CMD9命令
     * ======================================== */
    errcode_t ret;
    uint8_t cmd9_response[17]; // 17字节内部缓冲区

    // CMD9: 命令索引=9, 参数=0x00000000, CRC=0x00 (通常不需要CRC)
    ret = sd_send_command(SD_CMD9, SD_CMD9_ARG, SD_GENERIC_CRC, cmd9_response, 17);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to send CMD9, error: %#x", ret);
        return ret;
    }

    /* ========================================
     * 3. 处理响应数据
     * ======================================== */
    // 将第2到第17个字节（16字节CSD数据）复制到响应缓冲区
    memcpy(response, &cmd9_response[1], 16);

    /* ========================================
     * 4. 检查R2响应状态
     * ======================================== */
    // 检查R2响应的第一个字节（R1部分）
    uint8_t r1_response = cmd9_response[0];

    if (r1_response & SD_R1_ILLEGAL_COMMAND) {
        LOG_ERROR("CMD9 not supported (R1=0x%02X)", r1_response);
        return ERRCODE_FAIL;
    }

    LOG_INFO("CMD9 R2 response: R1=0x%02X", r1_response);

    LOG_INFO("CMD9 successful: CSD register read completed");
    LOG_INFO("========================================");
    return ERRCODE_SUCC;
}

/****************************************************************************
 * @brief       解析CID寄存器数据
 * @param[in]   cid_data: CID数据缓冲区指针，包含16字节纯CID数据。
 * @return      errcode_t:
 *              - ERRCODE_SUCC: 解析成功。
 *              - ERRCODE_FAIL: 参数无效或解析失败。
 * @note        - 解析SD卡标识数据寄存器，获取制造商、产品名称、序列号等信息。
 *              - 此函数会解析制造商ID、OEM ID、产品名称、版本、序列号和制造日期。
 *              - 解析结果通过日志输出显示。
 ****************************************************************************/
errcode_t sd_parse_cid_data(uint8_t *cid_data)
{
    /* ========================================
     * 1. 参数验证
     * ======================================== */
    if (cid_data == NULL) {
        LOG_ERROR("Invalid CID data buffer");
        return ERRCODE_FAIL;
    }

    /* ========================================
     * 2. 解析制造商信息
     * ======================================== */
    // 制造商ID（位120-127）
    uint8_t mid = cid_data[0];
    LOG_INFO("Manufacturer ID: 0x%02X", mid);

    // OEM/应用ID（位104-119）
    uint16_t oid = (cid_data[1] << 8) | cid_data[2];
    uint8_t oid_char1 = (oid >> 8) & SD_CID_OEM_ID_MASK;
    uint8_t oid_char2 = oid & SD_CID_OEM_ID_MASK;

    // 确保OEM ID字符是可打印的ASCII字符
    char oid_str1 __attribute__((unused)) = (oid_char1 >= SD_ASCII_PRINTABLE_MIN && oid_char1 <= SD_ASCII_PRINTABLE_MAX) ? oid_char1 : '?';
    char oid_str2 __attribute__((unused)) = (oid_char2 >= SD_ASCII_PRINTABLE_MIN && oid_char2 <= SD_ASCII_PRINTABLE_MAX) ? oid_char2 : '?';

    LOG_INFO("OEM/Application ID: 0x%04X (%c%c)", oid, oid_str1, oid_str2);

    /* ========================================
     * 3. 解析产品信息
     * ======================================== */
    // 产品名称（位64-103，5个ASCII字符）
    char product_name[6] __attribute__((unused));
    for (int i = 0; i < 5; i++) {
        uint8_t ch = cid_data[3 + i];
        // 确保字符是可打印的ASCII字符，否则用'?'替代
        if (ch >= SD_ASCII_PRINTABLE_MIN && ch <= SD_ASCII_PRINTABLE_MAX) {
            product_name[i] = ch;
        } else {
            product_name[i] = '?';
        }
    }
    product_name[5] = '\0';
    LOG_INFO("Product Name: %s", product_name);

    // 产品版本（位56-63）
    uint8_t prv = cid_data[8];
    uint8_t prv_major __attribute__((unused)) = (prv >> SD_CID_PRV_MAJOR_SHIFT) & SD_CID_PRV_MAJOR_MASK;
    uint8_t prv_minor __attribute__((unused)) = prv & SD_CID_PRV_MINOR_MASK;
    LOG_INFO("Product Revision: %d.%d", prv_major, prv_minor);

    // 产品序列号（位24-55）
    uint32_t psn __attribute__((unused)) = (cid_data[9] << 24) | (cid_data[10] << 16) |
                                           (cid_data[11] << 8) | cid_data[12];
    LOG_INFO("Product Serial Number: 0x%08X", psn);

    /* ========================================
     * 4. 解析制造日期
     * ======================================== */
    // MDT字段格式：年份(8位，从2000年开始偏移) + 月份(4位)
    uint16_t mdt = ((cid_data[13] & SD_CID_MDT_MONTH_MASK) << 8) | cid_data[14];
    uint8_t mdt_month = mdt & SD_CID_MDT_MONTH_MASK;                                 // 低4位为月份
    uint8_t mdt_year_offset = (mdt >> SD_CID_MDT_YEAR_SHIFT) & SD_CID_MDT_YEAR_MASK; // 高8位为年份偏移
    uint16_t mdt_year __attribute__((unused)) = 2000 + mdt_year_offset;

    // 验证月份有效性
    if (mdt_month < 1 || mdt_month > 12) {
        LOG_INFO("Manufacturing Date: Invalid month (%02u), raw MDT=0x%04X", mdt_month, mdt);
    } else {
        LOG_INFO("Manufacturing Date: %02u/%04u", mdt_month, mdt_year);
    }

    /* ========================================
     * 5. 解析CRC校验和制造商信息
     * ======================================== */
    // CRC7校验（位1-7）
    uint8_t crc __attribute__((unused)) = (cid_data[15] >> SD_CID_CRC_SHIFT) & SD_CID_CRC_MASK;
    LOG_INFO("CRC7 Checksum: 0x%02X", crc);

    // 根据制造商ID提供一些常见的制造商信息
    const char *manufacturer __attribute__((unused)) = "Unknown";
    switch (mid) {
    case SD_MFG_ID_PANASONIC:
        manufacturer = "Panasonic";
        break;
    case SD_MFG_ID_TOSHIBA:
        manufacturer = "Toshiba";
        break;
    case SD_MFG_ID_SANDISK:
        manufacturer = "SanDisk";
        break;
    case SD_MFG_ID_RITEK:
        manufacturer = "Ritek";
        break;
    case SD_MFG_ID_GENERIC_OEM:
        manufacturer = "Generic/OEM";
        break;
    case SD_MFG_ID_KINGMAX:
        manufacturer = "Kingmax";
        break;
    case SD_MFG_ID_SAMSUNG:
        manufacturer = "Samsung";
        break;
    case SD_MFG_ID_TRANSCEND:
        manufacturer = "Transcend";
        break;
    case SD_MFG_ID_CORSAIR:
        manufacturer = "Corsair";
        break;
    case SD_MFG_ID_PHISON:
        manufacturer = "Phison";
        break;
    case SD_MFG_ID_LEXAR:
        manufacturer = "Lexar";
        break;
    case SD_MFG_ID_KINGSTON:
        manufacturer = "Kingston";
        break;
    case SD_MFG_ID_STMICRO:
        manufacturer = "STMicroelectronics";
        break;
    case SD_MFG_ID_TRANSCEND_ALT:
        manufacturer = "Transcend";
        break;
    case SD_MFG_ID_PATRIOT:
        manufacturer = "Patriot";
        break;
    case SD_MFG_ID_GOBE_SONY:
        manufacturer = "Gobe/Sony";
        break;
    case SD_MFG_ID_UNKNOWN:
        manufacturer = "Unknown";
        break;
    default:
        manufacturer = "Unknown";
        break;
    }
    LOG_INFO("Manufacturer: %s", manufacturer);

    return ERRCODE_SUCC;
}

/****************************************************************************
 * @brief       发送SD卡CMD10命令（读取CID寄存器）
 * @param[out]  response: 响应缓冲区指针，至少17字节用于存储R2响应。
 * @return      errcode_t:
 *              - ERRCODE_SUCC: 命令成功发送且响应正常。
 *              - ERRCODE_FAIL: 参数无效、发送失败或响应异常。
 * @note        - 读取SD卡标识数据寄存器，获取卡的标识信息。
 *              - 返回R2响应，包含16字节CID数据。
 *              - 此函数会自动处理响应数据，将CID数据复制到响应缓冲区。
 ****************************************************************************/
errcode_t sd_send_cmd10(uint8_t *response)
{
    LOG_INFO("========================================");
    LOG_INFO("  Function: sd_send_cmd10");
    LOG_INFO("========================================");

    /* ========================================
     * 1. 参数验证
     * ======================================== */
    if (response == NULL) {
        LOG_ERROR("Invalid response buffer");
        return ERRCODE_FAIL;
    }

    errcode_t ret;
    uint8_t cmd10_response[17]; // 17字节内部缓冲区

    /* ========================================
     * 2. 发送CMD10命令
     * ======================================== */
    // CMD10: 命令索引=10, 参数=0x00000000, CRC=0x00 (通常不需要CRC)
    ret = sd_send_command(SD_CMD10, SD_CMD10_ARG, SD_GENERIC_CRC, cmd10_response, 17);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to send CMD10, error: %#x", ret);
        return ret;
    }

    /* ========================================
     * 3. 处理响应数据
     * ======================================== */
    // 将第2到第17个字节（16字节CID数据）复制到响应缓冲区
    memcpy(response, &cmd10_response[1], 16);

    // 检查R2响应的第一个字节（R1部分）
    uint8_t r1_response = cmd10_response[0];

    if (r1_response & SD_R1_ILLEGAL_COMMAND) {
        LOG_ERROR("CMD10 not supported (R1=0x%02X)", r1_response);
        return ERRCODE_FAIL;
    }

    LOG_INFO("CMD10 R2 response: R1=0x%02X", r1_response);

    LOG_INFO("CMD10 successful: CID register read completed");
    LOG_INFO("========================================");
    return ERRCODE_SUCC;
}

/****************************************************************************
 * @brief       发送SD卡CMD17命令（读取单个数据块）
 * @param[in]   sector_address: 扇区地址（对于SDHC/SDXC是扇区号，对于SDSC是字节地址）。
 * @param[out]  buffer:         数据缓冲区指针，至少512字节用于存储读取的数据。
 * @return      errcode_t:
 *              - ERRCODE_SUCC: 命令成功发送且数据读取完成。
 *              - ERRCODE_FAIL: 参数无效、发送失败或数据读取失败。
 * @note        - 从指定扇区地址读取512字节的数据块。
 *              - 此函数会自动选中和取消选中SD卡。
 *              - 读取完成后会输出前16字节数据用于调试。
 ****************************************************************************/
errcode_t sd_send_cmd17(uint32_t sector_address, uint8_t *buffer)
{
    LOG_INFO("========================================");
    LOG_INFO("  Function: sd_send_cmd17");
    LOG_INFO("========================================");

    /* ========================================
     * 1. 参数验证
     * ======================================== */
    if (buffer == NULL) {
        LOG_ERROR("Invalid buffer pointer");
        return ERRCODE_FAIL;
    }

    LOG_INFO("Reading sector at address: 0x%08X", sector_address);

    errcode_t ret;

    /* ========================================
     * 2. 选中SD卡
     * ======================================== */
    ret = sd_select();
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to select SD card");
        return ret;
    }

    /* ========================================
     * 3. 发送CMD17命令
     * ======================================== */
    // CMD17: 命令索引=17, 参数=扇区地址, CRC=0x00 (通常不需要CRC)
    uint8_t r1_response = sd_send_basic_command(SD_CMD17, sector_address, SD_CMD17_CRC);
    if (r1_response == SD_ERROR_RESPONSE) {
        sd_deselect();
        LOG_ERROR("Failed to send CMD17 command");
        return ERRCODE_FAIL;
    }

    /* ========================================
     * 4. 检查R1响应
     * ======================================== */
    if (r1_response != SD_SUCCESS_RESPONSE) {
        sd_deselect();
        LOG_ERROR("CMD17 failed with R1 response: 0x%02X", r1_response);
        return ERRCODE_FAIL;
    }

    LOG_INFO("CMD17 R1 response: 0x%02X (success)", r1_response);

    /* ========================================
     * 5. 接收数据块
     * ======================================== */
    // 接收数据块（512字节数据 + 2字节CRC）
    ret = sd_receive_data_block(buffer, SD_MAX_DATA_BLOCK_SIZE);
    if (ret != ERRCODE_SUCC) {
        sd_deselect();
        LOG_ERROR("Failed to receive data block, error: %#x", ret);
        return ret;
    }

    /* ========================================
     * 6. 清理和调试输出
     * ======================================== */
    // 取消选中SD卡
    sd_deselect();

    LOG_INFO("CMD17 successful: 512 bytes read from sector 0x%08X", sector_address);

    // 打印读取数据的前16字节用于调试
    // LOG_INFO("First 16 bytes of sector data:");
    // recorder_info_print_bytes("Sector data", buffer, 16);

    LOG_INFO("========================================");
    return ERRCODE_SUCC;
}
/****************************************************************************
 * @brief       发送SD卡CMD12命令（停止传输）
 * @return      errcode_t:
 *              - ERRCODE_SUCC: 命令成功发送且停止传输完成。
 *              - ERRCODE_FAIL: 发送失败或响应错误。
 * @note        - 用于停止多扇区读取操作。
 *              - 根据SD卡规范，CMD12后需要先读取并丢弃一个stuff byte，然后再接收R1响应。
 *              - 此函数会自动处理stuff byte和R1响应的读取。
 ****************************************************************************/
errcode_t sd_send_cmd12(void)
{
    LOG_INFO("Sending CMD12 (STOP_TRANSMISSION)...");
    errcode_t ret;

    /* ========================================
     * 发送CMD12命令帧
     * ======================================== */
    uint8_t cmd_frame[6] = {
        SD_CMD12|0x40,               // 命令字节
        0x00, 0x00, 0x00, 0x00,     // 参数（4字节，全为0）
        SD_CMD12_CRC                // CRC字节
    };

    uint8_t dummy_rx[6];
    ret = spi_transmit_receive(SPI_BUS_ID, cmd_frame, dummy_rx, 6, 6, SD_TIMEOUT_MS);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to send CMD12 command");
        return ret;
    }
    LOG_INFO("Sending CMD12, arg=0x%08X, crc=0x%02X", 0x00000000, SD_CMD12_CRC);

    /* ========================================
     * 读取并丢弃stuff byte
     * ======================================== */
    uint8_t stuff_byte;
    uint8_t dummy = SD_DUMMY_BYTE;
    ret = spi_transmit_receive(SPI_BUS_ID, &dummy, &stuff_byte, 1, 1, SD_TIMEOUT_MS);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to read stuff byte after CMD12");
        return ret;
    }
    LOG_DEBUG("Stuff byte discarded: 0x%02X", stuff_byte);

    /* ========================================
     * 等待并接收R1响应
     * ======================================== */
    uint8_t response;
    uint32_t timeout_count = 0;
    const uint32_t max_timeout = 0xFF;

    do {
        ret = spi_transmit_receive(SPI_BUS_ID, &dummy, &response, 1, 1, SD_TIMEOUT_MS);
        if (ret != ERRCODE_SUCC) {
            LOG_ERROR("Failed to read R1 response for CMD12");
            return ret;
        }
        timeout_count++;
    } while (response == SD_DUMMY_BYTE && timeout_count < max_timeout);

    if (timeout_count >= max_timeout) {
        LOG_ERROR("Timeout waiting for CMD12 R1 response");
        return ERRCODE_FAIL;
    }
    LOG_INFO("R1 response: 0x%02X", response);

    /* ========================================
     * 检查R1响应状态
     * ======================================== */
    if (response != SD_SUCCESS_RESPONSE) {
        LOG_ERROR("CMD12 failed with R1 response: 0x%02X", response);
        return ERRCODE_FAIL;
    }

    LOG_INFO("CMD12 completed successfully");
    return ERRCODE_SUCC;
}

/****************************************************************************
 * @brief       发送SD卡CMD18命令（读取多个数据块）
 * @param[in]   start_sector_address: 起始扇区地址（对于SDHC/SDXC是扇区号，对于SDSC是字节地址）。
 * @param[in]   sector_count:         要读取的扇区数量。
 * @param[out]  buffer:               数据缓冲区指针，至少sector_count*512字节用于存储读取的数据。
 * @return      errcode_t:
 *              - ERRCODE_SUCC: 命令成功发送且所有数据读取完成。
 *              - ERRCODE_FAIL: 参数无效、发送失败或数据读取失败。
 * @note        - 开始多扇区读取操作，会自动发送CMD12停止传输。
 *              - 此函数会自动选中和取消选中SD卡。
 *              - 如果读取过程中出现错误，会尝试发送CMD12停止传输。
 ****************************************************************************/
errcode_t sd_send_cmd18(uint32_t start_sector_address, uint32_t sector_count, uint8_t *buffer)
{
    LOG_INFO("Sending CMD18 (READ_MULTIPLE_BLOCK) from sector %d, count %d...", start_sector_address, sector_count);

    /* ========================================
     * 参数验证
     * ======================================== */
    if (buffer == NULL || sector_count == 0) {
        LOG_ERROR("Invalid parameters: buffer=%p, sector_count=%d", buffer, sector_count);
        return ERRCODE_FAIL;
    }

    errcode_t ret;

    /* ========================================
     * 选择SD卡
     * ======================================== */
    ret = sd_select();
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to select SD card");
        return ret;
    }

    /* ========================================
     * 发送CMD18命令
     * ======================================== */
    uint8_t response = sd_send_basic_command(SD_CMD18, start_sector_address, SD_CMD18_CRC);
    if (response == SD_ERROR_RESPONSE) {
        LOG_ERROR("CMD18 command failed");
        sd_deselect();
        return ERRCODE_FAIL;
    }

    /* ========================================
     * 检查R1响应状态
     * ======================================== */
    if (response != SD_SUCCESS_RESPONSE) {
        LOG_ERROR("CMD18 failed with R1 response: 0x%02X", response);
        sd_deselect();
        return ERRCODE_FAIL;
    }

    /* ========================================
     * 读取多个数据块
     * ======================================== */
    uint8_t *current_buffer = buffer;
    for (uint32_t i = 0; i < sector_count; i++) {
        // 等待数据令牌
        uint8_t data_token;
        uint32_t timeout_count = 0;
        const uint32_t max_timeout = 0xFFFF;

        do {
            uint8_t dummy = SD_DUMMY_BYTE;
            ret = spi_transmit_receive(SPI_BUS_ID, &dummy, &data_token, 1, 1, SD_TIMEOUT_MS);
            if (ret != ERRCODE_SUCC) {
                LOG_ERROR("Failed to read data token for sector %d", i);
                sd_send_cmd12(); // 尝试停止传输
                sd_deselect();
                return ret;
            }
            timeout_count++;
        } while (data_token != SD_DATA_TOKEN && timeout_count < max_timeout);

        if (data_token != SD_DATA_TOKEN) {
            LOG_ERROR("Timeout waiting for data token for sector %d, got: 0x%02X", i, data_token);
            sd_send_cmd12(); // 尝试停止传输
            sd_deselect();
            return ERRCODE_FAIL;
        }

        // 读取512字节数据 + 2字节CRC
        static uint8_t dummy_tx_buffer[SD_MAX_DATA_BLOCK_SIZE + 2];
        static uint8_t temp_buffer[SD_MAX_DATA_BLOCK_SIZE + 2];

        // 填充dummy数据
        memset(dummy_tx_buffer, SD_DUMMY_BYTE, SD_MAX_DATA_BLOCK_SIZE + 2);

        ret = spi_transmit_receive(SPI_BUS_ID, dummy_tx_buffer, temp_buffer, SD_MAX_DATA_BLOCK_SIZE + 2, SD_MAX_DATA_BLOCK_SIZE + 2, SD_TIMEOUT_MS);
        if (ret != ERRCODE_SUCC) {
            LOG_ERROR("Failed to read data for sector %d", i);
            sd_send_cmd12(); // 尝试停止传输
            sd_deselect();
            return ret;
        }

        // 复制数据到用户缓冲区
        memcpy(current_buffer, temp_buffer, SD_MAX_DATA_BLOCK_SIZE);

        // CRC已经读取并丢弃
        // uint8_t crc[2] = {temp_buffer[SD_MAX_DATA_BLOCK_SIZE], temp_buffer[SD_MAX_DATA_BLOCK_SIZE + 1]};
        // CRC已在上面一起读取，无需额外处理

        current_buffer += SD_MAX_DATA_BLOCK_SIZE;
        LOG_INFO("Successfully read sector %d/%d", i + 1, sector_count);
    }

    /* ========================================
     * 发送CMD12停止传输
     * ======================================== */
    ret = sd_send_cmd12();
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to stop transmission with CMD12");
        sd_deselect();
        return ret;
    }

    /* ========================================
     * 取消选择SD卡
     * ======================================== */
    sd_deselect();

    LOG_INFO("CMD18 completed successfully, read %d sectors", sector_count);
    return ERRCODE_SUCC;
}
/****************************************************************************
 * @brief       发送SD卡CMD24命令（写入单个数据块）
 * @param[in]   sector_address: 扇区地址（对于SDHC/SDXC是扇区号，对于SDSC是字节地址）。
 * @param[in]   buffer:         数据缓冲区指针，包含512字节要写入的数据。
 * @return      errcode_t:
 *              - ERRCODE_SUCC: 命令成功发送且数据写入完成。
 *              - ERRCODE_FAIL: 参数无效、发送失败或数据写入失败。
 * @note        - 向指定扇区地址写入512字节的数据块。
 *              - 此函数会自动选中和取消选中SD卡。
 *              - 写入完成后会等待SD卡内部写操作完成。
 ****************************************************************************/
errcode_t sd_send_cmd24(uint32_t sector_address, const uint8_t *buffer)
{
    LOG_INFO("Sending CMD24 (WRITE_BLOCK) to sector %d...", sector_address);

    /* ========================================
     * 参数验证
     * ======================================== */
    if (buffer == NULL) {
        LOG_ERROR("Invalid buffer pointer");
        return ERRCODE_FAIL;
    }

    errcode_t ret;

    /* ========================================
     * 选择SD卡
     * ======================================== */
    ret = sd_select();
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to select SD card");
        return ret;
    }

    /* ========================================
     * 发送CMD24命令
     * ======================================== */
    uint8_t response = sd_send_basic_command(SD_CMD24, sector_address, SD_CMD24_CRC);
    if (response == SD_ERROR_RESPONSE) {
        LOG_ERROR("CMD24 command failed");
        sd_deselect();
        return ERRCODE_FAIL;
    }

    /* ========================================
     * 检查R1响应状态
     * ======================================== */
    if (response != SD_SUCCESS_RESPONSE) {
        LOG_ERROR("CMD24 failed with R1 response: 0x%02X", response);
        sd_deselect();
        return ERRCODE_FAIL;
    }

    /* ========================================
     * 发送写数据令牌
     * ======================================== */
    uint8_t write_token = SD_WRITE_DATA_TOKEN;
    uint8_t dummy_rx;
    ret = spi_transmit_receive(SPI_BUS_ID, &write_token, &dummy_rx, 1, 1, SD_TIMEOUT_MS);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to send write data token");
        sd_deselect();
        return ret;
    }

    /* ========================================
     * 发送512字节数据
     * ======================================== */
    static uint8_t dummy_rx_buffer[SD_MAX_DATA_BLOCK_SIZE];
    ret = spi_transmit_receive(SPI_BUS_ID, (uint8_t*)buffer, dummy_rx_buffer, SD_MAX_DATA_BLOCK_SIZE, SD_MAX_DATA_BLOCK_SIZE, SD_TIMEOUT_MS);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to send data block");
        sd_deselect();
        return ret;
    }

    /* ========================================
     * 发送CRC字节
     * ======================================== */
    uint8_t crc_bytes[2] = {0xFF, 0xFF};
    uint8_t crc_dummy[2];
    ret = spi_transmit_receive(SPI_BUS_ID, crc_bytes, crc_dummy, 2, 2, SD_TIMEOUT_MS);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to send CRC bytes");
        sd_deselect();
        return ret;
    }

    /* ========================================
     * 接收数据响应令牌
     * ======================================== */
    uint8_t data_response;
    uint8_t dummy = SD_DUMMY_BYTE;
    ret = spi_transmit_receive(SPI_BUS_ID, &dummy, &data_response, 1, 1, SD_TIMEOUT_MS);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to receive data response");
        sd_deselect();
        return ret;
    }

    /* ========================================
     * 检查数据响应状态
     * ======================================== */
    uint8_t response_status = data_response & SD_WRITE_RESPONSE_MASK;
    if (response_status != SD_WRITE_RESPONSE_ACCEPTED) {
        LOG_ERROR("Write data rejected, response: 0x%02X (status: 0x%02X)", data_response, response_status);
        sd_deselect();
        return ERRCODE_FAIL;
    }
    LOG_INFO("Write data accepted, response: 0x%02X", data_response);

    /* ========================================
     * 等待写操作完成
     * ======================================== */
    uint32_t timeout_count = 0;
    const uint32_t max_timeout = 0xFFFFFF; // 写操作可能需要较长时间
    uint8_t busy_response;

    do {
        ret = spi_transmit_receive(SPI_BUS_ID, &dummy, &busy_response, 1, 1, SD_TIMEOUT_MS);
        if (ret != ERRCODE_SUCC) {
            LOG_ERROR("Failed to check busy status");
            sd_deselect();
            return ret;
        }
        timeout_count++;
    } while (busy_response != SD_DUMMY_BYTE && timeout_count < max_timeout);

    if (timeout_count >= max_timeout) {
        LOG_ERROR("Timeout waiting for write operation to complete");
        sd_deselect();
        return ERRCODE_FAIL;
    }

    /* ========================================
     * 取消选择SD卡
     * ======================================== */
    sd_deselect();

    LOG_INFO("CMD24 completed successfully, sector %d written", sector_address);
    return ERRCODE_SUCC;
}
/****************************************************************************
 * @brief       发送SD卡CMD25命令（写入多个数据块）
 * @param[in]   start_sector_address: 起始扇区地址（对于SDHC/SDXC是扇区号，对于SDSC是字节地址）。
 * @param[in]   sector_count:         要写入的扇区数量。
 * @param[in]   buffer:               数据缓冲区指针，至少sector_count*512字节的数据。
 * @return      errcode_t:
 *              - ERRCODE_SUCC: 命令成功发送且所有数据写入完成。
 *              - ERRCODE_FAIL: 参数无效、发送失败或数据写入失败。
 * @note        - 开始多扇区写入操作，会自动发送停止传输令牌。
 *              - 此函数会自动选中和取消选中SD卡。
 *              - 如果写入过程中出现错误，会尝试发送停止传输令牌。
 ****************************************************************************/
errcode_t sd_send_cmd25(uint32_t start_sector_address, uint32_t sector_count, const uint8_t *buffer)
{
    LOG_INFO("========================================");
    LOG_INFO("  Function: sd_send_cmd25");
    LOG_INFO("========================================");
    
    /* ========================================
     * 参数验证
     * ======================================== */
    if (buffer == NULL || sector_count == 0) {
        LOG_ERROR("Invalid parameters: buffer=%p, sector_count=%d", buffer, sector_count);
        return ERRCODE_FAIL;
    }
    
    LOG_INFO("Writing %d sectors starting from sector %d", sector_count, start_sector_address);
    errcode_t ret;
    
    /* ========================================
     * 选择SD卡
     * ======================================== */
    ret = sd_select();
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to select SD card");
        return ret;
    }
    
    /* ========================================
     * 发送CMD25命令
     * ======================================== */
    uint8_t r1_response = sd_send_basic_command(SD_CMD25, start_sector_address, SD_CMD25_CRC);
    if (r1_response != SD_SUCCESS_RESPONSE) {
        LOG_ERROR("CMD25 failed with R1 response: 0x%02X", r1_response);
        sd_deselect();
        return ERRCODE_FAIL;
    }
    
    LOG_INFO("CMD25 successful, starting data transmission");
    
    /* ========================================
     * 写入每个扇区的数据
     * ======================================== */
    for (uint32_t i = 0; i < sector_count; i++) {
        const uint8_t *sector_data = buffer + (i * SD_MAX_DATA_BLOCK_SIZE);
        
        LOG_INFO("Writing sector %d/%d (sector %d)", i + 1, sector_count, start_sector_address + i);
        
        // 发送多扇区写入数据令牌
        uint8_t token = SD_WRITE_MULTIPLE_TOKEN;
        uint8_t dummy_rx;
        ret = spi_transmit_receive(SPI_BUS_ID, &token, &dummy_rx, 1, 1, SD_TIMEOUT_MS);
        if (ret != ERRCODE_SUCC) {
            LOG_ERROR("Failed to send write token for sector %d, error: %#x", i, ret);
            break;
        }
        
        // 发送512字节数据
        static uint8_t dummy_rx_buffer[SD_MAX_DATA_BLOCK_SIZE];
        ret = spi_transmit_receive(SPI_BUS_ID, (uint8_t*)sector_data, dummy_rx_buffer, SD_MAX_DATA_BLOCK_SIZE, SD_MAX_DATA_BLOCK_SIZE, SD_TIMEOUT_MS);
        if (ret != ERRCODE_SUCC) {
            LOG_ERROR("Failed to send data for sector %d, error: %#x", i, ret);
            break;
        }
        
        // 发送CRC（在SPI模式下通常被忽略）
        uint8_t crc_bytes[2] = {0xFF, 0xFF};
        uint8_t crc_rx[2];
        ret = spi_transmit_receive(SPI_BUS_ID, crc_bytes, crc_rx, 2, 2, SD_TIMEOUT_MS);
        if (ret != ERRCODE_SUCC) {
            LOG_ERROR("Failed to send CRC for sector %d, error: %#x", i, ret);
            break;
        }
        
        // 读取数据响应令牌
        uint8_t response;
        uint8_t dummy = SD_DUMMY_BYTE;
        ret = spi_transmit_receive(SPI_BUS_ID, &dummy, &response, 1, 1, SD_TIMEOUT_MS);
        if (ret != ERRCODE_SUCC) {
            LOG_ERROR("Failed to receive write response for sector %d, error: %#x", i, ret);
            break;
        }
        
        // 检查写入响应
        if ((response & SD_WRITE_RESPONSE_MASK) != SD_WRITE_RESPONSE_ACCEPTED) {
            LOG_ERROR("Write rejected for sector %d, response: 0x%02X", i, response);
            ret = ERRCODE_FAIL;
            break;
        }
        
        // 等待写入完成（等待卡不再忙）
        uint32_t timeout_count = 0;
        const uint32_t max_timeout = 0xFFFFFF;
        uint8_t busy_response;
        
        do {
            ret = spi_transmit_receive(SPI_BUS_ID, &dummy, &busy_response, 1, 1, SD_TIMEOUT_MS);
            if (ret != ERRCODE_SUCC) {
                LOG_ERROR("Failed to check busy status for sector %d, error: %#x", i, ret);
                break;
            }
            timeout_count++;
        } while (busy_response != SD_DUMMY_BYTE && timeout_count < max_timeout);
        
        if (ret != ERRCODE_SUCC) {
            break;
        }
        
        if (timeout_count >= max_timeout) {
            LOG_ERROR("Timeout waiting for write completion for sector %d", i);
            ret = ERRCODE_FAIL;
            break;
        }
        
        LOG_INFO("Sector %d written successfully", start_sector_address + i);
    }
    
    /* ========================================
     * 发送停止传输令牌
     * ======================================== */
    if (ret == ERRCODE_SUCC) {
        uint8_t stop_token = SD_STOP_TRAN_TOKEN;
        uint8_t dummy_rx;
        errcode_t stop_ret = spi_transmit_receive(SPI_BUS_ID, &stop_token, &dummy_rx, 1, 1, SD_TIMEOUT_MS);
        if (stop_ret != ERRCODE_SUCC) {
            LOG_ERROR("Failed to send stop transmission token, error: %#x", stop_ret);
            ret = ERRCODE_FAIL;
        } else {
            LOG_INFO("Stop transmission token sent successfully");
            
            // 等待最终写入完成
            uint32_t timeout_count = 0;
            const uint32_t max_timeout = 0xFFFFFF;
            uint8_t busy_response;
            uint8_t dummy = SD_DUMMY_BYTE;
            
            do {
                errcode_t wait_ret = spi_transmit_receive(SPI_BUS_ID, &dummy, &busy_response, 1, 1, SD_TIMEOUT_MS);
                if (wait_ret != ERRCODE_SUCC) {
                    LOG_ERROR("Failed to check final busy status, error: %#x", wait_ret);
                    ret = ERRCODE_FAIL;
                    break;
                }
                timeout_count++;
            } while (busy_response != SD_DUMMY_BYTE && timeout_count < max_timeout);
            
            if (timeout_count >= max_timeout) {
                LOG_ERROR("Timeout waiting for final write completion");
                ret = ERRCODE_FAIL;
            }
        }
    }
    
    /* ========================================
     * 取消选择SD卡
     * ======================================== */
    sd_deselect();
    
    if (ret == ERRCODE_SUCC) {
        LOG_INFO("Successfully wrote %d sectors starting from sector %d", sector_count, start_sector_address);
    } else {
        LOG_ERROR("Failed to write multiple sectors");
    }
    
    LOG_INFO("========================================");
    return ret;
}
// ============================================================================
// 高级接口函数
// ============================================================================

/****************************************************************************
 * @brief       SD卡初始化函数
 * @return      errcode_t:
 *              - ERRCODE_SUCC: SD卡初始化成功。
 *              - ERRCODE_FAIL: 初始化失败。
 * @note        - 执行完整的SD卡初始化序列，包括CMD0、CMD8、CMD55+ACMD41、CMD58。
 *              - 初始化完成后会切换到高速模式（25MHz）。
 *              - 此函数会自动初始化SPI控制器和引脚。
 ****************************************************************************/
errcode_t sd_init(void)
{
    LOG_INFO("========================================");
    LOG_INFO("  Function: sd_init");
    LOG_INFO("========================================");

    errcode_t ret;

    /* ========================================
     * 初始化SPI引脚
     * ======================================== */
    spi_pin_init();

    /* ========================================
     * 初始化SPI控制器
     * ======================================== */
    ret = spi_init(1); // 1MHz初始频率
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("SPI initialization failed, error: %#x", ret);
        return ret;
    }

    /* ========================================
     * 设置SD卡初始化频率
     * ======================================== */
    ret = spi_set_actual_frequency_hz(SD_SPI_INIT_FREQUENCY);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to set SPI frequency, error: %#x", ret);
        return ret;
    }

    /* ========================================
     * 发送CMD0复位命令
     * ======================================== */
    ret = sd_send_cmd0();
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("CMD0 failed, error: %#x", ret);
        return ret;
    }

    /* ========================================
     * 发送CMD8命令检查SD卡版本和电压范围
     * ======================================== */
    uint8_t cmd8_response[5];
    ret = sd_send_cmd8(SD_CMD8_VOLTAGE_RANGE, SD_CMD8_CHECK_PATTERN, cmd8_response);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("CMD8 failed, error: %#x", ret);
        return ret;
    }

    /* ========================================
     * 发送CMD55 + ACMD41序列完成SD卡初始化
     * ======================================== */
    uint8_t acmd41_response;
    uint32_t init_retry_count = 0;
    const uint32_t max_init_retries = 1000; // 最大重试次数

    do {
        // 先发送CMD55
        ret = sd_send_cmd55();
        if (ret != ERRCODE_SUCC) {
            LOG_ERROR("CMD55 failed, error: %#x", ret);
            return ret;
        }
        osal_msleep(1);
        // 然后发送ACMD41（支持SDHC/SDXC）
        ret = sd_send_acmd41(1, &acmd41_response);
        if (ret != ERRCODE_SUCC) {
            LOG_ERROR("ACMD41 failed, error: %#x", ret);
            return ret;
        }

        init_retry_count++;

        // 如果SD卡还在初始化中，等待一小段时间再重试
        if (acmd41_response == SD_R1_IDLE_STATE) {
            osal_msleep(1);
        }

    } while (acmd41_response != SD_SUCCESS_RESPONSE && init_retry_count < max_init_retries);

    if (init_retry_count >= max_init_retries) {
        LOG_ERROR("SD card initialization timeout after %d retries", max_init_retries);
        return ERRCODE_FAIL;
    }

    LOG_INFO("ACMD41 initialization completed successfully after %d attempts", init_retry_count);

    /* ========================================
     * 发送CMD58读取OCR寄存器
     * ======================================== */
    LOG_INFO("Sending CMD58 to read OCR register...");
    uint8_t cmd58_response[5];
    ret = sd_send_cmd58(cmd58_response);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("CMD58 failed, error: %#x", ret);
        return ret;
    }

    /* ========================================
     * SD卡基本初始化完成
     * ======================================== */
    LOG_INFO("SD card basic initialization completed successfully");

    /* ========================================
     * 切换到高速模式
     * ======================================== */
    LOG_INFO("Switching to high-speed mode...");
    ret = spi_set_actual_frequency_hz(SD_SPI_HIGH_FREQUENCY);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to set high-speed SPI frequency, error: %#x", ret);
        // 即使频率设置失败，也不返回错误，使用默认频率继续工作
        LOG_INFO("Continuing with current SPI frequency");
    } else {
        LOG_INFO("Successfully switched to 25MHz high-speed mode");
    }

    LOG_INFO("SD card initialization completed successfully");
    LOG_INFO("========================================");
    return ERRCODE_SUCC;
}

/****************************************************************************
 * @brief       读取SD卡信息（CSD和CID寄存器）
 * @return      errcode_t:
 *              - ERRCODE_SUCC: SD卡信息读取成功。
 *              - ERRCODE_FAIL: 读取失败或解析失败。
 * @note        - 执行CMD9和CMD10命令来获取SD卡的详细信息。
 *              - 会自动解析CSD和CID寄存器数据并输出到日志。
 *              - 此函数需要在SD卡初始化完成后调用。
 ****************************************************************************/
errcode_t sd_read_card_info(void)
{
    LOG_INFO("========================================");
    LOG_INFO("  Function: sd_read_card_info");
    LOG_INFO("========================================");

    errcode_t ret;

    /* ========================================
     * 发送CMD9读取CSD寄存器
     * ======================================== */
    LOG_INFO("Sending CMD9 to read CSD register...");
    uint8_t cmd9_response[16]; // 16字节CSD数据缓冲区
    ret = sd_send_cmd9(cmd9_response);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("CMD9 failed, error: %#x", ret);
        return ret;
    }

    /* ========================================
     * 解析CSD数据
     * ======================================== */
    ret = sd_parse_csd_data(cmd9_response);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to parse CSD data");
        return ret;
    }

    /* ========================================
     * 发送CMD10读取CID寄存器
     * ======================================== */
    LOG_INFO("Sending CMD10 to read CID register...");
    uint8_t cmd10_response[16]; // 16字节CID数据缓冲区
    ret = sd_send_cmd10(cmd10_response);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("CMD10 failed, error: %#x", ret);
        return ret;
    }

    /* ========================================
     * 解析CID数据
     * ======================================== */
    ret = sd_parse_cid_data(cmd10_response);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to parse CID data");
        return ret;
    }

    LOG_INFO("SD card information read completed successfully");
    LOG_INFO("========================================");
    return ERRCODE_SUCC;
}

/****************************************************************************
 * @brief       读取SD卡单个扇区数据
 * @param[in]   sector_number: 扇区号（从0开始）。
 * @param[out]  buffer:        数据缓冲区指针，至少512字节用于存储读取的数据。
 * @return      errcode_t:
 *              - ERRCODE_SUCC: 扇区数据读取成功。
 *              - ERRCODE_FAIL: 参数无效或读取失败。
 * @note        - 从指定扇区读取512字节数据，针对SDHC/SDXC卡优化（使用扇区地址）。
 *              - 此函数会自动调用CMD17命令进行单扇区读取。
 *              - 读取完成后会输出前16字节数据用于调试。
 ****************************************************************************/
errcode_t sd_read_single_sector(uint32_t sector_number, uint8_t *buffer)
{
    LOG_INFO("========================================");
    LOG_INFO("  Function: sd_read_single_sector");
    LOG_INFO("========================================");

    /* ========================================
     * 参数验证
     * ======================================== */
    if (buffer == NULL) {
        LOG_ERROR("Invalid buffer pointer");
        return ERRCODE_FAIL;
    }

    LOG_INFO("Reading sector number: %d", sector_number);

    /* ========================================
     * 计算扇区地址
     * ======================================== */
    uint32_t address = sector_number;
    LOG_INFO("Using sector address: 0x%08X", address);

    /* ========================================
     * 发送CMD17命令读取数据块
     * ======================================== */
    errcode_t ret = sd_send_cmd17(address, buffer);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to read sector %d, error: %#x", sector_number, ret);
        return ret;
    }

    LOG_INFO("Successfully read sector %d", sector_number);
    LOG_INFO("========================================");
    return ERRCODE_SUCC;
}



/****************************************************************************
 * @brief       读取SD卡多个连续扇区数据
 * @param[in]   start_sector:  起始扇区号（从0开始）。
 * @param[in]   sector_count:  要读取的扇区数量。
 * @param[out]  buffer:        数据缓冲区指针，至少sector_count*512字节用于存储读取的数据。
 * @return      errcode_t:
 *              - ERRCODE_SUCC: 扇区数据读取成功。
 *              - ERRCODE_FAIL: 参数无效或读取失败。
 * @note        - 从指定起始扇区开始连续读取多个扇区的数据，针对SDHC/SDXC卡优化。
 *              - 单扇区时使用CMD17，多扇区时使用CMD18+CMD12。
 *              - 此函数会自动选择最优的读取方式。
 ****************************************************************************/
errcode_t sd_read_multiple_sectors(uint32_t start_sector, uint32_t sector_count, uint8_t *buffer)
{
    LOG_INFO("========================================");
    LOG_INFO("  Function: sd_read_multiple_sectors");
    LOG_INFO("========================================");

    /* ========================================
     * 参数验证
     * ======================================== */
    if (buffer == NULL) {
        LOG_ERROR("Invalid buffer pointer");
        return ERRCODE_FAIL;
    }

    if (sector_count == 0) {
        LOG_ERROR("Invalid sector count: %d", sector_count);
        return ERRCODE_FAIL;
    }

    LOG_INFO("Reading %d sectors starting from sector %d", sector_count, start_sector);

    errcode_t ret;

    /* ========================================
     * 根据扇区数量选择读取方式
     * ======================================== */
    if (sector_count == 1) {
        LOG_INFO("Single sector read, using CMD17");
        ret = sd_read_single_sector(start_sector, buffer);
    } else {
        // 多个扇区使用CMD18
        LOG_INFO("Multiple sectors read, using CMD18");

        // SDHC/SDXC卡直接使用扇区地址（扇区号）
        uint32_t address = start_sector;
        LOG_INFO("Using sector address: 0x%08X", address);

        // 发送CMD18命令读取多个数据块
        ret = sd_send_cmd18(address, sector_count, buffer);
    }

    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to read %d sectors from sector %d, error: %#x", sector_count, start_sector, ret);
        return ret;
    }

    LOG_INFO("Successfully read %d sectors from sector %d", sector_count, start_sector);
    LOG_INFO("========================================");
    return ERRCODE_SUCC;
}



/****************************************************************************
 * @brief       写入SD卡单个扇区数据
 * @param[in]   sector_number: 扇区号（从0开始）。
 * @param[in]   buffer:        数据缓冲区指针，包含512字节要写入的数据。
 * @return      errcode_t:
 *              - ERRCODE_SUCC: 扇区数据写入成功。
 *              - ERRCODE_FAIL: 参数无效或写入失败。
 * @note        - 向指定扇区写入512字节数据，针对SDHC/SDXC卡优化。
 *              - 此函数会自动调用CMD24命令进行单扇区写入。
 *              - 写入完成后会等待SD卡内部写操作完成。
 ****************************************************************************/
errcode_t sd_write_single_sector(uint32_t sector_number, const uint8_t *buffer)
{
    LOG_INFO("========================================");
    LOG_INFO("  Function: sd_write_single_sector");
    LOG_INFO("========================================");

    /* ========================================
     * 参数验证
     * ======================================== */
    if (buffer == NULL) {
        LOG_ERROR("Invalid buffer pointer");
        return ERRCODE_FAIL;
    }

    LOG_INFO("Writing sector %d", sector_number);

    errcode_t ret;

    /* ========================================
     * 计算扇区地址
     * ======================================== */
    uint32_t address = sector_number;
    LOG_INFO("Using sector address: 0x%08X", address);

    /* ========================================
     * 发送CMD24命令写入数据块
     * ======================================== */
    ret = sd_send_cmd24(address, buffer);
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to write sector %d, error: %#x", sector_number, ret);
        return ret;
    }

    LOG_INFO("Successfully wrote sector %d", sector_number);
    LOG_INFO("========================================");
    return ERRCODE_SUCC;
}



/****************************************************************************
 * @brief       写入SD卡多个连续扇区数据
 * @param[in]   start_sector:  起始扇区号（从0开始）。
 * @param[in]   sector_count:  要写入的扇区数量。
 * @param[in]   buffer:        数据缓冲区指针，至少sector_count*512字节的数据。
 * @return      errcode_t:
 *              - ERRCODE_SUCC: 扇区数据写入成功。
 *              - ERRCODE_FAIL: 参数无效或写入失败。
 * @note        - 向指定起始扇区开始连续写入多个扇区的数据。
 *              - 单扇区时使用CMD24，多扇区时使用CMD25。
 *              - 此函数会自动选择最优的写入方式。
 ****************************************************************************/
errcode_t sd_write_multiple_sectors(uint32_t start_sector, uint32_t sector_count, const uint8_t *buffer)
{
    LOG_INFO("========================================");
    LOG_INFO("  Function: sd_write_multiple_sectors");
    LOG_INFO("========================================");
    
    /* ========================================
     * 参数验证
     * ======================================== */
    if (buffer == NULL || sector_count == 0) {
        LOG_ERROR("Invalid parameters: buffer=%p, sector_count=%d", buffer, sector_count);
        return ERRCODE_FAIL;
    }
    
    LOG_INFO("Writing %d sectors starting from sector %d", sector_count, start_sector);
    
    errcode_t ret;
    
    /* ========================================
     * 根据扇区数量选择写入方式
     * ======================================== */
    if (sector_count == 1) {
        LOG_INFO("Single sector write, using CMD24");
        ret = sd_write_single_sector(start_sector, buffer);
    } else {
        // 多个扇区使用CMD25
        LOG_INFO("Multiple sectors write, using CMD25");
        
        // SDHC/SDXC卡直接使用扇区地址（扇区号）
        uint32_t address = start_sector;
        LOG_INFO("Using sector address: 0x%08X", address);
        
        // 发送CMD25命令写入多个数据块
        ret = sd_send_cmd25(address, sector_count, buffer);
    }
    
    if (ret != ERRCODE_SUCC) {
        LOG_ERROR("Failed to write %d sectors from sector %d, error: %#x", sector_count, start_sector, ret);
        return ret;
    }
    
    LOG_INFO("Successfully wrote %d sectors from sector %d", sector_count, start_sector);
    LOG_INFO("========================================");
    return ERRCODE_SUCC;
}
