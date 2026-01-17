#include <stdio.h>
#include <stdlib.h>
#include <memory.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "hi_time.h"
#include "control_Main.h"
#include "hi_adc.h"
#include "iot_errno.h"

#define GPIO5 5 // GPIO5 is connected to a switch
#define ADC_TEST_LENGTH (20)
#define VLT_MIN (100)
#define OLED_FALG_ON ((unsigned char)0x01)
#define OLED_FALG_OFF ((unsigned char)0x00)

unsigned short g_adc_buf[ADC_TEST_LENGTH] = {0};
unsigned short g_gpio5_adc_buf[ADC_TEST_LENGTH] = {0};
unsigned int g_gpio5_tick = 0;
unsigned char g_car_control_mode = 0;
unsigned char g_car_speed_control = 0;
unsigned int g_car_control_demo_task_id = 0;
unsigned char g_car_status = CAR_STOP_STATUS;

// Ultrasonic Ranging
extern float HCSR04_distance_get(int);

// Following the Trace
extern void Trace_Follow(void);

// Basic movements
extern void TurnLeft(void);
extern void TurnRight(void);
extern void GoForward(void);
extern void GoBack(void);
extern void CarStop(void);

// trigger two motors
extern void RunMotor(void);

//Receive Message from another car
extern void Task_NetConnection(void);

void switch_init(void)
{
    IoTGpioInit(5);
    hi_io_set_func(5, 0);
    IoTGpioSetDir(5, 0); // input
    hi_io_set_pull(5, 1);
}

void gpio5_isr_func_mode(void)
{
    printf("gpio5_isr_func_mode start\n");
    unsigned int tick_interval = 0;
    unsigned int current_gpio5_tick = 0;

    current_gpio5_tick = hi_get_tick();                // get the current tick
    tick_interval = current_gpio5_tick - g_gpio5_tick; // claculate the interval

    if (tick_interval < KEY_INTERRUPT_PROTECT_TIME)
    {
        return NULL;
    }
    g_gpio5_tick = current_gpio5_tick;                 //update the value of tick

    if (g_car_status == CAR_STOP_STATUS)
    {
        g_car_status = CAR_TRACE_STATUS;               //follow the trace
        printf("trace\n");
    }
    else if (g_car_status == CAR_TRACE_STATUS)
    {
        g_car_status = CAR_OBSTACLE_AVOIDANCE_STATUS; //ultrasonic ranging and avoid obstacle
        printf("ultrasonic\n");
    }
    else if (g_car_status == CAR_OBSTACLE_AVOIDANCE_STATUS)
    {
        g_car_status = CAR_STOP_STATUS; // 停止
        printf("stop\n");
    }
}

unsigned char get_gpio5_voltage(void *param)
{
    int i;
    unsigned short data;
    unsigned int ret;
    unsigned short vlt;
    float voltage;
    float vlt_max = 0;
    float vlt_min = VLT_MIN;

    hi_unref_param(param);
    memset_s(g_gpio5_adc_buf, sizeof(g_gpio5_adc_buf), 0x0, sizeof(g_gpio5_adc_buf));
    for (i = 0; i < ADC_TEST_LENGTH; i++)
    {
        ret = hi_adc_read(HI_ADC_CHANNEL_2, &data, HI_ADC_EQU_MODEL_4, HI_ADC_CUR_BAIS_DEFAULT, 0xF0);
        // ADC_Channal_2  自动识别模式  CNcomment:4次平均算法模式 CNend */
        if (ret != IOT_SUCCESS)
        {
            printf("ADC Read Fail\n");
            return NULL;
        }
        g_gpio5_adc_buf[i] = data;
    }

    for (i = 0; i < ADC_TEST_LENGTH; i++)
    {
        vlt = g_gpio5_adc_buf[i];
        voltage = (float)vlt * 1.8 * 4 / 4096.0;
        /* vlt * 1.8* 4 / 4096.0为将码字转换为电压 */
        vlt_max = (voltage > vlt_max) ? voltage : vlt_max;
        vlt_min = (voltage < vlt_min) ? voltage : vlt_min;
    }
    printf("vlt_max is %f\r\n", vlt_max);
    if (vlt_max > 0.6 && vlt_max < 1.0)
    {
        gpio5_isr_func_mode();
    }
}

