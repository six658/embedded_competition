#ifndef GNSS_H
#define GNSS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// RMC语句数据结构
struct RMC_DATA
{
    double utc_time;    // UTC时间
    char status;        // 状态(A=有效,V=无效)
    double latitude;    // 纬度
    char lat_dir;       // 纬度方向(N/S)
    double longitude;   // 经度
    char lon_dir;       // 经度方向(E/W)
    double speed_knots; // 速度（节）
    double course;      // 航向
    char date[7];
};

// 函数声明
double nmea_to_decimal(double nmea_coord, char direction);
int parse_RMC(const char *sentence, struct RMC_DATA *rmc);
unsigned char calculate_checksum(const char *nmea);
int verify_checksum(const char *nmea);
void parseGNRMCData(const char *buffer, const struct RMC_DATA *rmc);
#endif // GNSS_H
