#include "classify.h"
#include "ai_infer_process.h"
#include "evaluate.h"
#include <iostream>
#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <algorithm>
#include <vector>
#include <cmath>

squat_eval_depth eval = {squat_eval_depth::State::IDLE, true, false};
int count1 = 0;
int count2 = 0;
int count3 = 0;
const int latency = 5;

//计算2D关键点x和y之间的水平距离与垂直距离的比值的绝对值
float get_xyratio(std::vector<float> &keypoints, int index_x, int index_y) {
    float xdiff = std::abs(keypoints[index_x*3] - keypoints[index_y*3]);
    float ydiff = std::abs(keypoints[index_x*3 + 1] - keypoints[index_y*3 + 1]);
    return xdiff/ydiff;
}

bool get_xyhigher(std::vector<float> &kpts_sframe, int index_x, int index_y) {
  float ydiff = kpts_sframe[index_x*3 + 1] - kpts_sframe[index_y*3 + 1];
  return ydiff > 0;
}

//计算2D关键点角度(b点为顶点)
float get_2D_angle(std::vector<float> &keypoints, int a, int b, int c) {
    float angle;
    int kpts[3] = {a, b, c};

    float dx1 = keypoints[kpts[1]*3] - keypoints[kpts[0]*3];
    float dy1 = keypoints[kpts[1]*3+1] - keypoints[kpts[0]*3+1];
    float dx2 = keypoints[kpts[1]*3] - keypoints[kpts[2]*3];
    float dy2 = keypoints[kpts[1]*3+1] - keypoints[kpts[2]*3+1];

    angle = std::acos((dx1*dx2 + dy1*dy2) / (std::hypot(dx1, dy1) * std::hypot(dx2, dy2))) * 180.0f / CV_PI;
    
    if (std::abs(angle) > 180.0f){
        angle = 360.0f - angle; 
    }

    return angle;
}

// 计算3D空间中点b处，由点a和点c形成的夹角（单位：度）
float get_3D_angle(const std::vector<float>& keypoints, int a, int b, int c) {
    // 定义三维向量结构体
    struct Vec3 {
        float x, y, z;
        Vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
    };

    // 提取点坐标并构造向量（从b指向a、从b指向c）
    Vec3 vec_b_to_a(
        keypoints[a * 3]     - keypoints[b * 3],     // x分量：a.x - b.x（向量起点b，终点a）
        keypoints[a * 3 + 1] - keypoints[b * 3 + 1], // y分量：a.y - b.y
        keypoints[a * 3 + 2] - keypoints[b * 3 + 2]  // z分量：a.z - b.z
    );

    Vec3 vec_b_to_c(
        keypoints[c * 3]     - keypoints[b * 3],     // x分量：c.x - b.x（向量起点b，终点c）
        keypoints[c * 3 + 1] - keypoints[b * 3 + 1], // y分量：c.y - b.y
        keypoints[c * 3 + 2] - keypoints[b * 3 + 2]  // z分量：c.z - b.z
    );

    // 计算向量点积（vec_b_to_a · vec_b_to_c）
    float dot_product = 
        vec_b_to_a.x * vec_b_to_c.x +
        vec_b_to_a.y * vec_b_to_c.y +
        vec_b_to_a.z * vec_b_to_c.z;

    // 计算向量模长
    float len_ba = std::sqrt(vec_b_to_a.x * vec_b_to_a.x + 
                            vec_b_to_a.y * vec_b_to_a.y + 
                            vec_b_to_a.z * vec_b_to_a.z);

    float len_bc = std::sqrt(vec_b_to_c.x * vec_b_to_c.x + 
                            vec_b_to_c.y * vec_b_to_c.y + 
                            vec_b_to_c.z * vec_b_to_c.z);

    // 处理零向量（两点重合时无法计算角度）
    if (len_ba < 1e-6f || len_bc < 1e-6f) {
        return -1.0f;  // 无效向量返回-1
    }

    // 计算余弦值
    float cos_theta = dot_product / (len_ba * len_bc);

    // 弧度转角度（acos结果范围[0, π]，对应角度[0°, 180°]）
    float angle_deg = std::acos(cos_theta) * 180.0f / CV_PI;

    return angle_deg;
}

// 深蹲评估函数
squat_eval_depth evaluate_squat_depth(float angle) {
    const float min_hip_angle = 40.0f;  // 达标角度阈值
    const float warning_angle = 145.0f; // 预警角度阈值

    if (eval.current_state == squat_eval_depth::State::COMPLETED)
    {
        eval.current_state = squat_eval_depth::State::IDLE;
        eval.error = false;
        eval.depth_inadequate = true;
        count1 = 0;
        count2 = 0;
        count3 = 0;
        return eval;
    }
    // 计算当前髋角
    float current_angle = angle;

    // 状态转移逻辑
    switch(eval.current_state) {
        case squat_eval_depth::State::IDLE:
            if(current_angle < warning_angle) {
                count1++;
                if(count1 == latency){
                    eval.current_state = squat_eval_depth::State::DEEPENING;
                    count1 = 0;
                }
            }
            else{
                count1 = 0;
            }
            break;
            
        case squat_eval_depth::State::DEEPENING:
            if(current_angle > warning_angle) {
                count2++;
                if(count2 == latency){
                    eval.current_state = squat_eval_depth::State::COMPLETED;
                    count2 = 0;
                }
            }
            else{
                count2 = 0;
            }
            break;

        default:
            break;
    }

    // 错误检测
    if(eval.current_state == squat_eval_depth::State::DEEPENING) {
        if(current_angle < min_hip_angle){
            count3++;
            if(count3 == latency){
                eval.depth_inadequate = false;
                count3 = 0;
            }
        }
        else{
            count3 = 0;
        }
    }

    if (eval.current_state == squat_eval_depth::State::COMPLETED)
    {
        if(eval.depth_inadequate == false){
            eval.error = false;
        }
        else{
            eval.error = true;
        }
    }

    return eval;
}