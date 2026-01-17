#ifndef APP_DEMO_IOT_H
#define APP_DEMO_IOT_H

typedef enum {
    HELMET_NOT_WORN = 0,
    HELMET_WORN = 1
} HelmetStatus;

// 声明上报函数
void ReportHelmetStatusToCloud(HelmetStatus status);

#endif // APP_DEMO_IOT_H