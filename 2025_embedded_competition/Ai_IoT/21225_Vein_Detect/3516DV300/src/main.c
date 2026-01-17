#include "camera.h"

int main() {
    Camera cam;
    unsigned char *frame_data = NULL;
    size_t frame_size = 0;
    
    // 初始化摄像头
    if (camera_init(&cam, "/dev/video0", WIDTH, HEIGHT) != 0) {
        fprintf(stderr, "Failed to initialize camera\n");
        return -1;
    }
    
    // 开始数据流
    if (camera_start(&cam) != 0) {
        fprintf(stderr, "Failed to start camera\n");
        camera_cleanup(&cam);
        return -1;
    }
    
    // 捕获一帧
    if (camera_capture_frame(&cam, &frame_data, &frame_size) != 0) {
        fprintf(stderr, "Failed to capture frame\n");
        camera_cleanup(&cam);
        return -1;
    }
    
    // 分配BGR缓冲区
    size_t bgr_size = cam.width * cam.height * 3;
    unsigned char *bgr_data = (unsigned char*)malloc(bgr_size);
    if (!bgr_data) {
        fprintf(stderr, "Memory allocation failed\n");
        camera_cleanup(&cam);
        return -1;
    }
    
    // 转换为BGR格式
    if (camera_yuyv_to_bgr(frame_data, cam.width, cam.height, bgr_data) != 0) {
        fprintf(stderr, "Failed to convert to BGR\n");
        free(bgr_data);
        camera_cleanup(&cam);
        return -1;
    }
    
    // 保存BGR图像为PPM格式
    if (save_bgr_to_ppm(bgr_data, cam.width, cam.height, "output.ppm") != 0) {
        fprintf(stderr, "Failed to save BGR image\n");
    }
    
    // 分配YUV420缓冲区
    size_t yuv420_size = cam.width * cam.height * 3 / 2;
    unsigned char *yuv420_data = (unsigned char*)malloc(yuv420_size);
    if (!yuv420_data) {
        fprintf(stderr, "Memory allocation failed\n");
        free(bgr_data);
        camera_cleanup(&cam);
        return -1;
    }
    
    // 转换为YUV420格式
    if (camera_yuyv_to_yuv420(frame_data, cam.width, cam.height, yuv420_data) != 0) {
        fprintf(stderr, "Failed to convert to YUV420\n");
        free(bgr_data);
        free(yuv420_data);
        camera_cleanup(&cam);
        return -1;
    }
    
    // 保存YUV420图像
    if (save_yuv420_to_file(yuv420_data, cam.width, cam.height, "output.yuv") != 0) {
        fprintf(stderr, "Failed to save YUV420 image\n");
    }
    
    printf("Successfully captured and saved images\n");
    
    // 释放资源
    free(bgr_data);
    free(yuv420_data);
    camera_cleanup(&cam);
    
    return 0;
}
    