#ifndef __Calculate_H_
#define __Calculate_H_

typedef struct {
     double latitude; // 纬度
     double longitude; // 经度
} Coordinate;

double calculate_distance(Coordinate current, Coordinate target);
double calculate_target_heading(Coordinate current, Coordinate target);
double calculate_turn_angle(double current_heading, double target_heading);

#endif