#include "classify.h"
#include "ai_infer_process.h"
#include "evaluate.h"
#include "audio_test.h"
#include <string.h>
#include <iostream>
#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <algorithm>
#include <vector>
#include <cmath>
#include <thread>
#include <chrono>

/*
keypoint indexes(coco格式):
0: 'nose', 鼻子
1: 'left_eye', 左眼
2: 'right_eye',
3: 'left_ear', 左耳
4: 'right_ear',
5: 'left_shoulder', 左肩
6: 'right_shoulder',
7: 'left_elbow', 左肘
8: 'right_elbow',
9: 'left_wrist', 左腕
10: 'right_wrist',
11: 'left_hip', 左髋
12: 'right_hip',
13: 'left_knee', 左膝
14: 'right_knee',
15: 'left_ankle', 左踝
16: 'right_ankle'
*/

/*
keypoint indexes(h36m格式):
# 0: root (骨盆中心)
# 1: right_hip (右髋)
# 2: right_knee (右膝)
# 3: right_foot (右脚踝)
# 4: left_hip (左髋)
# 5: left_knee (左膝)
# 6: left_foot (左脚踝)
# 7: spine (脊柱底部)
# 8: thorax (脊柱中部)
# 9: neck_base (脊柱顶部/颈底)
# 10: head (头部)
# 11: left_shoulder (左肩)
# 12: left_elbow (左肘)
# 13: left_wrist (左手腕)
# 14: right_shoulder (右肩)
# 15: right_elbow (右肘)
# 16: right_wrist (右手腕)
*/

/*
动作索引：
1.侧平举
2.站姿上举
3.深蹲
4.俯卧撑
5.仰卧起坐
6.臀桥
7.开合跳
8.高抬腿
9.登山跑
10.箭步跳
11.波比跳
12.马步蹲
13.平板支撑
14.侧平板支撑
*/

float thres_conf = 0.2;
bool error;
int latency_threshold = 4; // 状态确认所需连续帧数（防抖动）
int memory = 0;

action_check action;
action_check left_action;
action_check right_action;

// 侧平举计数
int check_lateral_raise(std::vector<float> &keypoints) {
    std::vector<int> kpts = {11, 13, 14, 16};
    float down_thres=0.5;
    float up_thres=3.;
    float xy_ratio;

    if (keypoints.empty()) {
        return action.count;
    }

    if (keypoints[kpts[0]*3 + 2] > thres_conf && keypoints[kpts[1]*3 + 2] > thres_conf) {
        xy_ratio = get_xyratio(keypoints, kpts[0], kpts[1]);
    }
    else if (keypoints[kpts[2]*3 + 2] > thres_conf && keypoints[kpts[3]*3 + 2] > thres_conf) {
        xy_ratio = get_xyratio(keypoints, kpts[2], kpts[3]);
    }
    else {
        return action.count;
    }

    if (xy_ratio < down_thres && action.mark) {
        action.latency++;
        if (action.latency == latency_threshold) {
          action.mark = false;
          action.latency = 0;
      }
    }
    else if (xy_ratio > up_thres && !(action.mark)) {
        action.latency++;
        if (action.latency == latency_threshold) {
            action.count++;
            action.mark = true;
            action.latency = 0;
      }
    }

    return action.count;
}

// 站姿上举计数
int check_stand_press(std::vector<float> &keypoints) {
    std::vector<int> kpts = {12, 11, 15, 14};
    bool xy_ratio;

    if (keypoints.empty()) {
        return action.count;
    }

    if (keypoints[kpts[0]*3 + 2] > thres_conf && keypoints[kpts[1]*3 + 2] > thres_conf) {
        xy_ratio = get_xyhigher(keypoints, kpts[0], kpts[1]);
    }
    else if (keypoints[kpts[2]*3 + 2] > thres_conf && keypoints[kpts[3]*3 + 2] > thres_conf) {
        xy_ratio = get_xyhigher(keypoints, kpts[2], kpts[3]);
    }
    else {
        return action.count;
    }

    if (xy_ratio && !(action.mark)) {
        action.latency++;
        if (action.latency == latency_threshold) {
            action.mark = true;
            action.latency = 0;
        }
    }
    else if (!xy_ratio && action.mark) {
        action.latency++;
        if (action.latency == latency_threshold) {
            action.count++;
            action.mark = false;
            action.latency = 0;
        }
    }

    return action.count;
}

