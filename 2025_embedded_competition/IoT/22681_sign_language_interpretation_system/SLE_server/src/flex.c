#include "../inc/flex.h"

#define THUMB_ADC_CHANNEL 5
#define INDEX_ADC_CHANNEL 3
#define MIDDLE_ADC_CHANNEL 4
#define RING_ADC_CHANNEL 2
#define PINKY_ADC_CHANNEL 1

#define MIN_ANGLE_DEGREE 0
#define MAX_ANGLE_DEGREE 90

#define ADC_MIN_2K2 230
#define ADC_MAX_2K2 600

#define ADC_MIN2_4K5 660
#define ADC_MAX2_4K5 1420

#define ADC_MIN_4K5 800
#define ADC_MAX_4K5 1600

#define FLEX_SAMPLE_INTERVAL 1000
#define FLEX_TASK_PRIO 25
#define FLEX_TASK_STACK_SIZE 0x1000

flex_sensor_t g_flex_sensors[5] = {
    {THUMB_ADC_CHANNEL, 0, 0, ADC_MIN_2K2, ADC_MAX_2K2, "大拇指", "2.2K"},
    {INDEX_ADC_CHANNEL, 0, 0, ADC_MIN2_4K5, ADC_MAX2_4K5, "食指", "4.5K"},
    {MIDDLE_ADC_CHANNEL, 0, 0, ADC_MIN_4K5, ADC_MAX_4K5, "中指", "4.5K"},
    {RING_ADC_CHANNEL, 0, 0, ADC_MIN_4K5, ADC_MAX_4K5, "无名指", "4.5K"},
    {PINKY_ADC_CHANNEL, 0, 0, ADC_MIN_2K2, ADC_MAX_2K2, "小拇指", "2.2K"}};

static uint8_t flex_convert_to_angle(uint16_t raw_value, uint16_t min_value, uint16_t max_value)
{
    if (raw_value < min_value)
    {
        raw_value = min_value;
    }
    else if (raw_value > max_value)
    {
        raw_value = max_value;
    }

    float percentage = (float)(raw_value - min_value) / (float)(max_value - min_value);
    uint8_t angle = (uint8_t)(MIN_ANGLE_DEGREE + percentage * (MAX_ANGLE_DEGREE - MIN_ANGLE_DEGREE));

    return angle;
}

void flex_sensors_init(void)
{
    uapi_adc_init(ADC_CLOCK_NONE);

    for (int i = 0; i < 5; i++)
    {
        g_flex_sensors[i].raw_value = 0;
        g_flex_sensors[i].angle = 0;
    }
}

void flex_sensors_update(void)
{
    for (int i = 0; i < 5; i++)
    {
        uint16_t voltage = 0;

        adc_port_read(g_flex_sensors[i].adc_channel, &voltage);
        g_flex_sensors[i].raw_value = voltage;
        g_flex_sensors[i].angle = flex_convert_to_angle(voltage, g_flex_sensors[i].min_value, g_flex_sensors[i].max_value);
    }
}

uint8_t flex_get_angle(uint8_t finger)
{
    if (finger < 5)
    {
        return g_flex_sensors[finger].angle;
    }
    return 0;
}

uint16_t flex_get_raw_value(uint8_t finger)
{
    if (finger < 5)
    {
        return g_flex_sensors[finger].raw_value;
    }
    return 0;
}

void flex_calibrate(uint8_t finger, uint16_t min_value, uint16_t max_value)
{
    if (finger < 5)
    {
        g_flex_sensors[finger].min_value = min_value;
        g_flex_sensors[finger].max_value = max_value;
    }
}

void flex_print_status(void)
{
    static uint32_t data_group_count = 0;

    data_group_count++;

    for (int i = 0; i < 5; i++)
    {
        osal_printk("[%d] %s(%s): 原始值=%d, 角度=%d°\r\n",
                    i + 1,
                    g_flex_sensors[i].name,
                    g_flex_sensors[i].type,
                    g_flex_sensors[i].raw_value,
                    g_flex_sensors[i].angle);
    }
}

void *flex_task(const char *arg)
{
    unused(arg);

    flex_sensors_init();

    while (1)
    {
        flex_sensors_update();
        flex_print_status();
        osal_msleep(FLEX_SAMPLE_INTERVAL);
    }

    return NULL;
}