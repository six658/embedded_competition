#include "HCSR04.h"
#include "kalman.h"
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include "wifiiot_errno.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "wifiiot_adc.h"
#include "wifiiot_uart.h"
#include <sys/time.h> // for gettimeofday()
#include "mpu6050.h"

extern osEventFlagsId_t EVE_ID1;
extern osEventFlagsId_t EVE_ID2;
extern osEventFlagsId_t EVE_ID3;
extern osEventFlagsId_t EVE_ID4;

float distance1;
float distance2;
float distance3;
float distance4;

void HCS1_TASK(void *argument)
{
    //char* data = "HCS1\n";//test
    uint8_t flag1 = 0, flag2 = 0; //超时标记
    struct timeval start, end;    //计时
    double usval;                 //
    int sval;
    float temp;
    int flagx = 0;
    WifiIotGpioValue IntputVal = {0};
    (void)argument;
    while (1)
    {
        Trig1_H;
        usleep(12);
        Trig1_L;
        //等待高电平，如果超时的话则中断
        GpioGetInputVal(HCS1_ECHO_GPIO, &IntputVal);
        gettimeofday(&start, NULL);
        while (IntputVal != 1)
        {
            GpioGetInputVal(HCS1_ECHO_GPIO, &IntputVal);
            gettimeofday(&end, NULL);
            if ((end.tv_sec - start.tv_sec) > 1) //超过一秒
            {
                // printf("end1  %d  start1  %d\n", end.tv_sec, start.tv_sec);
                flag1 = 1;
                break;
            }
        }
        if (flag1 == 0)
        {
            //开始计时
            gettimeofday(&start, NULL);
            //采集高电平的时间，如果超时的话则中断
            GpioGetInputVal(HCS1_ECHO_GPIO, &IntputVal);
            while (IntputVal == 1)
            {
                GpioGetInputVal(HCS1_ECHO_GPIO, &IntputVal);
                gettimeofday(&end, NULL);
                if ((end.tv_sec - start.tv_sec) > 1)
                {
                    //printf("end2  %d  start2  %d\n", end.tv_sec, start.tv_sec);
                    flag2 = 1;
                    printf("out of time!!\r\n");
                    break;
                }
            }
            if (flag2 == 0)
            {
                //计算距离
                gettimeofday(&end, NULL);
                sval = end.tv_sec - start.tv_sec;
                //printf("sval:%d\n", sval);
                //printf("end: %d.%d\n", end.tv_sec, end.tv_usec);
                if (sval > 0)
                {
                    //这里根据实际情况，默认为1
                    temp = 1000000 - start.tv_usec;
                    usval = end.tv_usec + temp;
                }
                else
                {
                    usval = end.tv_usec - start.tv_usec;
                }
                distance1 = usval * 0.017;
                distance1 = KalmanFilter_for_hcs1(distance1, 0.018, 0.1);
                printf("distance1:%f\n", distance1);
                osEventFlagsSet(EVE_ID1, FLAGS_MSK1); //该事件完成

                if (distance1 < DANGER_DISTANCE)
                {
                    
                    if(flagx==0||flagx == 3)
                    {
                        //发送警报
                        UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)BLUETOOTH_ORDER, strlen(BLUETOOTH_ORDER));
                        flagx=1;
                    }
                    flagx++;
                }
                else 
                {
                    flagx=0;
                }
            }
        }
        flag1 = 0;
        flag2 = 0;
        osDelay(10);
    }
}

