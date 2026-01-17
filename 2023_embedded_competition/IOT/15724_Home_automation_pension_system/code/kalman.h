#ifndef __KALMAN_H__
#define __KALMAN_H__

float KalmanFilter_for_hcs1(const double ResrcData,double ProcessNiose_Q,double MeasureNoise_R);
float KalmanFilter_for_hcs2(const double ResrcData,double ProcessNiose_Q,double MeasureNoise_R);
float KalmanFilter_for_hcs3(const double ResrcData,double ProcessNiose_Q,double MeasureNoise_R);
float KalmanFilter_for_hcs4(const double ResrcData,double ProcessNiose_Q,double MeasureNoise_R);

#endif