// 深蹲计数
int check_deep_down(std::vector<float> &keypoints2D) {
    std::vector<int> kpts_coco = {11, 13, 15, 12, 14, 16};
    std::vector<int> kpts_h36m = {4, 5, 6, 1, 2, 3};
    const float standard_angle = 40.0f;

    if (keypoints2D.empty()) {
        return action.count;
    }

    float conf_sum_left;
    float conf_sum_right;
    conf_sum_left = keypoints2D[kpts_coco[0]*3+2] + keypoints2D[kpts_coco[1]*3+2] + keypoints2D[kpts_coco[2]*3+2];
    conf_sum_right = keypoints2D[kpts_coco[3]*3+2] + keypoints2D[kpts_coco[4]*3+2] + keypoints2D[kpts_coco[5]*3+2];

    float angle = 0.0f;
    if (conf_sum_left >= conf_sum_right){
        angle = get_2D_angle(keypoints2D, kpts_coco[0], kpts_coco[1], kpts_coco[2]);
    }
    else{
        angle = get_2D_angle(keypoints2D, kpts_coco[3], kpts_coco[4], kpts_coco[5]);
    }

    if (angle > standard_angle && !(action.mark)) {
        action.latency++;
        if (action.latency == latency_threshold) {
            action.mark = true;
            action.latency = 0;
        }
    }
    else if (angle < standard_angle && angle > 0 && action.mark) {
        action.latency++;
        if (action.latency == latency_threshold) {
            action.count++;
            action.mark = false;
            action.latency = 0;
        }
    }
    
    error = evaluate_squat_depth(angle).error;
    if (error){
        AudioTest(1, -1);
        std::this_thread::sleep_for(std::chrono::seconds(3));
    }

    return action.count;
}

// 俯卧撑计数函数
int check_push_up(std::vector<float> &keypoints2D, std::vector<float> &keypoints3D) {
    std::vector<int> kpts_coco = {5, 7, 9, 6, 8, 10};
    std::vector<int> kpts_h36m = {11, 12, 13, 14, 15, 16};
    const float min_angle = 60.0f;    // 最低点角度阈值（手臂弯曲）
    const float max_angle = 160.0f;  // 最高点角度阈值（手臂伸直）
    
    if (keypoints2D.empty()||keypoints3D.empty()) {
        return action.count;
    }

    float conf_sum_left;
    float conf_sum_right;
    conf_sum_left = keypoints2D[kpts_coco[0]*3+2] + keypoints2D[kpts_coco[1]*3+2] + keypoints2D[kpts_coco[2]*3+2];
    conf_sum_right = keypoints2D[kpts_coco[3]*3+2] + keypoints2D[kpts_coco[4]*3+2] + keypoints2D[kpts_coco[5]*3+2];

    // 取有效角度（优先使用置信度高的手臂）
    float angle = 0.0f;
    if (conf_sum_left >= conf_sum_right){
        angle = get_3D_angle(keypoints3D, kpts_h36m[0], kpts_h36m[1], kpts_h36m[2]);
    }
    else{
        angle = get_3D_angle(keypoints3D, kpts_h36m[3], kpts_h36m[4], kpts_h36m[5]);
    }

    // 状态转换逻辑
    if (angle < min_angle && angle > 0 && !(action.mark)) {
        action.latency++;
        if (action.latency == latency_threshold) {
            action.mark = true;  // 到达最低点
            action.latency = 0;
        }
    }
    else if (angle > max_angle && action.mark) {
        action.latency++;
        if (action.latency == latency_threshold) {
            action.count++;    // 完成一次俯卧撑
            action.mark = false;
            action.latency = 0;
        }
    }

    return action.count;
}