void HCS2_TASK(void *argument)
{
    //char* data = "HCS2\n";
    uint8_t flag1 = 0, flag2 = 0; //超时标记
    struct timeval start, end;    //计时
    double usval;                 //
    int sval;
    float temp;
    int flagx=0;
    WifiIotGpioValue IntputVal = {0};
    printf("HCS2_INTO\r\n");
    (void)argument;
    while (1)
    {
        //printf("%s\n", data);
        Trig2_H;
        usleep(12);
        Trig2_L;
        //等待高电平，如果超时的话则中断
        GpioGetInputVal(HCS2_ECHO_GPIO, &IntputVal);
        gettimeofday(&start, NULL);
        while (IntputVal != 1)
        {
            GpioGetInputVal(HCS2_ECHO_GPIO, &IntputVal);
            gettimeofday(&end, NULL);
            if ((end.tv_sec - start.tv_sec) > 1) //超过一秒
            {
                //printf("end1  %d  start1  %d\n", end.tv_sec, start.tv_sec);
                flag1 = 1;
                break;
            }
        }
        if (flag1 == 0)
        {
            //开始计时
            gettimeofday(&start, NULL);
            //采集高电平的时间，如果超时的话则中断
            GpioGetInputVal(HCS2_ECHO_GPIO, &IntputVal);
            while (IntputVal == 1)
            {
                GpioGetInputVal(HCS2_ECHO_GPIO, &IntputVal);
                gettimeofday(&end, NULL);
                if ((end.tv_sec - start.tv_sec) > 1)
                {
                    //printf("end2  %d  start2  %d\n", end.tv_sec, start.tv_sec);
                    flag2 = 1;
                    break;
                }
            }
            if (flag2 == 0)
            {
                //计算距离
                gettimeofday(&end, NULL);
                sval = end.tv_sec - start.tv_sec;
                //printf("sval:%d\n", sval);
                //printf("end: %d.%d\n", end.tv_sec, end.tv_usec);
                if (sval > 0)
                {
                    //这里根据实际情况，默认为1
                    temp = 1000000 - start.tv_usec;
                    usval = end.tv_usec + temp;
                }
                else
                {
                    usval = end.tv_usec - start.tv_usec;
                }
                distance2 = usval * 0.017;
                distance2 = KalmanFilter_for_hcs2(distance2, 0.018, 0.1);
                printf("distance2:%f\n", distance2);
                osEventFlagsSet(EVE_ID2, FLAGS_MSK2); //该事件完成

                
                if (distance2 < DANGER_DISTANCE)
                {
                    
                    if(flagx==0||flagx == 5)
                    {
                        //发送警报
                        UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)BLUETOOTH_ORDER, strlen(BLUETOOTH_ORDER));
                    }
                    flagx++;
                }
                else 
                {
                    flagx=0;
                }
                
        }
        
        flag1 = 0;
        flag2 = 0;
        // if (distance2 < DANGER_DISTANCE)
        // {
        //     UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)BLUETOOTH_ORDER, strlen(BLUETOOTH_ORDER));
        // }
        usleep(10);
    }
}
}

void HCS3_TASK(void *argument)
{
    //char* data = "HCS3\n";
    uint8_t flag1 = 0, flag2 = 0; //超时标记
    struct timeval start, end;    //计时
    double usval;                 //
    int sval;
    float temp;
    int flagx=0;
    WifiIotGpioValue IntputVal = {0};
    printf("HCS3_INTO\r\n");
    (void)argument;
    while (1)
    {
        //printf("%s\n", data);
        Trig3_H;
        usleep(12);
        Trig3_L;
        //等待高电平，如果超时的话则中断
        GpioGetInputVal(HCS3_ECHO_GPIO, &IntputVal);
        gettimeofday(&start, NULL);
        while (IntputVal != 1)
        {
            GpioGetInputVal(HCS3_ECHO_GPIO, &IntputVal);
            gettimeofday(&end, NULL);
            if ((end.tv_sec - start.tv_sec) > 1) //超过一秒
            {
                //printf("end1  %d  start1  %d\n", end.tv_sec, start.tv_sec);
                flag1 = 1;
                break;
            }
        }
        if (flag1 == 0)
        {
            //开始计时
            gettimeofday(&start, NULL);
            //采集高电平的时间，如果超时的话则中断
            GpioGetInputVal(HCS3_ECHO_GPIO, &IntputVal);
            while (IntputVal == 1)
            {
                GpioGetInputVal(HCS3_ECHO_GPIO, &IntputVal);
                gettimeofday(&end, NULL);
                if ((end.tv_sec - start.tv_sec) > 1)
                {
                    //printf("end2  %d  start2  %d\n", end.tv_sec, start.tv_sec);
                    flag2 = 1;
                    break;
                }
            }
            if (flag2 == 0)
            {
                //计算距离
                gettimeofday(&end, NULL);
                sval = end.tv_sec - start.tv_sec;
                //printf("sval:%d\n", sval);
                //printf("end: %d.%d\n", end.tv_sec, end.tv_usec);
                if (sval > 0)
                {
                    //这里根据实际情况，默认为1
                    temp = 1000000 - start.tv_usec;
                    usval = end.tv_usec + temp;
                }
                else
                {
                    usval = end.tv_usec - start.tv_usec;
                }
                distance3 = usval * 0.017;
                distance3 = KalmanFilter_for_hcs3(distance3, 0.018, 0.1);
                printf("distance3:%f\n", distance3);
                osEventFlagsSet(EVE_ID3, FLAGS_MSK3); //该事件完成

                if (distance3 < DANGER_DISTANCE)
                {
                    
                    if(flagx==0||flagx == 5)
                    {
                        //发送警报
                        UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)BLUETOOTH_ORDER, strlen(BLUETOOTH_ORDER));
                    }
                    flagx++;
                }
                else 
                {
                    flagx=0;
                }
                
            }
        }
        flag1 = 0;
        flag2 = 0;
        usleep(10);
    }
}

