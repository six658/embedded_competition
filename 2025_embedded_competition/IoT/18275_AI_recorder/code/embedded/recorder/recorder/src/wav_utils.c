#include "wav_utils.h"
#include "log.h"
#include "fs_utils.h"
#include <string.h>



// WAV头部大小（字节）
#define WAV_HEADER_SIZE 44

/**
 * @brief 使用默认参数初始化WAV头部
 * 
 * @param header 要初始化的头部结构指针
 */
static void wav_init_header(wav_header_t *header) {
    if (header == NULL) {
        return;
    }
    
    // RIFF块描述符
    memcpy(header->riff_header, "RIFF", 4);
    header->wav_size = 36;  // 稍后更新：36 + data_bytes
    memcpy(header->wave_header, "WAVE", 4);
    
    // 格式子块
    memcpy(header->fmt_header, "fmt ", 4);
    header->fmt_chunk_size = 16;  // PCM格式块大小为16
    header->audio_format = 1;     // PCM = 1
    header->num_channels = WAV_NUM_CHANNELS;
    header->sample_rate = WAV_SAMPLE_RATE;
    header->bits_per_sample = WAV_BITS_PER_SAMPLE;
    header->byte_rate = header->sample_rate * header->num_channels * header->bits_per_sample / 8;
    header->block_align = header->num_channels * header->bits_per_sample / 8;
    
    // 数据子块
    memcpy(header->data_header, "data", 4);
    header->data_bytes = 0;  // 稍后更新
}

/**
 * @brief 检查文件是否存在并创建带递增编号的新文件名
 * 
 * @param base_path 基本目录路径
 * @param filename 基本文件名（不含扩展名）
 * @param new_filename 存储新文件名的缓冲区
 * @param max_len 新文件名缓冲区的最大长度
 */
static void wav_get_unique_filename(const char *base_path, const char *filename, 
                                   char *new_filename, size_t max_len) {
    int counter = 0;
    
    // 首先尝试原始文件名
    snprintf(new_filename, max_len, "%s/%s.wav", base_path, filename);
    
    // 如果文件存在，则递增计数器直到找到未使用的名称
    while (fs_exists(new_filename) && counter < 9999) {
        counter++;
        snprintf(new_filename, max_len, "%s/%s_%04d.wav", base_path, filename, counter);
    }
    
    LOG_INFO("Using filename: %s", new_filename);
}

/**
 * @brief 在/record目录中创建新的WAV文件
 * 如果目录不存在，将会创建
 * 如果同名文件存在，将创建递增编号的新文件
 * 
 * @param filename 文件基本名称（不包含路径或扩展名）
 * @param file 文件对象指针，用于填充
 * @param header WAV头部结构指针，用于初始化
 * @return fs_result_t 操作结果代码
 */
fs_result_t wav_create_file(const char *filename, FIL *file, wav_header_t *header) {
    fs_result_t result;
    char filepath[FF_MAX_LFN + 1];
    uint32_t written;
    
    if (filename == NULL || file == NULL || header == NULL) {
        LOG_ERROR("Invalid parameters in wav_create_file");
        return FS_ERR_INVALID_PATH;
    }
    
    // 确保文件系统已挂载
    if (!fs_is_mounted()) {
        LOG_INFO("File system not mounted, attempting to mount");
        result = fs_mount(true);
        if (result != FS_OK) {
            LOG_ERROR("Failed to mount file system: %s", fs_result_str(result));
            return result;
        }
    }
    
    // 如果/record目录不存在则创建
    result = fs_mkdir_recursive("/record");
    if (result != FS_OK) {
        LOG_ERROR("Failed to create /record directory: %s", fs_result_str(result));
        return result;
    }
    
    // 生成唯一文件名
    wav_get_unique_filename("/record", filename, filepath, sizeof(filepath));
    
    // 初始化WAV头部
    wav_init_header(header);
    
    // 创建文件
    result = fs_open_write(filepath, file, false);
    if (result != FS_OK) {
        LOG_ERROR("Failed to create WAV file: %s", fs_result_str(result));
        return result;
    }
    
    // 将头部写入文件
    result = fs_write(file, header, WAV_HEADER_SIZE, &written);
    if (result != FS_OK || written != WAV_HEADER_SIZE) {
        LOG_ERROR("Failed to write WAV header: %s", fs_result_str(result));
        fs_close(file);
        return FS_ERR_FILE_WRITE;
    }
    
    LOG_INFO("WAV file created successfully: %s", filepath);
    return FS_OK;
}