// 仰卧起坐计数函数
int check_sit_up(std::vector<float> &keypoints2D, std::vector<float> &keypoints3D) {
    std::vector<int> kpts_coco = {5, 11, 13, 6, 12, 14};
    std::vector<int> kpts_h36m = {11, 4, 5, 14, 1, 2};
    const float min_angle = 60.0f;    // 起身角度阈值
    const float max_angle = 100.0f;  // 仰卧角度阈值
    
    if (keypoints2D.empty()||keypoints3D.empty()) {
        return action.count;
    }

    float conf_sum_left;
    float conf_sum_right;
    conf_sum_left = keypoints2D[kpts_coco[0]*3+2] + keypoints2D[kpts_coco[1]*3+2] + keypoints2D[kpts_coco[2]*3+2];
    conf_sum_right = keypoints2D[kpts_coco[3]*3+2] + keypoints2D[kpts_coco[4]*3+2] + keypoints2D[kpts_coco[5]*3+2];
    
    // 取有效角度
    float angle = 0.0f;
    if (conf_sum_left >= conf_sum_right){
        angle = get_3D_angle(keypoints3D, kpts_h36m[0], kpts_h36m[1], kpts_h36m[2]);
    }
    else{
        angle = get_3D_angle(keypoints3D, kpts_h36m[3], kpts_h36m[4], kpts_h36m[5]);
    }

    // 状态转换逻辑
    if (angle > max_angle && !(action.mark)) {
        action.latency++;
        if (action.latency == latency_threshold) {
            action.mark = true;  // 到达最低点
            action.latency = 0;
        }
    }
    else if (angle < min_angle && angle > 0 && action.mark) {
        action.latency++;
        if (action.latency == latency_threshold) {
            action.count++;    // 完成一次俯卧撑
            action.mark = false;
            action.latency = 0;
        }
    }
    
    return action.count;
}

// 臀桥计数函数
int check_hip_bridge(std::vector<float> &keypoints2D, std::vector<float> &keypoints3D) {
    // 定义COCO格式关键点索引（先左后右，用于置信度筛选：左肩、左髋、左膝、右肩、右髋、右膝）
    std::vector<int> kpts_coco = {5, 11, 13, 6, 12, 14};
    // 定义H36M格式关键点索引（先左后右，用于3D角度计算：左肩、左髋、左膝、右肩、右髋、右膝）
    std::vector<int> kpts_h36m = {11, 4, 5, 14, 1, 2}; 

    const float min_angle = 150.0f;   // 臀桥最低点角度阈值（臀部触地时，肩-髋-膝角度较小）
    const float max_angle = 170.0f;   // 臀桥最高点角度阈值（身体成直线时，肩-髋-膝角度较大）

    if (keypoints2D.empty() || keypoints3D.empty()) {
        return action.count;
    }

    // 计算左右侧的2D置信度之和（直接累加肩、髋、膝的confidence）
    // 左侧：左肩(5)、左髋(11)、左膝(13)
    float conf_sum_left = keypoints2D[kpts_coco[0]*3+2] + keypoints2D[kpts_coco[1]*3+2] + keypoints2D[kpts_coco[2]*3+2];
    // 右侧：右肩(6)、右髋(12)、右膝(14)
    float conf_sum_right = keypoints2D[kpts_coco[3]*3+2] + keypoints2D[kpts_coco[4]*3+2] + keypoints2D[kpts_coco[5]*3+2];

    float angle = 0.0f;
    if (conf_sum_left >= conf_sum_right){
        angle = get_3D_angle(keypoints3D, kpts_h36m[0], kpts_h36m[1], kpts_h36m[2]);
    }
    else{
        angle = get_3D_angle(keypoints3D, kpts_h36m[3], kpts_h36m[4], kpts_h36m[5]);
    }

    // 状态转换逻辑
    if (angle < min_angle && angle > 0 && !(action.mark)) {
        action.latency++;
        if (action.latency == latency_threshold) {
            action.mark = true;  // 放松状态
            action.latency = 0;
        }
    }
    else if (angle > max_angle && action.mark) {
        action.latency++;
        if (action.latency == latency_threshold) {
            action.count++;    // 完成一次臀桥
            action.mark = false;
            action.latency = 0;
        }
    }
    SAMPLE_PRT("\n------------------------------angle:%f------------------------------\n", angle);
    return action.count;
}

