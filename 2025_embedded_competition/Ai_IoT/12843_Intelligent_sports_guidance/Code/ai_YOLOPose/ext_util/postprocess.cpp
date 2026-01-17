//
// Created by cTony on 2025/6/4.
//

#include <vector>
#include <cmath>
#include "postprocess.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>  // 用于isspace()
#include <errno.h>  // 用于错误检测

using namespace std;

// 构造函数
RobustSmoother::RobustSmoother(float alpha, float beta, float threshold)
    : alpha(alpha), beta(beta), threshold(threshold), initialized(false) {}

// 重置平滑器状态
void RobustSmoother::reset() {
    initialized = false;
}

// 更新点坐标（返回平滑后的点）
Point2D RobustSmoother::update(int x, int y) {
    // 初始化处理
    if (!initialized) {
        s.x = x;
        s.y = y;
        b.x = 0;
        b.y = 0;
        lastValid.x = x;
        lastValid.y = y;
        initialized = true;
        return {x, y};
    }

    // 计算预测位置
    int predX = s.x + b.x;
    int predY = s.y + b.y;

    // 异常值检测
    int dx = x - predX;
    int dy = y - predY;
    float distance = std::sqrt(dx*dx + dy*dy);

    // 如果检测到异常值，使用预测值代替
    if (distance > threshold) {
        x = predX;
        y = predY;
    } else {
        // 更新最后有效点
        lastValid.x = x;
        lastValid.y = y;
    }

    // 更新平滑位置
    double newSx = alpha * x + (1 - alpha) * (s.x + b.x);
    double newSy = alpha * y + (1 - alpha) * (s.y + b.y);

    // 更新趋势
    double newBx = beta * (newSx - s.x) + (1 - beta) * b.x;
    double newBy = beta * (newSy - s.y) + (1 - beta) * b.y;

    // 更新状态
    s.x = (int)newSx;
    s.y = (int)newSy;
    b.x = (int)newBx;
    b.y = (int)newBy;

    return {s.x, s.y};
}

PoseSmoother::PoseSmoother() {
    // 初始化17个平滑器（每个关节点一个）
    for (int i = 0; i < 17; i++) {
        // 根据不同关节类型设置不同参数
        float alpha, beta, threshold;

        // 核心关节（躯干）使用更强的平滑
        if (i == 0 || i == 1 || i == 2 || i == 5 || i == 8 || i == 11) {
            alpha = 0.45;       // 更强的平滑
            beta = 0.15;
            threshold = 100000;   // 较低的异常阈值
        }
        // 四肢关节使用中等平滑
        else {
            alpha = 0.55;        // 中等平滑
            beta = 0.20;
            threshold = 200000;   // 较高的异常阈值
        }

        smoothers.emplace_back(alpha, beta, threshold);
    }
}

// 平滑所有关节点
std::vector<Point2D> PoseSmoother::smooth(const int Keypoints[][3]) {
    std::vector<Point2D> smoothedPoints;
    smoothedPoints.reserve(17);

    for (int i = 0; i < 17; i++) {
        smoothedPoints.push_back(smoothers[i].update(Keypoints[i][0], Keypoints[i][1]));
    }

    return smoothedPoints;
}

// 重置所有平滑器
void PoseSmoother::resetAll() {
    for (auto& smoother : smoothers) {
        smoother.reset();
    }
}




// 移除字符串首尾空白字符
char* trim_whitespace(char* str) {
    // 移除首部空格
    while(isspace((unsigned char)*str)) str++;

    // 移除尾部空格
    char* end = str + strlen(str) - 1;
    while(end > str && isspace((unsigned char)*end)) end--;
    *(end+1) = '\0';

    return str;
}


// 主处理函数
void process_string(const char* input, int* SportsName, int* SportsNumber) {
    char* desc = NULL;
    char* value_str = NULL;

    // 1. 创建可修改的副本
    char* buffer = strdup(input);

    // 2. 分割描述和数值
    char* colon = strchr(buffer, ':');
    if(!colon) {
        printf("错误：未找到分隔符 ':'\n");
        free(buffer);
        return;
    }

    // 分隔字符串
    *colon = '\0';  // 在冒号处截断
    desc = buffer;
    value_str = colon + 1;

    // 3. 清理空白字符
    trim_whitespace(desc);
    value_str = trim_whitespace(value_str);

    // 5. 安全转换数值
    char* endptr;
    errno = 0;  // 重置错误码

    // 判断是否可能是浮点数（包含小数点或科学计数法）
    int is_float = (strchr(value_str, '.') != NULL) ||
                  (strchr(value_str, 'e') != NULL) ||
                  (strchr(value_str, 'E') != NULL);

    if(is_float) {
        double value = strtod(value_str, &endptr);

        // 错误检测
        if(errno == ERANGE) {
            printf("  错误：浮点数超出范围\n");
        } else if(*endptr != '\0') {
            printf("  错误：无效浮点格式\n");
        } else {
            printf("  浮点值: %.2f\n", value);
        }
    } else {
        long value = strtol(value_str, &endptr, 10);

        // 错误检测
        if(errno == ERANGE) {
            printf("  错误：整数超出范围\n");
        } else if(*endptr != '\0') {
            printf("  错误：无效整数格式\n");
        } else {
            // 根据描述执行不同操作
            if(strcmp(desc, "Sports") == 0) {
                *SportsName = value;
            } else if(strstr(desc, "Number") != NULL) {
                *SportsNumber = value;
            }
        }
    }

    free(buffer);
}