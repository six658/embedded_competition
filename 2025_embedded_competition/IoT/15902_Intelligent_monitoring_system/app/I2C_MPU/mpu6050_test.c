#include <stdio.h>
#include <unistd.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "mpu6050.h"
#include <math.h>
#include "oled_ssd1306.h"
#include "iot_gpio.h"
#include "iot_pwm.h"
#include "hi_io.h"
#include <time.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include "lwip/inet.h"

// 硬件定义
#define IOT_GPIO_IDX_10     10  // 红色LED
#define IOT_GPIO_IDX_12     12  // 黄色LED
#define IOT_GPIO_IDX_8      8   // 按钮
#define IOT_GPIO_IDX_9      9   // 蜂鸣器
#define IOT_PWM_PORT_PWM0   0   // PWM端口
#define ALARM_PORT          8888

// 参数定义
#define FALL_THRESHOLD        7.0f    // 摔倒阈值(m/s²)
#define BUTTON_TIMEOUT        10      // 按钮超时(秒)
#define STATIONARY_THRESHOLD  20      // 静止判定采样次数
#define STATIONARY_DELTA      1.5f    // 静止判定变化量(m/s²)
#define FILTER_N              7      // 滤波窗口大小
#define ACCEL_SCALE         16384.0f  // ±2g量程灵敏度(LSB/g)
#define SAMPLE_RATE          50       // 采样率(Hz)
#define SAMPLE_INTERVAL_US   (1000000/SAMPLE_RATE) // 采样间隔(μs)
// #define BUZZER_FREQ          2000     // 蜂鸣器频率(Hz)
// #define BUZZER_DUTY          50       // 蜂鸣器占空比(%)

// 全局变量
static volatile int g_buttonPressed = 0;
static volatile int g_fallDetected = 0;
static float g_accel_z_offset = 0;
static float g_accel_total = 0.0f;  // 总加速度
static float g_filtered_az = 0.0f;  // 滤波后的Z轴加速度（用于显示）
// 滤波缓冲区和索引
static float g_accel_x_buf[FILTER_N] = {0};
static float g_accel_y_buf[FILTER_N] = {0};
static float g_accel_z_buf[FILTER_N] = {0};
static int g_accel_x_idx = 0;
static int g_accel_y_idx = 0;
static int g_accel_z_idx = 0;

// 传感器数据结构体
typedef struct {
    float ax, ay, az;  // 加速度(m/s²)
    float gx, gy, gz;  // 角速度(rad/s)
} SensorData;

// 滤波函数
float filter(float new_val, float *buf, int *idx) {
    buf[*idx] = new_val;
    *idx = (*idx + 1) % FILTER_N;
    float sum = 0;
    for (int i = 0; i < FILTER_N; i++) {
        sum += buf[i];
    }
    return sum / FILTER_N;
}

// 按钮中断处理
static void OnButtonPressed(void) {
    g_buttonPressed = 1;
}

// 硬件初始化
static void InitHardware(void) {
    // 初始化LED
    IoTGpioInit(IOT_GPIO_IDX_12);
    IoTGpioSetDir(IOT_GPIO_IDX_12, IOT_GPIO_DIR_OUT);
    IoTGpioSetOutputVal(IOT_GPIO_IDX_12, 0);
    
    IoTGpioInit(IOT_GPIO_IDX_10);
    IoTGpioSetDir(IOT_GPIO_IDX_10, IOT_GPIO_DIR_OUT);
    IoTGpioSetOutputVal(IOT_GPIO_IDX_10, 0);
    
    // 初始化按钮
    IoTGpioInit(IOT_GPIO_IDX_8);
    hi_io_set_func(IOT_GPIO_IDX_8, HI_IO_FUNC_GPIO_8_GPIO);
    IoTGpioSetDir(IOT_GPIO_IDX_8, IOT_GPIO_DIR_IN);
    hi_io_set_pull(IOT_GPIO_IDX_8, HI_IO_PULL_UP);
    IoTGpioRegisterIsrFunc(IOT_GPIO_IDX_8, IOT_INT_TYPE_EDGE,
                           IOT_GPIO_EDGE_FALL_LEVEL_LOW, OnButtonPressed, NULL);
    
    // 初始化蜂鸣器
    IoTGpioInit(IOT_GPIO_IDX_9);
    hi_io_set_func(IOT_GPIO_IDX_9, HI_IO_FUNC_GPIO_9_PWM0_OUT);
    IoTGpioSetDir(IOT_GPIO_IDX_9, IOT_GPIO_DIR_OUT);
    IoTPwmInit(IOT_PWM_PORT_PWM0);
}