// 开合跳计数函数
int check_jump_jack(std::vector<float> &keypoints3D) {

    std::vector<int> kpts_h36m = {0, 6, 3};  // 0:骨盆中心(root), 6:左踝(left_foot), 3:右踝(right_foot)

    const float min_angle = 10.0f;   // 开合跳并拢时角度阈值
    const float max_angle = 30.0f;  // 开合跳分开时角度阈值

    if (keypoints3D.empty()) {
        return action.count;
    }

    // 直接从3D坐标计算左踝-骨盆中心-右踝的角度
    float angle = get_3D_angle(keypoints3D, kpts_h36m[1], kpts_h36m[0], kpts_h36m[2]);  // 参数顺序：左踝(a)→骨盆(b)→右踝(c)

    // 状态转换逻辑
    if (angle > max_angle && !action.mark) {
        action.latency++;
        if (action.latency == latency_threshold) {
            action.mark = true;  // 标记为已展开状态（双腿完全分开）
            action.latency = 0;
        }
    }
    else if (angle < min_angle && angle > 0 && action.mark) {
        action.latency++;
        if (action.latency == latency_threshold) {
            action.count++;    // 完成一次完整开合跳（分开→并拢）
            action.mark = false;  // 重置展开标记
            action.latency = 0;
        }
    }
    SAMPLE_PRT("\n------------------------------angle:%f------------------------------\n", angle);
    return action.count;
}

// 高抬腿计数函数
int check_high_leg(std::vector<float> &keypoints3D) {
    // 定义H36M格式关键点索引（先左后右，用于3D角度计算：左髋、左膝、左踝、右髋、右膝、右踝）
    std::vector<int> kpts_h36m = {4, 5, 6, 1, 2, 3};

    const float min_angle = 90.0f;    // 高抬腿抬起时角度阈值
    const float max_angle = 170.0f;   // 高抬腿放下时角度阈值

    if (keypoints3D.empty()) {
        return action.count;
    }

    // 计算髋关节处的角度（由膝→髋→踝的夹角，反映腿部抬升幅度）
    float left_angle = 0.0f;
    float right_angle = 0.0f;
    left_angle = get_3D_angle(keypoints3D, kpts_h36m[0], kpts_h36m[1], kpts_h36m[2]);
    right_angle = get_3D_angle(keypoints3D, kpts_h36m[3], kpts_h36m[4], kpts_h36m[5]);

    // 状态转换逻辑
    if (left_angle < min_angle && left_angle > 0 && !left_action.mark) {
        left_action.latency++;
        if (left_action.latency == latency_threshold) {
            left_action.mark = true; 
            left_action.latency = 0;
        }
    }
    else if (left_angle > max_angle && left_action.mark) {
        left_action.latency++;
        if (left_action.latency == latency_threshold) {
            left_action.count++;    
            left_action.mark = false;  
            left_action.latency = 0;
        }
    }

    if (right_angle < min_angle && right_angle > 0 && !right_action.mark) {
        right_action.latency++;
        if (right_action.latency == latency_threshold) {
            right_action.mark = true; 
            right_action.latency = 0;
        }
    }
    else if (right_angle > max_angle && right_action.mark) {
        right_action.latency++;
        if (right_action.latency == latency_threshold) {
            right_action.count++;    
            right_action.mark = false;  
            right_action.latency = 0;
        }
    }

    action.count = left_action.count + right_action.count;

    return action.count;
}

