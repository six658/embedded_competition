#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "hi_time.h"
#include "iot_watchdog.h"
#include "robot_control.h"
#include "iot_errno.h"
#include "hi_pwm.h"
#include "hi_timer.h"
#include "iot_pwm.h"
#include "robot_l9110s.h" // <-- 添加这一行
#include <stdbool.h> // 【新增】为了使用 bool 类型 (true/false)
//左右两轮电机各由一个L9110S驱动
//GPOI0和GPIO1控制左轮,GPIO9和GPIO10控制右轮。通过输入GPIO的电平高低控制车轮正转/反转/停止/刹车。
#define GPIO0 0
#define GPIO1 1
#define GPIO9 9
#define GPIO10 10

//查阅机器人板原理图可知
//左边的红外传感器通过GPIO11与3861芯片连接
//右边的红外传感器通过GPIO12与3861芯片连接
#define GPIO11 11
#define GPIO12 12

// 【新修改】定义光电门传感器连接的引脚
#define PHOTO_GATE_GPIO 14

#define GPIO_FUNC 0
#define car_speed_left 0
#define car_speed_right 0
extern unsigned char g_car_status;

unsigned int g_car_speed_left = car_speed_left;
unsigned int g_car_speed_right = car_speed_right;
IotGpioValue io_status_left;
IotGpioValue io_status_right;

//【函数声明】因为在trace_module中需要调用gpio_control
void gpio_control(unsigned int gpio, IotGpioValue value);

//获取红外传感器的值，调整电机的状态
void timer1_callback(unsigned int arg)
{
    IotGpioValue io_status;

    //调整左轮状态
    //如果左轮处于停止状态（GPIO1为高电平），则左边红外传感器没检测黑色的话把左轮处于正转状态（GPIO1为低电平）
    if(g_car_speed_left != car_speed_left)
    {
        IoTGpioGetInputVal(GPIO11,&io_status);
        if(io_status != IOT_GPIO_VALUE0){
            g_car_speed_left = car_speed_left;
            printf("left speed change \r\n");
        }
    }

    //调整右轮状态
    //如果右轮处于停止状态（GPIO10为高电平），则右边红外传感器没检测黑色的话把右轮处于正转状态（GPIO10为低电平）
    if(g_car_speed_right != car_speed_right)
    {
        IoTGpioGetInputVal(GPIO12,&io_status);
        if(io_status != IOT_GPIO_VALUE0){
            g_car_speed_right = car_speed_right;
            printf("right speed change \r\n");
        }
    }

    //小车处于停止状态，则把小车变成前进状态（如果GPIO1和GPIO10输出高电平，则GPIO1和GPIO10输出低电平）
    if(g_car_speed_left != car_speed_left && g_car_speed_right != car_speed_right)
    {
        g_car_speed_left = car_speed_left;
        g_car_speed_right = car_speed_right;
    }

    IoTGpioGetInputVal(GPIO11,&io_status_left); //获取GPIO11引脚的输入电平值
    IoTGpioGetInputVal(GPIO12,&io_status_right);//获取GPIO12引脚的输入电平值

    //小车往左偏，则需要向右修正方向(右转)
    //如果GPIO12输入低电平（右边的红外传感器检测到黑色）并且GPIO11输入高电平（左边的红外传感器未检测到黑色）
    if(io_status_right == IOT_GPIO_VALUE0 && io_status_left != IOT_GPIO_VALUE0)
    {
        //则GPIO1输出低电平,GPIO10输出高电平。小车右转（右轮不转，左轮正转）
        g_car_speed_left = car_speed_left;
        g_car_speed_right = 1;
    }

    //小车往右偏，则需要向左修正方向（左转）
    //如果GPIO12输入高电平（右边的红外传感器未检测到黑色）并且GPIO11输入低电平（左边的红外传感器检测到黑色）
    if(io_status_right != IOT_GPIO_VALUE0 && io_status_left == IOT_GPIO_VALUE0)
    {
        //则GPIO1输出高电平,GPIO10输出低电平。小车左转（右轮正转，左轮不转）
        g_car_speed_left = 1;
        g_car_speed_right = car_speed_right;
    }
}

// 【新增】模块私有静态变量，用于“记住”定时器状态
static unsigned int s_trace_timer_id = 0;
static bool s_is_timer_running = false;

void trace_module(void)
{
    // 【新修改】等待光电门触发的逻辑
    IotGpioValue photo_gate_status;
    
    // 初始化光电门GPIO为输入模式
    IoTGpioInit(PHOTO_GATE_GPIO);
    hi_io_set_func(PHOTO_GATE_GPIO, GPIO_FUNC);
    IoTGpioSetDir(PHOTO_GATE_GPIO, IOT_GPIO_DIR_IN);
    hi_io_set_pull(PHOTO_GATE_GPIO, HI_IO_PULL_UP);

    printf("Waiting for photo gate to be triggered...\r\n");
    while (1) {
        IoTGpioGetInputVal(PHOTO_GATE_GPIO, &photo_gate_status);

        // 【==== 在这里加上打印 ====】
        printf("Current GPIO4 (Photo Gate) status: %d\r\n", photo_gate_status);
        
        // 光电门检测到物体时，通常输出低电平。如果您的传感器相反，请将下一行改为 IOT_GPIO_VALUE1
        if (photo_gate_status == IOT_GPIO_VALUE0) {
            printf("Photo gate triggered! Starting trace module.\r\n");
            break; // 检测到物体，跳出等待循环
        }

        // 如果按键切换了模式，也应退出
        if (g_car_status != CAR_TRACE_STATUS) {
            printf("Mode changed, exiting trace module.\r\n");
            return;
        }
        
        osDelay(200); // 【建议】把延时调大一点，比如200ms，方便观察打印结果
    }


    // --- 光电门触发后，才执行以下原有的循迹逻辑 ---

    // 【修改】只在定时器未运行时才创建
    if (s_is_timer_running == false) {
        printf("Timer not running, creating it now...\n");
        hi_timer_create(&s_trace_timer_id);
        hi_timer_start(s_trace_timer_id, HI_TIMER_TYPE_PERIOD, 1, timer1_callback, 0);
        s_is_timer_running = true;
}

    // 初始化电机引脚
    gpio_control(GPIO0, IOT_GPIO_VALUE1);
    gpio_control(GPIO1, g_car_speed_left);
    gpio_control(GPIO9, IOT_GPIO_VALUE1);
    gpio_control(GPIO10, g_car_speed_right);

    while (1) {
        gpio_control(GPIO1, g_car_speed_left);
        gpio_control(GPIO10, g_car_speed_right);

        hi_udelay(20);

        // 【修改】当模式变化时，不仅要跳出循环，还要负责删除定时器
        if (g_car_status != CAR_TRACE_STATUS) {
            printf("Mode changed in trace loop, cleaning up timer...\n");
        hi_timer_delete(s_trace_timer_id); // 增加删除操作
        s_is_timer_running = false;      // 增加重置标志位操作
        break; 
        }
    }
    
}

/**
 * @brief 因为 trace_model.c 需要调用 robot_l9110s.c 中的 gpio_control 函数，
 * 但头文件中没有声明，所以在这里提供一个实现或声明。
 * 最好的做法是在 robot_l9110s.h 中声明它，但为方便起见，此处直接提供实现。
 */
