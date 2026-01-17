/**
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 *
 * Description: ADC Sample Source with WS2812B LED Control. \n
 *
 * History: \n
 * 2025-07-06, Create file. \n
 */
#include "pinctrl.h"
#include "soc_osal.h"
#include "adc.h"
#include "adc_porting.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "gpio.h"
#include "timer.h"
#include <stdint.h>

#define ADC_TASK_STACK_SIZE               0x1000
#define ADC_TASK_PRIO                     (osPriority_t)(17)
#define ADC_AUTO_SAMPLE_TEST_TIMES        1000

#define LIGHT_SENSOR_CONVERSION_FACTOR 3.3f

// ================== WS2812B 配置 ==================
#define WS2812B_GPIO_PIN        1           // 数据输出引脚
#define LED_QUANTITY            60          // 灯珠数量

// WS2812B协议时序参数（单位：ns）
#define WS2812B_T0H_NS  350   // 标准值
#define WS2812B_T0L_NS  800   // 标准值
#define WS2812B_T1H_NS  700   // 标准值
#define WS2812B_T1L_NS  600   // 标准值
#define WS2812B_RESET_US  200

// 光照阈值（mV）
#define LIGHT_THRESHOLD_MV      1540        // 1540mV阈值
#define CONTROL_GPIO9_PIN       9           //控制继电器引脚

// ========== 土壤湿度与雾化相关定义 ===========
#define SOIL_MOISTURE_ADC_CHANNEL        ADC_CHANNEL_5  // 使用ADC通道5
#define SOIL_MOISTURE_PIN                12             // GPIO12
#define FOGGING_GPIO_PIN                 4              // GPIO4
#define SOIL_MOISTURE_READ_INTERVAL_MS   1000           // 读取间隔1秒
#define ADC_MAX_VALUE                    4095           // 12位ADC最大值
#define ADC_REF_VOLTAGE                  3300           // 参考电压3.3V (单位:mV)
#define DRY_THRESHOLD_HIGH      2500    // 干燥阈值（单位:mV）
#define DRY_THRESHOLD_LOW       1800    // 微湿阈值（单位:mV）

typedef enum {
    SOIL_STATE_WET,         // 湿润（低电压）
    SOIL_STATE_MOIST,       // 微湿
    SOIL_STATE_DRY,         // 干燥（高电压）
} SoilMoistureState;

// ================== 全局变量 ==================
static uint8_t g_ledBuffer[LED_QUANTITY * 3] = {0};  // LED的GRB数据缓冲区
static bool g_ledsEnabled = false;  // LED使能状态
static uint32_t g_currentVoltage = 0;  // 当前电压值

// ========== 土壤湿度与雾化相关变量 ===========
static uint32_t g_soilMoistureValue = 0;
static bool g_soilAdcConversionComplete = false;
static bool g_needFogging = false; // 是否需要启动雾化

// ================== WS2812B 底层驱动函数 ==================
// 汇编实现的精确纳秒延时（不是很准确，要细调）
static void Delay_ns(uint32_t ns)
{
    if (ns == 0) return;
    uint32_t cycles = (ns * 240) / 1000;
    if (cycles == 0) cycles = 1;
    __asm__ volatile(
        "1: \n"
        "   addi %0, %0, -1 \n"
        "   bnez %0, 1b \n"
        : "+r" (cycles)
        :
        :
    );
}

// 输出高低电平
static void Gpio_Write(uint8_t level)
{
    uapi_gpio_set_val(WS2812B_GPIO_PIN, level ? GPIO_LEVEL_HIGH : GPIO_LEVEL_LOW);
}

// 发送1位数据
static void SendBit(uint8_t bit)
{
    if (bit) {
        Gpio_Write(1);
        Delay_ns(WS2812B_T1H_NS);
        Gpio_Write(0);
        Delay_ns(WS2812B_T1L_NS);
    } else {
        Gpio_Write(1);
        Delay_ns(WS2812B_T0H_NS);
        Gpio_Write(0);
        Delay_ns(WS2812B_T0L_NS);
    }
}

// 发送字节数据 (高位先行)
static void SendByte(uint8_t byte)
{
    for (uint8_t i = 0; i < 8; i++) {
        SendBit((byte >> (7 - i)) & 0x01);
    }
}

