#include "stepcount.h"
#include <stdio.h>
#include <unistd.h>
#include "ohos_init.h"
#include "cmsis_os2.h"

// 模块内部变量
static AxisValue old_ave_GyroValue, ave_GyroValue;
static PeakValue peak_value;
static ActiveAxis most_active_axis = ACTIVE_NULL;
static uint16_t step_count = 0;
static uint16_t total_steps = 0;

/* 内部函数声明 */
static void Gyro_sample_update(void);
static void which_is_active(void);
static void detect_step(void);
static void Step_Count_Task(void *arg);

/* 更新陀螺仪采样数据 */
static void Gyro_sample_update(void)
{
    MPU6050_Data sensor_data;
    AxisValue change;
    int sum[3] = {0};
    uint8_t success_num = 0;

    // 保存上一次数据
    old_ave_GyroValue = ave_GyroValue;

    // 多次采样取平均
    for (uint8_t i = 0; i < SAMPLE_NUM; i++)
    {
        if (MPU6050_ReadData(&sensor_data) == IOT_SUCCESS)
        {
            sum[0] += sensor_data.gyro_x;
            sum[1] += sensor_data.gyro_y;
            sum[2] += sensor_data.gyro_z;
            success_num++;
        }
        usleep(1000);
    }

    if (success_num > 0)
    {
        ave_GyroValue.X = sum[0] / success_num;
        ave_GyroValue.Y = sum[1] / success_num;
        ave_GyroValue.Z = sum[2] / success_num;
    }

    // 计算变化量并过滤异常值
    change.X = ABS(ave_GyroValue.X - old_ave_GyroValue.X);
    change.Y = ABS(ave_GyroValue.Y - old_ave_GyroValue.Y);
    change.Z = ABS(ave_GyroValue.Z - old_ave_GyroValue.Z);

    if (change.X < MIN_RELIABLE_VARIATION || change.X > MAX_RELIABLE_VARIATION)
    {
        ave_GyroValue.X = old_ave_GyroValue.X;
    }
    if (change.Y < MIN_RELIABLE_VARIATION || change.Y > MAX_RELIABLE_VARIATION)
    {
        ave_GyroValue.Y = old_ave_GyroValue.Y;
    }
    if (change.Z < MIN_RELIABLE_VARIATION || change.Z > MAX_RELIABLE_VARIATION)
    {
        ave_GyroValue.Z = old_ave_GyroValue.Z;
    }

    // 更新极值
    peak_value.max.X = MAX(peak_value.max.X, ave_GyroValue.X);
    peak_value.min.X = MIN(peak_value.min.X, ave_GyroValue.X);
    peak_value.max.Y = MAX(peak_value.max.Y, ave_GyroValue.Y);
    peak_value.min.Y = MIN(peak_value.min.Y, ave_GyroValue.Y);
    peak_value.max.Z = MAX(peak_value.max.Z, ave_GyroValue.Z);
    peak_value.min.Z = MIN(peak_value.min.Z, ave_GyroValue.Z);
}

/* 确定最活跃轴 */
static void which_is_active(void)
{
    AxisValue change;
    static AxisValue active;
    static uint8_t active_sample_num = 0;

    Gyro_sample_update();
    active_sample_num++;

    if (active_sample_num >= ACTIVE_NUM)
    {
        if (active.X > active.Y && active.X > active.Z)
        {
            most_active_axis = ACTIVE_X;
        }
        else if (active.Y > active.X && active.Y > active.Z)
        {
            most_active_axis = ACTIVE_Y;
        }
        else if (active.Z > active.X && active.Z > active.Y)
        {
            most_active_axis = ACTIVE_Z;
        }
        else
        {
            most_active_axis = ACTIVE_NULL;
        }
        active_sample_num = 0;
        active.X = active.Y = active.Z = 0;
    }

    change.X = ABS(ave_GyroValue.X - old_ave_GyroValue.X);
    change.Y = ABS(ave_GyroValue.Y - old_ave_GyroValue.Y);
    change.Z = ABS(ave_GyroValue.Z - old_ave_GyroValue.Z);

    if (change.X > change.Y && change.X > change.Z)
    {
        active.X++;
    }
    else if (change.Y > change.X && change.Y > change.Z)
    {
        active.Y++;
    }
    else if (change.Z > change.X && change.Z > change.Y)
    {
        active.Z++;
    }
}

/* 步数检测 */
static void detect_step(void)
{
    int16_t mid;
    which_is_active();

    switch (most_active_axis)
    {
    case ACTIVE_X:
        mid = (peak_value.max.X + peak_value.min.X) / 2;
        if ((old_ave_GyroValue.X < mid && ave_GyroValue.X > mid) ||
            (old_ave_GyroValue.X > mid && ave_GyroValue.X < mid))
        {
            step_count++;
        }
        break;

    case ACTIVE_Y:
        mid = (peak_value.max.Y + peak_value.min.Y) / 2;
        if ((old_ave_GyroValue.Y < mid && ave_GyroValue.Y > mid) ||
            (old_ave_GyroValue.Y > mid && ave_GyroValue.Y < mid))
        {
            step_count++;
        }
        break;

    case ACTIVE_Z:
        mid = (peak_value.max.Z + peak_value.min.Z) / 2;
        if ((old_ave_GyroValue.Z < mid && ave_GyroValue.Z > mid) ||
            (old_ave_GyroValue.Z > mid && ave_GyroValue.Z < mid))
        {
            step_count++;
        }
        break;

    default:
        break;
    }
}

/* 计步任务 */
static void Step_Count_Task(void *arg)
{
    (void)arg;
    uint8_t step_time_count = 0;

    // 初始化极值
    peak_value.max.X = peak_value.max.Y = peak_value.max.Z = INT16_MIN;
    peak_value.min.X = peak_value.min.Y = peak_value.min.Z = INT16_MAX;

    while (1)
    {
        detect_step();
        step_time_count++;

        if (step_time_count == 6)
        { // 300ms周期
            step_time_count = 0;
            if (step_count != 0)
            {
                total_steps += step_count;
                step_count = 0;
            }
        }

        usleep(50000); // 50ms延迟
    }
}

/* 初始化计步功能 */
void Step_Count_Init(void)
{
    osThreadAttr_t attr = {
        .name = "StepCountTask",
        .stack_size = 4096,
        .priority = osPriorityNormal,
    };

    if (osThreadNew(Step_Count_Task, NULL, &attr) == NULL)
    {
        printf("[StepCount] Task create failed!\n");
    }
}

/* 获取总步数 */
uint16_t Get_Total_Steps(void)
{
    return total_steps;
}

/* 重置步数计数器 */
void Reset_Step_Count(void)
{
    total_steps = 0;
    step_count = 0;
}