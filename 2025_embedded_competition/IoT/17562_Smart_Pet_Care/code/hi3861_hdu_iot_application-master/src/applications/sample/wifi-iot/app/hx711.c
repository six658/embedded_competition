#include "hx711.h"
#include "hi_gpio.h"
#include "hi_time.h"
#include "hi_io.h"
#include <stdio.h>
#include "servo_control.h"    // 控制舵机
#include "iot_profile.h"      // 上报函数
#include "cmsis_os2.h"

extern osSemaphoreId_t g_feedDoneSem;

#define HX711_SCK  HI_GPIO_IDX_7
#define HX711_DT   HI_GPIO_IDX_6

#define GAP_VALUE 419                // 根据标定得到的增益值
static int32_t weight_maopi =  8030229;  // 电源正常接入时的空载原始值（避免未上电错误去皮）

static osMutexId_t g_weightMutex = NULL;

// 延时函数
static void delay_us(uint32_t us)
{
    hi_udelay(us);
}

// 读取 DT 电平
static hi_gpio_value read_dt_level(void)
{
    hi_gpio_value val = HI_GPIO_VALUE1;
    hi_gpio_get_input_val(HX711_DT, &val);
    return val;
}

// 读取 24bit 原始数据，带超时保护
static int32_t hx711_read_raw(void)
{
    int32_t count = 0;
    hi_gpio_value val;
    int timeout = 0;

    // 等待 DT 变为低电平（数据准备好），超时1秒返回错误
    do {
        hi_gpio_get_input_val(HX711_DT, &val);
        delay_us(10);
        if (++timeout > 100000) {
            printf("[HX711] Timeout waiting for data ready\n");
            return -1;
        }
    } while (val == HI_GPIO_VALUE1);

    // 读取 24 位数据
    for (int i = 0; i < 24; i++) {
        hi_gpio_set_ouput_val(HX711_SCK, HI_GPIO_VALUE1);
        delay_us(1);

        count <<= 1;
        hi_gpio_get_input_val(HX711_DT, &val);
        if (val == HI_GPIO_VALUE1) {
            count++;
        }

        hi_gpio_set_ouput_val(HX711_SCK, HI_GPIO_VALUE0);
        delay_us(1);
    }

    // 第 25 个脉冲：设置增益为 128（通道 A）
    hi_gpio_set_ouput_val(HX711_SCK, HI_GPIO_VALUE1);
    delay_us(1);
    hi_gpio_set_ouput_val(HX711_SCK, HI_GPIO_VALUE0);
    delay_us(1);

    // 24位有符号整数取补码（符号位扩展）
    count ^= 0x800000;

    return count;
}

// 动态校准空载去皮值（采样10次取平均）
void hx711_calibrate_zero(void)
{
    if (osMutexAcquire(g_weightMutex, osWaitForever) != osOK) {
        printf("[HX711] Failed to acquire mutex for calibration\n");
        return;
    }

    int32_t sum = 0;
    int valid_samples = 0;

    for (int i = 0; i < 10; i++) {
        int32_t raw = hx711_read_raw();
        if (raw >= 0) {
            sum += raw;
            valid_samples++;
            printf("[HX711][Calib] raw[%d] = %d\n", i, raw);
        } else {
            printf("[HX711][Calib] Invalid sample %d\n", i);
        }
        hi_sleep(50);
    }

    if (valid_samples > 0) {
        weight_maopi = sum / valid_samples;
        printf("[HX711] Calibrated zero offset = %d (from %d valid samples)\n", weight_maopi, valid_samples);
    } else {
        printf("[HX711] Calibration failed, keeping old maopi = %d\n", weight_maopi);
    }

    osMutexRelease(g_weightMutex);
}

// 初始化 GPIO 并动态采样去皮
void hx711_init(void)
{
    // 设置 SCK 为输出，初始为低
    hi_gpio_set_dir(HX711_SCK, HI_GPIO_DIR_OUT);
    hi_gpio_set_ouput_val(HX711_SCK, HI_GPIO_VALUE0);

    // 设置 DT 为输入
    hi_gpio_set_dir(HX711_DT, HI_GPIO_DIR_IN);

    if (g_weightMutex == NULL) {
        osMutexAttr_t mutex_attr = {
            .name = "WeightMutex",
            .attr_bits = osMutexRecursive
        };
        g_weightMutex = osMutexNew(&mutex_attr);
    }

    hi_sleep(1000); // 稍等 HX711 稳定

    // 动态采样去皮值
    hx711_calibrate_zero();
}

// 获取实物重量（单位：克）
int32_t hx711_get_weight(void)
{
    if (osMutexAcquire(g_weightMutex, osWaitForever) != osOK) {
        printf("[HX711] Failed to acquire mutex\n");
        return -1;
    }

    int32_t sum = 0;
    int valid_samples = 0;

    for (int i = 0; i < 10; i++) {
        int32_t raw = hx711_read_raw();
        if (raw >= 0) {
            sum += raw;
            valid_samples++;
            printf("[DEBUG] raw[%d] = %d\n", i, raw);
        } else {
            printf("[DEBUG] raw[%d] read error\n", i);
        }
        hi_sleep(10);
    }

    int32_t avg_raw = valid_samples > 0 ? sum / valid_samples : -1;
    int32_t weight = (avg_raw >= 0) ? (avg_raw - weight_maopi) / GAP_VALUE : -1;

    printf("[DEBUG] avg_raw = %d, maopi = %d, GAP = %d => weight = %d\n",
           avg_raw, weight_maopi, GAP_VALUE, weight);

    osMutexRelease(g_weightMutex);
    return weight;
}

static int32_t g_start_weight = 0;

void HX711_HandleStart(void)
{
    int32_t weight = hx711_get_weight();
    printf("[HX711] Initial Weight: %d g\n", weight);

    if (weight >= 0 && weight < 30) {
        printf("[HX711] Weight < 30g, feeding...\n");
        StartFeedCycle(1);

        if (g_feedDoneSem) {
            osStatus_t status = osSemaphoreAcquire(g_feedDoneSem, 10000);
            if (status != osOK) {
                printf("[HX711] Timeout waiting for feed completion!\n");
            } else {
                printf("[HX711] Feeding complete, now re-weighing...\n");
            }
        } else {
            hi_sleep(3000);
        }

        weight = hx711_get_weight();  // 重新称重
    }

    g_start_weight = weight;  // ✅ 现在才设置起始重量
    printf("[HX711] Start Weight (after feed if any): %d g\n", g_start_weight);
    ReportCurrentWeight(g_start_weight);
}

void HX711_HandleEnd(void)
{
    int32_t end_weight = hx711_get_weight();
    printf("[HX711] End Weight: %d g\n", end_weight);

    ReportCurrentWeight(end_weight);

    int32_t appetite = g_start_weight - end_weight;
    if (appetite < 0) appetite = 0;

    ReportAppetite(appetite);
}
