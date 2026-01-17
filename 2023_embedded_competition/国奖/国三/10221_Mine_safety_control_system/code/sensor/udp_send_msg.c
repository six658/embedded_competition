#include "udp_send_msg.h"


char* get_json_msg1(E53ST1Data* payload){
    udp_msg msg;
    msg.time_str = "time";
    strcpy(msg.time, payload->time);

    msg.mac_addr_str = "mac_addr";
    strcpy(msg.mac_addr, "fc584a61072b");
    
    msg.to_a_str = "to_a_distance";
    msg.to_a = payload->AnchorA;
    
    msg.to_b_str = "to_b_distance";
    msg.to_b = payload->AnchorB;
    
    msg.to_c_str = "to_c_distance";
    msg.to_c = payload->AnchorC;    
    
    msg.to_d_str = "to_d_distance";
    msg.to_d = payload->AnchorD; 

    return udp_send_json_msg(&msg); 
}

char* udp_send_json_msg(udp_msg* payload){
    cJSON* root;
    char* ret = NULL;
    root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, payload->time_str, payload->time);
    cJSON_AddStringToObject(root, payload->mac_addr_str, payload->mac_addr);

    cJSON_AddNumberToObject(root, payload->to_a_str, payload->to_a);
    cJSON_AddNumberToObject(root, payload->to_b_str, payload->to_b);
    cJSON_AddNumberToObject(root, payload->to_c_str, payload->to_c);
    cJSON_AddNumberToObject(root, payload->to_d_str, payload->to_d);

    ret = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    
    return ret;
}

void my_parse_json(char* json_str, struct Weather* weather){
    cJSON *root = cJSON_Parse(json_str);
    cJSON *results = cJSON_GetObjectItem(root, "results");
    cJSON *now = cJSON_GetObjectItem(cJSON_GetArrayItem(results, 0), "now");

    // struct Weather weather;
    strcpy(weather->clouds, cJSON_GetObjectItem(now, "clouds")->valuestring);
    strcpy(weather->code,cJSON_GetObjectItem(now, "code")->valuestring);
    strcpy(weather->dew_point,cJSON_GetObjectItem(now, "dew_point")->valuestring);
    strcpy(weather->feels_like,cJSON_GetObjectItem(now, "feels_like")->valuestring);
    strcpy(weather->humidity,cJSON_GetObjectItem(now, "humidity")->valuestring);
    strcpy(weather->pressure,cJSON_GetObjectItem(now, "pressure")->valuestring);
    strcpy(weather->temperature,cJSON_GetObjectItem(now, "temperature")->valuestring);
    strcpy(weather->text,cJSON_GetObjectItem(now, "text")->valuestring);
    strcpy(weather->visibility,cJSON_GetObjectItem(now, "visibility")->valuestring);
    strcpy(weather->wind_direction,cJSON_GetObjectItem(now, "wind_direction")->valuestring);
    strcpy(weather->wind_direction_degree,cJSON_GetObjectItem(now, "wind_direction_degree")->valuestring);
    strcpy(weather->wind_scale,cJSON_GetObjectItem(now, "wind_scale")->valuestring);
    strcpy(weather->wind_speed,cJSON_GetObjectItem(now, "wind_speed")->valuestring);

    printf("气象: %s\n", weather->text);
    printf("气象代码: %s\n", weather->code);
    printf("温度: %s°C\n", weather->temperature);
    printf("体感温度: %s°C\n", weather->feels_like);
    printf("气压: %s\nmb", weather->pressure);
    printf("相对湿度: %s%%\n", weather->humidity);
    printf("能见度: %skm\n", weather->visibility);
    printf("风向: %s\n", weather->wind_direction);
    printf("风向角度: %s°\n", weather->wind_direction_degree);
    printf("风速: %skm\\h\n", weather->wind_speed);
    printf("风力等级: %s级\n", weather->wind_scale);

    cJSON_Delete(root);
}

