#ifndef UART2_H
#define UART2_H

typedef struct{
    float temp_now;
    short delta_weight_g_int;
    short time_cnt;
    float weight_g_diff_filtered
}UART2_RCV_STRUCT;

#endif