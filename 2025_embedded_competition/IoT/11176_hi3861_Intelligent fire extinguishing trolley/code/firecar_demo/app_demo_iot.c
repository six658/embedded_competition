/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * You may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * This file implements the main logic for the fire-fighting car, including hardware initialization,
 * sensor data processing, motor control, and communication with IoT platforms.
 */

 #include <stdio.h>
 #include <string.h>
 #include <stdlib.h>
 #include <unistd.h>
 #include <math.h>
 #include <memory.h>
 #include <stdbool.h>
 #include "hi_pwm.h"
 #include "iot_config.h"
 #include "iot_main.h"
 #include "iot_profile.h"
 #include "ohos_init.h"
 #include "hcsr04.h"
 #include "hi_io.h"
 #include "hi_task.h"
 #include "cmsis_os2.h"
 #include "hi_gpio.h"
 #include "hi_adc.h"
 #include "hi_time.h"
 #include "hi_pwm.h"
 #include "iot_adc.h"
 #include "motor_control.h"
 #include "sg92r_control.h"
 #include "wifi_connecter.h"
 #include "iot_gpio_ex.h"
 #include "iot_gpio.h"
 #include "iot_pwm.h"
 #include "iot_watchdog.h"
 #include "cjson_init.h"
 #include "hi_stdlib.h"
 #include "app_demo_iot.h"
 #include "histreaming.h"
 #include "pca9555.h"
 
 /* Definitions for IoT attributes */
 #define TAKE_THE_INITIATIVE_TO_REPORT
 #define CN_COMMAND_INDEX "commands/request_id="
 #define CAR_WORK "work"
 #define CAR_WORK_OFF "work_off"
 #define CAR_WORK_ON "work_on"
 #define CAR_WORK_AVOID "work_avoid"
    #define CAR_WORK_RESET "work_reset"
 #define CAR_DIRECTION "direction"
 #define CAR_DIRECTION_FORWARD "car_forward"
 #define CAR_DIRECTION_BACKWARD "car_backward"
 #define CAR_DIRECTION_LEFT "car_left"
 #define CAR_DIRECTION_RIGHT "car_right"
 #define CAR_DIRECTION_STOP "car_stop"
 #define CAR_ENGINE "engine"
 #define CAR_ENGINE_MIDDLE "engine_middle"
 #define CAR_ENGINE_LEFT "engine_left"
 #define CAR_ENGINE_RIGHT "engine_right"
 #define CAR_FIRE "fire"
 #define CAR_FIRE_FULL "null"
 #define CAR_FIRE_TRUE "true"
 #define TASK_SLEEP_1000MS (1000)
 #define IOT_PWM_PORT_PWM0 0
 #define IOT_PWM_PORT_PWM1 1
 #define IOT_PWM_PORT_PWM2 2
 #define IOT_PWM_PORT_PWM3 3
 #define IOT_PWM_PORT_PWM4 4
 #define IOT_FREQ 2500
 #define IOT_DUTY 50
 #define IR_LEFT_GPIO 12 // 左红外GPIO12(ADC0)
 #define IR_RIGHT_GPIO 7 // 右红外GPIO7(ADC3)
 #define SAMPLE_INTERVAL 200 // 采样间隔(ms)
 #define ADC_LEFT_CH HI_ADC_CHANNEL_0
 #define ADC_RIGHT_CH HI_ADC_CHANNEL_3

 
 /* Global variables */
 int work = 0;
 int direction = 0;
 int engine = 0;
 int fire = 0;
 unsigned char g_car_control_work = 0;
 unsigned short g_car_modular_control_module = 0;

 osThreadId_t id1; // 路径线程
 osThreadId_t id2; // 传感器线程
 osThreadId_t id3; // 舵机线程
 
 /* Mutex and semaphores for fire detection */
 osMutexId_t g_flame_mutex; // 火焰检测互斥锁
 osSemaphoreId_t g_flame_detected_sem; // 火焰检测信号量
 osSemaphoreId_t g_flame_right_sem; // 右侧火焰信号量
 osSemaphoreId_t g_flame_right1_sem; // 右侧火焰信号量1
 
 /* Sensor calibration data */
 typedef struct {
     float min_voltage; // 最远距离电压(80cm)
     float max_voltage; // 最近距离电压(10cm)
 } SensorCalibration;
 
 static SensorCalibration calibration = {
     .min_voltage = 0.5f,
     .max_voltage = 2.8f
 };
 
 /* Task stack size and priority */
 #define CN_IOT_TASK_STACKSIZE 1024 * 5 // 线程栈大小
 #define CN_IOT_TASK_PRIOR osPriorityNormal // 线程优先级
 
 /*********************** 驱动函数 ************************/
 /* Initialize hardware components */
 static void Hardware_Init(void) {
     // 左红外传感器初始化
     hi_io_set_func(HI_IO_NAME_GPIO_12, HI_IO_FUNC_GPIO_12_GPIO);
     hi_adc_init(ADC_LEFT_CH, HI_ADC_EQU_MODEL_4, HI_ADC_CUR_BAIS_DEFAULT, 0);
 
     // 右红外传感器初始化
     hi_io_set_func(HI_IO_NAME_GPIO_7, HI_IO_FUNC_GPIO_7_GPIO);
     hi_adc_init(ADC_RIGHT_CH, HI_ADC_EQU_MODEL_4, HI_ADC_CUR_BAIS_DEFAULT, 0);
 }
 void GA12N20Init(void)
{
    // 初始化左电机 GPIO5 和 GPIO6
    IoTGpioInit(IOT_IO_NAME_GPIO_5);
    IoTGpioInit(IOT_IO_NAME_GPIO_6);
    // 初始化右电机 GPIO9 和 GPIO10
    IoTGpioInit(IOT_IO_NAME_GPIO_9);
    IoTGpioInit(IOT_IO_NAME_GPIO_10);
    // 设置 GPIO5 引脚功能为 PWM2 输出
    IoSetFunc(IOT_IO_NAME_GPIO_5, IOT_IO_FUNC_GPIO_5_PWM2_OUT);
    // 设置 GPIO6 引脚功能为 PWM3 输出
    IoSetFunc(IOT_IO_NAME_GPIO_6, IOT_IO_FUNC_GPIO_6_PWM3_OUT);
    // 设置 GPIO9 引脚功能为 PWM0 输出
    IoSetFunc(IOT_IO_NAME_GPIO_9, IOT_IO_FUNC_GPIO_9_PWM0_OUT);
    // 设置 GPIO10 引脚功能为 PWM1 输出
    IoSetFunc(IOT_IO_NAME_GPIO_10, IOT_IO_FUNC_GPIO_10_PWM1_OUT);
    // 配置 GPIO5 方向为输出
    IoTGpioSetDir(IOT_IO_NAME_GPIO_5, IOT_GPIO_DIR_OUT);
    // 配置 GPIO6 方向为输出
    IoTGpioSetDir(IOT_IO_NAME_GPIO_6, IOT_GPIO_DIR_OUT);
    // 配置 GPIO9 方向为输出
    IoTGpioSetDir(IOT_IO_NAME_GPIO_9, IOT_GPIO_DIR_OUT);
    // 配置 GPIO10 方向为输出
    IoTGpioSetDir(IOT_IO_NAME_GPIO_10, IOT_GPIO_DIR_OUT);
    // 初始化左电机的 PWM2
    IoTPwmInit(IOT_PWM_PORT_PWM2);
    // 初始化左电机的 PWM3
    IoTPwmInit(IOT_PWM_PORT_PWM3);
    // 初始化右电机的 PWM0
    IoTPwmInit(IOT_PWM_PORT_PWM0);
    // 初始化右电机的 PWM1
    IoTPwmInit(IOT_PWM_PORT_PWM1);
    // 初始化水泵 GPIO1
    IoTGpioInit(IOT_IO_NAME_GPIO_1);
    // 设置 GPIO1 引脚功能为 GPIO 模式
    IoSetFunc(IOT_IO_NAME_GPIO_1, HI_IO_FUNC_GPIO_1_GPIO);
    // 初始化水泵的 PWM4
    IoTPwmInit(IOT_PWM_PORT_PWM4);
}
 
 /* Set PWM angle for servo motor */
 static void SetAngle(unsigned int duty) {
     unsigned int time = 20000; // PWM周期为20ms
 
     IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_2, IOT_GPIO_VALUE1);
     hi_udelay(duty);
     IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_2, IOT_GPIO_VALUE0);
     hi_udelay(time - duty);
 }
 
 /*********************** 距离测量函数 ************************/
 /* Measure distance using left infrared sensor */
 static float Get_Left_Distance(void) {
     hi_u16 adc_value;
     float samples[3];
 
     // 三次采样取中值
     for (int i = 0; i < 3; i++) {
         hi_adc_read(ADC_LEFT_CH, &adc_value, HI_ADC_EQU_MODEL_4, HI_ADC_CUR_BAIS_DEFAULT, 0xFF);
         samples[i] = adc_value * 3.3f / 4095.0f; // 转换为电压值
         hi_sleep(10); // 延时10ms
     }
 
     // 中值滤波
     for (int i = 0; i < 2; i++) {
         if (samples[i] > samples[i + 1]) {
             float temp = samples[i];
             samples[i] = samples[i + 1];
             samples[i + 1] = temp;
         }
     }
 
     // 计算距离
     float ratio = (samples[1] - calibration.min_voltage) / 
                   (calibration.max_voltage - calibration.min_voltage);
     return 10.0f + ratio * 70.0f; // 距离范围为10cm~80cm
 }
 
 /* Measure distance using right infrared sensor */
 static float Get_Right_Distance(void) {
     hi_u16 adc_value;
     float samples[3];
 
     // 三次采样取中值
     for (int i = 0; i < 3; i++) {
         hi_adc_read(ADC_RIGHT_CH, &adc_value, HI_ADC_EQU_MODEL_4, HI_ADC_CUR_BAIS_DEFAULT, 0xFF);
         samples[i] = adc_value * 3.3f / 4095.0f; // 转换为电压值
         hi_sleep(10); // 延时10ms
     }
 
     // 中值滤波
     for (int i = 0; i < 2; i++) {
         if (samples[i] > samples[i + 1]) {
             float temp = samples[i];
             samples[i] = samples[i + 1];
             samples[i + 1] = temp;
         }
     }
 
     // 计算距离
     float ratio = (samples[1] - calibration.min_voltage) / 
                   (calibration.max_voltage - calibration.min_voltage);
     return 10.0f + ratio * 70.0f; // 距离范围为10cm~80cm
 }
 
 /*********************** 线程重置函数 ************************/
 /* Reset all threads */
 void ResetAllThreads(void) {
     osThreadSuspend(id1);
     osThreadSuspend(id2);
     osThreadSuspend(id3);
     osDelay(10); // 确保挂起生效
     osThreadResume(id1);
     osThreadResume(id2);
    osThreadResume(id3);

    // 重置信号量
    osSemaphoreDelete(g_flame_detected_sem);
    osSemaphoreDelete(g_flame_right_sem);
    osSemaphoreDelete(g_flame_right1_sem);
    g_flame_detected_sem = osSemaphoreNew(1, 0, NULL);
    g_flame_right_sem = osSemaphoreNew(1, 0, NULL);
    g_flame_right1_sem = osSemaphoreNew(1, 0, NULL);
     
     printf("已重置所有线程\n");
 }
 
 /*********************** 舵机控制主循环 ************************/
 /* Main loop for servo motor control */
 void servo_control_loop() {
     enum {CENTER, LEFT45, LEFT90, RIGHT45, RIGHT90} last_servo_pos = CENTER;
 
     while (1) {
         // 舵机回中
         RegressMiddle();
         last_servo_pos = CENTER;
         osDelay(20);
 
         // 左转45度
         EngineTurnLeft1();
         last_servo_pos = LEFT45;
         osDelay(20);
         if (osSemaphoreGetCount(g_flame_detected_sem) > 0) goto stop_and_turn;
 
         // 左转90度
         EngineTurnLeft();
         last_servo_pos = LEFT90;
         osDelay(20);
         if (osSemaphoreGetCount(g_flame_detected_sem) > 0) goto stop_and_turn;
 
         // 右转45度
         EngineTurnRight1();
         last_servo_pos = RIGHT45;
         osDelay(20);
         if (osSemaphoreGetCount(g_flame_detected_sem) > 0) goto stop_and_turn;
 
         // 右转90度
         EngineTurnRight();
         last_servo_pos = RIGHT90;
         osDelay(20);
         if (osSemaphoreGetCount(g_flame_detected_sem) > 0) goto stop_and_turn;
 
         continue;
 
     stop_and_turn:
         printf("检测到信号量，停止舵机\n");
         printf("最后舵机位置: %d\n", last_servo_pos);
 
         // 停止舵机线程
         osThreadSuspend(id1);
         printf("挂起线程1\n");
 
         // 根据舵机方向让小车转向
         if (last_servo_pos == LEFT45 || last_servo_pos == LEFT90) {
             if (last_servo_pos == LEFT45) {
                 printf("小车左转45度\n");
                 car_left();
                 osDelay(38);
                 car_stop();
             } else if (last_servo_pos == LEFT90) {
                 printf("小车左转90度\n");
                 car_left();
                 osDelay(260);
                    car_stop();
             }
             
         } else if (last_servo_pos == RIGHT45 || last_servo_pos == RIGHT90) {
            
            if (last_servo_pos == RIGHT45) {
                 printf("小车右转45度\n");
                 car_right();
                 osDelay(38);
                    car_stop();
             } else if (last_servo_pos == RIGHT90) {
                 printf("小车右转90度\n");
                 car_right();
                 osDelay(260);
                    car_stop();
             }
         }
 
         // 小车前进
         printf("小车前进\n");
         car_forward();
 
         // 判断火源距离，足够近则停止并灭火
         while (1) {
             if (osSemaphoreGetCount(g_flame_right1_sem)) {
                 car_stop();
                 break;
             }
             osDelay(100);
         }
 
         break; // 跳出舵机控制循环
     }
 
     water(); // 开始灭火
     ResetAllThreads(); // 重置所有线程
 }
 
 /*********************** 灭火函数 ************************/
 /* Control water pump for fire extinguishing */
 void water(void) {
     printf("Watering...\n");
     IoTPwmStart(IOT_PWM_PORT_PWM4, 100, IOT_FREQ); // 启动水泵
     osDelay(5000); // 喷水5秒
     IoTPwmStop(IOT_PWM_PORT_PWM4); // 停止水泵
     printf("Watering done.\n");
 }
 
 /*********************** 路径循环函数 ************************/
 /* Execute a predefined path cycle */
 void cycle(void)
 {  for(int i = 0; i < 10; i++) {
     car_forward();
  osDelay(500);
     car_stop();
     car_left();
     osDelay(100);
     car_stop();
     car_forward();
  osDelay(500);
     car_stop();
     car_left();
     osDelay(100);
        car_stop();
 }
}

 
 /*********************** 工作模式控制函数 ************************/
 /* Control car work modes */
 void car_work_control_func(void) {
     int work = 0;
     unsigned short current_car_modular_control_module = g_car_modular_control_module;
     unsigned short current_car_control_work = g_car_control_work;
     RegressMiddle();
     Hcsr04Init();
 
     while (1) {
         if ((current_car_modular_control_module != g_car_modular_control_module) ||
             (current_car_control_work != g_car_control_work)) {
             printf("car_work_control_func 1 module changed\n");
             RegressMiddle();
         }
         /* 获取前方物体的距离 */
         ultrasonic_demo();
     }
 }
 
 /* Set work mode */
 void Setwork(void) {
     if (work == 0) {
         car_stop();
         if (osThreadGetState(id1) != osThreadInactive) {
             osThreadSuspend(id1);
         }
         if (osThreadGetState(id2) != osThreadBlocked) {
             osThreadSuspend(id2);
         }
         if (osThreadGetState(id3) != osThreadBlocked) {
             osThreadSuspend(id3);
         }
         GA12N20Init();
     } else if (work == 1) {
         osThreadResume(id1);
         osThreadResume(id2);
         osThreadResume(id3);
         printf("trace\n ");
     } else if (work == 2) {
         // 避障模式
         osThreadSuspend(id1); // 路径线程
         osThreadSuspend(id2); // 传感器线程
         osThreadSuspend(id3); // 舵机线程
         car_work_control_func();
         printf("avoid\n ");
     }
 }
 
 /*********************** 任务函数 ************************/
 /* Task for motor control */
 static void GA12N205Task(void) {
     GA12N20Init(); // 初始化电机模块
 
     while (1) {
         servo_control_loop(); // 启动舵机控制循环
     }
 }
 
 /* Task for infrared sensor processing */
 static void IR_Task(void *arg) {
     (void)arg;
     printf("传感器");
     Hardware_Init();
 
     while (1) {
         float left_dist = Get_Left_Distance();
         float right_dist = Get_Right_Distance();
 
         printf("[IR] Left: %.1fcm, Right: %.1fcm\n", left_dist, right_dist);
 
         // 左上右下
         // 安全判断
         if (left_dist < 7.0f) {
             printf("[WARNING] Left obstacle too close!\n");
             osSemaphoreRelease(g_flame_detected_sem); // 设置火焰检测信号
         }
 
         if (right_dist < 7.0f) {
             printf("[WARNING] Right obstacle too close!\n");
             osSemaphoreRelease(g_flame_right_sem); // 设置右侧火焰检测信号
         }
 
         if (right_dist < -0.5f) {
             osSemaphoreRelease(g_flame_right1_sem); // 设置右侧火焰检测信号1
             printf("火源足够近，开始灭火\n");
         }
 
         if (osSemaphoreGetCount(g_flame_detected_sem) || osSemaphoreGetCount(g_flame_right_sem)) {
             printf("[IR] Flame detected! Stopping car.\n");
             PCA9555Init(); // 初始化PCA9555
             SetPCA9555GpioValue(PCA9555_PART1_OUTPUT, WHITE_LED);
             SetPCA9555GpioValue(PCA9555_PART1_OUTPUT, RED_LED);
         }
 
         hi_sleep(SAMPLE_INTERVAL);
     }
 }
 
 /* Task for path processing */
 static void IR_Task1(void *arg) {
     (void)arg;
 
     while (1) {
         // 检查火焰信号量
         uint32_t flame_detected = osSemaphoreGetCount(g_flame_detected_sem);
         uint32_t flame_right = osSemaphoreGetCount(g_flame_right_sem);
 
         // 如果检测到火焰，停止车辆并退出循环
         if (flame_detected > 0 || flame_right > 0) {
             printf("[IR_Task1] 火焰检测到，停止车辆。\n");
             car_stop();
             continue; // 跳过轨迹循环
         }
 
         // 执行路径循环
         cycle();
     }
 }
 
