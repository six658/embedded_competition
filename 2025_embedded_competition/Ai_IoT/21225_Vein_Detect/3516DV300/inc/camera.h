#ifndef CAMERA_H
#define CAMERA_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/videodev2.h>
#include <errno.h>

#define WIDTH 1280
#define HEIGHT 720

// 摄像头设备结构体
typedef struct {
    int fd;                 // 设备文件描述符
    void *buffer_start;     // 缓冲区起始地址
    size_t buffer_length;   // 缓冲区长度
    int width;              // 图像宽度
    int height;             // 图像高度
    int is_initialized;     // 初始化标志
} Camera;

// 函数声明
int camera_init(Camera *cam, const char *device, int width, int height);
int camera_start(Camera *cam);
int camera_capture_frame(Camera *cam, unsigned char **frame_data, size_t *frame_size);
int camera_yuyv_to_bgr(const unsigned char *yuyv_data, int width, int height, unsigned char *bgr_data);
int save_bgr_to_ppm(const unsigned char *bgr_data, int width, int height, const char *filename);
int camera_yuyv_to_yuv420(const unsigned char *yuyv_data, int width, int height, unsigned char *yuv420_data);
int camera_yuyv_to_yuv420sp(const unsigned char *yuyv_data, int width, int height, unsigned char *yuv420sp_data);
int save_yuv420_to_file(const unsigned char *yuv420_data, int width, int height, const char *filename);
int camera_stop(Camera *cam);
void camera_cleanup(Camera *cam);

#endif /* CAMERA_H */
