#ifndef EVALUATE_H
#define EVALUATE_H

#include <iostream>
#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <algorithm>
#include <vector>
#include <cmath>

// 深蹲评估结构体
typedef struct {
    enum class State {IDLE, DEEPENING, COMPLETED} current_state;
    bool depth_inadequate;     // 下蹲不足
    bool error;
} squat_eval_depth;

float get_xyratio(std::vector<float> &keypoints, int index_x, int index_y);

bool get_xyhigher(std::vector<float> &keypoints, int index_x, int index_y);

float get_2D_angle(std::vector<float> &keypoints, int a, int b, int c);

float get_3D_angle(const std::vector<float>& keypoints, int a, int b, int c);

squat_eval_depth evaluate_squat_depth(float angle);

#endif