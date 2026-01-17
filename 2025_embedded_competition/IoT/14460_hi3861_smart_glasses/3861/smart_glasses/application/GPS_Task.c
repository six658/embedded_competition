/*
 * @Author】:
 * @Date: 2025-05-04 19:31:00
 * @brief: GPS任务
 * @LastEditTime: 2025-07-10 09:54:10
 * @FilePath: \hi3861\src\vendor\smart_glasses_project\smart_glasses\application\GPS_Task.c
 */

#include "GPS_Task.h"

osMessageQueueId_t GPS_Queue_ID; // 消息队列的ID
osThreadId_t GPS_Task_ID;

uint8_t result[8] = {0, 0, 0, 0, 0, 0, 0, 0};

int parseGGA(const char* gga, uint8_t result[5]);

void GPS_Task(void)
 {
    uart1_init(9600);
    
    int len=0;
    uint8_t rx1_data[120]="";
    uint8_t tx1_data[120]="$PCAS03,1,0,0,0,0,0,0,0,0,0,,,0,0*03\r\n";
    uart1_send_data(tx1_data,120);
    int ret = 1;

    while (1) 
    {
        uart1_read_data(rx1_data,120);
        
        ret = parseGGA((char*)rx1_data, result);
        // printf("ret value: %d\n", ret);  // 打印 ret 的值
        if (ret == 0) {
            // printf("%s\r\n",rx1_data);
            // printf("纬度: %d° %02d.%02d' %s\n", 
            //            result[0], result[1], (result[2] * 10 + result[3]), 
            //            result[4] == 0 ? "北" : "南");
            // printf("经度: %d° %02d.%02d' %s\n", 
            //            result[5], result[6], (result[2] * 10 + result[3]), 
            //            result[7] == 0 ? "东" : "西");
            
            osStatus_t msgStatus=osMessageQueuePut(GPS_Queue_ID, &result, 0, 100);
            // printf("%s",result);
            // printf("GPS_Queue_ID status: %d\n", msgStatus);
        }
        else if (ret == -2);
        else {
            printf("%s\r\n",rx1_data);
            // printf("GGA parse error! %d\n", ret);

            result[0] = 'e';
            result[1] = 'r';
            result[2] = 'r';
            result[3] = 'o';
            result[4] = 'r';
            result[5] = ' ';
            result[6] = ' ';
            result[7] = '\n';
            osStatus_t msgStatus=osMessageQueuePut(GPS_Queue_ID, &result, 0, 100);
            // printf("%s",result);
            // printf("GPS_Queue_ID status: %d\n", msgStatus);
        }
        delay_ms(600);
    }
}

/**
 * @description: 启动GPS任务
 * @param 
 * @brief 
 * @return void
 */
void GPS_Task_run(void)
{
    osThreadAttr_t taskOptions;
    taskOptions.name = "GPS_Task";              // 任务的名字
    taskOptions.attr_bits = 0;               // 属性位
    taskOptions.cb_mem = NULL;               // 堆空间地址
    taskOptions.cb_size = 0;                 // 堆空间大小
    taskOptions.stack_mem = NULL;            // 栈空间地址
    taskOptions.stack_size = 2048;           // 栈空间大小 单位:字节
    taskOptions.priority = osPriorityNormal; // 任务的优先级:wq

    GPS_Task_ID = osThreadNew((osThreadFunc_t)GPS_Task, NULL, &taskOptions); // 创建任务1
    if (GPS_Task_ID != NULL) 
    {
        printf("ID = %d, Create GPS_Task is OK!\r\n", GPS_Task);
    }

    GPS_Queue_ID = osMessageQueueNew(8, sizeof(result), NULL);
    if (GPS_Queue_ID != NULL) {
        printf("ID = %d, Create GPS_Queue_ID is OK!\n", GPS_Queue_ID);
    }
}

