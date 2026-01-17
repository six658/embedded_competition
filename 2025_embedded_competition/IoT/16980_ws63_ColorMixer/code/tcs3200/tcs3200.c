#include <stdio.h>
#include "soc_osal.h"
#include "app_init.h"
#include "common_def.h"
#include "gpio.h"
#include "hal_gpio.h"
#include "pinctrl.h"
#include "watchdog.h"
#include <math.h>

/**************************************************************************************************/
/* TCS3200 改进版驱动实现                                           */
/**************************************************************************************************/

#define TCS3200_S0_PIN      10
#define TCS3200_S1_PIN      11
#define TCS3200_S2_PIN      12
#define TCS3200_S3_PIN      13
#define TCS3200_OUT_PIN     9

// 校准结构体
typedef struct {
    long white_r, white_g, white_b;   // 白色参考值
    long black_r, black_g, black_b;   // 黑色参考值
    float gain_r, gain_g, gain_b;     // 增益系数
    float offset_r, offset_g, offset_b; // 偏移系数
    bool is_calibrated;               // 是否已校准
} tcs3200_calibration_t;

// 全局校准数据
static tcs3200_calibration_t g_calibration = {0};

// 测量配置
#define MEASUREMENT_TIME_MS     1000      // 增加到1秒测量时间
#define SAMPLE_COUNT            10        // 增加样本数量
#define OUTLIER_THRESHOLD       0.3       // 异常值阈值(30%)

// 频率测量相关变量
static volatile uint32_t pulse_count = 0;
static volatile uint32_t system_tick_counter = 0;

// 私有函数声明
static void TCS3200_Set_Filter(uint8_t level_s2, uint8_t level_s3);
static long TCS3200_Measure_Frequency_Precise(void);
static uint8_t TCS3200_Frequency_To_RGB(long frequency, char color);
static void TCS3200_GPIO_ISR(uint8_t pin, uintptr_t param);
static uint32_t get_system_tick(void);
static void remove_outliers(long *data, int size, long *result);
static float calculate_std_dev(long *data, int size, long mean);
static void TCS3200_Load_Hardcoded_Calibration(void);


/**
 * @brief 系统时钟获取
 */
static uint32_t get_system_tick(void)
{
    return system_tick_counter;
}

/**
 * @brief 系统时钟更新任务
 */
static void system_tick_update(void)
{
    while (1) {
        osal_msleep(1);
        system_tick_counter++;
    }
}

/**
 * @brief GPIO中断服务函数
 */
static void TCS3200_GPIO_ISR(uint8_t pin, uintptr_t param)
{
    unused(pin);
    unused(param);
    pulse_count++;
}

/**
 * @brief 计算标准差
 */
static float calculate_std_dev(long *data, int size, long mean)
{
    float sum = 0.0;
    for (int i = 0; i < size; i++) {
        sum += (data[i] - mean) * (data[i] - mean);
    }
    return sqrt(sum / size);
}

/**
 * @brief 去除异常值
 */
static void remove_outliers(long *data, int size, long *result)
{
    // 计算平均值
    long sum = 0;
    for (int i = 0; i < size; i++) {
        sum += data[i];
    }
    long mean = sum / size;
    
    // 计算标准差
    float std_dev = calculate_std_dev(data, size, mean);
    
    // 去除异常值并重新计算平均值
    sum = 0;
    int valid_count = 0;
    for (int i = 0; i < size; i++) {
        if (abs(data[i] - mean) <= std_dev * 2) { // 2倍标准差内的数据
            sum += data[i];
            valid_count++;
        }
    }
    
    *result = valid_count > 0 ? sum / valid_count : mean;
}

/**
 * @brief 精确频率测量函数
 */
static long TCS3200_Measure_Frequency_Precise(void)
{
    long frequencies[SAMPLE_COUNT];
    
    printf("Taking %d samples over %dms each...\r\n", SAMPLE_COUNT, MEASUREMENT_TIME_MS);
    
    for (int i = 0; i < SAMPLE_COUNT; i++) {
        // 重置计数器
        pulse_count = 0;
        
        // 开始精确计时
        uint32_t start_tick = get_system_tick();
        
        // 等待测量时间
        osal_msleep(MEASUREMENT_TIME_MS);
        
        // 获取结果
        uint32_t end_tick = get_system_tick();
        uint32_t measured_pulses = pulse_count;
        uint32_t actual_time_ms = end_tick - start_tick;
        
        // 计算频率
        if (actual_time_ms > 0) {
            frequencies[i] = (measured_pulses * 1000) / actual_time_ms;
        } else {
            frequencies[i] = 0;
        }
        
        // 取消逐样本打印以减少日志
        // printf("Sample %d: %ld Hz\r\n", i+1, frequencies[i]);
        
        // 短暂间隔
        osal_msleep(50);
    }
    
    // 去除异常值并计算结果
    long final_freq;
    remove_outliers(frequencies, SAMPLE_COUNT, &final_freq);
    
    printf("Final frequency (outliers removed): %ld Hz\r\n", final_freq);
    return final_freq;
}

/**
 * @brief 加载固定的校准数据
 */
