#include <stdio.h>
#include <math.h>
#include "Calculate.h"

#define PI 3.14159265358979323846
#define EARTH_RADIUS 6371000.0 // 地球半径，单位：米

// 计算两点之间的距离（Haversine公式）
double calculate_distance(Coordinate current, Coordinate target) {
    double dLat = (target.latitude - current.latitude) * PI / 180.0;
    double dLon = (target.longitude - current.longitude) * PI / 180.0;
   
    double a = sin(dLat/2) * sin(dLat/2) +
    cos(current.latitude * PI / 180.0) * 
    cos(target.latitude * PI / 180.0) * 
    sin(dLon/2) * sin(dLon/2);
     
     double c = 2 * atan2(sqrt(a), sqrt(1-a));
     
     return EARTH_RADIUS * c;
}

// 计算从当前位置到目标位置的航向角
double calculate_target_heading(Coordinate current, Coordinate target) {
     double dLon = (target.longitude - current.longitude) * PI / 180.0;
     
     double y = sin(dLon) * cos(target.latitude * PI / 180.0);
     double x = cos(current.latitude * PI / 180.0) * 
    sin(target.latitude * PI / 180.0) - 
    sin(current.latitude * PI / 180.0) * 
    cos(target.latitude * PI / 180.0) * 
      cos(dLon);
     
     double heading = atan2(y, x) * 180.0 / PI;

    // 将角度转换为0-360度范围
    return fmod(heading + 360.0, 360.0);
}

// 计算需要调整的角度
double calculate_turn_angle(double current_heading, double target_heading) {
     double diff = target_heading - current_heading;
     
     // 将差值转换到-180到180度之间
     if (diff > 180.0)
     diff -= 360.0;
     if (diff < -180.0)
     diff += 360.0;
     
     return diff;
}