// 报警服务器任务
static void *AlarmServerTask(void *arg) {
    int server_fd, client_fd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_len = sizeof(client_addr);

    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        printf("Alarm socket create failed\n");
        return NULL;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(ALARM_PORT);

    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        printf("Alarm bind failed\n");
        close(server_fd);
        return NULL;
    }

    listen(server_fd, 1);
    printf("Alarm server listening on port %d\n", ALARM_PORT);

    while (1) {
        client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &addr_len);
        if (client_fd < 0) continue;

        printf("Alarm client connected\n");
        while (1) {
            if (g_fallDetected) {
                send(client_fd, "ALARM: FALL_DETECTED\n", 18, 0);
            }
            usleep(1000000);
        }
        close(client_fd);
    }
    close(server_fd);
    return NULL;
}

// 报警控制任务
static void *AlertTask(void *arg) {
    (void)arg;
    printf("AlertTask start!\n");
    char oled_buf[32];

    while (1) {
        if (g_fallDetected) {
            printf("[ALERT] 开始报警流程...\n");

            // 第一阶段：黄灯闪烁
            time_t startTime = time(NULL);
            int timeout = 0;
            while (!timeout) {
                int elapsed = time(NULL) - startTime;
                int remaining = BUTTON_TIMEOUT - elapsed;
                if (remaining < 0) remaining = 0;
                
                 printf("yellow\n");
                // OledShowString(0, 4, "yellow_led_light", FONT8x16);
                // snprintf(oled_buf, sizeof(oled_buf), "time: %ds", remaining);
                // OledShowString(0, 6, oled_buf, FONT8x16);
                // 黄灯亮时蜂鸣器响，黄灯灭时蜂鸣器停（500ms周期）
                IoTGpioSetOutputVal(IOT_GPIO_IDX_12, 1);  // 黄灯亮
                IoTPwmStart(IOT_PWM_PORT_PWM0, 50, 4000);  // 蜂鸣器响
                usleep(500000);  // 持续500ms
                
                IoTGpioSetOutputVal(IOT_GPIO_IDX_12, 0);  // 黄灯灭
                IoTPwmStop(IOT_PWM_PORT_PWM0);  // 蜂鸣器停
                usleep(500000);  // 持续500ms

                if (g_buttonPressed) {
                    IoTGpioSetOutputVal(IOT_GPIO_IDX_12, 0);
                    g_buttonPressed = g_fallDetected = 0;
                    OledShowString(0, 6, "                    ", FONT8x16);
                    printf("[ALERT] 用户取消报警\n");
                    break;
                }
                if (elapsed >= BUTTON_TIMEOUT) timeout = 1;

                // IoTGpioSetOutputVal(IOT_GPIO_IDX_12, 1);
                // usleep(500000);
                // IoTGpioSetOutputVal(IOT_GPIO_IDX_12, 0);
                // usleep(500000);
            }

            // 第二阶段：红灯+蜂鸣器
            if (g_fallDetected) {
                printf("red\n");
                IoTGpioSetOutputVal(IOT_GPIO_IDX_10, 1);
                IoTPwmStart(IOT_PWM_PORT_PWM0, 50, 4000);
                //OledShowString(0, 6, "red_led_light", FONT8x16);

                while (g_fallDetected) {
                    if (g_buttonPressed) {
                        IoTGpioSetOutputVal(IOT_GPIO_IDX_10, 0);
                        IoTPwmStop(IOT_PWM_PORT_PWM0);
                        g_buttonPressed = g_fallDetected = 0;
                        OledShowString(0, 6, "                    ", FONT8x16);
                        printf("[ALERT] 用户关闭警报\n");
                    }
                    usleep(200000);
                }
            }
        }
        usleep(100000);
    }
    return NULL;
}

// 读取MPU6050原始数据
static int ReadSensorData(mpu6050_data_t *raw, SensorData *processed) {
    if (mpu6050_read(raw) != 0) {
        return -1;
    }
      char oled_buf[32];
    // 打印原始数据（调试用）
     printf("Raw accel_x: %d, accel_y: %d, accel_z: %d; gyro_x: %d, gyro_y: %d, gyro_z: %d\n",
          raw->accel_x, raw->accel_y, raw->accel_z,
          raw->gyro_x, raw->gyro_y, raw->gyro_z);
    // snprintf(oled_buf, sizeof(oled_buf), "AX:%6d AY:%6d", raw->accel_x, raw->accel_y);
    // OledShowString(0, 0, oled_buf, FONT8x16);
    
    // snprintf(oled_buf, sizeof(oled_buf), "AZ:%6d", raw->accel_z);
    // OledShowString(0, 2, oled_buf, FONT8x16);
    
   
    
    // 转换加速度数据(m/s²)
    processed->ax = (raw->accel_x / ACCEL_SCALE) * 9.80665f;
    processed->ay = (raw->accel_y / ACCEL_SCALE) * 9.80665f;
    processed->az = (raw->accel_z / ACCEL_SCALE) * 9.80665f - g_accel_z_offset;
    
    // 转换角速度数据(rad/s)
    processed->gx = (raw->gyro_x / 16.384f) * (3.1415926f / 180.0f);
    processed->gy = (raw->gyro_y / 16.384f) * (3.1415926f / 180.0f);
    processed->gz = (raw->gyro_z / 16.384f) * (3.1415926f / 180.0f);
    
    return 0;
}

