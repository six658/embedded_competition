// robot_ctrl.c 顶部

#include <stdio.h>
#include <stdlib.h>
#include <memory.h>
#include <unistd.h> // [新增] 为 close() 函数

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "hi_time.h"
#include "robot_control.h"
#include "hi_adc.h"
#include "iot_errno.h"
#include "gate.h"
#include "wifi_connecter.h"
#include "lwip/sockets.h"   // [新增] 标准网络接口
#include "robot_l9110s.h"

#define GPIO5 5
#define FUNC_GPIO 0
#define     ADC_TEST_LENGTH             (20)
#define     VLT_MIN                     (100)
#define     OLED_FALG_ON                ((unsigned char)0x01)
#define     OLED_FALG_OFF               ((unsigned char)0x00)
#define GATE0_CHANNEL   3
// 在 robot_control.h 或 car_ctrl.c 顶部
// 在文件顶部添加
#define GATE(x) (_gate+(x))

unsigned short  g_adc_buf[ADC_TEST_LENGTH] = { 0 };
unsigned short  g_gpio5_adc_buf[ADC_TEST_LENGTH] = { 0 };
unsigned int  g_gpio5_tick = 0;
unsigned char   g_car_control_mode = 0;
unsigned char   g_car_speed_control = 0;
unsigned int  g_car_control_demo_task_id = 0;
// 修改全局变量的初始值
unsigned char   g_car_status = CAR_WAITING_FOR_CMD; 
static gate _gate[1];

extern float GetDistance(void);
extern void trace_module(void);
extern void car_backward(void);
extern void car_forward(void);
extern void car_left(void);
extern void car_right(void);
extern void car_stop(void);
extern void engine_turn_left(void);
extern void engine_turn_right(void);
extern void regress_middle(void);


void switch_init(void)
{
    IoTGpioInit(5);
    hi_io_set_func(5, 0);
    IoTGpioSetDir(5, IOT_GPIO_DIR_IN);
    hi_io_set_pull(5, 1);
}

