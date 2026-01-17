/**
 * @brief 录音应用日志系统头文件
 */
#ifndef LOG_H
#define LOG_H

#include "main.h"

/**
 * @brief 日志级别定义
 */
#define LOG_LEVEL_NONE    0    /*!< 无日志输出 */
#define LOG_LEVEL_ERROR   1    /*!< 仅错误信息 */
#define LOG_LEVEL_INFO    2    /*!< 错误和信息消息 */
#define LOG_LEVEL_DEBUG   3    /*!< 包括调试信息的所有消息 */

/**
 * @brief 配置当前日志级别
 */
#ifndef LOG_LEVEL
#define LOG_LEVEL 2 /*!< 默认日志级别 */
#endif

/**
 * @brief 抑制未使用变量警告的实用宏
 */
#define LOG_UNUSED(var) ((void)(var))

/**
 * @brief 用于附加格式化的专用宏
 */
#define LOG_SEPARATOR "----------------------------------------"
#define LOG_DOUBLE_SEPARATOR "========================================"

/**
 * @brief 带自动级别检查的核心日志宏
 */
#if LOG_LEVEL >= LOG_LEVEL_ERROR
#define LOG_ERROR(fmt, ...) osal_printk("[ERROR] " fmt "\r\n", ##__VA_ARGS__)
#else
#define LOG_ERROR(fmt, ...) do { /* Empty */ } while(0)
#endif

#if LOG_LEVEL >= LOG_LEVEL_INFO
#define LOG_INFO(fmt, ...) osal_printk("[INFO] " fmt "\r\n", ##__VA_ARGS__)
#else
#define LOG_INFO(fmt, ...) do { /* Empty */ } while(0)
#endif

#if LOG_LEVEL >= LOG_LEVEL_DEBUG
#define LOG_DEBUG(fmt, ...) osal_printk("[DEBUG] " fmt "\r\n", ##__VA_ARGS__)
#else
#define LOG_DEBUG(fmt, ...) do { /* Empty */ } while(0)
#endif

// --- Additional logging helper macros ---

// Log separator lines at different levels
#if LOG_LEVEL >= LOG_LEVEL_ERROR
#define LOG_ERROR_SEP() LOG_ERROR(LOG_SEPARATOR)
#define LOG_ERROR_DOUBLE_SEP() LOG_ERROR(LOG_DOUBLE_SEPARATOR)
#else
#define LOG_ERROR_SEP() do { /* Empty */ } while(0)
#define LOG_ERROR_DOUBLE_SEP() do { /* Empty */ } while(0)
#endif

#if LOG_LEVEL >= LOG_LEVEL_INFO
#define LOG_INFO_SEP() LOG_INFO(LOG_SEPARATOR)
#define LOG_INFO_DOUBLE_SEP() LOG_INFO(LOG_DOUBLE_SEPARATOR)
#else
#define LOG_INFO_SEP() do { /* Empty */ } while(0)
#define LOG_INFO_DOUBLE_SEP() do { /* Empty */ } while(0)
#endif

#if LOG_LEVEL >= LOG_LEVEL_DEBUG
#define LOG_DEBUG_SEP() LOG_DEBUG(LOG_SEPARATOR)
#define LOG_DEBUG_DOUBLE_SEP() LOG_DEBUG(LOG_DOUBLE_SEPARATOR)
#else
#define LOG_DEBUG_SEP() do { /* Empty */ } while(0)
#define LOG_DEBUG_DOUBLE_SEP() do { /* Empty */ } while(0)
#endif

/**
 * @brief 日志系统函数声明
 */

/**
 * @brief 初始化日志系统
 */
void recorder_log_init(void);

/**
 * @brief 运行时设置日志级别
 * @param[in] level 新的日志级别（使用LOG_LEVEL_XXX常量）
 */
void recorder_set_log_level(int level);

/**
 * @brief 获取当前日志级别
 * @return 当前日志级别
 */
int recorder_get_log_level(void);

/**
 * @brief 将日志级别转换为字符串表示
 * @param[in] level 日志级别值
 * @return 日志级别的字符串名称
 */
const char* recorder_log_level_name(int level);

/**
 * @brief 调试辅助函数：以十六进制打印字节数组内容
 * @param[in] prefix 打印的标签前缀
 * @param[in] data 要打印的字节数组指针
 * @param[in] len 字节数组长度
 */
void recorder_debug_print_bytes(const char *prefix, const uint8_t *data, int len);

/**
 * @brief 信息辅助函数：以十六进制打印字节数组内容
 * @param[in] prefix 打印的标签前缀
 * @param[in] data 要打印的字节数组指针
 * @param[in] len 字节数组长度
 */
void recorder_info_print_bytes(const char *prefix, const uint8_t *data, int len);

// 为了向后兼容而创建的别名函数
#define debug_print_bytes recorder_debug_print_bytes
#define info_print_bytes recorder_info_print_bytes
#define set_log_level recorder_set_log_level
#define get_log_level recorder_get_log_level
#define log_init recorder_log_init
#define log_level_name recorder_log_level_name

#endif /* LOG_H */