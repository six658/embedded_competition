#include "driver_monitor.h"
#include "hi3863_comm.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <hi_i2c.h>
#include <hi_gpio.h>
#include <hi_time.h>
#include <hi_stdlib.h>
#include <hi_camera.h>
#include <hi_errno.h>
#include <hi_task.h>

static bool is_eye_closed = false;
static unsigned int close_start_time = 0;
static bool monitor_initialized = false;
static hi_handle camera_handle = NULL;

// 眼睛状态检测模型参数
#define EYE_OPEN_THRESHOLD 0.6f  // 睁眼阈值
#define EYE_CLOSE_THRESHOLD 0.4f // 闭眼阈值
#define EYE_REGION_WIDTH_RATIO 0.3f
#define EYE_REGION_HEIGHT_RATIO 0.2f
#define EYE_REGION_X_OFFSET_RATIO 0.35f
#define EYE_REGION_Y_OFFSET_RATIO 0.25f

// 模板匹配参数
#define TEMPLATE_MATCH_THRESHOLD 0.7f

// 左眼和右眼模板
static uint8_t *left_eye_template = NULL;
static uint8_t *right_eye_template = NULL;
static uint32_t template_width = 0;
static uint32_t template_height = 0;
static bool templates_initialized = false;

// 摄像头初始化
static hi_s32 init_camera(void) {
    hi_s32 ret;
    hi_camera_attr camera_attr = {0};
    
    // 配置摄像头参数
    camera_attr.resolution = HI_CAMERA_RESOLUTION_640_480;
    camera_attr.format = HI_CAMERA_PIXEL_FORMAT_YUV420_SP;
    camera_attr.fps = 30;
    
    // 初始化摄像头
    ret = hi_camera_init(&camera_attr, &camera_handle);
    if (ret != HI_ERR_SUCCESS) {
        printf("Failed to initialize camera: %d\n", ret);
        return ret;
    }
    
    // 启动摄像头
    ret = hi_camera_start(camera_handle);
    if (ret != HI_ERR_SUCCESS) {
        printf("Failed to start camera: %d\n", ret);
        hi_camera_deinit(camera_handle);
        return ret;
    }
    
    printf("Camera initialized successfully\n");
    return HI_ERR_SUCCESS;
}

// 初始化眼睛模板
static bool init_eye_templates(const uint8_t* frame_data, size_t width, size_t height) {
    if (!frame_data || width < 100 || height < 100) {
        return false;
    }
    
    // 计算眼睛区域
    uint32_t eye_region_width = (uint32_t)(width * EYE_REGION_WIDTH_RATIO);
    uint32_t eye_region_height = (uint32_t)(height * EYE_REGION_HEIGHT_RATIO);
    
    // 左眼区域
    uint32_t left_eye_x = (uint32_t)(width * EYE_REGION_X_OFFSET_RATIO);
    uint32_t left_eye_y = (uint32_t)(height * EYE_REGION_Y_OFFSET_RATIO);
    
    // 右眼区域
    uint32_t right_eye_x = (uint32_t)(width * (1.0f - EYE_REGION_X_OFFSET_RATIO - EYE_REGION_WIDTH_RATIO));
    uint32_t right_eye_y = left_eye_y;
    
    // 分配模板内存
    template_width = eye_region_width;
    template_height = eye_region_height;
    uint32_t template_size = eye_region_width * eye_region_height;
    
    left_eye_template = (uint8_t*)hi_malloc(template_size);
    right_eye_template = (uint8_t*)hi_malloc(template_size);
    
    if (!left_eye_template || !right_eye_template) {
        if (left_eye_template) hi_free(left_eye_template);
        if (right_eye_template) hi_free(right_eye_template);
        return false;
    }
    
    // 提取左眼模板
    for (uint32_t y = 0; y < eye_region_height; y++) {
        for (uint32_t x = 0; x < eye_region_width; x++) {
            uint32_t src_idx = (left_eye_y + y) * width + (left_eye_x + x);
            uint32_t dst_idx = y * eye_region_width + x;
            
            if (src_idx < width * height) {
                left_eye_template[dst_idx] = frame_data[src_idx];
            }
        }
    }
    
    // 提取右眼模板
    for (uint32_t y = 0; y < eye_region_height; y++) {
        for (uint32_t x = 0; x < eye_region_width; x++) {
            uint32_t src_idx = (right_eye_y + y) * width + (right_eye_x + x);
            uint32_t dst_idx = y * eye_region_width + x;
            
            if (src_idx < width * height) {
                right_eye_template[dst_idx] = frame_data[src_idx];
            }
        }
    }
    
    templates_initialized = true;
    printf("Eye templates initialized successfully\n");
    return true;
}

// 模板匹配函数
static float match_template(const uint8_t* image, size_t image_width, size_t image_height,
                           const uint8_t* template_data, size_t template_width, size_t template_height,
                           int x, int y) {
    if (!image || !template_data || 
        x < 0 || y < 0 || 
        x + template_width > image_width || 
        y + template_height > image_height) {
        return 0.0f;
    }
    
    uint32_t match_count = 0;
    uint32_t total_count = template_width * template_height;
    
    for (uint32_t ty = 0; ty < template_height; ty++) {
        for (uint32_t tx = 0; tx < template_width; tx++) {
            uint32_t image_idx = (y + ty) * image_width + (x + tx);
            uint32_t template_idx = ty * template_width + tx;
            
            // 简单比较像素差异
            if (abs(image[image_idx] - template_data[template_idx]) < 30) {
                match_count++;
            }
        }
    }
    
    return (float)match_count / total_count;
}