/* Task function for the 'another' thread */
static void AnotherTask(void *arg)
{
    (void)arg;
    printf("AnotherTask started.\n");
   cycle();
    
}
static void TooTask(void *arg)
{
    (void)arg;
    printf("TooTask started.\n");
    for(int i = 0; i < 100; i++) {
        RegressMiddle();
        osDelay(30);
        EngineTurnLeft1();
        osDelay(30);
        EngineTurnLeft();
        osDelay(30);
        EngineTurnLeft1();
        osDelay(30);
        RegressMiddle();
        osDelay(30);
        EngineTurnRight1();
        osDelay(30);
        EngineTurnRight();
        osDelay(30);
        EngineTurnRight1();
        osDelay(30);
        RegressMiddle();
         osDelay(30);
    }
     EngineTurnLeft1();
}
 /*********************** 消息处理函数 ************************/
 /* Callback for processing received MQTT messages */
 void TrafficLightMsgRcvCallBack(char *payload) {
     printf("PAYLOAD:%s\r\n", payload);
 
     // 处理工作模式
     if (strstr(payload, CAR_WORK) != NULL) {
         if (strstr(payload, CAR_WORK_OFF) != NULL) {
             work = 0;
         } else if (strstr(payload, CAR_WORK_ON) != NULL) {
             work = 1;
         } else if (strstr(payload, CAR_WORK_AVOID) != NULL) {
             work = 2;
         } else if( strstr(payload, CAR_WORK_RESET) != NULL) {
             work =3;
            // 创建另一个线程
            osThreadAttr_t anotherAttr;
            anotherAttr.name = "AnotherTask";
            anotherAttr.attr_bits = 0U;
            anotherAttr.cb_mem = NULL;
            anotherAttr.cb_size = 0U;
            anotherAttr.stack_mem = NULL;
            anotherAttr.stack_size = CN_IOT_TASK_STACKSIZE;
            anotherAttr.priority = CN_IOT_TASK_PRIOR;
            if (osThreadNew((osThreadFunc_t)AnotherTask, NULL, &anotherAttr) == NULL) {
                printf("Failed to create AnotherTask!\n");
            }
            anotherAttr.name = "TooTask";
            if (osThreadNew((osThreadFunc_t)TooTask, NULL, &anotherAttr) == NULL) {
                printf("Failed to create TooTask!\n");
            }
         }
         Setwork();
     }
 
     // 处理方向控制
     if (strstr(payload, CAR_DIRECTION) != NULL) {
         if (strstr(payload, CAR_DIRECTION_STOP) != NULL) {
             direction = 0;
             car_stop();
         } else if (strstr(payload, CAR_DIRECTION_BACKWARD) != NULL) {
             direction = 1;
             car_backward();
         } else if (strstr(payload, CAR_DIRECTION_LEFT) != NULL) {
             direction = 2;
             car_left();
         } else if (strstr(payload, CAR_DIRECTION_RIGHT) != NULL) {
             direction = 3;
             car_right();
         } else if (strstr(payload, CAR_DIRECTION_FORWARD) != NULL) {
             direction = 4;
             car_forward();
         }
     }
 
     // 处理舵机控制
     if (strstr(payload, CAR_ENGINE) != NULL) {
         if (strstr(payload, CAR_ENGINE_MIDDLE) != NULL) {
             engine = 0;
             RegressMiddle();
         } else if (strstr(payload, CAR_ENGINE_LEFT) != NULL) {
             engine = 1;
             EngineTurnLeft();
         } else if (strstr(payload, CAR_ENGINE_RIGHT) != NULL) {
             engine = 2;
             EngineTurnRight();
         }
     }
 }
 
 /* Callback for processing MQTT messages */
 static void DemoMsgRcvCallBack(int qos, char *topic, char *payload) {
     const char *requesID;
     char *tmp;
     IoTCmdResp resp;
 
     // 打印接收到的消息内容
     printf("RCVMSG:QOS:%d TOPIC:%s PAYLOAD:%s\r\n", qos, topic, payload);
 
     // 调用消息处理回调函数
     TrafficLightMsgRcvCallBack(payload);
 
     // 检查是否包含命令索引
     tmp = strstr(topic, CN_COMMAND_INDEX);
     if (tmp != NULL) {
         // 提取请求ID并构造响应
         requesID = tmp + strlen(CN_COMMAND_INDEX);
         resp.requestID = requesID;
         resp.respName = NULL;
         resp.retCode = 0; // 0表示成功
         resp.paras = NULL;
 
         // 发送响应到平台
         (void)IoTProfileCmdResp(CONFIG_DEVICE_PWD, &resp);
     }
 }
 
 /* Publish IoT data to the platform */
 void IotPublishSample(void) {
     IoTProfileService service;
     IoTProfileKV property;
 
     // 上报工作模式
     printf("work\r\n");
     memset_s(&property, sizeof(property), 0, sizeof(property));
     property.type = EN_IOT_DATATYPE_STRING;
     property.key = "work";
     if (work == 0) {
         property.value = CAR_WORK_OFF; // 工作模式关闭
     } else {
         property.value = CAR_WORK_ON; // 工作模式开启
     }
     memset_s(&service, sizeof(service), 0, sizeof(service));
     service.serviceID = "xiaofang";
     service.serviceProperty = &property;
     IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
 
     // 上报方向信息
     printf("direction\r\n");
     memset_s(&property, sizeof(property), 0, sizeof(property));
     property.type = EN_IOT_DATATYPE_STRING;
     property.key = "direction";
     if (direction == 0) {
         property.value = CAR_DIRECTION_STOP;
     } else if (direction == 1) {
         property.value = CAR_DIRECTION_BACKWARD;
     } else if (direction == 2) {
         property.value = CAR_DIRECTION_LEFT;
     } else if (direction == 3) {
         property.value = CAR_DIRECTION_RIGHT;
     } else if (direction == 4) {
         property.value = CAR_DIRECTION_FORWARD;
     }
     service.serviceProperty = &property;
     IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
 
     // 上报舵机状态
     printf("engine\r\n");
     memset_s(&property, sizeof(property), 0, sizeof(property));
     property.type = EN_IOT_DATATYPE_STRING;
     property.key = "engine";
     if (engine == 0) {
         property.value = CAR_ENGINE_MIDDLE;
     } else if (engine == 1) {
         property.value = CAR_ENGINE_LEFT;
     } else if (engine == 2) {
         property.value = CAR_ENGINE_RIGHT;
     }
     service.serviceProperty = &property;
     IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
 
     // 上报火焰检测状态
     printf("fire\r\n");
     memset_s(&property, sizeof(property), 0, sizeof(property));
     property.type = EN_IOT_DATATYPE_STRING;
     property.key = "fire";
     if (fire == 0) {
         property.value = CAR_FIRE_FULL; // 无火焰
     } else if (fire == 1) {
         property.value = CAR_FIRE_TRUE; // 检测到火焰
     }
     service.serviceProperty = &property;
     IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
 
     printf("IotPublishSample end\r\n");
 }
 
 /* Main task entry for the demo */
 static void DemoEntry(void) {
     ConnectToHotspot();
     // 初始化硬件模块
     S92RInit();
     CJsonInit();
     IoTMain();
     IoTSetMsgCallback(DemoMsgRcvCallBack);
     // 延时等待连接到云平台
     TaskMsleep(30000); // 30000 = 3秒
 
     // 主动上报数据到平台
     while (1) {
         TaskMsleep(TASK_SLEEP_1000MS*5); // 每5秒上报一次
         IotPublishSample();
     }
 }
 
 /* Main application entry point */
 static void AppDemoIot(void) {
     // 创建互斥锁和信号量
     g_flame_mutex = osMutexNew(NULL);
     g_flame_detected_sem = osSemaphoreNew(1, 0, NULL); // 火焰检测信号量
     g_flame_right_sem = osSemaphoreNew(1, 0, NULL);    // 右侧火焰信号量
     g_flame_right1_sem = osSemaphoreNew(1, 0, NULL);   // 右侧火焰信号量1
 
     // 配置线程属性
     osThreadAttr_t attr;
     IoTWatchDogDisable();
     attr.name = "IOTDEMO";
     attr.attr_bits = 0U;
     attr.cb_mem = NULL;
     attr.cb_size = 0U;
     attr.stack_mem = NULL;
     attr.stack_size = CN_IOT_TASK_STACKSIZE;
     attr.priority = CN_IOT_TASK_PRIOR;
 
     // 创建主线程
     if (osThreadNew((osThreadFunc_t)DemoEntry, NULL, &attr) == NULL) {
         printf("[TrafficLight] Failed to create IOTDEMO!\n");
     }
 
     // 创建路径线程
     attr.name = "IR_Task1";
     id1 = osThreadNew((osThreadFunc_t)IR_Task1, NULL, &attr);
     if (id1 == NULL) {
         printf("Failed to create IR_Task1!\n");
     }
 
     // 创建传感器线程
     attr.name = "IR_Task";
     id2 = osThreadNew((osThreadFunc_t)IR_Task, NULL, &attr);
     if (id2 == NULL) {
         printf("Failed to create IR_Task!\n");
     }
 
     // 创建舵机线程
     attr.name = "GA12N205Task";
     id3 = osThreadNew((osThreadFunc_t)GA12N205Task, NULL, &attr);
     if (id3 == NULL) {
         printf("Failed to create GA12N205Task!\n");
     }
 
     // 挂起所有线程
     osThreadSuspend(id1); // 路径线程
     osThreadSuspend(id2); // 传感器线程
     osThreadSuspend(id3); // 舵机线程
   
 }
 
 SYS_RUN(AppDemoIot);