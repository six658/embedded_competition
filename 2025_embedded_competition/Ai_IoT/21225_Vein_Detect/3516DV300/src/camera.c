#include "camera.h"

// 错误处理函数
static void errno_exit(const char *s) {
    fprintf(stderr, "%s error %d, %s\n", s, errno, strerror(errno));
}

/**
 * 初始化摄像头设备
 * @param cam 摄像头结构体指针
 * @param device 设备路径，如"/dev/video0"
 * @param width 图像宽度
 * @param height 图像高度
 * @return 成功返回0，失败返回-1
 */
int camera_init(Camera *cam, const char *device, int width, int height) {
    struct v4l2_capability cap;
    struct v4l2_format fmt;
    struct v4l2_requestbuffers req;
    struct v4l2_buffer buf;

    // 初始化结构体
    memset(cam, 0, sizeof(Camera));
    cam->width = width;
    cam->height = height;

    // 打开设备
    cam->fd = open(device, O_RDWR | O_NONBLOCK, 0);
    if (cam->fd == -1) {
        fprintf(stderr, "Cannot open device: %s, error %d, %s\n", 
                device, errno, strerror(errno));
        return -1;
    }

    // 检查设备能力
    if (ioctl(cam->fd, VIDIOC_QUERYCAP, &cap) == -1) {
        errno_exit("VIDIOC_QUERYCAP");
        close(cam->fd);
        return -1;
    }

    if (!(cap.capabilities & V4L2_CAP_VIDEO_CAPTURE)) {
        fprintf(stderr, "%s is not a video capture device\n", device);
        close(cam->fd);
        return -1;
    }

    if (!(cap.capabilities & V4L2_CAP_STREAMING)) {
        fprintf(stderr, "%s does not support streaming i/o\n", device);
        close(cam->fd);
        return -1;
    }

    // 设置图像格式
    memset(&fmt, 0, sizeof(fmt));
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    fmt.fmt.pix.width = width;
    fmt.fmt.pix.height = height;
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV;
    fmt.fmt.pix.field = V4L2_FIELD_INTERLACED;

    if (ioctl(cam->fd, VIDIOC_S_FMT, &fmt) == -1) {
        errno_exit("VIDIOC_S_FMT");
        close(cam->fd);
        return -1;
    }

    // 请求缓冲区
    memset(&req, 0, sizeof(req));
    req.count = 1;
    req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    req.memory = V4L2_MEMORY_MMAP;

    if (ioctl(cam->fd, VIDIOC_REQBUFS, &req) == -1) {
        errno_exit("VIDIOC_REQBUFS");
        close(cam->fd);
        return -1;
    }

    // 查询缓冲区
    memset(&buf, 0, sizeof(buf));
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;
    buf.index = 0;

    if (ioctl(cam->fd, VIDIOC_QUERYBUF, &buf) == -1) {
        errno_exit("VIDIOC_QUERYBUF");
        close(cam->fd);
        return -1;
    }

    // 映射缓冲区
    cam->buffer_start = mmap(NULL, buf.length, PROT_READ | PROT_WRITE, MAP_SHARED, cam->fd, buf.m.offset);
    if (cam->buffer_start == MAP_FAILED) {
        errno_exit("mmap");
        close(cam->fd);
        return -1;
    }

    cam->buffer_length = buf.length;
    cam->is_initialized = 1;
    return 0;
}

/**
 * 开始摄像头数据流
 * @param cam 摄像头结构体指针
 * @return 成功返回0，失败返回-1
 */
int camera_start(Camera *cam) {
    if (!cam->is_initialized) {
        fprintf(stderr, "Camera not initialized\n");
        return -1;
    }

    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    
    // 队列缓冲区
    struct v4l2_buffer buf;
    memset(&buf, 0, sizeof(buf));
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;
    buf.index = 0;

    if (ioctl(cam->fd, VIDIOC_QBUF, &buf) == -1) {
        errno_exit("VIDIOC_QBUF");
        return -1;
    }

    // 开始数据流
    if (ioctl(cam->fd, VIDIOC_STREAMON, &type) == -1) {
        errno_exit("VIDIOC_STREAMON");
        return -1;
    }

    return 0;
}

/**
 * 捕获一帧图像
 * @param cam 摄像头结构体指针
 * @param frame_data 输出参数，指向捕获的帧数据
 * @param frame_size 输出参数，指向帧数据大小
 * @return 成功返回0，失败返回-1
 */
