#ifndef STEPCOUNT_H
#define STEPCOUNT_H

#include <stdint.h>
#include <stdbool.h>
#include "mpu6050.h"

// 宏定义
#define ABS(a) ((a) < 0 ? -(a) : (a))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

// 参数配置
#define SAMPLE_NUM 10               // 采样次数
#define MIN_RELIABLE_VARIATION 500  // 最小可信变化量
#define MAX_RELIABLE_VARIATION 5000 // 最大可信变化量
#define ACTIVE_NUM 30               // 活跃轴更新周期

// 枚举定义
typedef enum
{
    ACTIVE_NULL = 0,
    ACTIVE_X = 1,
    ACTIVE_Y = 2,
    ACTIVE_Z = 3
} ActiveAxis;

// 结构体定义
typedef struct
{
    int16_t X;
    int16_t Y;
    int16_t Z;
} AxisValue;

typedef struct
{
    AxisValue max;
    AxisValue min;
} PeakValue;

// 函数声明
void Step_Count_Init(void);
uint16_t Get_Total_Steps(void);
void Reset_Step_Count(void);

#endif /* STEPCOUNT_H */