// 眼睛状态检测
static bool detect_eye_state(const uint8_t* frame_data, size_t width, size_t height) {
    if (!frame_data || width < 4 || height < 4) {
        return false;
    }
    
    // 如果模板未初始化，先初始化模板
    if (!templates_initialized) {
        return init_eye_templates(frame_data, width, height);
    }
    
    // 计算眼睛区域
    uint32_t eye_region_width = (uint32_t)(width * EYE_REGION_WIDTH_RATIO);
    uint32_t eye_region_height = (uint32_t)(height * EYE_REGION_HEIGHT_RATIO);
    
    // 左眼区域
    uint32_t left_eye_x = (uint32_t)(width * EYE_REGION_X_OFFSET_RATIO);
    uint32_t left_eye_y = (uint32_t)(height * EYE_REGION_Y_OFFSET_RATIO);
    
    // 右眼区域
    uint32_t right_eye_x = (uint32_t)(width * (1.0f - EYE_REGION_X_OFFSET_RATIO - EYE_REGION_WIDTH_RATIO));
    uint32_t right_eye_y = left_eye_y;
    
    // 模板匹配
    float left_eye_match = match_template(frame_data, width, height, 
                                         left_eye_template, template_width, template_height,
                                         left_eye_x, left_eye_y);
    
    float right_eye_match = match_template(frame_data, width, height, 
                                          right_eye_template, template_width, template_height,
                                          right_eye_x, right_eye_y);
    
    // 计算平均匹配度
    float avg_match = (left_eye_match + right_eye_match) / 2.0f;
    
    // 如果匹配度低于阈值，认为眼睛是闭着的
    return (avg_match < TEMPLATE_MATCH_THRESHOLD);
}

// 初始化驾驶员监测系统
bool init_driver_monitor() {
    if (monitor_initialized) {
        return true;
    }
    
    hi_s32 ret;
    
    // 初始化摄像头
    ret = init_camera();
    if (ret != HI_ERR_SUCCESS) {
        printf("Failed to initialize camera\n");
        return false;
    }
    
    monitor_initialized = true;
    printf("Driver monitor initialized successfully\n");
    return true;
}

// 获取一帧图像
static hi_s32 capture_frame(uint8_t** frame_data, size_t* width, size_t* height) {
    if (!camera_handle || !frame_data || !width || !height) {
        return HI_ERR_FAILURE;
    }
    
    hi_s32 ret;
    hi_camera_frame_info frame_info = {0};
    
    // 捕获一帧图像
    ret = hi_camera_capture_frame(camera_handle, &frame_info, 1000);
    if (ret != HI_ERR_SUCCESS) {
        printf("Failed to capture frame: %d\n", ret);
        return ret;
    }
    
    *frame_data = frame_info.data;
    *width = frame_info.width;
    *height = frame_info.height;
    
    return HI_ERR_SUCCESS;
}

// 释放帧资源
static void release_frame(hi_camera_frame_info* frame_info) {
    if (frame_info && frame_info->data) {
        hi_camera_release_frame(camera_handle, frame_info);
    }
}

// 处理摄像头帧数据
void process_camera_frame(void) {
    if (!monitor_initialized) {
        return;
    }
    
    uint8_t* frame_data = NULL;
    size_t width = 0;
    size_t height = 0;
    
    // 捕获一帧图像
    hi_s32 ret = capture_frame(&frame_data, &width, &height);
    if (ret != HI_ERR_SUCCESS) {
        return;
    }
    
    // 检测眼睛状态
    bool current_eye_state = detect_eye_state(frame_data, width, height);
    
    // 释放帧资源
    hi_camera_frame_info frame_info = {0};
    frame_info.data = frame_data;
    frame_info.width = width;
    frame_info.height = height;
    release_frame(&frame_info);
    
    if (current_eye_state && !is_eye_closed) {
        is_eye_closed = true;
        close_start_time = hi_get_tick();
        printf("Eye closed detected\n");
    } else if (!current_eye_state) {
        is_eye_closed = false;
        printf("Eye opened detected\n");
    }
    
    if (is_eye_closed) {
        unsigned int current_time = hi_get_tick();
        unsigned int duration = (current_time - close_start_time) / 1000; // 转换为秒
        
        if (duration >= EYE_CLOSE_ALERT_THRESHOLD) {
            send_alert_to_hi3863(ALERT_EYE_CLOSED);
            is_eye_closed = false; // 发送警报后重置状态
            printf("Eye closed alert sent: %u seconds\n", duration);
        }
    }
}

// 清理资源
void deinit_driver_monitor(void) {
    if (!monitor_initialized) {
        return;
    }
    
    if (templates_initialized) {
        if (left_eye_template) {
            hi_free(left_eye_template);
            left_eye_template = NULL;
        }
        
        if (right_eye_template) {
            hi_free(right_eye_template);
            right_eye_template = NULL;
        }
        
        templates_initialized = false;
    }
    
    if (camera_handle) {
        hi_camera_stop(camera_handle);
        hi_camera_deinit(camera_handle);
        camera_handle = NULL;
    }
    
    monitor_initialized = false;
    printf("Driver monitor deinitialized\n");
}  