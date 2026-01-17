#ifndef WAV_UTILS_H
#define WAV_UTILS_H

#include "main.h"
#include "fatfs_ff.h"
#include "fs_utils.h"

// 标准WAV格式参数
#define WAV_SAMPLE_RATE       16000    // 16kHz采样率
#define WAV_BITS_PER_SAMPLE   24       // 16位采样深度
#define WAV_NUM_CHANNELS      2        // 单声道

// WAV文件头结构（44字节）
typedef struct {
    // RIFF块描述符
    uint8_t riff_header[4];      // "RIFF"标识
    uint32_t wav_size;           // 文件大小 - 8
    uint8_t wave_header[4];      // "WAVE"标识
    
    // 格式子块
    uint8_t fmt_header[4];       // "fmt "标识
    uint32_t fmt_chunk_size;     // PCM格式为16
    uint16_t audio_format;       // PCM格式为1
    uint16_t num_channels;       // 单声道=1，立体声=2
    uint32_t sample_rate;        // 采样率(Hz)
    uint32_t byte_rate;          // 字节率 = sample_rate * num_channels * bits_per_sample/8
    uint16_t block_align;        // 数据块对齐 = num_channels * bits_per_sample/8
    uint16_t bits_per_sample;    // 采样位数
    
    // 数据子块
    uint8_t data_header[4];      // "data"标识
    uint32_t data_bytes;         // 实际音频数据大小
} wav_header_t;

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
fs_result_t wav_create_file(const char *filename, FIL *file, wav_header_t *header);

/**
 * @brief 在录音完成后更新WAV文件头部，设置正确的大小
 * 
 * @param file 文件对象指针
 * @param header WAV头部结构指针
 * @return fs_result_t 操作结果代码
 */
fs_result_t wav_update_header(FIL *file, wav_header_t *header);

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
fs_result_t wav_read_data(FIL *file, void *buffer, uint32_t offset, uint32_t size, uint32_t *bytes_read);

#endif /* WAV_UTILS_H */ 