/**
 * @brief  GPS数据解析函数
 * @param  gga: GGA语句字符串
 * @param  result[8]: 存储解析结果的数组
 * @retval 0:解析成功 其他:错误码
 */
int parseGGA(const char* gga, uint8_t result[8]) {
    if (gga == NULL || result == NULL) {
        return -1; // 输入参数为空
    }

    // 检查是否是有效的GGA语句
    if (strncmp(gga, "$GNGGA", 6) != 0 && strncmp(gga, "$GPGGA", 6) != 0) {
        return -2; // 非GGA语句
    }

    // 复制字符串用于分割处理
    char* dup = strdup(gga);
    if (dup == NULL) {
        return -3; // 内存分配失败
    }

    char* token = strtok(dup, ","); // $GNGGA或$GPGGA
    if (token == NULL) {
        free(dup);
        return -4; // 数据格式错误
    }

    // 解析各字段
    token = strtok(NULL, ","); // UTC时间
    token = strtok(NULL, ","); // 纬度
    if (token == NULL || strlen(token) < 3) {
        free(dup);
        return -5; // 纬度数据无效
    }
    double latitude = atof(token);
    
    token = strtok(NULL, ","); // 纬度方向
    if (token == NULL || (token[0] != 'N' && token[0] != 'S')) {
        free(dup);
        return -6; // 纬度方向无效
    }
    uint8_t lat_dir = (token[0] == 'N') ? 0 : 1;
    
    token = strtok(NULL, ","); // 经度
    if (token == NULL || strlen(token) < 4) {
        free(dup);
        return -7; // 经度数据无效
    }
    double longitude = atof(token);
    
    token = strtok(NULL, ","); // 经度方向
    if (token == NULL || (token[0] != 'E' && token[0] != 'W')) {
        free(dup);
        return -8; // 经度方向无效
    }
    uint8_t lon_dir = (token[0] == 'E') ? 0 : 1;
    
    free(dup);

    // 转换为度分格式
    // 纬度格式：DDMM.MMMM
    int lat_deg = (int)(latitude / 100);
    double lat_min = latitude - (lat_deg * 100);
    
    // 经度格式：DDDMM.MMMM
    int lon_deg = (int)(longitude / 100);
    double lon_min = longitude - (lon_deg * 100);
    
    // 验证范围
    if (lat_deg < 0 || lat_deg > 90 || lon_deg < 0 || lon_deg > 180) {
        return -9; // 度数超出范围
    }
    
    if (lat_min < 0 || lat_min >= 60 || lon_min < 0 || lon_min >= 60) {
        return -10; // 分数超出范围
    }

    // 提取分的整数部分和小数部分
    uint8_t lat_min_int = (uint8_t)lat_min;
    uint8_t lat_min_frac = (uint8_t)((lat_min - lat_min_int) * 100); // 保留两位小数
    uint8_t lat_min_frac_high = lat_min_frac / 10; // 小数部分的十位
    uint8_t lat_min_frac_low = lat_min_frac % 10;  // 小数部分的个位
    
    uint8_t lon_min_int = (uint8_t)lon_min;
    uint8_t lon_min_frac = (uint8_t)((lon_min - lon_min_int) * 100); // 保留两位小数
    uint8_t lon_min_frac_high = lon_min_frac / 10; // 小数部分的十位
    uint8_t lon_min_frac_low = lon_min_frac % 10;  // 小数部分的个位

    // 存储结果到8字节数组
    result[0] = lat_deg;           // 纬度度数
    result[1] = lat_min_int;       // 纬度分整数部分
    result[2] = lat_min_frac_high; // 纬度分小数部分的十位
    result[3] = lat_min_frac_low;  // 纬度分小数部分的个位
    result[4] = lat_dir;           // 纬度方向
    result[5] = lon_deg;           // 经度度数
    result[6] = lon_min_int;       // 经度分整数部分
    result[7] = lon_dir;           // 经度方向

    return 0; // 解析成功
}