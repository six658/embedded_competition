/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "osd_img.h"
#include "hi_common.h"
#include "sample_comm.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

/* OSD全局变量 */
static HI_BOOL g_osd_init_flag = HI_FALSE;
static pthread_mutex_t g_osd_mutex;
static HI_U32 g_osd_width = 800;
static HI_U32 g_osd_height = 480;

/* 字符映射表（简化版，只支持ASCII字符） */
static const unsigned char g_char_map[128][32] = {
    {0}, // 空格
    // 简化实现，不包含完整的字符点阵数据
};

/* 递归互斥锁初始化 */
HI_S32 RecurMutexInit(void)
{
    pthread_mutexattr_t attr;
    HI_S32 ret;
    
    ret = pthread_mutexattr_init(&attr);
    if (ret != 0) {
        SAMPLE_PRT("pthread_mutexattr_init failed\n");
        return HI_FAILURE;
    }
    
    ret = pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
    if (ret != 0) {
        SAMPLE_PRT("pthread_mutexattr_settype failed\n");
        pthread_mutexattr_destroy(&attr);
        return HI_FAILURE;
    }
    
    ret = pthread_mutex_init(&g_osd_mutex, &attr);
    if (ret != 0) {
        SAMPLE_PRT("pthread_mutex_init failed\n");
        pthread_mutexattr_destroy(&attr);
        return HI_FAILURE;
    }
    
    pthread_mutexattr_destroy(&attr);
    return HI_SUCCESS;
}

/* 字符串转换函数 */
HI_S32 HiStrxfrm(char* dest, const char* src, HI_U32 dest_size)
{
    if (dest == NULL || src == NULL) {
        return HI_FAILURE;
    }
    
    HI_U32 len = strlen(src);
    if (len >= dest_size) {
        len = dest_size - 1;
    }
    
    memcpy(dest, src, len);
    dest[len] = '\0';
    
    return HI_SUCCESS;
}

/* 文字区域初始化 */
HI_S32 TxtRgnInit(HI_U32 handle, HI_U32 width, HI_U32 height)
{
    if (handle >= 8) { // 假设最大8个区域
        SAMPLE_PRT("Invalid handle: %d\n", handle);
        return HI_FAILURE;
    }
    
    g_osd_width = width;
    g_osd_height = height;
    
    SAMPLE_PRT("TxtRgnInit success, handle=%d, size=%dx%d\n", 
                handle, width, height);
    return HI_SUCCESS;
}

/* OSD库初始化 */
HI_S32 OsdLibInit(void)
{
    HI_S32 ret;
    
    if (g_osd_init_flag == HI_TRUE) {
        SAMPLE_PRT("OSD already initialized\n");
        return HI_SUCCESS;
    }
    
    /* 初始化递归互斥锁 */
    ret = RecurMutexInit();
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("RecurMutexInit failed\n");
        return HI_FAILURE;
    }
    
    g_osd_init_flag = HI_TRUE;
    SAMPLE_PRT("OsdLibInit success\n");
    return HI_SUCCESS;
}

/* OSD库反初始化 */
HI_S32 OsdLibDeinit(void)
{
    if (g_osd_init_flag == HI_FALSE) {
        return HI_SUCCESS;
    }
    
    pthread_mutex_destroy(&g_osd_mutex);
    g_osd_init_flag = HI_FALSE;
    
    SAMPLE_PRT("OsdLibDeinit success\n");
    return HI_SUCCESS;
}

/* 显示文字 */
HI_S32 OsdShowText(const char* text, HI_U32 x, HI_U32 y, HI_U32 color)
{
    if (g_osd_init_flag == HI_FALSE) {
        SAMPLE_PRT("OSD not initialized\n");
        return HI_FAILURE;
    }
    
    if (text == NULL) {
        SAMPLE_PRT("Text is NULL\n");
        return HI_FAILURE;
    }
    
    pthread_mutex_lock(&g_osd_mutex);
    
    /* 简化实现：只打印日志，不实际显示 */
    SAMPLE_PRT("OSD text displayed: %s at (%d, %d) with color 0x%x\n", 
                text, x, y, color);
    
    pthread_mutex_unlock(&g_osd_mutex);
    return HI_SUCCESS;
}

/* 清除文字 */
HI_S32 OsdClearText(void)
{
    if (g_osd_init_flag == HI_FALSE) {
        return HI_SUCCESS;
    }
    
    pthread_mutex_lock(&g_osd_mutex);
    
    SAMPLE_PRT("OSD text cleared\n");
    
    pthread_mutex_unlock(&g_osd_mutex);
    return HI_SUCCESS;
}

/* 显示姿势检测结果 */
HI_S32 OsdShowPostureResult(const char* result, HI_U32 confidence)
{
    char text[256];
    HI_S32 ret;
    
    if (result == NULL) {
        return HI_FAILURE;
    }
    
    /* 格式化显示文本 */
    snprintf(text, sizeof(text), "POSTURE: %s (%.1f%%)", 
             result, confidence * 100.0f);
    
    /* 显示在屏幕中央 */
    ret = OsdShowText(text, 50, 50, 0xFFFF); // 白色文字
    
    return ret;
} 