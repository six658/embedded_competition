#ifndef SPI_HX711_H
#define SPI_HX711_H



typedef struct{
    char flag_water_flowing;
    char stop_water_flag;
}flag_Hx711;

typedef struct{
    float x; // state, x(k) = a * x(k-1) + b * u(k)
    float a; // state transfer matrix
    float b; // control matrix
    float h; // observer matrix
    float p; // estimate cov
    float q; // process cov
    float r; // observer cov
    float g; // kalman gain
}Kalman_struct;

#endif