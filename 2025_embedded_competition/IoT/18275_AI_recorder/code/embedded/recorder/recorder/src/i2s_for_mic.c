/**
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2024-2024. All rights reserved.
 *
 * 描述: I2S DMA从设备LLI示例源码。 \n
 *
 * 历史记录: \n
 * 2024-04-26, 创建文件。 \n
 */
#include "i2s.h"
#include "watchdog.h"
#include "hal_sio.h"
#include "hal_dma.h"
#include "soc_osal.h"
#include "app_init.h"
#include "i2s_for_mic.h"
#include "recorder.h"
#define I2S_DIV_NUMBER 32                                             // I2S分频系数
#define I2S_CHANNEL_NUMBER 2                                          // I2S通道数
#define I2S_TX_INT_THRESHOLD 7                                        // 发送中断阈值
#define I2S_RX_INT_THRESHOLD 1                                        // 接收中断阈值
#define I2S_DMA_TRANSFER_EVENT 1                                      // DMA传输事件标志
#define I2S_RING_BUFFER_NUMBER 4                                      // 环形缓冲区数量
#define I2S_DMA_DATA_CMP_MIDDLE 9                                     // 中间数据比较位置
#define I2S_DMA_DATA_CMP_END (CONFIG_I2S_TRANSFER_LEN_OF_DMA_LLI - 1) // 结束数据比较位置
#define I2S_DMA_TRANS_STEP 1                                          // 数据传输步长

#define I2S_TASK_PRIO 24          // I2S任务优先级
#define I2S_TASK_STACK_SIZE 0xc00 // I2S任务堆栈大小

// 添加全局变量保存任务句柄
static osal_task *g_i2s_task_handle = NULL;

#define CONFIG_I2S_TRANSFER_LEN_OF_DMA_LLI 1024                             // DMA LLI传输长度
uint32_t g_i2s_dma_data0[CONFIG_I2S_TRANSFER_LEN_OF_DMA_LLI] = {0}; // DMA数据缓冲区0
uint32_t g_i2s_dma_data1[CONFIG_I2S_TRANSFER_LEN_OF_DMA_LLI] = {0}; // DMA数据缓冲区1
uint32_t g_i2s_dma_data2[CONFIG_I2S_TRANSFER_LEN_OF_DMA_LLI] = {0}; // DMA数据缓冲区2
uint32_t g_i2s_dma_data3[CONFIG_I2S_TRANSFER_LEN_OF_DMA_LLI] = {0}; // DMA数据缓冲区3
uint32_t *g_i2s_dma_data[I2S_RING_BUFFER_NUMBER] = {g_i2s_dma_data0, g_i2s_dma_data1, g_i2s_dma_data2,
                                                           g_i2s_dma_data3}; // DMA数据缓冲区指针数组
osal_event g_i2s_dma_id;                                              // DMA事件标识符
// static uint8_t g_transfer_err_flag = 0;                                      // 传输错误标志
uint32_t g_cb_count = 0;                                              // 回调计数器
i2s_ring_buffer_mgr_t g_ring_buffer_mgr = {0};                       // 环形缓冲区管理器

// 添加DMA LLI节点
static int32_t i2s_add_dma_lli_node(uint8_t index, dma_channel_t dma_channel, dma_transfer_cb_t trans_done)
{
    dma_ch_user_peripheral_config_t transfer_config;

    transfer_config.src = i2s_porting_rx_merge_data_addr_get(SIO_BUS_0);         // 源地址
    transfer_config.dest = (uint32_t)(uintptr_t)g_i2s_dma_data[index];           // 目标地址
    transfer_config.transfer_num = (uint16_t)CONFIG_I2S_TRANSFER_LEN_OF_DMA_LLI; // 转移数量
    transfer_config.src_handshaking = HAL_DMA_HANDSHAKING_I2S_RX;                // 源握手信号
    transfer_config.dest_handshaking = 0;                                        // 目标握手信号
    transfer_config.trans_type = HAL_DMA_TRANS_PERIPHERAL_TO_MEMORY_DMA;         // 传输类型
    transfer_config.trans_dir = HAL_DMA_TRANSFER_DIR_PERIPHERAL_TO_MEM;          // 传输方向
    transfer_config.priority = 0;                                                // 优先级
    transfer_config.src_width = HAL_DMA_TRANSFER_WIDTH_32;                       // 源宽度
    transfer_config.dest_width = HAL_DMA_TRANSFER_WIDTH_32;                      // 目标宽度
    transfer_config.burst_length = 0;                                            // 爆发长度
    transfer_config.src_increment = HAL_DMA_ADDRESS_INC_NO_CHANGE;               // 源地址增量
    transfer_config.dest_increment = HAL_DMA_ADDRESS_INC_INCREMENT;              // 目标地址增量
    transfer_config.protection = HAL_DMA_PROTECTION_CONTROL_BUFFERABLE;          // 保护控制

    errcode_t ret = uapi_dma_configure_peripheral_transfer_lli(dma_channel, &transfer_config, trans_done);
    if (ret != ERRCODE_SUCC)
    {
        osal_printk("%s Configure the DMA fail. %x\r\n", "i2s dma lli", ret); // 配置DMA失败
        return 1;
    }
    return 0;
}

