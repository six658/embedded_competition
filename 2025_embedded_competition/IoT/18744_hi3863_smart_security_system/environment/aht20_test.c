#include "pinctrl.h"
#include "i2c.h"
#include "osal_debug.h"
#include "ssd1306_fonts.h"
#include "ssd1306.h"
#include "soc_osal.h"
#include "aht20.h"
#include "app_init.h"
#include "cmsis_os2.h"
#include "pwm.h"
#include "gpio.h"
#include "common_def.h"
#include "watchdog.h"

#define CONFIG_I2C_SCL_MASTER_PIN 15
#define CONFIG_I2C_SDA_MASTER_PIN 16
#define CONFIG_I2C_MASTER_PIN_MODE 2

#define I2C_MASTER_ADDR 0x0
#define I2C_SLAVE1_ADDR 0x38
#define I2C_SET_BANDRATE 400000
#define I2C_TASK_STACK_SIZE 0x1000//I2C栈大小
#define I2C_TASK_PRIO 17

#define CONFIG_PWM_PIN           9//蜂鸣器gpio引脚
#define CONFIG_LOCK_PIN          2//门锁引脚
#define CONFIG_PWM_PIN_MODE      1
#define PWM_CHANNEL              1//pwm通道
#define PWM_GROUP_ID             1
//蜂鸣器报警延时
#define BEEP_DURATION_MS         500
#define BEEP_INTERVAL_MS         500

volatile bool g_beep_alarm = false;  // 蜂鸣器报警标志

const unsigned char headSize[] = {64, 64};

