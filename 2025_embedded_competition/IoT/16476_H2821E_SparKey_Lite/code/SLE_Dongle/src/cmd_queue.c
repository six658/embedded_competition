

//==============================================================================
// 系统头文件
//==============================================================================
#include "securec.h"
#include "osal_debug.h"

//==============================================================================
// 项目头文件
//==============================================================================
#include "cmd_queue.h"

//==============================================================================
// 静态变量定义
//==============================================================================
static cmd_msg_t g_cmd_queue[CMD_QUEUE_SIZE];      // 命令队列缓冲区
static volatile uint32_t g_queue_head = 0;         // 队列头指针
static volatile uint32_t g_queue_tail = 0;         // 队列尾指针
static volatile uint32_t g_queue_count = 0;        // 队列中元素数量
static osal_mutex g_queue_mutex;                   // 队列互斥锁
static bool g_queue_initialized = false;           // 队列初始化标志

//==============================================================================
// 公共函数实现
//==============================================================================
/**
 * @brief 初始化命令队列
 */
void cmd_queue_init(void)
{
    if (g_queue_initialized) {
        return;
    }
    
    // 初始化互斥锁
    int ret = osal_mutex_init(&g_queue_mutex);
    if (ret != 0) {
        osal_printk("Failed to initialize mutex\n");
        return;
    }
    
    // 初始化队列参数
    g_queue_head = 0;
    g_queue_tail = 0;
    g_queue_count = 0;
    g_queue_initialized = true;
    
    osal_printk("Command queue initialized\n");
}

/**
 * @brief 向命令队列中添加数据
 * @param data 要添加的数据
 * @param len 数据长度
 * @return 0 成功，-1 失败
 */
int cmd_queue_put(const uint8_t *data, uint8_t len)
{
    // 参数检查
    if (!g_queue_initialized || data == NULL || len == 0 || len > MAX_CMD_LENGTH) {
        return -1;
    }
    
    osal_mutex_lock(&g_queue_mutex);
    
    // 队列满时，丢弃最老的数据
    if (g_queue_count >= CMD_QUEUE_SIZE) {
        g_queue_tail = (g_queue_tail + 1) % CMD_QUEUE_SIZE;
        g_queue_count--;
    }
    
    // 添加新数据
    memcpy(g_cmd_queue[g_queue_head].data, data, len);
    g_cmd_queue[g_queue_head].data_len = len;
    g_queue_head = (g_queue_head + 1) % CMD_QUEUE_SIZE;
    g_queue_count++;
    
    osal_mutex_unlock(&g_queue_mutex);
    return 0;
}

/**
 * @brief 从命令队列中获取数据
 * @param msg 用于存储获取数据的结构体
 * @return 0 成功，-1 队列为空
 */
int cmd_queue_get(cmd_msg_t *msg)
{
    // 参数检查
    if (!g_queue_initialized || msg == NULL) {
        return -1;
    }
    
    osal_mutex_lock(&g_queue_mutex);
    
    // 检查队列是否为空
    if (g_queue_count == 0) {
        osal_mutex_unlock(&g_queue_mutex);
        return -1;
    }
    
    // 获取数据
    memcpy(msg, &g_cmd_queue[g_queue_tail], sizeof(cmd_msg_t));
    g_queue_tail = (g_queue_tail + 1) % CMD_QUEUE_SIZE;
    g_queue_count--;
    
    osal_mutex_unlock(&g_queue_mutex);
    return 0;
}

/**
 * @brief 检查命令队列是否已初始化
 * @return true 已初始化，false 未初始化
 */
bool cmd_queue_is_initialized(void)
{
    return g_queue_initialized;
}