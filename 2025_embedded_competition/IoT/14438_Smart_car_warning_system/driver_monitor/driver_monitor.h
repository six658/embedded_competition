#ifndef DRIVER_MONITOR_H
#define DRIVER_MONITOR_H

#include <stdint.h>
#include "hi3863_comm.h"

#define EYE_CLOSE_ALERT_THRESHOLD 5 // 闭眼警报阈值(秒)

// 初始化驾驶员监测系统
bool init_driver_monitor(void);

// 处理摄像头帧数据
void process_camera_frame(void);

// 清理资源
void deinit_driver_monitor(void);

#endif // DRIVER_MONITOR_H  