/**
 * @brief 在录音完成后更新WAV文件头部，设置正确的大小
 * 
 * @param file 文件对象指针
 * @param header WAV头部结构指针
 * @return fs_result_t 操作结果代码
 */
fs_result_t wav_update_header(FIL *file, wav_header_t *header) {
    fs_result_t result;
    uint32_t written;
    uint32_t file_size;
    FRESULT fr;
    
    if (file == NULL || header == NULL) {
        LOG_ERROR("Invalid parameters in wav_update_header");
        return FS_ERR_INVALID_PATH;
    }
    
    // 获取当前文件大小
    file_size = fs_get_file_size(file);
    if (file_size <= WAV_HEADER_SIZE) {
        LOG_ERROR("Invalid file size: %u bytes", file_size);
        return FS_ERR_UNKNOWN;
    }
    
    // 更新头部字段
    header->data_bytes = file_size - WAV_HEADER_SIZE;
    header->wav_size = 36 + header->data_bytes;
    
    LOG_INFO("Updating WAV header: data_bytes=%u, total_size=%u", 
             header->data_bytes, header->wav_size + 8);
    
    // 定位到文件开头
    fr = f_lseek(file, 0);
    if (fr != FR_OK) {
        LOG_ERROR("Failed to seek to the beginning of file, error code: %d", fr);
        return FS_ERR_UNKNOWN;
    }
    
    // 写入更新后的头部
    result = fs_write(file, header, WAV_HEADER_SIZE, &written);
    if (result != FS_OK || written != WAV_HEADER_SIZE) {
        LOG_ERROR("Failed to update WAV header: %s", fs_result_str(result));
        return FS_ERR_FILE_WRITE;
    }
    
    // 确保数据写入存储
    fr = f_sync(file);
    if (fr != FR_OK) {
        LOG_ERROR("Failed to sync file, error code: %d", fr);
        return FS_ERR_FILE_WRITE;
    }
    
    LOG_INFO("WAV header updated successfully");
    return FS_OK;
}

/**
 * @brief 从WAV文件读取数据到缓冲区
 * 
 * @param file 文件对象指针
 * @param buffer 用于存储数据的缓冲区指针
 * @param offset 从音频数据开始处的偏移量（字节）
 * @param size 要读取的字节数
 * @param bytes_read 指针，用于存储实际读取的字节数
 * @return fs_result_t 操作结果代码
 */
fs_result_t wav_read_data(FIL *file, void *buffer, uint32_t offset, uint32_t size, uint32_t *bytes_read) {
    fs_result_t result;
    FRESULT fr;
    
    if (file == NULL || buffer == NULL || bytes_read == NULL) {
        LOG_ERROR("Invalid parameters in wav_read_data");
        return FS_ERR_INVALID_PATH;
    }
    
    // 定位到音频数据开始位置加上偏移量
    fr = f_lseek(file, WAV_HEADER_SIZE + offset);
    if (fr != FR_OK) {
        LOG_ERROR("Failed to seek to offset %u, error code: %d", WAV_HEADER_SIZE + offset, fr);
        return FS_ERR_UNKNOWN;
    }
    
    // 读取数据
    result = fs_read(file, buffer, size, bytes_read);
    if (result != FS_OK) {
        LOG_ERROR("Failed to read WAV data: %s", fs_result_str(result));
        return result;
    }
    
    LOG_DEBUG("Read %u bytes of WAV data from offset %u", *bytes_read, offset);
    return FS_OK;
} 