//按键中断响应函数
void gpio5_isr_func_mode(void)
{
    printf("gpio5_isr_func_mode start\n");
    unsigned int tick_interval = 0;
    unsigned int current_gpio5_tick = 0; 

    current_gpio5_tick = hi_get_tick();
    tick_interval = current_gpio5_tick - g_gpio5_tick;
    
    if (tick_interval < KEY_INTERRUPT_PROTECT_TIME) {  
        return NULL;
    }
    g_gpio5_tick = current_gpio5_tick;

    if (g_car_status == CAR_STOP_STATUS) {                
        g_car_status = CAR_TRACE_STATUS;                 //寻迹        
        printf("trace\n");
    } else if (g_car_status == CAR_TRACE_STATUS) {       
        g_car_status = CAR_OBSTACLE_AVOIDANCE_STATUS;   //超声波
        printf("ultrasonic\n");
    } else if (g_car_status == CAR_OBSTACLE_AVOIDANCE_STATUS) {                           
        g_car_status = CAR_STOP_STATUS;                 //停止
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
    for (i = 0; i < ADC_TEST_LENGTH; i++) {
        ret = hi_adc_read(HI_ADC_CHANNEL_2, &data, HI_ADC_EQU_MODEL_4, HI_ADC_CUR_BAIS_DEFAULT, 0xF0); 
		//ADC_Channal_2  自动识别模式  CNcomment:4次平均算法模式 CNend */
        if (ret != IOT_SUCCESS) {
            printf("ADC Read Fail\n");
            return  NULL;
        }    
        g_gpio5_adc_buf[i] = data;
    }

    for (i = 0; i < ADC_TEST_LENGTH; i++) {  
        vlt = g_gpio5_adc_buf[i]; 
        voltage = (float)vlt * 1.8 * 4 / 4096.0;  
		/* vlt * 1.8* 4 / 4096.0为将码字转换为电压 */
        vlt_max = (voltage > vlt_max) ? voltage : vlt_max;
        vlt_min = (voltage < vlt_min) ? voltage : vlt_min;
    }
    printf("vlt_max is %f\r\n", vlt_max);
    if (vlt_max > 0.6 && vlt_max < 1.0) {
        gpio5_isr_func_mode();
    } 
}



//按键中断
void interrupt_monitor(void)
{
    unsigned int  ret = 0;
    /*gpio5 switch2 mode*/
    g_gpio5_tick = hi_get_tick();
    ret = IoTGpioRegisterIsrFunc(GPIO5, IOT_INT_TYPE_EDGE, IOT_GPIO_EDGE_FALL_LEVEL_LOW, get_gpio5_voltage, NULL);
    if (ret == IOT_SUCCESS) {
        printf(" register gpio5\r\n");
    }
}

/*Judge steering gear*/
static unsigned int engine_go_where(void)
{
    float left_distance = 0;
    float right_distance = 0;
    /*舵机往左转动测量左边障碍物的距离*/

    engine_turn_left();
    hi_sleep(100);
    left_distance = GetDistance();
    hi_sleep(100);

    /*归中*/
    regress_middle();
    hi_sleep(100);

    /*舵机往右转动测量右边障碍物的距离*/
    engine_turn_right();
    hi_sleep(100);
    right_distance = GetDistance();
    hi_sleep(100);

    /*归中*/
    regress_middle();
    if (left_distance > right_distance) {
        return CAR_TURN_LEFT;
    } else {
        return CAR_TURN_RIGHT;
    }
}

/*根据障碍物的距离来判断小车的行走方向
1、距离大于等于20cm继续前进
2、距离小于20cm，先停止再后退0.5s,再继续进行测距,再进行判断
*/
/*Judge the direction of the car*/
static void car_where_to_go(float distance)
{
    if (distance < DISTANCE_BETWEEN_CAR_AND_OBSTACLE) {
        car_stop();
        hi_sleep(500);
        car_backward();
        hi_sleep(500);
        car_stop();
        unsigned int ret = engine_go_where();
        printf("ret is %d\r\n", ret);
        if (ret == CAR_TURN_LEFT) {
            car_left();
            hi_sleep(500);
        } else if (ret == CAR_TURN_RIGHT) {
            car_right();
            hi_sleep(500);
        }
        car_stop();
    } else {
        car_forward();
        } 
}

// [新增] 完整的网络任务函数
#define SERVER_PORT 8888  // 必须与主控板连接的端口一致
#define LISTEN_BACKLOG 1
#define TURN_DURATION_MS 100 // 转向持续时间，单位毫秒，可根据实际情况调整

void* CarNetworkTask(void* arg)
{
    (void)arg; // 参数未使用

    // 1. 初始化WiFi并连接 (此部分需要您根据开发板SDK实现)
    // 此处为示例，请替换为您开发环境的实际WiFi连接代码
    printf("Starting WiFi connection...\n");
    WifiDeviceConfig config = {0};
    strcpy_s(config.ssid, WIFI_MAX_SSID_LEN, "vivo S17 Pro");    // 请修改为您的WiFi名称
    strcpy_s(config.preSharedKey, WIFI_MAX_KEY_LEN, "11111111"); // 请修改为您的WiFi密码
    config.securityType = WIFI_SEC_TYPE_PSK;

    int netId = ConnectToHotspot(&config);
    if (netId < 0) {
        printf("Failed to connect to WiFi!\n");
        return NULL;
    }
    printf("WiFi connected successfully!\n");
    
    // 2. 创建TCP Server
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        printf("Failed to create socket.\n");
        return NULL;
    }

    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        printf("Failed to bind socket.\n");
        close(sockfd);
        return NULL;
    }

    if (listen(sockfd, LISTEN_BACKLOG) < 0) {
        printf("Failed to listen on socket.\n");
        close(sockfd);
        return NULL;
    }
    printf("TCP Server listening on port %d\n", SERVER_PORT);

    // 3. 循环等待客户端（主控板）连接和指令
    while (1) {
        struct sockaddr_in client_addr = {0};
        socklen_t client_addr_len = sizeof(client_addr);
        int connfd = accept(sockfd, (struct sockaddr*)&client_addr, &client_addr_len);

        if (connfd < 0) {
            printf("Failed to accept connection.\n");
            continue;
        }
        printf("Client connected.\n");

        char buffer[32];
        while (1) {
            memset(buffer, 0, sizeof(buffer));
            int n = recv(connfd, buffer, sizeof(buffer) - 1, 0);
            if (n <= 0) {
                printf("Client disconnected or error.\n");
                break; // 退出内层循环，等待下一个客户端连接
            }
            
            printf("Received command: %s\n", buffer);

            // 根据接收到的第一个字符执行动作
            if (buffer[0] == 'L') {
                printf("Executing LEFT turn...\n");
                g_car_status = CAR_TURNING; // [!!! 1. 先修改状态 !!!]
                car_left();
                osDelay(TURN_DURATION_MS);
                car_stop();
                g_car_status = CAR_WAITING_FOR_TRIGGER; // [状态切换] 转向完成，进入等待光电门触发状态
                printf("Turn complete. Now waiting for photo-gate trigger.\n");
                break; // [!!! 新增 !!!] 处理完指令后，跳出内层循环
            } else if (buffer[0] == 'R') {
                printf("Executing RIGHT turn...\n");
                g_car_status = CAR_TURNING; // [!!! 1. 先修改状态 !!!]
                car_right();
                osDelay(TURN_DURATION_MS);
                car_stop();
                g_car_status = CAR_WAITING_FOR_TRIGGER; // [状态切换] 转向完成，进入等待光电门触发状态
                printf("Turn complete. Now waiting for photo-gate trigger.\n");
                break; // [!!! 新增 !!!] 处理完指令后，跳出内层循环
            }
        }
        close(connfd); // 关闭当前连接
    }

    close(sockfd); // 理论上不会执行到这里
    return NULL;
}

