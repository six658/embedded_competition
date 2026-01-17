#include "traffic.h"
static int g_ledStates[3] = {0, 1, 1};  //红 绿 黄
static int g_currentBright = 0;
static int g_red_currentBright = 0;
static int g_beepState = 0;

void TrafficLightTask(E53ST1Data* Data)
{
    // printf("TrafficLightTask start!\r\n");
    hi_u16 value;
    if (hi_adc_read(HI_ADC_CHANNEL_3, &value,
        HI_ADC_EQU_MODEL_4, HI_ADC_CUR_BAIS_DEFAULT, 0) != HI_ERR_SUCCESS) {
        printf("ADC read error!\n");
        sleep(1);
    } else {
        // printf("ADC_VALUE = %u\n", (unsigned int)value);
        usleep(1 * 1000 * 100);
    }

    if(value >= 600){
        g_ledStates[2] = 1;
        Data->dishat = 1;
    }
    else{
        g_ledStates[2] = 0;
        Data->dishat = 0;
    }


    // g_ledStates[2] = !g_ledStates[2];
    // sleep(1);

    unsigned int  pins[LIGHT_NUM] = {IOT_GPIO_IDX_5, IOT_GPIO_IDX_6, IOT_GPIO_IDX_10}; //红  绿  黄
    for (unsigned int j = 0; j < LIGHT_NUM; j++) {
        IoTGpioSetOutputVal(pins[j], g_ledStates[j]);
    }

    if (Data->sos_flag){
        g_beepState = 1;
        g_red_currentBright = 1;
        g_ledStates[1] = 0, g_ledStates[0] = 1;
        Data->sos_flag = 0;
    }
    
    if(g_beepState){
        Data->sos = 1;
        IoTPwmStart(IOT_PWM_PORT_PWM0, PWM_DUTY_50, PWM_FREQ_4K);
    }
    else{
        Data->sos = 0;
        IoTPwmStop(IOT_PWM_PORT_PWM0);
    }
    

    return NULL;
}

void OnButtonPressed(void)
{
    g_red_currentBright = !g_red_currentBright;
    g_beepState = !g_beepState;
    if(g_red_currentBright){
        g_ledStates[1] = 0, g_ledStates[0] = 1;
    }else{
        g_ledStates[1] = 1, g_ledStates[0] = 0;
    }

}

void traffic_gpio_init(){

    // hi_gpio_init();
    IoTGpioInit(IOT_GPIO_IDX_7);
    hi_io_set_func(IOT_GPIO_IDX_7, HI_IO_FUNC_GPIO_9_GPIO);
    hi_gpio_set_dir(IOT_GPIO_IDX_7, HI_GPIO_DIR_IN);

    IoTGpioInit(IOT_GPIO_IDX_5);
    IoTGpioSetDir(IOT_GPIO_IDX_5, IOT_GPIO_DIR_OUT);  //红

    IoTGpioInit(IOT_GPIO_IDX_6);
    IoTGpioSetDir(IOT_GPIO_IDX_6, IOT_GPIO_DIR_OUT);  //绿

    IoTGpioInit(IOT_GPIO_IDX_10);
    IoTGpioSetDir(IOT_GPIO_IDX_10, IOT_GPIO_DIR_OUT);  //黄

    IoTGpioInit(IOT_GPIO_IDX_8);
    hi_io_set_func(IOT_GPIO_IDX_8, HI_IO_FUNC_GPIO_8_GPIO);
    IoTGpioSetDir(IOT_GPIO_IDX_8, IOT_GPIO_DIR_IN);
    hi_io_set_pull(IOT_GPIO_IDX_8, HI_IO_PULL_UP);
    IoTGpioRegisterIsrFunc(IOT_GPIO_IDX_8, IOT_INT_TYPE_EDGE,
        IOT_GPIO_EDGE_FALL_LEVEL_LOW, OnButtonPressed, NULL);  //按键

    IoTGpioInit(IOT_GPIO_IDX_9);
    hi_io_set_func(IOT_GPIO_IDX_9, HI_IO_FUNC_GPIO_9_PWM0_OUT);  //蜂鸣器
    IoTGpioSetDir(IOT_GPIO_IDX_9, IOT_GPIO_DIR_OUT);
    IoTPwmInit(IOT_PWM_PORT_PWM0);
    IoTWatchDogDisable();
}