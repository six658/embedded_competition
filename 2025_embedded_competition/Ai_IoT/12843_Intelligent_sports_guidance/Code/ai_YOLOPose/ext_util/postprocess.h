//
// Created by cTony on 2025/6/4.
//

#ifndef POSTPROCESS_H
#define POSTPROCESS_H

#include <vector>
#include <cmath>

struct Point2D {
    int x;
    int y;

    Point2D(int x = 0, int y = 0) : x(x), y(y) {}
};

// 带异常检测的双指数平滑器
class RobustSmoother {
private:
    float alpha;       // 平滑因子 (0 < alpha < 1)
    float beta;        // 趋势因子 (0 < beta < 1)
    float threshold;   // 异常值检测阈值

    Point2D s;          // 平滑位置
    Point2D b;          // 平滑速度（趋势）
    Point2D lastValid;   // 最后有效点
    bool initialized;    // 是否已初始化

public:
    // 构造函数
    RobustSmoother(float alpha = 0.35, float beta = 0.08, float threshold = 40.0);

    // 重置平滑器状态
    void reset();

    // 更新点坐标（返回平滑后的点）
    Point2D update(int x, int y);
};

// 全身关节点平滑系统 (17个关节点)
class PoseSmoother {
private:
    std::vector<RobustSmoother> smoothers;

public:
    PoseSmoother();

    // 平滑所有关节点
    std::vector<Point2D> smooth(const int Keypoints[][3]);

    // 重置所有平滑器
    void resetAll();
};

void process_string(const char* input, int* SportsName, int* SportsNumber);

#endif //POSTPROCESS_H
