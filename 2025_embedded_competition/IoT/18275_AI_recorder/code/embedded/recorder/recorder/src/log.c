#include "main.h"
#include "log.h"

// 运行时日志级别 - 默认为编译时设置，但可以更改
static int g_current_log_level = LOG_LEVEL;

// 日志级别名称，用于人类可读的输出
static const char* const LOG_LEVEL_NAMES[] = {
    "NONE",
    "ERROR",
    "INFO",
    "DEBUG"
};

/**
 * @brief 初始化日志系统
 * 配置初始日志级别并准备所需资源
 */
void recorder_log_init(void)
{
    g_current_log_level = LOG_LEVEL;
    LOG_INFO("Logging system initialized at level %s (%d)", 
             recorder_log_level_name(g_current_log_level), g_current_log_level);
}

/**
 * @brief 运行时设置日志级别
 * 允许在不重新编译的情况下更改详细程度
 * 
 * @param level 新的日志级别（使用LOG_LEVEL_XXX常量）
 */
void recorder_set_log_level(int level)
{
    if (level >= LOG_LEVEL_NONE && level <= LOG_LEVEL_DEBUG) {
        g_current_log_level = level;
        LOG_INFO("Log level changed to %s (%d)", 
                 recorder_log_level_name(level), level);
    }
}

/**
 * @brief 获取当前日志级别
 * 
 * @return int 当前日志级别
 */
int recorder_get_log_level(void)
{
    return g_current_log_level;
}

/**
 * @brief 将日志级别转换为字符串表示
 * 
 * @param level 日志级别值
 * @return const char* 日志级别的字符串名称
 */
const char* recorder_log_level_name(int level)
{
    if (level >= LOG_LEVEL_NONE && level <= LOG_LEVEL_DEBUG) {
        return LOG_LEVEL_NAMES[level];
    }
    return "UNKNOWN";
}

/**
 * @brief 调试辅助函数：以十六进制打印字节数组内容
 * 仅在日志级别为DEBUG或更高时有效
 * 
 * @param prefix 打印的标签前缀
 * @param data 要打印的字节数组指针
 * @param len 字节数组长度
 */
void recorder_debug_print_bytes(const char *prefix, const uint8_t *data, int len)
{
#if LOG_LEVEL >= LOG_LEVEL_DEBUG
    if (g_current_log_level >= LOG_LEVEL_DEBUG) {
        osal_printk("[DEBUG] %s:", prefix);
        for (int i = 0; i < len; i++) {
            osal_printk(" %02X", data[i]); // 以两位十六进制格式打印每个字节
            
            // 每16个字节添加换行以提高可读性
            if ((i + 1) % 16 == 0 && i + 1 < len) {
                osal_printk("\r\n        ");
            }
        }
        osal_printk("\r\n");
    }
#else
    // 使用LOG_UNUSED宏防止编译器警告
    LOG_UNUSED(prefix);
    LOG_UNUSED(data);
    LOG_UNUSED(len);
#endif
}

/**
 * @brief 信息辅助函数：以十六进制打印字节数组内容
 * 仅在日志级别为INFO或更高时有效
 * 
 * @param prefix 打印的标签前缀
 * @param data 要打印的字节数组指针
 * @param len 字节数组长度
 */
void recorder_info_print_bytes(const char *prefix, const uint8_t *data, int len)
{
#if LOG_LEVEL >= LOG_LEVEL_INFO
    if (g_current_log_level >= LOG_LEVEL_INFO) {
        osal_printk("[INFO] %s:", prefix);
        for (int i = 0; i < len; i++) {
            osal_printk(" %02X", data[i]); // 以两位十六进制格式打印每个字节
            
            // 每16个字节添加换行以提高可读性
            if ((i + 1) % 16 == 0 && i + 1 < len) {
                osal_printk("\r\n        ");
            }
        }
        osal_printk("\r\n");
    }
#else
    // 使用LOG_UNUSED宏防止编译器警告
    LOG_UNUSED(prefix);
    LOG_UNUSED(data);
    LOG_UNUSED(len);
#endif
}