void i2s_pinmux(void)
{
    uapi_pin_set_mode(I2S_SCLK_PIN, I2S_SCLK_PIN_MODE);
    uapi_pin_set_mode(I2S_WS_PIN, I2S_WS_PIN_MODE);
    uapi_pin_set_mode(I2S_DO_PIN, I2S_DO_PIN_MODE);
    uapi_pin_set_mode(I2S_DI_PIN, I2S_DI_PIN_MODE);
}

// 环形缓冲区管理函数实现
void i2s_ring_buffer_init(void)
{
    // 初始化环形缓冲区管理器
    g_ring_buffer_mgr.write_index = 0;
    g_ring_buffer_mgr.read_index = 0;
    
    // 清空缓冲区就绪标志
    for (uint32_t i = 0; i < I2S_RING_BUFFER_NUMBER; i++) {
        g_ring_buffer_mgr.buffer_ready[i] = 0;
    }
    
    // 初始化互斥锁
    if (osal_mutex_init(&g_ring_buffer_mgr.buffer_mutex) != OSAL_SUCCESS) {
        osal_printk("Failed to initialize ring buffer mutex\r\n");
    }
}

int32_t i2s_ring_buffer_get_next_ready(uint32_t **buffer_ptr, uint32_t *buffer_size)
{
    int32_t buffer_index = -1;
    
    // 加锁保护缓冲区状态
    if (osal_mutex_lock(&g_ring_buffer_mgr.buffer_mutex) != OSAL_SUCCESS) {
        return -1;
    }
    
    // 检查当前读取索引的缓冲区是否就绪
    if (g_ring_buffer_mgr.buffer_ready[g_ring_buffer_mgr.read_index]) {
        buffer_index = g_ring_buffer_mgr.read_index;
        *buffer_ptr = g_i2s_dma_data[buffer_index];
        *buffer_size = CONFIG_I2S_TRANSFER_LEN_OF_DMA_LLI * sizeof(uint32_t);
        
        // 移动到下一个缓冲区
        g_ring_buffer_mgr.read_index = (g_ring_buffer_mgr.read_index + 1) % I2S_RING_BUFFER_NUMBER;
    }
    
    osal_mutex_unlock(&g_ring_buffer_mgr.buffer_mutex);
    return buffer_index;
}

void i2s_ring_buffer_mark_processed(uint32_t buffer_index)
{
    if (buffer_index >= I2S_RING_BUFFER_NUMBER) {
        return;
    }
    
    // 加锁保护缓冲区状态
    if (osal_mutex_lock(&g_ring_buffer_mgr.buffer_mutex) != OSAL_SUCCESS) {
        return;
    }
    
    // 标记缓冲区为未就绪（已处理）
    g_ring_buffer_mgr.buffer_ready[buffer_index] = 0;
    
    osal_mutex_unlock(&g_ring_buffer_mgr.buffer_mutex);
}

void i2s_ring_buffer_mark_ready(uint32_t buffer_index)
{
    if (buffer_index >= I2S_RING_BUFFER_NUMBER) {
        return;
    }
    
    // 加锁保护缓冲区状态
    if (osal_mutex_lock(&g_ring_buffer_mgr.buffer_mutex) != OSAL_SUCCESS) {
        return;
    }
    
    // 标记缓冲区为就绪
    g_ring_buffer_mgr.buffer_ready[buffer_index] = 1;
    
    osal_mutex_unlock(&g_ring_buffer_mgr.buffer_mutex);
}

