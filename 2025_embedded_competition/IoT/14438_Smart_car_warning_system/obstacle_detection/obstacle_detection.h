#ifndef OBSTACLE_DETECTION_H
#define OBSTACLE_DETECTION_H

#include <stdint.h>
#include "hi3863_comm.h"

#define OBSTACLE_ALERT_DISTANCE 10.0f // 障碍物警报距离(厘米)

// 初始化障碍物检测系统
bool init_obstacle_detection(void);

// 测量障碍物距离
float measure_distance(void);

// 处理障碍物检测
void process_obstacle_detection(void);

// 应用中值滤波(内部使用)
float apply_median_filter(void);

// 清理资源
void deinit_obstacle_detection(void);

#endif // OBSTACLE_DETECTION_H  