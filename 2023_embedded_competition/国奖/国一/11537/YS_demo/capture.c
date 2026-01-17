#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_gpio_ex.h"
#include "iot_errno.h"
#include "hi_types_base.h"
#include "capture.h"


typedef enum {
    /* Interrupt at a high level or rising edge */
    IOT_GPIO_INT_EDGE_RISE = 0,
    IOT_GPIO_INT_EDGE_FALL
} GpioIntEdgePolarity;


typedef struct {
    int pin_name_a;
    int pin_name_b;
    int16_t counter;
    GpioIntEdgePolarity polar;
} WHEEL_CODEC_STRUCT;

WHEEL_CODEC_STRUCT g_wheel_left;
WHEEL_CODEC_STRUCT g_wheel_right;

void INIT_GPIO_IN(IotIoName NAME, unsigned char FUNC)
{
    IoTGpioInit(NAME);
    IoSetFunc(NAME, FUNC);
    IoTGpioSetDir(NAME, IOT_GPIO_DIR_IN);
    IoSetPull(NAME, IOT_IO_PULL_UP);
}

int16_t get_wheel_cnt_right(void)
{
    return g_wheel_right.counter;
}

int16_t get_wheel_cnt_left(void)
{
    return g_wheel_left.counter;
}

void get_wheel_cnt(int16_t *left, int16_t *right)
{
    *left = g_wheel_left.counter;
    *right = g_wheel_right.counter;
    g_wheel_left.counter=0;
    g_wheel_right.counter=0;
    return;
}

void wheel_codec_svr(char *arg)
{
    IotGpioValue value_b;
    uint32_t * const reg = (uint32_t *)(0x5000603C); // reg GPIO_INT_POLARITY
    WHEEL_CODEC_STRUCT* pt = (WHEEL_CODEC_STRUCT*)(arg);

    if (IoTGpioGetInputVal(pt -> pin_name_b, &value_b) != IOT_SUCCESS) {
        printf("read wheel right SIGNAL B read fail\n");
    }

    if (value_b == 0) {
        pt -> counter += (pt -> polar == IOT_GPIO_INT_EDGE_RISE) ? COUNT_POSITVE : COUNT_NEGTITVE;
    } else {
        pt -> counter += (pt -> polar == IOT_GPIO_INT_EDGE_RISE) ? COUNT_NEGTITVE : COUNT_POSITVE;
    }
    /* 加速中�?极性转换时�? */
    pt -> polar ^= 1;
    if (pt -> polar) {
        *reg |= (1 << pt->pin_name_a);
    } else {
        *reg &= ~(1 << pt->pin_name_a);
    }
}


void init_wheel_codec(void)
{
    memset_s(&g_wheel_left, sizeof(g_wheel_left), 0, sizeof(g_wheel_left));
    memset_s(&g_wheel_right, sizeof(g_wheel_right), 0, sizeof(g_wheel_right));
    g_wheel_left.pin_name_a = WHEEL_LEFT_CA_PIN_NAME;
    g_wheel_left.pin_name_b = WHEEL_LEFT_CB_PIN_NAME;
    g_wheel_right.pin_name_a = WHEEL_RIGHT_CA_PIN_NAME;
    g_wheel_right.pin_name_b = WHEEL_RIGHT_CB_PIN_NAME;
    
    INIT_GPIO_IN(WHEEL_LEFT_CA_PIN_NAME, WHEEL_LEFT_CA_PIN_FUNC);
    INIT_GPIO_IN(WHEEL_LEFT_CB_PIN_NAME, WHEEL_LEFT_CB_PIN_FUNC);
    INIT_GPIO_IN(WHEEL_RIGHT_CA_PIN_NAME, WHEEL_RIGHT_CA_PIN_FUNC);
    INIT_GPIO_IN(WHEEL_RIGHT_CB_PIN_NAME, WHEEL_RIGHT_CB_PIN_FUNC);

    // IoTGpioRegisterIsrFunc(WHEEL_LEFT_CA_PIN_NAME, IOT_INT_TYPE_EDGE,
    //                        IOT_GPIO_INT_EDGE_RISE, wheel_codec_svr, (char *)(&g_wheel_left));
    IoTGpioRegisterIsrFunc(WHEEL_RIGHT_CA_PIN_NAME, IOT_INT_TYPE_EDGE, IOT_GPIO_INT_EDGE_RISE,  
                           wheel_codec_svr, (char *)(&g_wheel_right));

    printf("init_wheel_codec\n");
}

