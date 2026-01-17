#ifndef HCSR04_H
#define HCSR04_H

#define TRIG_LEFT  0  // 左侧触发引脚
#define ECHO_LEFT  1  // 左侧回波引脚
#define TRIG_MID   2  // 原BSP_LED_0 (中间触发)
#define ECHO_MID   3  // 原BSP_LED_1 (中间回波)
#define TRIG_RIGHT 4  // 右侧触发引脚
#define ECHO_RIGHT 5  // 右侧回波引脚

/* 超声波测量结构体 */
typedef struct {
    float left;
    float middle;
    float right;
} DistanceData_t;

void Hcsr04Init(void);
DistanceData_t GetDistances(void);


#endif 