int camera_capture_frame(Camera *cam, unsigned char **frame_data, size_t *frame_size) {
    if (!cam->is_initialized) {
        fprintf(stderr, "Camera not initialized\n");
        return -1;
    }

    // 等待帧
    fd_set fds;
    struct timeval tv = {0};
    int r;

    FD_ZERO(&fds);
    FD_SET(cam->fd, &fds);

    tv.tv_sec = 2;
    r = select(cam->fd + 1, &fds, NULL, NULL, &tv);

    if (r == -1) {
        if (errno != EINTR) {
            errno_exit("select");
            return -1;
        }
    } else if (r == 0) {
        fprintf(stderr, "select timeout\n");
        return -1;
    }

    // 出队缓冲区
    struct v4l2_buffer buf;
    memset(&buf, 0, sizeof(buf));
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;
    buf.index = 0;

    if (ioctl(cam->fd, VIDIOC_DQBUF, &buf) == -1) {
        errno_exit("VIDIOC_DQBUF");
        return -1;
    }

    // 设置返回值
    *frame_data = (unsigned char*)cam->buffer_start;
    *frame_size = buf.bytesused;

    // 将缓冲区重新入队
    if (ioctl(cam->fd, VIDIOC_QBUF, &buf) == -1) {
        errno_exit("VIDIOC_QBUF");
        return -1;
    }

    return 0;
}

/**
 * 将YUYV格式转换为BGR格式
 * @param yuyv_data YUYV格式数据
 * @param width 图像宽度
 * @param height 图像高度
 * @param bgr_data 输出的BGR格式数据缓冲区
 * @return 成功返回0，失败返回-1
 */
int camera_yuyv_to_bgr(const unsigned char *yuyv_data, int width, int height, unsigned char *bgr_data) {
    int i, j;
    unsigned char *yuyv = (unsigned char *)yuyv_data;
    unsigned char *bgr = bgr_data;
    
    for (i = 0; i < height; i++) {
        for (j = 0; j < width; j += 2) {
            int y0 = yuyv[0];
            int u = yuyv[1];
            int y1 = yuyv[2];
            int v = yuyv[3];
            
            // 转换第一个像素
            int c = y0 - 16;
            int d = u - 128;
            int e = v - 128;
            
            int b = (298 * c + 516 * d + 128) >> 8;
            int g = (298 * c - 100 * d - 208 * e + 128) >> 8;
            int r = (298 * c + 409 * e + 128) >> 8;
            
            // 裁剪
            b = (b < 0) ? 0 : (b > 255) ? 255 : b;
            g = (g < 0) ? 0 : (g > 255) ? 255 : g;
            r = (r < 0) ? 0 : (r > 255) ? 255 : r;
            
            bgr[0] = b;
            bgr[1] = g;
            bgr[2] = r;
            
            // 转换第二个像素
            c = y1 - 16;
            
            b = (298 * c + 516 * d + 128) >> 8;
            g = (298 * c - 100 * d - 208 * e + 128) >> 8;
            r = (298 * c + 409 * e + 128) >> 8;
            
            // 裁剪
            b = (b < 0) ? 0 : (b > 255) ? 255 : b;
            g = (g < 0) ? 0 : (g > 255) ? 255 : g;
            r = (r < 0) ? 0 : (r > 255) ? 255 : r;
            
            bgr[3] = b;
            bgr[4] = g;
            bgr[5] = r;
            
            yuyv += 4;
            bgr += 6;
        }
    }
    
    return 0;
}

/**
 * 将BGR数据保存为PPM格式图像文件
 * @param bgr_data BGR格式数据
 * @param width 图像宽度
 * @param height 图像高度
 * @param filename 输出文件名
 * @return 成功返回0，失败返回-1
 */
int save_bgr_to_ppm(const unsigned char *bgr_data, int width, int height, const char *filename) {
    FILE *fp = fopen(filename, "wb");
    if (!fp) {
        fprintf(stderr, "Cannot open file: %s, error %d, %s\n", 
                filename, errno, strerror(errno));
        return -1;
    }
    
    // 写入PPM文件头
    fprintf(fp, "P6\n%d %d\n255\n", width, height);
    
    // 写入BGR数据 (PPM格式为RGB)
    unsigned char *rgb_data = (unsigned char*)malloc(width * height * 3);
    if (!rgb_data) {
        fprintf(stderr, "Memory allocation failed\n");
        fclose(fp);
        return -1;
    }
    
    // BGR转RGB
    for (int i = 0; i < width * height; i++) {
        rgb_data[i*3] = bgr_data[i*3+2];   // B -> R
        rgb_data[i*3+1] = bgr_data[i*3+1]; // G -> G
        rgb_data[i*3+2] = bgr_data[i*3];   // R -> B
    }
    
    // 写入数据
    size_t written = fwrite(rgb_data, 1, width * height * 3, fp);
    if (written != width * height * 3) {
        fprintf(stderr, "Error writing to file: wrote %zu bytes instead of %zu\n", 
                written, width * height * 3);
        free(rgb_data);
        fclose(fp);
        return -1;
    }
    
    free(rgb_data);
    fclose(fp);
    printf("Successfully saved BGR image to %s\n", filename);
    return 0;
}