// DMA传输完成回调函数
static void i2s_dma_trans_done_callback(uint8_t intr, uint8_t channel, uintptr_t arg)
{
    unused(channel);
    unused(arg);
    
    // 声明变量在switch之前
    uint32_t completed_buffer_index;
    
    switch (intr)
    {
    case HAL_DMA_INTERRUPT_TFR:
        g_cb_count++;
        
        // 计算当前完成的缓冲区索引
        completed_buffer_index = g_ring_buffer_mgr.write_index;
        
        // 标记当前缓冲区为就绪
        i2s_ring_buffer_mark_ready(completed_buffer_index);
        
        // 移动写入索引到下一个缓冲区
        g_ring_buffer_mgr.write_index = (g_ring_buffer_mgr.write_index + 1) % I2S_RING_BUFFER_NUMBER;
        
        if (osal_event_write(&g_i2s_dma_id, I2S_DMA_TRANSFER_EVENT) != OSAL_SUCCESS)
        {
            osal_printk("osal_event_write fail!\r\n"); // 写事件失败
            return;
        }
        break;
    case HAL_DMA_INTERRUPT_ERR:
        osal_printk("i2s DMA transfer error.\r\n"); // DMA传输错误
        break;
    default:
        break;
    }
}

void i2s_task_init(void)
{
    if (osal_event_init(&g_i2s_dma_id) != OSAL_SUCCESS)
    {
        return ; // 初始化事件失败
    }
    
    // 初始化环形缓冲区管理器
    i2s_ring_buffer_init();
    // uapi_dma_deinit();              // 反初始化DMA
    uapi_i2s_deinit(SIO_BUS_0);     // 反初始化I2S
    uapi_i2s_init(SIO_BUS_0, NULL); // 初始化I2S
    // sio_porting_i2s_pinmux();       // 配置I2S引脚复用
    i2s_pinmux();
    i2s_config_t config = {
        .drive_mode = 1,        // 主模式
        .transfer_mode = 0,     // 标准传输模式
        .data_width = 4,        // 数据宽度为 24 位
        .channels_num = 0,      // 2 通道
        .timing = 0,            // 标准时序模式
        .clk_edge = 1,          // 上升沿触发
        .div_number = 32,       // 分频系数
        .number_of_channels = 2 // 通道数
    };

    i2s_dma_attr_t attr = {
        .tx_dma_enable = 0,
        .tx_int_threshold = I2S_TX_INT_THRESHOLD,
        .rx_dma_enable = 1,
        .rx_int_threshold = I2S_RX_INT_THRESHOLD,
    };

    uapi_i2s_set_config(SIO_BUS_0, &config); // 设置I2S配置
    uapi_i2s_dma_config(SIO_BUS_0, &attr);   // 设置I2S DMA属性

    /* DMA init. */
    uapi_dma_init(); // 初始化DMA
    uapi_dma_open(); // 打开DMA

    dma_channel_t dma_channel = uapi_dma_get_lli_channel(0, HAL_DMA_HANDSHAKING_MAX_NUM);
    for (uint8_t i = 0; i < I2S_RING_BUFFER_NUMBER; i++)
    {
        if (i2s_add_dma_lli_node(i, dma_channel, i2s_dma_trans_done_callback) != 0)
        {
            osal_printk("i2s_add_dma_lli_node fail!\r\n"); // 添加DMA LLI节点失败
            return ;
        }
    }

    if (uapi_dma_enable_lli(dma_channel, i2s_dma_trans_done_callback, (uintptr_t)NULL) == ERRCODE_SUCC)
    {
        osal_printk("dma enable lli memory transfer succ!\r\n"); // 启用DMA LLI内存传输成功
    }
    hal_sio_set_rx_enable(SIO_BUS_0, 1);
    // uapi_i2s_read_start(SIO_BUS_0);
}


void stop_i2s_task(void)
{
    if (g_i2s_task_handle != NULL)
    {
        hal_sio_set_rx_enable(SIO_BUS_0, 0);
        uapi_dma_close();
        uapi_i2s_deinit(SIO_BUS_0);
        uapi_dma_deinit();

        osal_kthread_destroy(g_i2s_task_handle, 1);
        g_i2s_task_handle = NULL;
        osal_printk("task over\r\n");
    }
}