static void TCS3200_Load_Hardcoded_Calibration(void)
{
    printf("\r\n=== 加载固定校准数据 ===\r\n");

    // 设置固定的参考值
    g_calibration.black_r = 5230;
    g_calibration.black_g = 5382;
    g_calibration.black_b = 6388;

    g_calibration.white_r = 66693;
    g_calibration.white_g = 68105;
    g_calibration.white_b = 81252;

    printf("黑色参考值 (固定): R=%ld, G=%ld, B=%ld Hz\r\n", 
           g_calibration.black_r, g_calibration.black_g, g_calibration.black_b);
    printf("白色参考值 (固定): R=%ld, G=%ld, B=%ld Hz\r\n", 
           g_calibration.white_r, g_calibration.white_g, g_calibration.white_b);

    // 验证分母不为零
    if ((g_calibration.white_r - g_calibration.black_r) == 0 ||
        (g_calibration.white_g - g_calibration.black_g) == 0 ||
        (g_calibration.white_b - g_calibration.black_b) == 0) {
        
        printf("警告：校准失败，白色和黑色读数相同！\r\n");
        g_calibration.is_calibrated = false;
        return;
    }

    // 计算增益和偏移
    g_calibration.gain_r = 255.0f / (g_calibration.white_r - g_calibration.black_r);
    g_calibration.gain_g = 255.0f / (g_calibration.white_g - g_calibration.black_g);
    g_calibration.gain_b = 255.0f / (g_calibration.white_b - g_calibration.black_b);
    
    g_calibration.offset_r = -g_calibration.black_r * g_calibration.gain_r;
    g_calibration.offset_g = -g_calibration.black_g * g_calibration.gain_g;
    g_calibration.offset_b = -g_calibration.black_b * g_calibration.gain_b;
    
    printf("计算得到的增益: R=%.4f, G=%.4f, B=%.4f\r\n", 
           g_calibration.gain_r, g_calibration.gain_g, g_calibration.gain_b);
    printf("计算得到的偏移: R=%.2f, G=%.2f, B=%.2f\r\n", 
           g_calibration.offset_r, g_calibration.offset_g, g_calibration.offset_b);
    
    g_calibration.is_calibrated = true;
    
    printf("=== 校准数据加载完成 ===\r\n");
    osal_msleep(2000);
}


/**
 * @brief 频率转RGB值（使用校准数据）
 */
static uint8_t TCS3200_Frequency_To_RGB(long frequency, char color)
{
    if (!g_calibration.is_calibrated) {
        printf("警告：传感器未校准！\r\n");
        return 0;
    }
    
    float rgb_value = 0;
    
    switch (color) {
        case 'R':
            rgb_value = frequency * g_calibration.gain_r + g_calibration.offset_r;
            break;
        case 'G':
            rgb_value = frequency * g_calibration.gain_g + g_calibration.offset_g;
            break;
        case 'B':
            rgb_value = frequency * g_calibration.gain_b + g_calibration.offset_b;
            break;
        default:
            return 0;
    }
    
    if (rgb_value < 0) rgb_value = 0;
    if (rgb_value > 255) rgb_value = 255;
    
    return (uint8_t)(rgb_value + 0.5f);
}

/**
 * @brief 改进的颜色检测函数
 */
void TCS3200_Detect_Color_Precise(uint8_t* red, uint8_t* green, uint8_t* blue)
{
    long freq_r, freq_g, freq_b;

    if (!g_calibration.is_calibrated) {
        printf("错误：传感器未校准！请先运行校准程序\r\n");
        *red = *green = *blue = 0;
        return;
    }

    printf("\r\n=== 精确颜色检测 ===\r\n");
    
    printf("测量红色分量...\r\n");
    TCS3200_Set_Filter(GPIO_LEVEL_LOW, GPIO_LEVEL_LOW);
    freq_r = TCS3200_Measure_Frequency_Precise();
    *red = TCS3200_Frequency_To_RGB(freq_r, 'R');

    printf("测量绿色分量...\r\n");
    TCS3200_Set_Filter(GPIO_LEVEL_HIGH, GPIO_LEVEL_HIGH);
    freq_g = TCS3200_Measure_Frequency_Precise();
    *green = TCS3200_Frequency_To_RGB(freq_g, 'G');
    
    printf("测量蓝色分量...\r\n");
    TCS3200_Set_Filter(GPIO_LEVEL_LOW, GPIO_LEVEL_HIGH);
    freq_b = TCS3200_Measure_Frequency_Precise();
    *blue = TCS3200_Frequency_To_RGB(freq_b, 'B');
    
    printf("原始频率: R=%ld, G=%ld, B=%ld Hz\r\n", freq_r, freq_g, freq_b);
    printf("校准后RGB: R=%d, G=%d, B=%d\r\n", *red, *green, *blue);
    printf("=== 检测完成 ===\r\n");
}

/**
 * @brief TCS3200初始化
 */
