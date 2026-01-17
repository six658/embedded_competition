/*
 * @Author: lpfwind 1402817215@qq.com
 * @Date: 2023-07-17 13:44:03
 * @LastEditors: lpfwind 1402817215@qq.com
 * @LastEditTime: 2023-07-17 16:42:15
 * @FilePath: /hoperun_hm_delay/applications/sample/wifi-iot/app/iothardware/HCSR04.c
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#include "HCSR04.h"

void HCSR04_Gpio_Init()
{
    IoTGpioInit(HCS_TRIG_GPIO);
    IoSetFunc(HCS_TRIG_GPIO, 0);
    IoTGpioSetDir(HCS_TRIG_GPIO, IOT_GPIO_DIR_OUT);

    IoTGpioInit(HCS_ECHO_GPIO);
    IoSetFunc(HCS_ECHO_GPIO, 0);
    IoTGpioSetDir(HCS_ECHO_GPIO, IOT_GPIO_DIR_IN);
}

float Get_HCS_Distance()
{
    static uint8_t flag1 = 0, flag2 = 0; // 超时标记
    struct timeval start, end;           // 计时
    double usval;                        //
    int sval;
    float temp;
    IotGpioValue IntputVal = {0};
    float distance;

    Trig_H;
    hi_udelay(12);
    Trig_L;
    // 等待高电平，如果超时的话则中断
    IoTGpioGetInputVal(HCS_ECHO_GPIO, &IntputVal);
    gettimeofday(&start, NULL);
    while (IntputVal != 1)
    {
        IoTGpioGetInputVal(HCS_ECHO_GPIO, &IntputVal);
        gettimeofday(&end, NULL);
        if ((end.tv_sec - start.tv_sec) > 1) // 超过一秒
        {
            // printf("end1  %d  start1  %d\n", end.tv_sec, start.tv_sec);
            flag1 = 1;
            break;
        }
    }
    if (flag1 == 0)
    {
        // 开始计时
        gettimeofday(&start, NULL);
        // 采集高电平的时间，如果超时的话则中断
        IoTGpioGetInputVal(HCS_ECHO_GPIO, &IntputVal);
        while (IntputVal == 1)
        {
            IoTGpioGetInputVal(HCS_ECHO_GPIO, &IntputVal);
            gettimeofday(&end, NULL);
            if ((end.tv_sec - start.tv_sec) > 1)
            {
                // printf("end2  %d  start2  %d\n", end.tv_sec, start.tv_sec);
                flag2 = 1;
                break;
            }
        }
        if (flag2 == 0)
        {
            // 计算距离
            gettimeofday(&end, NULL);
            sval = end.tv_sec - start.tv_sec;
            // printf("sval:%d\n", sval);
            // printf("end: %d.%d\n", end.tv_sec, end.tv_usec);
            if (sval > 0)
            {
                // 这里根据实际情况，默认为1
                temp = 1000000 - start.tv_usec;
                usval = end.tv_usec + temp;
            }
            else
            {
                usval = end.tv_usec - start.tv_usec;
            }
            distance = usval * 0.017;
            distance = KalmanFilter_for_hcs(distance, 0.018, 0.1);
            //printf("distance:%f\n", distance);
        }
    }
    flag1 = 0;
    flag2 = 0;
    return distance;
}

float KalmanFilter_for_hcs(const double ResrcData, double ProcessNiose_Q, double MeasureNoise_R)
{
    double R = MeasureNoise_R;
    double Q = ProcessNiose_Q;

    static double x_last;

    double x_mid = x_last;
    double x_now;

    static double p_last;

    double p_mid;
    double p_now;
    double kg;

    x_mid = x_last;                           // x_last=x(k-1|k-1),x_mid=x(k|k-1)
    p_mid = p_last + Q;                       // p_mid=p(k|k-1),p_last=p(k-1|k-1),Q=噪声
    kg = p_mid / (p_mid + R);                 // kg为kalman filter，R为噪声
    x_now = x_mid + kg * (ResrcData - x_mid); // 估计出的最优值

    p_now = (1 - kg) * p_mid; // 最优值对应的covariance

    p_last = p_now; // 更新covariance值
    x_last = x_now; // 更新系统状态值

    return x_now;
}