/*car mode control func*/
static void car_mode_control_func(void)
{
    float m_distance = 0.0;
    regress_middle();
    while (1) {
        if (g_car_status != CAR_OBSTACLE_AVOIDANCE_STATUS) {
            printf("car_mode_control_func 1 module changed\n");
            regress_middle();
            break;
        }

        /*获取前方物体的距离*/
        m_distance = GetDistance();
        // printf("m_distance = %f\n",m_distance);
        car_where_to_go(m_distance);
        hi_sleep(20);
    }
}

// [修改] RobotCarTestTask 函数
void *RobotCarTestTask(void* param)
{
    printf("Initializing robot...\r\n");
    switch_init();

    // 初始化光电门
    gate_init(GATE(0), HI_GPIO_IDX_7, HI_IO_FUNC_GPIO_7_GPIO, GATE0_CHANNEL, NULL, 700);
    printf("Robot initialized. Waiting for commands...\n");
    
    // [删除/注释] 不再需要按键中断来切换模式
    // interrupt_monitor(); 

    while (1) {
        switch (g_car_status) {
            case CAR_WAITING_FOR_CMD: // [新增] 处理等待指令状态
                car_stop(); // 在等待指令时，保持不动
                break;

            case CAR_TURNING: // [!!! 新增 CASE !!!]
            // 此状态下，网络任务正在控制小车，主控任务什么都不做，静静等待即可
            break;

            case CAR_WAITING_FOR_TRIGGER: // [修改] 复用您已有的逻辑
                car_stop(); // 保持停止，等待物品
                if (gate_detect(GATE(0))) {
                    printf("Gate triggered! Starting trace module...\n");
                    g_car_status = CAR_TRACE_STATUS; // 切换到循迹状态
                }
                break;
            
            case CAR_STOP_STATUS:
                car_stop();
                break;

            case CAR_OBSTACLE_AVOIDANCE_STATUS: // 此状态根据需求已不使用，但保留定义
                car_mode_control_func();
                break;

            case CAR_TRACE_STATUS:
                trace_module();
                break;
             // ---- 新增的处理逻辑 ----
            case CAR_TURNING_180_STATUS:
                printf("Executing 180-degree turn...\n");
                car_spin_left();  // 使用我们新加的原地左转函数
                osDelay(250);     // 等待250ms，这个值您可以根据小车实际表现微调
                car_stop();       // 停止旋转
                osDelay(100);     // 短暂延时，稳定一下状态
                g_car_status = CAR_TRACE_STATUS; // 将状态切换回循迹
                printf("Turn complete. Resuming trace module.\n");
                break;
            // -------------------------    
            default:
                car_stop();
                break;
        }
        printf("Current Car Status: %d\n", g_car_status);
        osDelay(20);        
    }
}

// [修改] RobotCarDemo 函数
void RobotCarDemo(void)
{
    osThreadAttr_t attr;
    attr.name = "RobotCarTestTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 10240; // 10K
    attr.priority = 25;

    if (osThreadNew(RobotCarTestTask, NULL, &attr) == NULL) {
        printf("[RobotCarDemo] Falied to create RobotCarTestTask!\n");
    }

    // [新增] 创建并启动网络任务
    attr.name = "CarNetworkTask";
    attr.stack_size = 10240; // 网络任务也需要足够的栈空间
    attr.priority = 24; // 可以设置与主任务不同的优先级
    if (osThreadNew(CarNetworkTask, NULL, &attr) == NULL) {
        printf("[RobotCarDemo] Falied to create CarNetworkTask!\n");
    }
}

APP_FEATURE_INIT(RobotCarDemo);