// 按键中断
void interrupt_monitor(void)
{
    unsigned int ret = 0;
    /*gpio5 switch2 mode*/
    g_gpio5_tick = hi_get_tick();
    ret = IoTGpioRegisterIsrFunc(GPIO5, IOT_INT_TYPE_EDGE, IOT_GPIO_EDGE_FALL_LEVEL_LOW, get_gpio5_voltage, NULL);
    if (ret == IOT_SUCCESS)
    {
        printf(" register gpio5\r\n");
    }
}

/*Judge steering gear*/
static unsigned int engine_go_where(void)
{
    float left_distance = 0;
    float right_distance = 0;

    //measure the left distance 
    left_distance = HCSR04_distance_get(-90);
    hi_sleep(100);

    /*regress*/
    HCSR04_distance_get(0);

    //measure the right distance 
    left_distance = HCSR04_distance_get(90);
    hi_sleep(100);

    //regress
    HCSR04_distance_get(0);
    if (left_distance > right_distance)
    {
        return CAR_TURN_LEFT;
    }
    else
    {
        return CAR_TURN_RIGHT;
    }
}

/*Judge the direction of the car*/
static void car_where_to_go(float distance)
{
    if (distance < DISTANCE_BETWEEN_CAR_AND_OBSTACLE)
    {
        CarStop();
        RunMotor();
        hi_sleep(500);
        GoBack();
        RunMotor;
        hi_sleep(500);
        CarStop();
        RunMotor();
        unsigned int ret = engine_go_where();
        printf("ret is %d\r\n", ret);
        if (ret == CAR_TURN_LEFT)
        {
            TurnLeft();
            RunMotor();
            hi_sleep(500);
        }
        else if (ret == CAR_TURN_RIGHT)
        {
            TurnRight();
            RunMotor();
            hi_sleep(500);
        }
        CarStop();
        RunMotor();
    }
    else
    {
        GoForward();
        RunMotor();
    }
}

/*car mode control func*/
static void car_mode_control_func(void)
{
    float m_distance = 0.0;
    regress_middle();
    while (1)
    {
        if (g_car_status != CAR_OBSTACLE_AVOIDANCE_STATUS)
        {
            printf("car_mode_control_func 1 module changed\n");
            regress_middle();
            break;
        }

        //measure the distance
        m_distance = GetDistance();
        printf("m_distance = %f\n",m_distance);
        car_where_to_go(m_distance);
        hi_sleep(20);
    }
}

void *Task_BasicControl(void *param)
{
    printf("switch\r\n");
    switch_init();
    interrupt_monitor();

    while (1)
    {
        switch (g_car_status)
        {
        case CAR_STOP_STATUS:
            CarStop();
            RunMotor();
            break;
        case CAR_OBSTACLE_AVOIDANCE_STATUS:
            car_mode_control_func();
            break;
        case CAR_TRACE_STATUS:
            Trace_Follow();
            break;
        default:
            break;
        }
        IoTWatchDogDisable();
        osDelay(20);
    }
}

void *Task_Receive(void *param)
{
    
}


void Thread_Management(void)
{
    osThreadAttr_t attr1;

    attr1.name = "BasicControl";
    attr1.attr_bits = 0U;
    attr1.cb_mem = NULL;
    attr1.cb_size = 0U;
    attr1.stack_mem = NULL;
    attr1.stack_size = 10240;
    attr1.priority = 25;

    if (osThreadNew(Task_BasicControl, NULL, &attr1) == NULL) printf("Error:failed to create BasicControl!\n");


    osThreadAttr_t attr2;

    attr2.name = "NetDemoTask";
    attr2.attr_bits = 0U;
    attr2.cb_mem = NULL;
    attr2.cb_size = 0U;
    attr2.stack_mem = NULL;
    attr2.stack_size = 10240; /* 堆栈大小为10240 */
    attr2.priority = 24;

    if (osThreadNew(Task_NetConnection, NULL, &attr2) == NULL) printf("Error: failed to create NetConnection\n");
}
APP_FEATURE_INIT(Thread_Management);