//登山跑计数
int check_mountain_running(std::vector<float> &keypoints3D) {
    // 定义H36M格式关键点索引（先左后右，用于3D角度计算：左髋、左膝、左踝、右髋、右膝、右踝）
    std::vector<int> kpts_h36m = {4, 5, 6, 1, 2, 3};

    const float min_angle = 90.0f;    // 腿抬起时角度阈值
    const float max_angle = 160.0f;   // 腿放下时角度阈值

    if (keypoints3D.empty()) {
        return action.count;
    }

    // 计算髋关节处的角度（由膝→髋→踝的夹角，反映腿部抬升幅度）
    float left_angle = 0.0f;
    float right_angle = 0.0f;
    left_angle = get_3D_angle(keypoints3D, kpts_h36m[0], kpts_h36m[1], kpts_h36m[2]);
    right_angle = get_3D_angle(keypoints3D, kpts_h36m[3], kpts_h36m[4], kpts_h36m[5]);

    // 状态转换逻辑
    if (left_angle < min_angle && left_angle > 0 && !left_action.mark) {
        left_action.latency++;
        if (left_action.latency == latency_threshold) {
            left_action.mark = true; 
            left_action.latency = 0;
        }
    }
    else if (left_angle > max_angle && left_action.mark) {
        left_action.latency++;
        if (left_action.latency == latency_threshold) {
            left_action.count++;    
            left_action.mark = false;  
            left_action.latency = 0;
        }
    }

    if (right_angle < min_angle && right_angle > 0 && !right_action.mark) {
        right_action.latency++;
        if (right_action.latency == latency_threshold) {
            right_action.mark = true; 
            right_action.latency = 0;
        }
    }
    else if (right_angle > max_angle && right_action.mark) {
        right_action.latency++;
        if (right_action.latency == latency_threshold) {
            right_action.count++;    
            right_action.mark = false;  
            right_action.latency = 0;
        }
    }

    action.count = left_action.count + right_action.count;

    return action.count;
}

//箭步蹲计数
int check_lunge(std::vector<float> &keypoints3D) {
    // 定义H36M格式关键点索引（先左后右，用于3D角度计算：左髋、左膝、左踝、左肩、右髋、右膝、右踝、右肩）
    std::vector<int> kpts_h36m = {4, 5, 6, 11, 1, 2, 3, 14};

    const float min_angle = 90.0f;    // 腿弯时角度阈值
    const float max_angle = 170.0f;   // 恢复时角度阈值
    const float hip_angle = 110.0f;   // 对髋角小于110度的一侧计数

    if (keypoints3D.empty()) {
        return action.count;
    }

    // 计算髋关节处的角度（由膝→髋→踝的夹角，反映腿部抬升幅度）
    float left_angle = 0.0f;
    float right_angle = 0.0f;
    float left_hip_angle = 0.0f;
    float right_hip_angle = 0.0f;
    left_angle = get_3D_angle(keypoints3D, kpts_h36m[0], kpts_h36m[1], kpts_h36m[2]);
    right_angle = get_3D_angle(keypoints3D, kpts_h36m[4], kpts_h36m[5], kpts_h36m[6]);
    left_hip_angle = get_3D_angle(keypoints3D, kpts_h36m[3], kpts_h36m[0], kpts_h36m[1]);
    right_hip_angle = get_3D_angle(keypoints3D, kpts_h36m[7], kpts_h36m[4], kpts_h36m[5]);


    // 状态转换逻辑
    if (left_angle < min_angle && left_angle > 0 && left_hip_angle < hip_angle && left_hip_angle > 0 && !left_action.mark) {
        left_action.latency++;
        if (left_action.latency == latency_threshold) {
            left_action.mark = true; 
            left_action.latency = 0;
        }
    }
    else if (left_angle > max_angle && left_action.mark) {
        left_action.latency++;
        if (left_action.latency == latency_threshold) {
            left_action.count++;    
            left_action.mark = false;  
            left_action.latency = 0;
        }
    }

    if (right_angle < min_angle && right_angle > 0 && right_hip_angle < hip_angle && right_hip_angle > 0 && !right_action.mark) {
        right_action.latency++;
        if (right_action.latency == latency_threshold) {
            right_action.mark = true; 
            right_action.latency = 0;
        }
    }
    else if (right_angle > max_angle && right_action.mark) {
        right_action.latency++;
        if (right_action.latency == latency_threshold) {
            right_action.count++;    
            right_action.mark = false;  
            right_action.latency = 0;
        }
    }

    action.count = left_action.count + right_action.count;

    return action.count;
}

