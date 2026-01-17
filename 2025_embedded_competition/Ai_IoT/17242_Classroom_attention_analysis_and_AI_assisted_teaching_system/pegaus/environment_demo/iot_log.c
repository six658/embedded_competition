/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "iot_log.h"

static const char *g_logLevelName[EN_IOT_LOG_LEVEL_MAX] = {"TRACE", "DEBUG", "INFO", "WARN", "ERROR", "FATAL"};
static EnIotLogLevelT g_logLevel = EN_IOT_LOG_LEVEL_DEBUG;

EnIotLogLevelT IoTLogLevelGet(void)
{
    return g_logLevel;
}

const char *IoTLogLevelGetName(EnIotLogLevelT logLevel)
{
    const char *ret = "UNKNOWN";
    if (logLevel < EN_IOT_LOG_LEVEL_MAX) {
        ret = g_logLevelName[logLevel];
    }

    return ret;
}

int IoTLogLevelSet(EnIotLogLevelT level)
{
    int ret = -1;
    if (level < EN_IOT_LOG_LEVEL_MAX) {
        ret = 0;
        g_logLevel = level;
    }

    return ret;
} 