// 检测摔倒状态
static int DetectFall(const SensorData *data, int *stationary_count) {
    // 计算滤波后的数据
    float filtered_ax = filter(data->ax, g_accel_x_buf, &g_accel_x_idx);
    float filtered_ay = filter(data->ay, g_accel_y_buf, &g_accel_y_idx);
    g_filtered_az = filter(data->az, g_accel_z_buf, &g_accel_z_idx);  // 保存滤波后的Z轴值（用于显示）
    
    // 计算总加速度（滤波后的数据）
    g_accel_total = sqrt(filtered_ax*filtered_ax + filtered_ay*filtered_ay + g_filtered_az*g_filtered_az);

    // 静止状态检测
    // static float last_az = 0;
    // if (fabs(g_filtered_az - last_az) < STATIONARY_DELTA) {
    //     (*stationary_count)++;
    // } else {
    //     *stationary_count = 0;
    // }
    // last_az = g_filtered_az;

    // 摔倒条件判断
    if ((g_filtered_az < FALL_THRESHOLD) && (*stationary_count < STATIONARY_THRESHOLD)) {
        return 1;
    }
    return 0;
}

// 显示数据（仅总加速度和滤波后的Z轴值）
static void DisplayData(int stationary_count, int fall_detected) {
    char oled_buf[32];
    
    // OLED显示：第一行总加速度，第二行滤波后Z轴值
    // snprintf(oled_buf, sizeof(oled_buf), "a: %.2f", g_accel_total);
    // OledShowString(0, 0, oled_buf, FONT8x16);
    // snprintf(oled_buf, sizeof(oled_buf), "z: %.2f", g_filtered_az);
    // OledShowString(0, 2, oled_buf, FONT8x16);
    
    // 控制台输出（每秒一次）
    static time_t last_print = 0;
    time_t now = time(NULL);
    if (now != last_print) {
        printf("[DATA] 总加速度=%.2f, 滤波后Z轴=%.2f\n", g_accel_total, g_filtered_az);
        last_print = now;
    }
}

// MPU6050任务
static void *Mpu6050Task(void *arg) {
    (void)arg;
    mpu6050_data_t raw_data;
    SensorData processed_data;
    int stationary_count = 0;
    int cali_samples = 0;

    printf("Mpu6050Task start!\n");
    OledInit();
    OledFillScreen(0x00);
    
    // 初始化MPU6050（增加重试）
    int init_retry = 5;
    while (init_retry-- > 0 && mpu6050_init() != 0) {
        printf("[MPU6050] 初始化失败，剩余重试: %d\n", init_retry);
        usleep(100000);
    }
    if (init_retry < 0) {
        printf("[MPU6050] 初始化失败，任务退出!\n");
        return NULL;
    }

    // 校准阶段
    printf("[MPU6050] 校准中...\n");
    time_t cali_start = time(NULL);
    while ((time(NULL) - cali_start) < 3) {
        if (ReadSensorData(&raw_data, &processed_data) == 0) {
            g_accel_z_offset += processed_data.az + 9.80665f;
            cali_samples++;
        }
        usleep(SAMPLE_INTERVAL_US);
    }
    if (cali_samples > 0) {
        g_accel_z_offset = (g_accel_z_offset / cali_samples) - 9.80665f;
        printf("[MPU6050] 校准完成. Z偏移:%.2f\n", g_accel_z_offset);
    }

    // 主循环
    while (1) {
        if (ReadSensorData(&raw_data, &processed_data) == 0) {
            // 摔倒检测
            int fall_status = DetectFall(&processed_data, &stationary_count);
            if (fall_status && !g_fallDetected) {
                g_fallDetected = 1;
                printf("[ALERT] 检测到摔倒! 滤波后Z轴=%.2f\n", g_filtered_az);               
            }

            // 显示数据（总加速度和Z轴值）
            DisplayData(stationary_count, g_fallDetected);
        }
        usleep(SAMPLE_INTERVAL_US);
    }
    return NULL;
}

// 主入口函数
static void FallDetectionEntry(void) {
    osThreadAttr_t attr = {
        .name = "Mpu6050Task",
        .stack_size = 4096,
        .priority = osPriorityNormal
    };

    InitHardware();
    
    // 创建任务
    if (osThreadNew((osThreadFunc_t)Mpu6050Task, NULL, &attr) == NULL) {
        printf("创建MPU6050任务失败!\n");
    }

    attr.name = "AlertTask";
    attr.stack_size = 2048;
    if (osThreadNew((osThreadFunc_t)AlertTask, NULL, &attr) == NULL) {
        printf("创建报警任务失败!\n");
    }

    attr.name = "AlarmServerTask";
    if (osThreadNew((osThreadFunc_t)AlarmServerTask, NULL, &attr) == NULL) {
        printf("创建报警服务器任务失败!\n");
    }
}

SYS_RUN(FallDetectionEntry);