//波比跳计数函数
int check_burpee(std::vector<float> &keypoints2D, std::vector<float> &keypoints3D) {
    // 定义关键点索引（先左后右，用于3D角度计算：左髋、左膝、左踝、右髋、右膝、右踝）
    std::vector<int> kpts_coco = {11, 13, 15, 12, 14, 16};
    std::vector<int> kpts_h36m = {4, 5, 6, 1, 2, 3};

    // 状态定义：0=站立准备，1=下蹲，2=平板/俯卧撑撑地，3=俯卧撑恢复蹲下
    static int burpee_state = 0;  
    static int latency = 0;  
    static int count = 0;
    static int push_up_count = 0;  
    const float min_angle = 90.0f;    
    const float max_angle = 160.0f;

    if (keypoints2D.empty() || keypoints3D.empty()) {
        burpee_state = 0;
        return count;
    }

    float conf_sum_left;
    float conf_sum_right;
    conf_sum_left = keypoints2D[kpts_coco[0]*3+2] + keypoints2D[kpts_coco[1]*3+2] + keypoints2D[kpts_coco[2]*3+2];
    conf_sum_right = keypoints2D[kpts_coco[3]*3+2] + keypoints2D[kpts_coco[4]*3+2] + keypoints2D[kpts_coco[5]*3+2];

    float angle = 0.0f;
    if (conf_sum_left >= conf_sum_right){
        angle = get_3D_angle(keypoints3D, kpts_h36m[0], kpts_h36m[1], kpts_h36m[2]);
    }
    else{
        angle = get_3D_angle(keypoints3D, kpts_h36m[3], kpts_h36m[4], kpts_h36m[5]);
    }
    
    // ---------------------- 状态机核心逻辑（0-3状态转换） ----------------------
    switch (burpee_state) {
        case 0:  // 状态0：站立准备（初始状态）
            if (angle < min_angle && angle > 0 ){
                latency++;
                if (latency == 3){
                    latency = 0;
                    burpee_state = 1;
                }
            }
            break;

        case 1:  // 状态1：下蹲阶段（膝盖弯曲）
            if (angle > max_angle){
                latency++;
                if (latency == 3){
                    latency = 0;
                    burpee_state = 2;
                }
            }
            break;

        case 2:  // 状态2：平板/俯卧撑撑地（双手触地）
            if (push_up_count + 1 == check_push_up(keypoints2D,keypoints3D)){
                if (angle < min_angle && angle > 0 ){
                    latency++;
                    if (latency == 3){
                        latency = 0;
                        burpee_state = 3;
                        push_up_count++;
                    }
                }
            }
            break;

        case 3:  // 状态3：俯卧撑恢复蹲下（手臂伸直后下沉）
            if (angle > max_angle){
                latency++;
                if (latency == 3){
                    latency = 0;
                    burpee_state = 0;
                    count++;
                }
            }
            break;

        default:  // 异常状态重置
            latency = 0;
            burpee_state = 0;
            break;
    }

    return count;
}