// 发送LED数据（支持多灯珠）
static void UpdateLeds(void)
{
    uint32_t irq_state = osal_irq_lock();
    uapi_pin_set_mode(WS2812B_GPIO_PIN, PIN_MODE_0);
    uapi_gpio_set_dir(WS2812B_GPIO_PIN, GPIO_DIRECTION_OUTPUT);
    for (uint32_t led = 0; led < LED_QUANTITY; led++) {
        SendByte(g_ledBuffer[led * 3]);
        SendByte(g_ledBuffer[led * 3 + 1]);
        SendByte(g_ledBuffer[led * 3 + 2]);
    }
    Gpio_Write(0);
    osal_irq_restore(irq_state);
    osal_msleep(WS2812B_RESET_US);
}

// 设置单颗LED颜色（参数为RGB，但内部按GRB存储）
static void SetLedColor(uint8_t ledIndex, uint8_t r, uint8_t g, uint8_t b)
{
    if (ledIndex >= LED_QUANTITY) return;
    g_ledBuffer[ledIndex * 3]     = g;
    g_ledBuffer[ledIndex * 3 + 1] = r;
    g_ledBuffer[ledIndex * 3 + 2] = b;
}

// 设置所有LED为关闭状态
static void SetAllLedsOff(void)
{
    for (uint8_t i = 0; i < LED_QUANTITY; i++) {
        SetLedColor(i, 0x00, 0x00, 0x00);
    }
}

// 设置所有LED为红色
static void SetAllLedsRed(void)
{
    for (uint8_t i = 0; i < LED_QUANTITY; i++) {
        SetLedColor(i, 0xFF, 0x00, 0x00);
    }
}

// 根据光照强度控制LED
static void ControlLedsByLight(uint32_t voltage)
{
    bool shouldEnable = (voltage < LIGHT_THRESHOLD_MV);
    
    if (shouldEnable && !g_ledsEnabled) {
        // 光照不足，开启LED
        g_ledsEnabled = true;
        SetAllLedsRed();
        UpdateLeds();
        osal_printk("Light level low (%dmV < %dmV) - LEDs ON\r\n", voltage, LIGHT_THRESHOLD_MV);
    } else if (!shouldEnable && g_ledsEnabled) {
        // 光照充足，关闭LED
        g_ledsEnabled = false;
        SetAllLedsOff();
        UpdateLeds();
        osal_printk("Light level high (%dmV >= %dmV) - LEDs OFF\r\n", voltage, LIGHT_THRESHOLD_MV);
    }
}

static void ControlGpio9ByVoltage(uint32_t voltage)
{
    static int last_gpio9_level = GPIO_LEVEL_LOW;
    // 只有当ADC通道4读取到的电压值高于2900mV时，GPIO9才输出高电平
    int new_level = (voltage > 2900) ? GPIO_LEVEL_HIGH : GPIO_LEVEL_LOW;
    uapi_gpio_set_val(CONTROL_GPIO9_PIN, new_level);
    // 检测上升沿：只有从低变高才发送
    if (last_gpio9_level == GPIO_LEVEL_LOW && new_level == GPIO_LEVEL_HIGH) {
        // 再次读取GPIO9电平，确保为高电平
        int confirm_level = uapi_gpio_get_val(CONTROL_GPIO9_PIN);
        if (confirm_level == GPIO_LEVEL_HIGH) {
            UpdateLeds();
        }
    }
    last_gpio9_level = new_level;
}

// 获取土壤湿度状态描述
const char* GetSoilStateDescription(SoilMoistureState state) {
    switch (state) {
        case SOIL_STATE_WET:    return "Wet";
        case SOIL_STATE_MOIST:  return "Moist";
        case SOIL_STATE_DRY:    return "Dry";
        default: return "Unknown";
    }
}

// 土壤湿度ADC采样回调
void SoilMoistureAdcCallback(uint8_t ch, uint32_t *buffer, uint32_t length, bool *next) 
{
    if (ch == SOIL_MOISTURE_ADC_CHANNEL && length > 0) {
        g_soilMoistureValue = buffer[0];
        g_soilAdcConversionComplete = true;
    }
    *next = false; // 只采样一次
}

