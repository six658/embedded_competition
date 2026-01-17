#include "Weather.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifi_device.h"
#include "lwip/netifapi.h"
#include "lwip/api_shell.h"
#include "lwip/sockets.h"
#include "cJSON.h"
#define AP_SSID        "OnePlus11"       // 替换为你的WiFi名称
#define AP_SKEY        "zxcvbnm12345"   // 替换为你的WiFi密码
// 心知天气API配置 - 替换为你的API密钥
#define API_KEY        "SU4u9OrT3MNKu_dC0"
#define LOCATION       "shanghai"    // 替换为查询地点
// API端点定义
#define API_NOW        "/v3/weather/now.json?key=" API_KEY "&location=" LOCATION "&language=en&unit=c"
#define API_DAILY      "/v3/weather/daily.json?key=" API_KEY "&location=" LOCATION "&language=en&unit=c&start=0&days=3"
// 延迟时间定义
#define DELAY_TICKS_10     (10)
#define DELAY_TICKS_50     (50)
#define DELAY_TICKS_100    (100)
#define DELAY_TICKS_200    (200)
#define DELAY_TICKS_500    (500)
#define MAX_JSON_SIZE      2048
#define API_SERVER_IP      "116.62.81.138" // api.seniverse.com的IP
OutdoorEnvironmentNow env={
    .weather_state={'\0'},  // 初始化为空字符串
    .weather_code={'\0'},
    .temperature={'\0'},
    .temperature_num=0
};
OutdoorEnvironmentForecast forecast={
    .weather_state={'\0'},  // 初始化为空字符串
    .weather_code={'\0'},
    .temperature_low={'\0'},
    .temperature_high={'\0'},
    .temperature_low_num=0,
    .temperature_high_num=0
};
void PrintLinkedInfo(WifiLinkedInfo* info){
    if (!info) return;
    static char macAddress[32] = { 0 };
    unsigned char* mac = info->bssid;
    snprintf_s(macAddress, sizeof(macAddress), sizeof(macAddress) - 1, "%02X:%02X:%02X:%02X:%02X:%02X",
        mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    printf("bssid: %s, rssi: %d, connState: %d, reason: %d, ssid: %s\r\n",
        macAddress, info->rssi, info->connState, info->disconnectedReason, info->ssid);
}
int g_connected=0;
void OnWifiConnectionChanged(int state, WifiLinkedInfo* info){
    if (!info) return;
    printf("OnWifiConnectionChanged, state = %d, info = \r\n", state);
    PrintLinkedInfo(info);
    if (state == WIFI_STATE_AVALIABLE) {
        g_connected = 1;
    }
    else {
        g_connected = 0;
    }
}
void OnWifiScanStateChanged(int state, int size){
    printf("OnWifiScanStateChanged, state = %X, size = %d\r\n", state, size);
}
// 解析实时天气数据
void ParseNowWeather(const char* json_str){
    cJSON* root = cJSON_Parse(json_str);
    if (!root) {
        printf("JSON parse failed!\n");
        return;
    }
    // 检查API返回状态
    cJSON* status = cJSON_GetObjectItem(root, "status");
    if (cJSON_IsString(status) && strcmp(status->valuestring, "ok") != 0) {
        printf("API error: %s\n", status->valuestring);
        cJSON_Delete(root);
        return;
    }
    cJSON* results = cJSON_GetObjectItem(root, "results");
    if (cJSON_IsArray(results)) {
        cJSON* item = cJSON_GetArrayItem(results, 0);
        if (item) {
            cJSON* location = cJSON_GetObjectItem(item, "location");
            cJSON* now = cJSON_GetObjectItem(item, "now");
            cJSON* last_update = cJSON_GetObjectItem(item, "last_update");
            if (location && now && last_update) {
                cJSON* name = cJSON_GetObjectItem(location, "name");
                cJSON* text = cJSON_GetObjectItem(now, "text");
                cJSON* temperature = cJSON_GetObjectItem(now, "temperature");
                cJSON* code = cJSON_GetObjectItem(now, "code");
                if (name && text && temperature) {
                    printf("\n------ Current Weather ------\n");
                    printf("  Location: %s\n", name->valuestring);
                    printf("  Conditions: %s\n", text->valuestring);
                    printf("  Weather Code: %s\n", code->valuestring);
                    printf("  Temperature: %s°C\n", temperature->valuestring);
                    printf("  API Time: %s\n", last_update->valuestring);
                    strncpy(env.weather_state, text->valuestring, sizeof(env.weather_state));
                    strncpy(env.weather_code, code->valuestring, sizeof(env.weather_code));
                    strncpy(env.temperature, temperature->valuestring, sizeof(env.temperature));
                    env.temperature_num=atoi(temperature->valuestring);
                }
            }
        }
    }
    else {
        printf("No weather data in response\n");
    }
    cJSON_Delete(root);
}
// 解析天气预报数据
void ParseDailyWeather(const char* json_str,int i){
    cJSON* root = cJSON_Parse(json_str);
    if (!root) {
        printf("JSON parse failed!\n");
        return;
    }
    // 检查API返回状态
    cJSON* status = cJSON_GetObjectItem(root, "status");
    if (cJSON_IsString(status) && strcmp(status->valuestring, "ok") != 0) {
        printf("API error: %s\n", status->valuestring);
        cJSON_Delete(root);
        return;
    }
    cJSON* results = cJSON_GetObjectItem(root, "results");
    if (cJSON_IsArray(results)) {
        cJSON* item = cJSON_GetArrayItem(results, 0);
        if (item) {
            cJSON* daily = cJSON_GetObjectItem(item, "daily");
            if (daily && cJSON_IsArray(daily)) {
                int size = cJSON_GetArraySize(daily);
                cJSON* day = cJSON_GetArrayItem(daily, i);
                if (day) {
                    cJSON* date = cJSON_GetObjectItem(day, "date");
                    cJSON* high = cJSON_GetObjectItem(day, "high");
                    cJSON* low = cJSON_GetObjectItem(day, "low");
                    cJSON* text_day = cJSON_GetObjectItem(day, "text_day");
                    cJSON* code_day = cJSON_GetObjectItem(day, "code_day");
                    if (date && high && low && text_day&&code_day) {
                        printf("  [%s]\n", date->valuestring);
                        printf("    Day: %s\n", text_day->valuestring);
                        printf("    High: %s°C, Low: %s°C\n", 
                               high->valuestring, low->valuestring);
                        printf("    Weather Code: %s\n", code_day->valuestring);
                        strncpy(forecast.weather_state, text_day->valuestring, sizeof(forecast.weather_state));
                        strncpy(forecast.weather_code, code_day->valuestring, sizeof(forecast.weather_code));
                        strncpy(forecast.temperature_low, low->valuestring, sizeof(forecast.temperature_low));
                        strncpy(forecast.temperature_high, high->valuestring, sizeof(forecast.temperature_high));
                        forecast.temperature_low_num=atoi(low->valuestring);
                        forecast.temperature_high_num=atoi(high->valuestring);
                    }
                }
            }
        }
    }
    else {
        printf("No forecast data in response\n");
    }
    cJSON_Delete(root);
}
void FetchAPI(const char* endpoint,void (*parser)(const char*, ...),...){
    int sock;
    struct sockaddr_in server_addr;
    char buffer[MAX_JSON_SIZE] = {0};
    char request[256];
    char* json_start = NULL;
    int total_received = 0;
    int received;
    // 创建socket（保持不变）
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        printf("Socket creation error: %d\n", errno);
        return;
    }
    // 设置服务器地址（保持不变）
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(80);
    server_addr.sin_addr.s_addr = inet_addr(API_SERVER_IP);
    // 连接服务器（保持不变）
    if (connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr))) {
        printf("Connection failed: %d\n", errno);
        close(sock);
        return;
    }
    // 发送HTTP请求（保持不变）
    snprintf(request, sizeof(request),
        "GET %s HTTP/1.1\r\n"
        "Host: api.seniverse.com\r\n"
        "Connection: close\r\n"
        "User-Agent: Hi3861-WiFi-IoT\r\n"
        "Accept: */*\r\n\r\n", endpoint);
    int sent = send(sock, request, strlen(request), 0);
    if (sent < 0) {
        printf("Send failed: %d\n", errno);
        close(sock);
        return;
    }
    // 接收HTTP响应（保持不变）
    while ((received = recv(sock, buffer + total_received,
        sizeof(buffer) - total_received - 1, 0)) > 0) {
        total_received += received;
        if (total_received >= sizeof(buffer) - 1) {
            printf("Buffer full, truncating response\n");
            break;
        }
    }
    if (received < 0) {
        printf("Receive error: %d\n", errno);
    }
    buffer[total_received] = '\0';
    close(sock);
    // 解析JSON数据（修改部分）
    if ((json_start = strstr(buffer, "\r\n\r\n")) != NULL) {
        json_start += 4;
        // 处理可变参数
        va_list args;
        va_start(args, parser);
        // 调用解析函数并传递额外参数
        if (parser == ParseDailyWeather) {
            int day_index = va_arg(args, int);
            ParseDailyWeather(json_start, day_index);
        } else {
            // 其他解析函数保持原样
            parser(json_start);
        }
        va_end(args);
    } else {
        parser(buffer);
    }
}