bool TCS3200_Init(void)
{
    printf("初始化TCS3200传感器...\r\n");
    
    // 创建系统时钟任务
    osal_task *tick_task = osal_kthread_create((osal_kthread_handler)system_tick_update, 
                                                 NULL, "sys_tick", 1024);
    if (tick_task == NULL) {
        printf("创建系统时钟任务失败\r\n");
        return false;
    }
    osal_kthread_set_priority(tick_task, 30);

    // 配置GPIO引脚
    uapi_pin_set_mode(TCS3200_S0_PIN, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(TCS3200_S0_PIN, GPIO_DIRECTION_OUTPUT);
    uapi_pin_set_mode(TCS3200_S1_PIN, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(TCS3200_S1_PIN, GPIO_DIRECTION_OUTPUT);
    uapi_pin_set_mode(TCS3200_S2_PIN, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(TCS3200_S2_PIN, GPIO_DIRECTION_OUTPUT);
    uapi_pin_set_mode(TCS3200_S3_PIN, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(TCS3200_S3_PIN, GPIO_DIRECTION_OUTPUT);

    uapi_pin_set_mode(TCS3200_OUT_PIN, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(TCS3200_OUT_PIN, GPIO_DIRECTION_INPUT);
    
    if (uapi_gpio_register_isr_func(TCS3200_OUT_PIN, GPIO_INTERRUPT_RISING_EDGE, TCS3200_GPIO_ISR) != ERRCODE_SUCC) {
        printf("注册GPIO中断失败\r\n");
        return false;
    }
    
    uapi_gpio_enable_interrupt(TCS3200_OUT_PIN);

    // 设置频率缩放为20%
    uapi_gpio_set_val(TCS3200_S0_PIN, GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(TCS3200_S1_PIN, GPIO_LEVEL_LOW);

    osal_msleep(500);

    printf("TCS3200初始化成功！\r\n");
    return true;
}

/**
 * @brief 设置颜色滤波器
 */
static void TCS3200_Set_Filter(uint8_t level_s2, uint8_t level_s3)
{
    uapi_gpio_set_val(TCS3200_S2_PIN, level_s2);
    uapi_gpio_set_val(TCS3200_S3_PIN, level_s3);
    
    const char* filter_name;
    if (level_s2 == GPIO_LEVEL_LOW && level_s3 == GPIO_LEVEL_LOW) {
        filter_name = "RED";
    } else if (level_s2 == GPIO_LEVEL_HIGH && level_s3 == GPIO_LEVEL_HIGH) {
        filter_name = "GREEN";
    } else if (level_s2 == GPIO_LEVEL_LOW && level_s3 == GPIO_LEVEL_HIGH) {
        filter_name = "BLUE";
    } else {
        filter_name = "CLEAR";
    }
    
    printf("滤波器设置为 %s\r\n", filter_name);
    osal_msleep(200);
}

/**************************************************************************************************/
/* 应用主入口                                                                                     */
/**************************************************************************************************/

static void *tcs3200_main_task(const char *arg)
{
    unused(arg);
    uint8_t r, g, b;
    uint32_t measurement_count = 0;

    printf("TCS3200 精确颜色传感器测试\r\n");
    
    osal_msleep(2000);

    if (!TCS3200_Init()) {
        printf("TCS3200初始化失败！\r\n");
        return NULL;
    }

    // 加载固定的校准数据而不是运行交互式校准
    TCS3200_Load_Hardcoded_Calibration();
    
    if (!g_calibration.is_calibrated) {
        printf("校准数据加载失败！程序退出\r\n");
        return NULL;
    }


    printf("开始RGB精确测量...\r\n");
    osal_msleep(2000);

    while (1) {
        measurement_count++;
        printf("\r\n########## 测量 #%u ##########\r\n", measurement_count);
        
        TCS3200_Detect_Color_Precise(&r, &g, &b);
        
        printf("最终结果: RGB(%d, %d, %d)\r\n", r, g, b);
        
        // 颜色分析
        uint16_t total = r + g + b;
        if (total > 0) {
            printf("亮度: %d, ", total);
            
            if (r > g && r > b && r > 150) {
                printf("主要颜色: 红色\r\n");
            } else if (g > r && g > b && g > 150) {
                printf("主要颜色: 绿色\r\n");
            } else if (b > r && b > g && b > 150) {
                printf("主要颜色: 蓝色\r\n");
            } else if (total > 600) {
                printf("主要颜色: 白色/亮色\r\n");
            } else if (total < 50) {
                printf("主要颜色: 黑色/暗色\r\n");
            } else {
                printf("主要颜色: 混合色\r\n");
            }
        }
        
        printf("################################\r\n");
        
        osal_msleep(5000);
        uapi_watchdog_kick();
    }

    return NULL;
}

static void tcs3200_entry(void)
{
    uint32_t ret;
    osal_task *taskid;

    printf("TCS3200精确测量应用启动...\r\n");

    osal_kthread_lock();
    taskid = osal_kthread_create((osal_kthread_handler)tcs3200_main_task, NULL, "tcs3200_main", 1024 * 4);
    ret = osal_kthread_set_priority(taskid, 25);
    if (ret != OSAL_SUCCESS) {
        printf("创建tcs3200_main任务失败\n");
    }
    osal_kthread_unlock();
}

app_run(tcs3200_entry);