// WS63雷达数据采集程序
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "uapi_radar.h"
#include "radar_service.h"
#include "td_type.h"

// 定义运动类型
typedef enum {
    MOTION_IDLE = 0,
    MOTION_SQUAT,
    MOTION_SITUP,
    MOTION_UNKNOWN
} motion_type_t;

// 数据采集结构体
typedef struct {
    uint32_t timestamp;
    uint32_t lower_boundary;
    uint32_t upper_boundary;
    uint8_t is_human_presence;
    uint16_t debug_data[16];  // 维测数据
    motion_type_t motion_type;
} radar_motion_data_t;

// 全局变量
static radar_motion_data_t g_motion_buffer[1000];
static uint32_t g_buffer_index = 0;
static motion_type_t g_current_motion = MOTION_IDLE;
static FILE* g_log_file = NULL;

// 雷达结果回调函数
static void radar_motion_callback(radar_result_t *result) {
    if (g_buffer_index >= 1000) {
        return;
    }
    
    radar_motion_data_t *data = &g_motion_buffer[g_buffer_index];
    data->timestamp = osKernelGetTickCount();
    data->lower_boundary = result->lower_boundary;
    data->upper_boundary = result->upper_boundary;
    data->is_human_presence = result->is_human_presence;
    data->motion_type = g_current_motion;
    
    // 获取维测数据
    uapi_radar_get_debug_info(data->debug_data, 16);
    
    // 实时打印数据到控制台和文件
    printf("[%u] Type:%d, LB:%u, UB:%u, HM:%u, Debug:[%d,%d,%d,%d...]\n",
           data->timestamp, data->motion_type,
           data->lower_boundary, data->upper_boundary,
           data->is_human_presence,
           data->debug_data[0], data->debug_data[1],
           data->debug_data[2], data->debug_data[3]);
    
    // 写入CSV文件
    if (g_log_file) {
        fprintf(g_log_file, "%u,%d,%u,%u,%u",
                data->timestamp, data->motion_type,
                data->lower_boundary, data->upper_boundary,
                data->is_human_presence);
        
        // 写入维测数据
        for (int i = 0; i < 16; i++) {
            fprintf(g_log_file, ",%d", data->debug_data[i]);
        }
        fprintf(g_log_file, "\n");
        fflush(g_log_file);
    }
    
    g_buffer_index++;
}

// 初始化雷达采集
int init_radar_collection(void) {
    td_s32 ret;
    
    // 开启WiFi (必需)
    printf("Starting WiFi STA mode...\n");
    ret = radar_start_sta();
    if (ret != 0) {
        printf("Failed to start STA mode\n");
        return -1;
    }
    
    osDelay(100);  // 等待WiFi稳定
    
    // 注册雷达回调
    ret = uapi_radar_register_result_cb(radar_motion_callback);
    if (ret != ERRCODE_SUCC) {
        printf("Failed to register radar callback\n");
        return -1;
    }
    
    // 设置雷达维测参数（获取详细数据）
    radar_dbg_para_t dbg_para = {
        .times = 0,      // 无限次
        .loop = 8,       // 默认值
        .ant = 0,        // 默认值
        .wave = 2,       // 默认值
        .dbg_type = 4,   // 输出维测数据到UART0
        .period = 10000  // 10ms间隔，提高采样率
    };
    ret = uapi_radar_set_debug_para(&dbg_para);
    
    // 选择算法参数套（适合室内运动检测）
    radar_sel_para_t sel_para = {
        .height = 1,      // 1.5-2.5米安装高度
        .scenario = 0,    // 家居环境
        .material = 0,    // 塑料材质
        .fusion_track = 1,// 开启距离跟踪
        .fusion_ai = 0    // 关闭AI（需要精确动作数据）
    };
    ret = uapi_radar_select_alg_para(&sel_para);
    
    // 调整算法门限（更敏感）
    radar_alg_para_t alg_para = {
        .d_th_1m = 30,    // 降低门限，提高灵敏度
        .d_th_2m = 25,
        .p_th = 25,
        .t_th_1m = 10,
        .t_th_2m = 15,
        .b_th_ratio = 50,
        .b_th_cnt = 15,
        .a_th = 70
    };
    ret = uapi_radar_set_alg_para(&alg_para, 0);
    
    // 设置快速退出时延（1秒）
    ret = uapi_radar_set_delay_time(1);
    
    // 启动雷达
    ret = uapi_radar_set_status(RADAR_STATUS_START);
    if (ret != ERRCODE_SUCC) {
        printf("Failed to start radar\n");
        return -1;
    }
    
    printf("Radar collection initialized successfully\n");
    return 0;
}

// 开始采集特定运动数据
void start_motion_collection(motion_type_t motion_type, const char* filename) {
    char filepath[256];
    time_t now = time(NULL);
    
    // 重置缓冲区
    g_buffer_index = 0;
    g_current_motion = motion_type;
    
    // 创建带时间戳的文件名
    snprintf(filepath, sizeof(filepath), "%s_%s_%ld.csv",
             filename,
             (motion_type == MOTION_SQUAT) ? "squat" : "situp",
             now);
    
    // 打开CSV文件
    g_log_file = fopen(filepath, "w");
    if (g_log_file) {
        // 写入CSV头
        fprintf(g_log_file, "timestamp,motion_type,lower_boundary,upper_boundary,presence");
        for (int i = 0; i < 16; i++) {
            fprintf(g_log_file, ",debug_%d", i);
        }
        fprintf(g_log_file, "\n");
    }
    
    printf("Started collecting %s data to %s\n",
           (motion_type == MOTION_SQUAT) ? "SQUAT" : "SITUP",
           filepath);
}

// 停止采集
void stop_motion_collection(void) {
    if (g_log_file) {
        fclose(g_log_file);
        g_log_file = NULL;
    }
    
    printf("Stopped collection. Total samples: %u\n", g_buffer_index);
}

// 主程序示例
int main(void) {
    // 初始化雷达
    if (init_radar_collection() != 0) {
        return -1;
    }
    
    // 采集深蹲数据30秒
    printf("\n=== Collecting SQUAT data for 30 seconds ===\n");
    printf("Please start doing squats...\n");
    start_motion_collection(MOTION_SQUAT, "data/motion");
    osDelay(30000);  // 30秒
    stop_motion_collection();
    
    // 休息5秒
    printf("\n=== Rest for 5 seconds ===\n");
    osDelay(5000);
    
    // 采集仰卧起坐数据30秒
    printf("\n=== Collecting SITUP data for 30 seconds ===\n");
    printf("Please start doing sit-ups...\n");
    start_motion_collection(MOTION_SITUP, "data/motion");
    osDelay(30000);  // 30秒
    stop_motion_collection();
    
    // 停止雷达
    uapi_radar_set_status(RADAR_STATUS_STOP);
    
    return 0;
}