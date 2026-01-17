#include "gnss.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "global_variable.h"
double nmea_to_decimal(double nmea_coord, char direction)
{
    int degrees = (int)(nmea_coord / 100);
    double minutes = nmea_coord - degrees * 100;
    double decimal = degrees + minutes / 60.0;
    return (direction == 'S' || direction == 'W') ? -decimal : decimal;
}
void parseGNRMCData(const char *buffer, const struct RMC_DATA *rmc)
{
    char rmc_sentence[128];
    sprintf(rmc_sentence, "$GNRMC,%s", buffer);
    if (verify_checksum(rmc_sentence))
    {
        osMutexAcquire(locationUploadMutex, osWaitForever);
        if (parse_RMC(rmc_sentence, rmc))
        {
            if (rmc->status != 'A')
            {
                printf("RMC status is not valid.\n");
                osMutexRelease(locationUploadMutex);
                return;
            }
            printf("[RMC] 时间: %.3f 纬度: %.5f%c  经度: %.5f%c\n",
                   rmc->utc_time,
                   nmea_to_decimal(rmc->latitude, rmc->lat_dir), rmc->lat_dir,
                   nmea_to_decimal(rmc->longitude, rmc->lon_dir), rmc->lon_dir);

            snprintf(locationStr, sizeof(locationStr), "%.5f|%.5f",
                     nmea_to_decimal(rmc->latitude, rmc->lat_dir),
                     nmea_to_decimal(rmc->longitude, rmc->lon_dir));
            readyread = 1; // 设置readyread为1，表示有新的位置信息可用
        }
        osMutexRelease(locationUploadMutex);
    }
    else
    {
        printf("Checksum Invalid.\n");
    }
}
int parse_RMC(const char *sentence, struct RMC_DATA *rmc)
{
    char *token;
    char copy[256];
    strncpy(copy, sentence, sizeof(copy));

    token = strtok(copy, ",");
    if (strcmp(token, "$GNRMC") != 0)
        return 0;

    for (int i = 0; i < 9; i++)
    {
        token = strtok(NULL, ",");
        if (token == NULL)
            return 0;
        switch (i)
        {
        case 0: // UTC时间
            rmc->utc_time = atof(token);
            break;
        case 1: // 状态
            rmc->status = *token;
            break;
        case 2: // 纬度
            rmc->latitude = atof(token);
            break;
        case 3: // 纬度方向
            rmc->lat_dir = *token;
            break;
        case 4: // 经度
            rmc->longitude = atof(token);
            break;
        case 5: // 经度方向
            rmc->lon_dir = *token;
            break;
        case 6: // 速度（节）
            rmc->speed_knots = atof(token);
            break;
        case 7: // 航向
            rmc->course = atof(token);
            break;
        case 8: // 日期
            strncpy(rmc->date, token, 6);
            rmc->date[6] = '\0';
            break;
        }
    }
    return 1;
}

unsigned char calculate_checksum(const char *nmea)
{
    if (nmea[0] != '$' || strchr(nmea, '*') == NULL)
    {
        return 0xFF; // 格式错误
    }

    unsigned char checksum = 0;
    for (int i = 1; nmea[i] != '*' && nmea[i] != '\0'; i++)
    {
        checksum ^= nmea[i]; // 逐字符异或
    }
    return checksum;
}

int verify_checksum(const char *nmea)
{
    const char *asterisk = strchr(nmea, '*');
    if (!asterisk || strlen(asterisk) < 3)
    {
        return 0;
    }
    char hex[3] = {asterisk[1], asterisk[2], '\0'};
    unsigned char expected = (unsigned char)strtol(hex, NULL, 16);
    unsigned char actual = calculate_checksum(nmea);
    if (actual == 0xFF)
    {
        return 0;
    }
    return (expected == actual);
}
