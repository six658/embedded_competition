
#ifndef I2S_FOR_MIC_H
#define I2S_FOR_MIC_H

#include "i2s.h"
#include "pinctrl.h"
#include "soc_osal.h"

// I2S Pin definitions
#define I2S_SCLK_PIN       25    // I2S serial clock pin
#define I2S_WS_PIN         26    // I2S word select pin
#define I2S_DO_PIN         27    // I2S data out pin
#define I2S_DI_PIN         28    // I2S data in pin

// I2S Pin modes
#define I2S_SCLK_PIN_MODE  35    // I2S serial clock pin mode
#define I2S_WS_PIN_MODE    36    // I2S word select pin mode
#define I2S_DO_PIN_MODE    37    // I2S data out pin mode 
#define I2S_DI_PIN_MODE    38    // I2S data in pin mode

// I2S Bus ID
#define I2S_BUS_ID         0    // I2S bus ID

// I2S DMA配置常量
#define CONFIG_I2S_TRANSFER_LEN_OF_DMA_LLI 1024  // DMA LLI传输长度
#define I2S_DMA_TRANSFER_EVENT 1                 // DMA传输事件标志
#define I2S_RING_BUFFER_NUMBER 4                 // 环形缓冲区数量

// 环形缓冲区管理结构
typedef struct {
    uint32_t write_index;                                    // 写入索引（DMA使用）
    uint32_t read_index;                                     // 读取索引（应用程序使用）
    uint32_t buffer_ready[I2S_RING_BUFFER_NUMBER];          // 缓冲区就绪标志
    osal_mutex buffer_mutex;                                 // 缓冲区互斥锁
} i2s_ring_buffer_mgr_t;

// 全局变量声明
extern osal_event g_i2s_dma_id;                                              // DMA事件标识符
extern uint32_t g_cb_count;                                                  // 回调计数器
extern uint32_t g_i2s_dma_data0[CONFIG_I2S_TRANSFER_LEN_OF_DMA_LLI];        // DMA数据缓冲区0
extern uint32_t g_i2s_dma_data1[CONFIG_I2S_TRANSFER_LEN_OF_DMA_LLI];        // DMA数据缓冲区1
extern uint32_t g_i2s_dma_data2[CONFIG_I2S_TRANSFER_LEN_OF_DMA_LLI];        // DMA数据缓冲区2
extern uint32_t g_i2s_dma_data3[CONFIG_I2S_TRANSFER_LEN_OF_DMA_LLI];        // DMA数据缓冲区3
extern uint32_t *g_i2s_dma_data[I2S_RING_BUFFER_NUMBER];                    // DMA数据缓冲区指针数组
extern i2s_ring_buffer_mgr_t g_ring_buffer_mgr;                             // 环形缓冲区管理器

// 函数声明
void i2s_task_init(void);
void stop_i2s_task(void);

// 环形缓冲区管理函数
void i2s_ring_buffer_init(void);                                             // 初始化环形缓冲区管理器
int32_t i2s_ring_buffer_get_next_ready(uint32_t **buffer_ptr, uint32_t *buffer_size); // 获取下一个就绪的缓冲区
void i2s_ring_buffer_mark_processed(uint32_t buffer_index);                  // 标记缓冲区已处理
void i2s_ring_buffer_mark_ready(uint32_t buffer_index);                      // 标记缓冲区就绪（DMA完成时调用）

#endif // I2S_FOR_MIC_H