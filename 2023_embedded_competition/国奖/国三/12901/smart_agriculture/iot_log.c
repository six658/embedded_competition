#include <iot_log.h>

static EnIotLogLevelT g_ioTLogLevel = EN_IOT_LOG_LEVEL_TRACE;
static const char *g_ioTLogLevelNames[] = {
    "TRACE",
    "DEBUG",
    "INFO ",
    "WARN ",
    "ERROR",
    "FATAL"
};

int IoTLogLevelSet(EnIotLogLevelT level)
{
    int ret = -1;
    if (level < EN_IOT_LOG_LEVEL_MAX) {
        g_ioTLogLevel = level;
        ret = 0;
    }
    return ret;
}

EnIotLogLevelT IoTLogLevelGet(void)
{
    return g_ioTLogLevel;
}

const char *IoTLogLevelGetName(EnIotLogLevelT logLevel)
{
    if (logLevel >= EN_IOT_LOG_LEVEL_MAX) {
        return "NULL ";
    } else {
        return g_ioTLogLevelNames[logLevel];
    }
}