// 读取土壤湿度传感器
void ReadSoilMoisture(void) {
    adc_scan_config_t config = {
       .type = 0,
       .threshold_l = 0.0f,
       .threshold_h = 3.3f,
       .freq = 1
    };
    g_soilAdcConversionComplete = false;
    errcode_t ret = uapi_adc_auto_scan_ch_enable(SOIL_MOISTURE_ADC_CHANNEL, config, SoilMoistureAdcCallback);
    if (ret != ERRCODE_SUCC) {
        osal_printk("Soil ADC enable failed: %d\r\n", ret);
        return;
    }
    uint32_t timeout = 100; 
    while (!g_soilAdcConversionComplete && timeout > 0) {
        osal_msleep(1);
        timeout--;
    }
    uapi_adc_auto_scan_ch_disable(SOIL_MOISTURE_ADC_CHANNEL);
    if (!g_soilAdcConversionComplete) {
        osal_printk("Soil ADC timeout!\r\n");
        return;
    }
    uint32_t voltage_mv = (g_soilMoistureValue * ADC_REF_VOLTAGE) / ADC_MAX_VALUE;
    SoilMoistureState state;
    if (voltage_mv >= DRY_THRESHOLD_HIGH) {
        state = SOIL_STATE_DRY;
        g_needFogging = true;
    } else if (voltage_mv >= DRY_THRESHOLD_LOW) {
        state = SOIL_STATE_MOIST;
        g_needFogging = true;
    } else {
        state = SOIL_STATE_WET;
        g_needFogging = false;
    }
    osal_printk("Soil: %dmV, State=%s, Fogging=%s\r\n", voltage_mv, GetSoilStateDescription(state), g_needFogging ? "ON" : "OFF");
}

void test_adc_callback(uint8_t ch, uint32_t *buffer, uint32_t length, bool *next) 
{ 
    UNUSED(next);
    for (uint32_t i = 0; i < length; i++) {
        uint32_t voltage = buffer[i];  // ADC原始值，单位mV
        g_currentVoltage = voltage;  // 更新当前电压值

        // 反转：用(最大电压-实际电压)表示光照强度
        uint32_t lightValue = (uint32_t)((ADC_REF_VOLTAGE - voltage) * LIGHT_SENSOR_CONVERSION_FACTOR * 100);
        uint32_t lightInt = lightValue / 100;
        uint32_t lightFrac = lightValue % 100;

        printf("channel: %d, voltage: %dmV, light: %u.%02ulx\r\n", 
               ch, voltage, lightInt, lightFrac);

        // 根据光照强度控制LED
        ControlLedsByLight(voltage);
        // 新增：根据电压控制GPIO9
        ControlGpio9ByVoltage(voltage);
    } 
}

static void *adc_task(const char *arg)
{
    UNUSED(arg);
    osal_printk("start adc sample test with WS2812B LED control and soil moisture/atomizer\r\n");
    // 初始化WS2812B GPIO
    uapi_pin_set_mode(WS2812B_GPIO_PIN, PIN_MODE_0);
    uapi_gpio_set_dir(WS2812B_GPIO_PIN, GPIO_DIRECTION_OUTPUT);
    // 初始化GPIO9为输出
    uapi_pin_set_mode(CONTROL_GPIO9_PIN, PIN_MODE_0);
    uapi_gpio_set_dir(CONTROL_GPIO9_PIN, GPIO_DIRECTION_OUTPUT);
    // 初始化ADC
    uapi_adc_init(ADC_CLOCK_500KHZ);
    uapi_adc_power_en(AFE_SCAN_MODE_MAX_NUM, true);
    // 初始化土壤湿度ADC和雾化模块GPIO
    uapi_pin_set_mode(SOIL_MOISTURE_PIN, 4); // GPIO12为ADC5
    uapi_pin_set_mode(FOGGING_GPIO_PIN, 2);  // GPIO4为普通GPIO输出（模式2）
    uapi_gpio_set_dir(FOGGING_GPIO_PIN, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(FOGGING_GPIO_PIN, GPIO_LEVEL_LOW);
    adc_scan_config_t config = {
        .type = 0,
        .freq = 1,
    };
    while (1)
    {
        // 1. 光照采集与LED控制（原有功能）
        uapi_adc_auto_scan_ch_enable(ADC_CHANNEL_4, config, test_adc_callback);
        uapi_adc_auto_scan_ch_disable(ADC_CHANNEL_4);
        // 2. 土壤湿度采集与雾化控制（新增功能）
        ReadSoilMoisture();
        if (g_needFogging) {
            uapi_gpio_set_val(FOGGING_GPIO_PIN, GPIO_LEVEL_HIGH);
        } else {
            uapi_gpio_set_val(FOGGING_GPIO_PIN, GPIO_LEVEL_LOW);
        }
        osal_msleep(2000); // 统一采样周期
    }
    return NULL;
}

static void adc_entry(void)
{
    osThreadAttr_t attr;

    attr.name = "ADCTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = ADC_TASK_STACK_SIZE;
    attr.priority = ADC_TASK_PRIO;

    if (osThreadNew((osThreadFunc_t)adc_task, NULL, &attr) == NULL) {
        /* Create task fail. */
    }
}

/* Run the adc_entry. */
app_run(adc_entry);