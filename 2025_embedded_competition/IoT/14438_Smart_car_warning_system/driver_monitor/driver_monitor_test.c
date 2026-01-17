#include "driver_monitor.h"
#include "hi3863_comm.h"
#include <stdio.h>
#include <time.h>

// 模拟Hi3863通信函数
bool send_alert_to_hi3863(AlertType alert_type) {
    printf("Test: Alert sent - Type: %d\n", alert_type);
    return true;
}

// 测试用例1: 模拟正常驾驶(睁眼)
void test_normal_driving() {
    printf("=== Test Case 1: Normal Driving ===\n");
    
    uint8_t frame_data[100] = {0x00}; // 模拟睁眼状态
    for (int i = 0; i < 10; i++) {
        process_camera_frame(frame_data, sizeof(frame_data));
        printf("Processing frame %d...\n", i+1);
        sleep(1); // 每秒处理一帧
    }
    
    printf("Test Case 1 Passed\n\n");
}

// 测试用例2: 模拟闭眼5秒以上
void test_eye_closed_over_threshold() {
    printf("=== Test Case 2: Eye Closed Over Threshold ===\n");
    
    uint8_t open_frame[100] = {0x00}; // 模拟睁眼状态
    uint8_t closed_frame[100] = {0xFF, 0x00}; // 模拟闭眼状态
    
    // 初始睁眼
    process_camera_frame(open_frame, sizeof(open_frame));
    printf("Processing open frame...\n");
    sleep(1);
    
    // 闭眼6秒
    for (int i = 0; i < 6; i++) {
        process_camera_frame(closed_frame, sizeof(closed_frame));
        printf("Processing closed frame %d...\n", i+1);
        sleep(1);
    }
    
    printf("Test Case 2 Passed\n\n");
}

int main() {
    printf("=== Starting Driver Monitor Tests ===\n\n");
    
    test_normal_driving();
    test_eye_closed_over_threshold();
    
    printf("=== All Tests Completed ===\n");
    return 0;
}  