/**
 * 将YUYV格式转换为YUV420格式
 * @param yuyv_data YUYV格式数据
 * @param width 图像宽度
 * @param height 图像高度
 * @param yuv420_data 输出的YUV420格式数据缓冲区
 * @return 成功返回0，失败返回-1
 */
int camera_yuyv_to_yuv420(const unsigned char *yuyv_data, int width, int height, unsigned char *yuv420_data) {
    unsigned char *yuv420_y = yuv420_data;
    unsigned char *yuv420_u = yuv420_data + width * height;
    unsigned char *yuv420_v = yuv420_data + width * height * 5 / 4;
    
    unsigned char *yuyv = (unsigned char *)yuyv_data;
    int i, j;

    // 提取Y值
    for (i = 0; i < height; i++) {
        for (j = 0; j < width; j++) {
            yuv420_y[i * width + j] = yuyv[(i * width + j) * 2];
        }
    }

    // 下采样并提取U和V值
    for (i = 0; i < height / 2; i++) {
        for (j = 0; j < width / 2; j++) {
            int yuyv_index = ((i * 2) * width + (j * 2)) * 2;
            yuv420_u[i * (width / 2) + j] = yuyv[yuyv_index + 1];
            yuv420_v[i * (width / 2) + j] = yuyv[yuyv_index + 3];
        }
    }
    
    return 0;
}

/**
 * 将 YUYV 格式转换为 YUV420SP（NV12）格式
 * @param yuyv_data  输入的 YUYV 数据
 * @param width      图像宽度
 * @param height     图像高度
 * @param yuv420sp_data 输出的 YUV420SP（NV12）数据缓冲区
 * @return 成功返回 0，失败返回 -1
 */
int camera_yuyv_to_yuv420sp(const unsigned char *yuyv_data, int width, int height, unsigned char *yuv420sp_data) {
    if (!yuyv_data || !yuv420sp_data || width <= 0 || height <= 0) {
        return -1;  // 参数检查
    }

    unsigned char *y_plane = yuv420sp_data;                  // Y 分量平面
    unsigned char *uv_plane = yuv420sp_data + width * height;  // UV 交错平面（NV12）

    // 提取 Y 分量（直接拷贝，YUYV 的 Y 已经是连续存储）
    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            y_plane[i * width + j] = yuyv_data[(i * width + j) * 2];
        }
    }

    // 提取并交错 UV 分量（NV12 格式：U0, V0, U1, V1, ...）
    for (int i = 0; i < height / 2; i++) {
        for (int j = 0; j < width / 2; j++) {
            int src_index = (i * 2 * width + j * 2) * 2;  // YUYV 像素索引
            int uv_index = i * width + j * 2;             // NV12 UV 平面索引

            uv_plane[uv_index]     = yuyv_data[src_index + 1];  // U 分量
            uv_plane[uv_index + 1] = yuyv_data[src_index + 3];  // V 分量
        }
    }

    return 0;
}

/**
 * 将YUV420数据保存为文件
 * @param yuv420_data YUV420格式数据
 * @param width 图像宽度
 * @param height 图像高度
 * @param filename 输出文件名
 * @return 成功返回0，失败返回-1
 */
int save_yuv420_to_file(const unsigned char *yuv420_data, int width, int height, const char *filename) {
    FILE *fp = fopen(filename, "wb");
    if (!fp) {
        fprintf(stderr, "Cannot open file: %s, error %d, %s\n", 
                filename, errno, strerror(errno));
        return -1;
    }
    
    // YUV420格式数据大小: width * height * 3/2
    size_t yuv420_size = width * height * 3 / 2;
    
    // 写入数据
    size_t written = fwrite(yuv420_data, 1, yuv420_size, fp);
    if (written != yuv420_size) {
        fprintf(stderr, "Error writing to file: wrote %zu bytes instead of %zu\n", 
                written, yuv420_size);
        fclose(fp);
        return -1;
    }
    
    fclose(fp);
    printf("Successfully saved YUV420 image to %s\n", filename);
    return 0;
}

/**
 * 停止摄像头数据流
 * @param cam 摄像头结构体指针
 * @return 成功返回0，失败返回-1
 */
int camera_stop(Camera *cam) {
    if (!cam->is_initialized) {
        return 0; // 已经清理或未初始化
    }

    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    
    if (ioctl(cam->fd, VIDIOC_STREAMOFF, &type) == -1) {
        errno_exit("VIDIOC_STREAMOFF");
        return -1;
    }

    return 0;
}

/**
 * 清理摄像头资源
 * @param cam 摄像头结构体指针
 */
void camera_cleanup(Camera *cam) {
    if (!cam->is_initialized) {
        return; // 已经清理或未初始化
    }

    // 停止数据流
    camera_stop(cam);
    
    // 解除映射
    if (munmap(cam->buffer_start, cam->buffer_length) == -1) {
        errno_exit("munmap");
    }
    
    // 关闭设备
    close(cam->fd);
    
    // 重置结构体
    memset(cam, 0, sizeof(Camera));
}