//马步蹲计时函数
float check_horse_stance_squat(std::vector<float> &keypoints2D, std::vector<float> &keypoints3D) {
    std::vector<int> kpts_coco = {11, 13, 15, 12, 14, 16};
    std::vector<int> kpts_h36m = {4, 5, 6, 1, 2, 3};
    const float min_angle = 100.0f;    // 蹲下角度阈值
    const float max_angle = 170.0f;  // 站起角度阈值
    static int latency = 0; 
    static auto start = std::chrono::steady_clock::now();
    static auto end = start;
    static auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    static float duration_seconds;

    if (keypoints2D.empty()||keypoints3D.empty()) {
        return action.count;
    }

    float conf_sum_left;
    float conf_sum_right;
    conf_sum_left = keypoints2D[kpts_coco[0]*3+2] + keypoints2D[kpts_coco[1]*3+2] + keypoints2D[kpts_coco[2]*3+2];
    conf_sum_right = keypoints2D[kpts_coco[3]*3+2] + keypoints2D[kpts_coco[4]*3+2] + keypoints2D[kpts_coco[5]*3+2];
    
    // 取有效角度
    float angle = 0.0f;
    if (conf_sum_left >= conf_sum_right){
        angle = get_3D_angle(keypoints3D, kpts_h36m[0], kpts_h36m[1], kpts_h36m[2]);
    }
    else{
        angle = get_3D_angle(keypoints3D, kpts_h36m[3], kpts_h36m[4], kpts_h36m[5]);
    }

    // 状态转换逻辑
    if (angle < min_angle && angle > 0) {
        latency++;
        if (latency == 3){
            start = std::chrono::steady_clock::now();
        }
        if (latency >= latency_threshold) {
            latency = 4; // 防止越界
            end = std::chrono::steady_clock::now();
            duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
            duration_seconds = duration_ms / 1000.0;
        }
    }
    else if (angle > max_angle) {
        latency--;
        if (latency <= 0) {
            latency = 0;
            SAMPLE_PRT("####################STOP####################");
        }
    }
    SAMPLE_PRT("\n------------------------------angle:%f------------------------------\n", angle);
    return duration_seconds;
}

//平板支撑计时函数
float check_plank(std::vector<float> &keypoints2D, std::vector<float> &keypoints3D) {
    std::vector<int> kpts_coco = {5, 11, 13, 6, 12, 14};
    std::vector<int> kpts_h36m = {11, 4, 5, 14, 1, 2};
    const float min_angle = 140.0f;    // 放下角度阈值
    const float max_angle = 165.0f;  // 抬起角度阈值
    static int latency = 0; 
    static auto start = std::chrono::steady_clock::now();
    static auto end = start;
    static auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    static float duration_seconds;

    if (keypoints2D.empty()||keypoints3D.empty()) {
        return action.count;
    }

    float conf_sum_left;
    float conf_sum_right;
    conf_sum_left = keypoints2D[kpts_coco[0]*3+2] + keypoints2D[kpts_coco[1]*3+2] + keypoints2D[kpts_coco[2]*3+2];
    conf_sum_right = keypoints2D[kpts_coco[3]*3+2] + keypoints2D[kpts_coco[4]*3+2] + keypoints2D[kpts_coco[5]*3+2];
    
    // 取有效角度
    float angle = 0.0f;
    if (conf_sum_left >= conf_sum_right){
        angle = get_3D_angle(keypoints3D, kpts_h36m[0], kpts_h36m[1], kpts_h36m[2]);
    }
    else{
        angle = get_3D_angle(keypoints3D, kpts_h36m[3], kpts_h36m[4], kpts_h36m[5]);
    }

    // 状态转换逻辑
    if (angle > max_angle) {
        latency++;
        if (latency == 3){
            start = std::chrono::steady_clock::now();
        }
        if (latency >= latency_threshold) {
            latency = 4; // 防止越界
            auto end = std::chrono::steady_clock::now();
            auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
            duration_seconds = duration_ms / 1000.0;
        }
    }
    else if (angle < min_angle && angle > 0) {
        latency--;
        if (latency <= 0) {
            latency = 0;
            SAMPLE_PRT("####################STOP####################");
        }
    }
    
    return duration_seconds;
}