static void gpio_set_value(pin_t pin)
{
    uapi_pin_set_mode(pin, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(pin, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(pin, GPIO_LEVEL_LOW);  // 默认输出低电平（锁定）
}

static void lock_init(void)
{
    uapi_gpio_init();
    gpio_set_value(CONFIG_LOCK_PIN);  //初始化门锁引脚
}

static void radar_switch_on_off(bool onoff)
{
    if (onoff) {
        osal_printk("Unlocking door: GPIO%d -> LOW\n", CONFIG_LOCK_PIN);
        uapi_gpio_set_val(CONFIG_LOCK_PIN, GPIO_LEVEL_HIGH);
    } else {
        osal_printk("Locking door: GPIO%d -> HIGH\n", CONFIG_LOCK_PIN);
        uapi_gpio_set_val(CONFIG_LOCK_PIN, GPIO_LEVEL_LOW);
    }
}

void app_i2c_init_pin(void)
{
    uapi_pin_set_mode(CONFIG_I2C_SCL_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    uapi_pin_set_mode(CONFIG_I2C_SDA_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
}

void TempHumChinese(void)
{
    const uint32_t W = 16;
    uint8_t fonts[][32] = {//温度字码
        {0x00, 0x08, 0x43, 0xFC, 0x32, 0x08, 0x12, 0x08, 0x83, 0xF8, 0x62, 0x08, 0x22, 0x08, 0x0B, 0xF8,
         0x10, 0x00, 0x27, 0xFC, 0xE4, 0xA4, 0x24, 0xA4, 0x24, 0xA4, 0x24, 0xA4, 0x2F, 0xFE, 0x20, 0x00},
        {0x01, 0x00, 0x00, 0x84, 0x3F, 0xFE, 0x22, 0x20, 0x22, 0x28, 0x3F, 0xFC, 0x22, 0x20, 0x23, 0xE0,
         0x20, 0x00, 0x2F, 0xF0, 0x22, 0x20, 0x21, 0x40, 0x20, 0x80, 0x43, 0x60, 0x8C, 0x1E, 0x30, 0x04}};
    uint8_t fonts2[][32] = {//湿度字码
        {0x00, 0x08, 0x47, 0xFC, 0x34, 0x08, 0x14, 0x08, 0x87, 0xF8, 0x64, 0x08, 0x24, 0x08, 0x0F, 0xF8,
         0x11, 0x20, 0x21, 0x20, 0xE9, 0x24, 0x25, 0x28, 0x23, 0x30, 0x21, 0x24, 0x3F, 0xFE, 0x20, 0x00},
        {0x01, 0x00, 0x00, 0x84, 0x3F, 0xFE, 0x22, 0x20, 0x22, 0x28, 0x3F, 0xFC, 0x22, 0x20, 0x23, 0xE0,
         0x20, 0x00, 0x2F, 0xF0, 0x22, 0x20, 0x21, 0x40, 0x20, 0x80, 0x43, 0x60, 0x8C, 0x1E, 0x30, 0x04}};
    for (size_t i = 0; i < sizeof(fonts) / sizeof(fonts[0]); i++) {
        ssd1306_DrawRegion(i * W, 3, W, fonts[i], sizeof(fonts[0]));
    }
    for (size_t j = 0; j < sizeof(fonts2) / sizeof(fonts2[0]); j++) {
        ssd1306_DrawRegion(j * W, 35, W, fonts2[j], sizeof(fonts2[0]));
    }
}

static void *pwm_task(void *arg)
{
    (void)arg;
    uapi_pin_set_mode(CONFIG_PWM_PIN, CONFIG_PWM_PIN_MODE);
    uapi_pwm_init();
    lock_init();

    pwm_config_t cfg = {20000, 10000, 0, 0, true};
    uapi_pwm_open(PWM_CHANNEL, &cfg);
    uapi_pwm_set_group(PWM_GROUP_ID, &(uint8_t){PWM_CHANNEL}, 1);
    uapi_pwm_stop_group(PWM_GROUP_ID);

    while (1) {
        radar_switch_on_off(g_beep_alarm);
        if (g_beep_alarm) {
            uapi_pwm_start_group(PWM_GROUP_ID);
            osal_printk("BEEP ON!\r\n");
            osal_msleep(BEEP_DURATION_MS);
            uapi_pwm_stop_group(PWM_GROUP_ID);
            osal_printk("BEEP OFF!\r\n");
            osal_msleep(BEEP_INTERVAL_MS);
        } else {
            osal_msleep(100);
        }
    }
    return NULL;
}

void Aht20TestTask(void)
{
    float temp = 0.0f, humi = 0.0f;
    static char templine[32] = {0};
    static char humiline[32] = {0};
    uint32_t baudrate = I2C_SET_BANDRATE;
    uint32_t hscode = I2C_MASTER_ADDR;

    // 创建蜂鸣器任务
    osal_task *beep_task = osal_kthread_create((osal_kthread_handler)pwm_task, 0, "BeepTask", 1024);
    if (beep_task != NULL) {
        osal_kthread_set_priority(beep_task, I2C_TASK_PRIO);
    }

    app_i2c_init_pin();
    if (uapi_i2c_master_init(1, baudrate, hscode) != 0) {
        printf("i2c init failed\r\n");
    }

    ssd1306_Init();
    ssd1306_Fill(Black);
    ssd1306_SetCursor(0, 0);

    while (AHT20_Calibrate() != 0) {
        printf("AHT20 sensor init failed!\r\n");
        osal_mdelay(100);
    }

  
    radar_switch_on_off(true);
    osal_mdelay(2000);  
    radar_switch_on_off(false);

    while (1) {
        TempHumChinese();
        AHT20_StartMeasure();
        AHT20_GetMeasureResult(&temp, &humi);

        ssd1306_SetCursor(32, 8);
        sprintf(templine, ": %.2f", temp);
        ssd1306_DrawString(templine, Font_7x10, White);

        ssd1306_SetCursor(32, 40);
        sprintf(humiline, ": %.2f", humi);
        ssd1306_DrawString(humiline, Font_7x10, White);

        if (temp >40.0f) {
            g_beep_alarm = true;
            ssd1306_Fill(Black);
            ssd1306_SetCursor(10, 20);
            ssd1306_DrawString("high temp!", Font_7x10, White);
            ssd1306_UpdateScreen();
            osal_mdelay(500);
            ssd1306_Fill(Black);
            ssd1306_UpdateScreen();
            osal_mdelay(500);
        } else {
            g_beep_alarm = false;
            ssd1306_UpdateScreen();
        }

        printf("temp = %s, humi = %s\r\n", templine, humiline);
        osal_mdelay(1000);
    }
}

void Aht20Test(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)Aht20TestTask, 0, "PwmTask", I2C_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, I2C_TASK_PRIO);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();
}

app_run(Aht20Test);