#include "HX711.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "pinctrl.h"
#include "gpio.h"
#include "osal_debug.h"

#define SCK_PIN 13
#define DT_PIN 14
#define GapValue 3355.4

uint32_t HX711_Buffer;
uint32_t Weight_MP;
uint32_t WiValue;
int32_t Weight_H;
int32_t Weight_L;
float Weight_tmp;

void HX711_W_SCK(unsigned char BitValue)
{
    uapi_gpio_set_val(SCK_PIN, BitValue);
}

void HX711_Init()
{

    uapi_pin_set_mode(SCK_PIN, PIN_MODE_0);
    uapi_gpio_set_dir(SCK_PIN, GPIO_DIRECTION_OUTPUT);

    uapi_pin_set_mode(DT_PIN, PIN_MODE_0);
    uapi_gpio_set_dir(DT_PIN, GPIO_DIRECTION_INPUT);

    HX711_W_SCK(1);

    Get_MP(); // 称毛皮重量
    osDelay(200);
    Get_MP(); // 重新获取毛皮重量
}

unsigned long HX711_Read(void)
{
    unsigned long Count;
    unsigned char i;
    HX711_W_SCK(0);
    Count = 0;
    while (uapi_gpio_get_val(DT_PIN))
        ;
    for (i = 0; i < 24; i++)
    {
        HX711_W_SCK(1);
        Count = Count << 1;
        HX711_W_SCK(0);
        if (uapi_gpio_get_val(DT_PIN))
        {
            Count++;
        }
    }
    HX711_W_SCK(1);
    Count = Count ^ 0x800000;
    HX711_W_SCK(0);
    return Count;
}

void Get_MP(void)
{
    Weight_MP = HX711_Read();
}

void Get_Weight(void)
{
    HX711_Buffer = HX711_Read();
    if (HX711_Buffer > Weight_MP)
    {
        Weight_H = HX711_Buffer;
        Weight_H = Weight_H - Weight_MP;                                 // 获取实物的AD采样数值。
        Weight_H = (int32_t)(((float)Weight_H / GapValue) * 10 / 1.082); // weight(x)=x*5kg/2^24
        Weight_tmp = ((float)Weight_H / GapValue) * 10 / 1.082;          // 注意，这里GapValue与1.082都是校准值，根据自己的实际情况进行调整
        Weight_tmp -= Weight_H;
        if (Weight_tmp < 0)
        {
            Weight_tmp = (-Weight_tmp);
        }
        Weight_L = (int32_t)(Weight_tmp * 10);
    }
}

float HX711_ReadData()
{
    WiValue = HX711_Read();
    Get_Weight();
    Weight_H *= 0.8;
    return Weight_H + Weight_L / 100.0f;
}
