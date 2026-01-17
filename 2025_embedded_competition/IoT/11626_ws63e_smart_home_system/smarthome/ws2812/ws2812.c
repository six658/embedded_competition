#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "app_init.h"
#include "tcxo.h"
#include "math.h"
#include "pwm.h"

#define TEST_TCXO_DELAY_1000MS 1000
#define CONFIG_PWM_PIN 9                         
#define CONFIG_PWM_PIN_MODE 1
#define WS2812B_CNT 30
#define T1H 67                                    // 1码高电平占67%的周期数
#define T1L 33                                    // 1码低电平占33%的周期数
#define T0H 33                                    // 0码高电平占33%的周期数
#define T0L 67                                    // 0码低电平占67%的周期数
#define CONFIG_WS2812B_CHANNEL         3
#define CONFIG_WS2812B_GROUP_ID        1
#define CONFIG_WS2812B_PIN             3//灯的io口
#define CONFIG_WS2812B_PIN_MODE        1
#define OFFSET_INCREMENT 1                        // 每次滚动的增量
#define MAX_LED_OFFSET (65535 - OFFSET_INCREMENT) // 防止溢出的阈值

void generate_rainbow_colors(uint32_t *colors, uint16_t time_counter)
{
    const uint8_t max_brightness = 100; // 适当减小亮度，提高柔和度
    const float hue_step = 360.0f / WS2812B_CNT;

    //  防止计数器溢出
    uint16_t safe_counter = time_counter % 60000;
    // 计算波状偏移（让 LED 像波浪流动）  多个波叠加;
    float wave_offset = sin(safe_counter * 0.08f) * 50.0f + cos(safe_counter * 0.08f) * 30.0f;

    for (int i = 0; i < WS2812B_CNT; i++) {
        uint16_t hue = (uint16_t)(i * hue_step + safe_counter + wave_offset) % 360;
        float h = fmod(hue / 60.0f, 6.0f); // 标准化h范围

        // HSV→RGB转换
        uint8_t r;
        uint8_t g;
        uint8_t b;
        int sector = (int)h; // 用于表示 色相（Hue）所处的六分之一区间
        float f = h - sector;
        float p = max_brightness * (1 - 1.0f); // 固定饱和度
        float q = max_brightness * (1 - 1.0f * f);
        float t = max_brightness * (1 - 1.0f * (1 - f));

        switch (sector) {
            case 0: // 0:色相第一个扇区 红色 → 黄色（红满，绿递增）
                r = max_brightness;
                g = t;
                b = p;
                break;
            case 1: // 1:色相第二个扇区 黄色 → 绿色（绿满，红递减）
                r = q;
                g = max_brightness;
                b = p;
                break;
            case 2: // 2:色相第三个扇区 绿色 → 青色（绿满，蓝递增）
                r = p;
                g = max_brightness;
                b = t;
                break;
            case 3: // 3:色相第四个扇区 青色 → 蓝色（蓝满，绿递减）
                r = p;
                g = q;
                b = max_brightness;
                break;
            case 4: // 4:色相第五个扇区 蓝色 → 品红（蓝满，红递增）
                r = t;
                g = p;
                b = max_brightness;
                break;
            default: // 5:色相第六个扇区 品红 → 红色（红满，蓝递减）
                r = max_brightness;
                g = p;
                b = q;
                break;
        }

        // 限制动态亮度范围  动态亮度调整（让灯光更像呼吸/霓虹效果）
        uint8_t brightness = fmaxf(0, fminf(255, max_brightness + sin(safe_counter * 0.15f + i * 0.5f) * 30));

        // 颜色计算（Gamma校正） 255:满量程值;16:左移16位;8:左移8位;
        colors[i] = (((r * brightness) / 255) << 16) | (((g * brightness) / 255) << 8) | ((b * brightness) / 255);
    }
}
void ws2812b_send_color(uint32_t color)
{
    // WS2812B要求数据格式是GRB，不是RGB
    uint8_t r = (color >> 16) & 0xFF; // 绿色
    uint8_t g = (color >> 8) & 0xFF;  // 红色
    uint8_t b = color & 0xFF;         // 蓝色

    uint32_t grb = (g << 16) | (r << 8) | b; // 组合成GRB格式
    pwm_config_t pwm_cfg;
    pwm_cfg.offset_time = 0;
    pwm_cfg.cycles = 1; // 只输出一个波形
    pwm_cfg.repeat = false;

    // 发送24位数据 (GRB各8位)
    for (int i = 23; i >= 0; i--) {
        if (grb & (1 << i)) {
            // 发送1码
            pwm_cfg.high_time = T1H;
            pwm_cfg.low_time = T1L;
        } else {
            // 发送0码
            pwm_cfg.high_time = T0H;
            pwm_cfg.low_time = T0L;
        }

        uapi_pwm_open(CONFIG_WS2812B_CHANNEL, &pwm_cfg);
        uapi_pwm_start_group(CONFIG_WS2812B_GROUP_ID);
    }
    // WS2812B需要RESET信号 (至少50μs的低电平)
    // 可以通过设置PWM为低电平来实现
    pwm_cfg.high_time = 1;
    pwm_cfg.low_time = 40; // 50μs / (1.25μs) = 40, 但为了保险取更大值
    uapi_pwm_open(CONFIG_WS2812B_CHANNEL, &pwm_cfg);
    uapi_pwm_start_group(CONFIG_WS2812B_GROUP_ID);
}
void ws2812b_send_color_8(uint32_t *colors)
{
    uapi_pin_set_mode(CONFIG_WS2812B_PIN, CONFIG_WS2812B_PIN_MODE);
    uapi_pwm_deinit();
    uapi_pwm_init();
    uint8_t channelId = CONFIG_WS2812B_CHANNEL;
    uapi_pwm_set_group(CONFIG_WS2812B_GROUP_ID, &channelId, 1);
    // 定义PWM配置
    pwm_config_t pwm_cfg;
    pwm_cfg.offset_time = 0;
    pwm_cfg.cycles = 1; // 只输出一个波形
    pwm_cfg.repeat = false;

    // 将8个LED的RGB颜色转换为GRB格式并合并为一个192位的数据流
    uint32_t grb_data[WS2812B_CNT]; // 存储转换后的GRB数据

    // 首先转换所有颜色到GRB格式
    for (int i = 0; i < WS2812B_CNT; i++) {
        uint8_t r = (colors[i] >> 16) & 0xFF; // 红色
        uint8_t g = (colors[i] >> 8) & 0xFF;  // 绿色
        uint8_t b = colors[i] & 0xFF;         // 蓝色
        // 16:左移16位;8:左移8位;
        grb_data[i] = (g << 16) | (r << 8) | b; // GRB格式
    }
    // 发送所有LED的数据 (数据顺序是第一个LED到最后一个LED)
    for (int led = 0; led < WS2812B_CNT; led++) {
        for (int bit = 23; bit >= 0; bit--) { // 每个LED 24位数据
            if (grb_data[led] & (1 << bit)) {
                // 发送1码
                pwm_cfg.high_time = T1H;
                pwm_cfg.low_time = T1L;
            } else {
                // 发送0码
                pwm_cfg.high_time = T0H;
                pwm_cfg.low_time = T0L;
            }

            uapi_pwm_open(CONFIG_WS2812B_CHANNEL, &pwm_cfg);
            uapi_pwm_start_group(CONFIG_WS2812B_GROUP_ID);
        }
    }
    // WS2812B需要RESET信号 (至少50μs的低电平)
    pwm_cfg.high_time = 1;
    pwm_cfg.low_time = 40; // 50μs / (1.25μs) = 40，但为了保险取更大值
    uapi_pwm_open(CONFIG_WS2812B_CHANNEL, &pwm_cfg);
    uapi_pwm_start_group(CONFIG_WS2812B_GROUP_ID);
}
void ws2812b_xuancai(void)
{
    uapi_pin_set_mode(CONFIG_WS2812B_PIN, CONFIG_WS2812B_PIN_MODE);
    uapi_pwm_deinit();
    uapi_pwm_init();
    uint8_t channelId = CONFIG_WS2812B_CHANNEL;
    uapi_pwm_set_group(CONFIG_WS2812B_GROUP_ID, &channelId, 1);
    uint16_t offset = 0;
    uint32_t led_colors[WS2812B_CNT] = {0};
    for(offset=0;offset<MAX_LED_OFFSET;offset++)
    {
        generate_rainbow_colors(led_colors, offset); // 生成带有当前偏移的彩虹色
        ws2812b_send_color_8(led_colors);            // 发送颜色到LED
        osal_msleep(100);
    }
    if (offset >= MAX_LED_OFFSET) { // 增加偏移，实现滚动效果
        offset = 0;
    }
    
}