//侧平板支撑计时函数
float check_side_plank(std::vector<float> &keypoints2D, std::vector<float> &keypoints3D) {
    std::vector<int> kpts_coco = {5, 11, 13, 6, 12, 14};
    std::vector<int> kpts_h36m = {11, 4, 5, 14, 1, 2};
    const float min_angle = 160.0f;    // 放下角度阈值
    const float max_angle = 170.0f;  // 抬起角度阈值
    static int latency = 0; 
    static auto start = std::chrono::steady_clock::now();
    static auto end = start;
    static auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    static float duration_seconds;

    if (keypoints2D.empty()||keypoints3D.empty()) {
        return action.count;
    }

    float conf_sum_left;
    float conf_sum_right;
    conf_sum_left = keypoints2D[kpts_coco[0]*3+2] + keypoints2D[kpts_coco[1]*3+2] + keypoints2D[kpts_coco[2]*3+2];
    conf_sum_right = keypoints2D[kpts_coco[3]*3+2] + keypoints2D[kpts_coco[4]*3+2] + keypoints2D[kpts_coco[5]*3+2];
    
    // 取有效角度
    float angle = 0.0f;
    if (conf_sum_left >= conf_sum_right){
        angle = get_3D_angle(keypoints3D, kpts_h36m[0], kpts_h36m[1], kpts_h36m[2]);
    }
    else{
        angle = get_3D_angle(keypoints3D, kpts_h36m[3], kpts_h36m[4], kpts_h36m[5]);
    }

    // 状态转换逻辑
    if (angle > max_angle) {
        latency++;
        if (latency == 3){
            start = std::chrono::steady_clock::now();
        }
        if (latency >= latency_threshold) {
            latency = 4; // 防止越界
            auto end = std::chrono::steady_clock::now();
            auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
            duration_seconds = duration_ms / 1000.0;
        }
    }
    else if (angle < min_angle && angle > 0) {
        latency--;
        if (latency <= 0) {
            latency = 0;
            SAMPLE_PRT("####################STOP####################");
        }
    }
    
    return duration_seconds;
}

// 计数主函数
int classify_and_count(int objKpts[][3], Pose3DInfo* objs_3d, int id) {
    std::vector<float> keypoints2D(51);
    std::vector<float> keypoints3D(51);
    int index2d = 0;
    int index3d = 0;
    int count = 0;
    float time = 0.0f;

    for (int i = 0; i < 17; i++) {
        for (int j = 0; j <3; j++) {
            keypoints2D[index2d] = static_cast<float>(objKpts[i][j]);
            index2d++;
        }
    }
    
    for (int k=0; k<17; k++){
        keypoints2D[3*k+2] = keypoints2D[3*k+2]/4096.0f;
    }

    for (int p=0; p<17; p++){
        for (int q = 0; q <3; q++) {
            keypoints3D[index3d] = static_cast<float>(objs_3d->keypoint[p][q]);
            index3d++;
        }
    }

    switch (id) {
        case 1:
            count = check_lateral_raise(keypoints2D);
            break;
        case 2:
            count = check_stand_press(keypoints2D);
            break;
        case 3:
            count = check_deep_down(keypoints2D);
            break;
        case 4:
            count = check_push_up(keypoints2D, keypoints3D);
            break;
        case 5:
            count = check_sit_up(keypoints2D, keypoints3D);
            break;
        case 6:
            count = check_hip_bridge(keypoints2D, keypoints3D);
            break;
        case 7:
            count = check_jump_jack(keypoints3D);
            break;
        case 8:
            count = check_high_leg(keypoints3D);
            break;
        case 9:
            count = check_mountain_running(keypoints3D);
            break;
        case 10:
            count = check_lunge(keypoints3D);
            break;
        case 11:
            count = check_burpee(keypoints2D, keypoints3D);
            break;
        case 12:
            time = check_horse_stance_squat(keypoints2D, keypoints3D);
            break;
        case 13:
            time = check_plank(keypoints2D, keypoints3D);
            break;
        case 14:
            time = check_side_plank(keypoints2D, keypoints3D);
            break;
        default:
            count = 0;
            break;
    }

    if (id < 12){
        SAMPLE_PRT("\n------------------------------count:%d------------------------------\n", count);
    }
    else{
        SAMPLE_PRT("\n------------------------------time:%.3f------------------------------\n", time);
    }

    return count;
}