void HCS4_TASK(void *argument)
{
    //char* data = "HCS4\n";
    uint8_t flag1 = 0, flag2 = 0; //超时标记
    struct timeval start, end;    //计时
    double usval;                 //
    int sval;
    float temp;
    WifiIotGpioValue IntputVal = {0};
    printf("HCS4_INTO\r\n");
    (void)argument;
    while (1)
    {
        //printf("%s\n", data);
        Trig4_H;
        usleep(12);
        Trig4_L;
        //等待高电平，如果超时的话则中断
        GpioGetInputVal(HCS4_ECHO_GPIO, &IntputVal);
        gettimeofday(&start, NULL);
        while (IntputVal != 1)
        {
            GpioGetInputVal(HCS4_ECHO_GPIO, &IntputVal);
            gettimeofday(&end, NULL);
            if ((end.tv_sec - start.tv_sec) > 1) //超过一秒
            {
                //printf("end1  %d  start1  %d\n", end.tv_sec, start.tv_sec);
                flag1 = 1;
                break;
            }
        }
        if (flag1 == 0)
        {
            //开始计时
            gettimeofday(&start, NULL);
            //采集高电平的时间，如果超时的话则中断
            GpioGetInputVal(HCS4_ECHO_GPIO, &IntputVal);
            while (IntputVal == 1)
            {
                GpioGetInputVal(HCS4_ECHO_GPIO, &IntputVal);
                gettimeofday(&end, NULL);
                if ((end.tv_sec - start.tv_sec) > 1)
                {
                    //printf("end2  %d  start2  %d\n", end.tv_sec, start.tv_sec);
                    flag2 = 1;
                    break;
                }
            }
            if (flag2 == 0)
            {
                //计算距离
                gettimeofday(&end, NULL);
                sval = end.tv_sec - start.tv_sec;
                //printf("sval:%d\n", sval);
                //printf("end: %d.%d\n", end.tv_sec, end.tv_usec);
                if (sval > 0)
                {
                    //这里根据实际情况，默认为1
                    temp = 1000000 - start.tv_usec;
                    usval = end.tv_usec + temp;
                }
                else
                {
                    usval = end.tv_usec - start.tv_usec;
                }
                distance4 = usval * 0.017;
                distance4 = KalmanFilter_for_hcs4(distance4, 0.018, 0.1);
                
                printf("distance4:%f\n", distance4);
                osEventFlagsSet(EVE_ID4, FLAGS_MSK4); //该事件完成
            }
        }
        flag1 = 0;
        flag2 = 0;
        osDelay(10);
    }
}

void GET_DISTANCE_TSAK(void *argument)
{
    //char* data = "Get\n";//test
    // uint8_t num = 0;    //可用的超声波数量
    // float distance = 0; //最终的距离
    printf("GET_DISTANCE_TSAK_INTO\r\n");
    (void)argument;
    while (1)
    {
        // //printf("%s\n", data);//test
        // if (osEventFlagsWait(EVE_ID1, FLAGS_MSK1, osFlagsWaitAny, 100) == 1)
        // {
        //     distance += distance1;
        //     num++;
        // }
        // if (osEventFlagsWait(EVE_ID2, FLAGS_MSK2, osFlagsWaitAny, 100) == 1)
        // {
        //     distance += distance2;
        //     num++;
        // }
        // if (osEventFlagsWait(EVE_ID3, FLAGS_MSK3, osFlagsWaitAny, 100) == 1)
        // {
        //     distance += distance3;
        //     num++;
        // }
        // if (osEventFlagsWait(EVE_ID4, FLAGS_MSK4, osFlagsWaitAny, 100) == 1)
        // {
        //     distance += distance4;
        //     num++;
        // }
        // distance /= num;
        // printf("num = %d, distance = %f\n", num, distance);
        // if (distance < DANGER_DISTANCE)
        // {
        //     //发送警报
        //     UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)BLUETOOTH_ORDER, strlen(BLUETOOTH_ORDER));
        // }


        
        // num = 0;
        // distance = 0;
        usleep(10);
    }
}