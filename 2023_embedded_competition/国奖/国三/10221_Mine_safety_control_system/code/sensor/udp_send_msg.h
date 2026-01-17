#include <hi_types_base.h>
#include <cJSON.h>
#include "aht20.h"
#define MAX_SIZE 4096 // 假设JSON字符串的最大长度为1024
typedef struct{
    char mac_addr[64];
    char time[64];
    int to_a;
    int to_b;
    int to_c;
    int to_d;

    const char* to_a_str;
    const char* to_b_str;
    const char* to_c_str;
    const char* to_d_str;
    const char* status_str;    
    const char* time_str;
    const char* mac_addr_str;
}udp_msg;

typedef struct {
    char time[20];
    char text[20];
    int code;
    int temperature;
    int humidity;
    char wind_direction[10];
    int wind_speed;
} WeatherData;


struct Weather {
    char text[20];  //天气现象文字
    char code[5]; // 天气现象代码
    char temperature[5]; // 温度  c
    char feels_like[5]; // 体感温度  c
    char pressure[5]; // 气压  mb
    char humidity[5]; // 相对湿度 %
    char visibility[10]; // 能见度 km
    char wind_direction[20]; // 风向文字
    char wind_direction_degree[5];  // 风向角度
    char wind_speed[5];  // 风速   km/h
    char wind_scale[5]; // 风力等级
    char clouds[5]; // 云量 %  不支持中国城市
    char dew_point[5]; // 露点温度 不支持中国城市
};

char* get_json_msg1(E53ST1Data* payload);
static char* udp_send_json_msg(udp_msg* msg);
void my_parse_json(char* json_str, struct Weather* weather);