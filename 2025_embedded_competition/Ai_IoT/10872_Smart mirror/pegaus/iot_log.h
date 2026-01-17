#ifndef IOT_LOG_H_
#define IOT_LOG_H_

#include <stdio.h>

/**
 * @brief
 */
typedef enum {
    EN_IOT_LOG_LEVEL_TRACE = 0,
    EN_IOT_LOG_LEVEL_DEBUG,
    EN_IOT_LOG_LEVEL_INFO,
    EN_IOT_LOG_LEVEL_WARN,
    EN_IOT_LOG_LEVEL_ERROR,
    EN_IOT_LOG_LEVEL_FATAL,
    EN_IOT_LOG_LEVEL_MAX,
}EnIotLogLevel;

/**
 * @brief:use this function to get the current output log
 * @return: the current output mask log, defined by en_iot_log_level_t
 */
EnIotLogLevel IoTLogLevelGet(void);

/**
 * @brief: use this function to get the debug level name
 * @parameter[in]:level, the level to get
 * @return: the mapped level name
 */
const char *IoTLogLevelGetName(EnIotLogLevel logLevel);

/**
 * @brief:use this function to set the current output log
 * @parameter[in] level:defined by en_iot_log_level_t
 * @return: 0 success while -1 failed
 */
int IoTLogLevelSet(EnIotLogLevel level);

#ifndef IOT_PRINT
#define IOT_PRINT(fmt, ...) \
    do \
    { \
        printf(fmt, ##__VA_ARGS__); \
    }while (0)
#endif

#ifdef CONFIG_LINKLOG_ENABLE

#define IOT_LOG(level, fmt, ...) \
    do \
    { \
        IOT_PRINT("[%s][%s] " fmt "\r\n", \
        IoTLogLevelGetName((level)), __FUNCTION__, ##__VA_ARGS__); \
    } while (0)

#define IOT_LOG_TRACE(fmt, ...) \
    do \
    { \
        if ((EN_IOT_LOG_LEVEL_TRACE) >= IoTLogLevelGet()) \
        { \
            IOT_LOG(EN_IOT_LOG_LEVEL_TRACE, fmt, ##__VA_ARGS__); \
        } \
    } while (0)

#define IOT_LOG_DEBUG(fmt, ...) \
    do \
    { \
        if ((EN_IOT_LOG_LEVEL_DEBUG) >= IoTLogLevelGet()) \
        { \
            IOT_LOG(EN_IOT_LOG_LEVEL_DEBUG, fmt, ##__VA_ARGS__); \
        } \
    } while (0)

#else
#define IOT_LOG(level, fmt, ...)
#define IOT_LOG_TRACE(fmt, ...)
#define IOT_LOG_DEBUG(fmt, ...)
#endif

#define IOT_LOG_INFO(fmt, ...)   IOT_LOG(EN_IOT_LOG_LEVEL_INFO, fmt, ##__VA_ARGS__)
#define IOT_LOG_WARN(fmt, ...)   IOT_LOG(EN_IOT_LOG_LEVEL_WARN, fmt, ##__VA_ARGS__)
#define IOT_LOG_ERROR(fmt, ...)  IOT_LOG(EN_IOT_LOG_LEVEL_ERROR, fmt, ##__VA_ARGS__)
#define IOT_LOG_FATAL(fmt, ...)  IOT_LOG(EN_IOT_LOG_LEVEL_FATAL, fmt, ##__VA_ARGS__)

#endif 