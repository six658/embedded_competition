#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h> 
#include "bsp_uart.h"
#include "bsp_gps.h"

uint16_t point1 ;
_SaveData Save_Data;

char GPS_recv_buff[GPS_RECV_MAX_LEN];
uint16_t GPS_rx_index = 0;
uint16_t GPS_recv_len;


double latitude = 0.0f;     //纬度    
double longitude = 0.0f;    //经度



void GPS_Init(void)
{
    UART2_Init();
}


double dm_to_dd(char* data) 
{
    double temp_data = atof(data);
	int degree = (int)(temp_data / 100);
	double f_degree = (temp_data / 100.0 - degree)*100/60.0;
	double result = degree + f_degree;
	return result;
}

void ParseGNGGAData(unsigned char *uartReadBuff)
{
    char *nmea_gngga = strstr((const char *)uartReadBuff, "$GNGGA");
    if (nmea_gngga == NULL) {
        //printf("[$GNGGA,WGS-84] The information on the $GNGGA line not found\n");
        return;
    }

    //printf("[$GNGGA,WGS-84] The information on the $GNGGA line is found\n");

    // 提取$GNGGA所在行（直到遇到换行或*为止）
    char gngga_line[128] = {0};
    int j = 0;
    while (nmea_gngga[j] != '\0' && nmea_gngga[j] != '\n' && nmea_gngga[j] != '*'
           && j < (int)(sizeof(gngga_line) - 1)) {
        gngga_line[j] = nmea_gngga[j];
        j++;
    }

    // 使用strtok分割字段
    char *nmea_fields[15] = {0};
    int i = 0;
    char *token = strtok(gngga_line, ",");
    while (token != NULL && i < 15) {
        nmea_fields[i++] = token;
        token = strtok(NULL, ",");
    }

    if (i >= 6 && nmea_fields[2] && nmea_fields[3] && nmea_fields[4] && nmea_fields[5]
        && strlen(nmea_fields[2]) > 0 && strlen(nmea_fields[4]) > 0) {

        // 打印原始ddmm.mmmm格式的经纬度
        //printf("[$GNGGA,WGS-84] Latitude and longitude data (ddmm.mmmmm) is : %s %s, %s %s\r\n",
        //       nmea_fields[2], nmea_fields[3], nmea_fields[4], nmea_fields[5]);

        strcpy(Save_Data.latitude,nmea_fields[2]);
        latitude = dm_to_dd(Save_Data.latitude);
        if (strcmp(nmea_fields[3], "S") == 0) latitude= -latitude;

        strcpy(Save_Data.longitude,nmea_fields[4]);
        longitude = dm_to_dd(Save_Data.longitude);

        if (strcmp(nmea_fields[5], "W") == 0) longitude = -longitude;

       // printf("[$GNGGA,WGS-84] Latitude and longitude data (dd.ddddd) is : %lf\r\n", latitude);
       // printf("[$GNGGA,WGS-84] Latitude and longitude data (dd.ddddd) is : %lf\r\n", longitude);
    } else {
        //printf("[$GNGGA] Latitude and longitude data not found or invalid.\r\n");
    }
}