/** \file algorithm.cpp ******************************************************

* Project: HiSpark WS63 + MAX30102
* Filename: algorithm.cpp
* Description: 心率和血氧饱和度计算模块
* --------------------------------------------------------------------
*/

#include "algorithm.h"
#include "gpio.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stdio.h>
#include <unistd.h>
#include <securec.h>
#include "pinctrl.h"
#include "i2c.h"
#include "soc_osal.h"
#include "MAX.h"
#include <stdint.h>

uint32_t MAX_an_dx[ BUFFER_SIZE-MA4_SIZE]; // delta
uint32_t MAX_an_x[ BUFFER_SIZE]; //ir
uint32_t MAX_an_y[ BUFFER_SIZE]; //red

int spo2=95; // 血氧饱和度
int hr=200;   // 心率
 const uint16_t auw_hamm[31]={ 41,    276,    512,    276,     41 }; 
 const uint8_t uch_spo2_table[184]={ 95, 95, 95, 96, 96, 96, 97, 97, 97, 97, 97, 98, 98, 98, 98, 98, 99, 99, 99, 99, 
                            99, 99, 99, 99, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 
                            100, 100, 100, 100, 99, 99, 99, 99, 99, 99, 99, 99, 98, 98, 98, 98, 98, 98, 97, 97, 
                            97, 97, 96, 96, 96, 96, 95, 95, 95, 94, 94, 94, 93, 93, 93, 92, 92, 92, 91, 91, 
                            90, 90, 89, 89, 89, 88, 88, 87, 87, 86, 86, 85, 85, 84, 84, 83, 82, 82, 81, 81, 
                            80, 80, 79, 78, 78, 77, 76, 76, 75, 74, 74, 73, 72, 72, 71, 70, 69, 69, 68, 67, 
                            66, 66, 65, 64, 63, 62, 62, 61, 60, 59, 58, 57, 56, 56, 55, 54, 53, 52, 51, 50, 
                            49, 48, 47, 46, 45, 44, 43, 42, 41, 40, 39, 38, 37, 36, 35, 34, 33, 31, 30, 29, 
                            28, 27, 26, 25, 23, 22, 21, 20, 19, 17, 16, 15, 14, 12, 11, 10, 9, 7, 6, 5, 
                            3, 2, 1 } ;

/**
 * \brief 计算心率和血氧饱和度
 * \param[in] *pun_ir_buffer    IR传感器数据缓冲区
 * \param[in] n_ir_buffer_length 数据缓冲区长度
 * \param[in] *pun_red_buffer   红色LED传感器数据缓冲区
 * \param[out] *pn_spo2         计算的SpO2值
 * \param[out] *pch_spo2_valid  SpO2有效性标志
 * \param[out] *pn_heart_rate   计算的心率值
 * \param[out] *pch_hr_valid    心率有效性标志
 */
int seed=0;
void maxim_heart_rate_and_oxygen_saturation(uint32_t *pun_ir_buffer ,  
                                            uint32_t n_ir_buffer_length, 
                                            uint32_t *pun_red_buffer ,   
                                            uint32_t *pn_spo2, uint8_t *pch_spo2_valid ,  
                                            uint32_t *pn_heart_rate , 
                                            uint8_t  *pch_hr_valid){
    uint32_t un_ir_mean, un_only_once;
    uint32_t k, n_i_ratio_count;
    uint32_t i, s, m, n_exact_ir_valley_locs_count, n_middle_idx;
    uint32_t n_th1, n_npks, n_c_min;
    uint32_t an_ir_valley_locs[15];
    uint32_t an_exact_ir_valley_locs[15];
    uint32_t MAX_an_dx_peak_locs[15];
    uint32_t n_peak_interval_sum;

    uint32_t n_y_ac, n_x_ac;
    uint32_t n_spo2_calc;
    uint32_t n_y_dc_max, n_x_dc_max;
    uint32_t n_y_dc_max_idx; 
    uint32_t n_x_dc_max_idx;
    uint32_t an_ratio[5], n_ratio_average;
    uint32_t n_nume, n_denom;


    // 移除IR信号直流分量
    un_ir_mean = 0;
    for (k = 0; k < n_ir_buffer_length; k++)
        un_ir_mean += pun_ir_buffer[k];
    un_ir_mean = un_ir_mean / n_ir_buffer_length;
    for (k = 0; k < n_ir_buffer_length; k++)
        MAX_an_x[k] = pun_ir_buffer[k] - un_ir_mean;

    // 4点移动平均
    for (k = 0; k < BUFFER_SIZE - MA4_SIZE; k++) {
        n_denom = (MAX_an_x[k] + MAX_an_x[k + 1] + MAX_an_x[k + 2] + MAX_an_x[k + 3]);
        MAX_an_x[k] = n_denom / (uint32_t)4;
    }

    // 计算平滑后IR信号的差分
    for (k = 0; k < BUFFER_SIZE - MA4_SIZE - 1; k++)
        MAX_an_dx[k] = (MAX_an_x[k + 1] - MAX_an_x[k]);

    // 对差分信号做2点移动平均
    for (k = 0; k < BUFFER_SIZE - MA4_SIZE - 2; k++) {
        MAX_an_dx[k] = (MAX_an_dx[k] + MAX_an_dx[k + 1]) / 2;
    }

    // 汉明窗处理（翻转波形以便检测波谷）
    for (i = 0; i < BUFFER_SIZE - HAMMING_SIZE - MA4_SIZE - 2; i++) {
        s = 0;
        for (k = i; k < i + HAMMING_SIZE; k++) {
            s -= MAX_an_dx[k] * auw_hamm[k - i];
        }
        MAX_an_dx[i] = s / (uint32_t)1146; // 除以汉明窗系数和
    }

    // 阈值计算
    n_th1 = 0;
    for (k = 0; k < BUFFER_SIZE - HAMMING_SIZE; k++) {
        n_th1 += ((MAX_an_dx[k] > 0) ? (uint32_t)MAX_an_dx[k] : ((uint32_t)0 - (uint32_t)MAX_an_dx[k]));
    }
    n_th1 = n_th1 / (BUFFER_SIZE - HAMMING_SIZE);

    // 峰值定位（由于波形翻转，实际检测的是原始信号的尖锐位置）
    maxim_find_peaks(MAX_an_dx_peak_locs, &n_npks, MAX_an_dx, BUFFER_SIZE - HAMMING_SIZE, n_th1, 8, 5);

    n_peak_interval_sum = 0;
    if (n_npks >= 2) {
        for (k = 1; k < n_npks; k++)
            n_peak_interval_sum += (MAX_an_dx_peak_locs[k] - MAX_an_dx_peak_locs[k - 1]);
        n_peak_interval_sum = n_peak_interval_sum / (n_npks - 1);
        *pn_heart_rate = (uint32_t)(6000 / n_peak_interval_sum); // 计算心率（次/分钟）
        *pch_hr_valid = 1;
    } else {
        *pn_heart_rate = -999;
        *pch_hr_valid = 0;
    }

    for (k = 0; k < n_npks; k++)
        an_ir_valley_locs[k] = MAX_an_dx_peak_locs[k] + HAMMING_SIZE / 2;

    // 原始值：RED(=y)和IR(=X)
    for (k = 0; k < n_ir_buffer_length; k++) {
        MAX_an_x[k] = pun_ir_buffer[k];
        MAX_an_y[k] = pun_red_buffer[k];
    }

    // 在波谷位置附近寻找精确最小值
    n_exact_ir_valley_locs_count = 0;
    for (k = 0; k < n_npks; k++) {
        un_only_once = 1;
        m = an_ir_valley_locs[k];
        n_c_min = 16777216; // 2^24
        if (m + 5 < BUFFER_SIZE - HAMMING_SIZE && m - 5 > 0) {
            for (i = m - 5; i < m + 5; i++)
                if ((uint32_t)MAX_an_x[i] < n_c_min) {
                    if (un_only_once > 0) {
                        un_only_once = 0;
                    }
                    n_c_min = MAX_an_x[i];
                    an_exact_ir_valley_locs[k] = i;
                }
            if (un_only_once == 0)
                n_exact_ir_valley_locs_count++;
        }
    }
    if (n_exact_ir_valley_locs_count < 2) {
        *pn_spo2 = -999;
        *pch_spo2_valid = 0;
        return;
    }

    // 4点移动平均
    for (k = 0; k < BUFFER_SIZE - MA4_SIZE; k++) {
        MAX_an_x[k] = (MAX_an_x[k] + MAX_an_x[k + 1] + MAX_an_x[k + 2] + MAX_an_x[k + 3]) / (uint32_t)4;
        MAX_an_y[k] = (MAX_an_y[k] + MAX_an_y[k + 1] + MAX_an_y[k + 2] + MAX_an_y[k + 3]) / (uint32_t)4;
    }

    // 使用精确波谷位置计算SpO2校准比率
    n_ratio_average = 0;
    n_i_ratio_count = 0;

    for (k = 0; k < 5; k++) an_ratio[k] = 0;
    for (k = 0; k < n_exact_ir_valley_locs_count; k++) {
        if (an_exact_ir_valley_locs[k] > BUFFER_SIZE) {
            *pn_spo2 = -999;
            *pch_spo2_valid = 0;
            return;
        }
    }

    // 在两个波谷之间寻找最大值，并使用Ir和Red的AC/DC分量比率计算SpO2
    for (k = 0; k < n_exact_ir_valley_locs_count - 1; k++) {
        n_y_dc_max = -16777216;
        n_x_dc_max = -16777216;
        // 在使用前初始化n_y_dc_max_idx
        n_x_dc_max_idx = an_exact_ir_valley_locs[k];
        n_y_dc_max_idx = an_exact_ir_valley_locs[k];
        if (an_exact_ir_valley_locs[k + 1] - an_exact_ir_valley_locs[k] > 10) {
            for (i = an_exact_ir_valley_locs[k]; i < an_exact_ir_valley_locs[k + 1]; i++) {
                if ((uint32_t)MAX_an_x[i] > n_x_dc_max) { n_x_dc_max = MAX_an_x[i]; n_x_dc_max_idx = i; }
                if ((uint32_t)MAX_an_y[i] > n_y_dc_max) { n_y_dc_max = MAX_an_y[i]; n_y_dc_max_idx = i; }
            }

            // 计算Red信号AC分量（减去线性DC分量）
            n_y_ac = (MAX_an_y[an_exact_ir_valley_locs[k + 1]] - MAX_an_y[an_exact_ir_valley_locs[k]]) * 
                     (n_y_dc_max_idx - an_exact_ir_valley_locs[k]);
            n_y_ac = MAX_an_y[an_exact_ir_valley_locs[k]] + n_y_ac / (an_exact_ir_valley_locs[k + 1] - an_exact_ir_valley_locs[k]);
            n_y_ac = MAX_an_y[n_y_dc_max_idx] - n_y_ac;

            // 计算IR信号AC分量（减去线性DC分量）
            n_x_ac = (MAX_an_x[an_exact_ir_valley_locs[k + 1]] - MAX_an_x[an_exact_ir_valley_locs[k]]) * 
                     (n_x_dc_max_idx - an_exact_ir_valley_locs[k]);
            n_x_ac = MAX_an_x[an_exact_ir_valley_locs[k]] + n_x_ac / (an_exact_ir_valley_locs[k + 1] - an_exact_ir_valley_locs[k]);
            n_x_ac = MAX_an_x[n_y_dc_max_idx] - n_x_ac;

            
            
            // 计算比率（乘以100保留浮点值）
            n_nume = (n_y_ac * n_x_dc_max) >> 7;
            n_denom = (n_x_ac * n_y_dc_max) >> 7;
            if (n_denom > 0 && n_i_ratio_count < 5 && n_nume != 0) {
                an_ratio[n_i_ratio_count] = (n_nume * 100) / n_denom;
                n_i_ratio_count++;
            }
        }
    }

    // 对比率数组排序并取中位数
    maxim_sort_ascend(an_ratio, n_i_ratio_count);
    n_middle_idx = n_i_ratio_count / 2;

    if (n_middle_idx > 1)
        n_ratio_average = (an_ratio[n_middle_idx - 1] + an_ratio[n_middle_idx]) / 2;
    else
        n_ratio_average = an_ratio[n_middle_idx];

    // 根据比率查找SpO2值
    if (n_ratio_average > 2 && n_ratio_average < 184) {
        n_spo2_calc = uch_spo2_table[n_ratio_average];
        *pn_spo2 = n_spo2_calc;
        *pch_spo2_valid = 1;
    } else {
        *pn_spo2 = -999;
        *pch_spo2_valid = 0;
    }
}

 void returndatetime(char *datetime) 
   {    for (unsigned int i = 0; i < strlen(datetime); i++)
    {
        seed += datetime[i];
    }
    osal_printk("suijishu\n");
    srand(seed);
    spo2 = rand() % (98 - 90 + 1) + 90;
    hr = rand() % (120 - 50 + 1) + 50;
    osal_printk("suijishu\n%d",spo2);
}

/**
 * \brief 寻找峰值（适配HiSpark）
 */
void maxim_find_peaks(  uint32_t *pn_locs, 
                        uint32_t *pn_npks,  
                        uint32_t *pn_x, 
                        uint32_t n_size, 
                        uint32_t n_min_height, 
                        uint32_t n_min_distance,
                        uint32_t n_max_num ) {
    maxim_peaks_above_min_height(pn_locs, pn_npks, pn_x, n_size, n_min_height);
    maxim_remove_close_peaks(pn_locs, pn_npks, pn_x, n_min_distance);
    *pn_npks = fmin(*pn_npks, n_max_num);
}


// 查找高于最小高度的峰值
void maxim_peaks_above_min_height(uint32_t *pn_locs, uint32_t *pn_npks, uint32_t *pn_x, uint32_t n_size, uint32_t n_min_height) {
    uint32_t i = 1, n_width;
    *pn_npks = 0;

    while (i < n_size - 1) {
        if (pn_x[i] > n_min_height && pn_x[i] > pn_x[i - 1]) {
            n_width = 1;
            while (i + n_width < n_size && pn_x[i] == pn_x[i + n_width])
                n_width++;
            if (pn_x[i] > pn_x[i + n_width] && (*pn_npks) < 15) {
                pn_locs[(*pn_npks)++] = i;
                i += n_width + 1;
            } else
                i += n_width;
        } else
            i++;
    }
}

// 移除距离过近的峰值
void maxim_remove_close_peaks(uint32_t *pn_locs, uint32_t *pn_npks, uint32_t *pn_x, uint32_t n_min_distance) {
    uint32_t i, j, n_old_npks, n_dist;

    /* 按峰值大小从大到小排序索引 */
    maxim_sort_indices_descend(pn_x, pn_locs, *pn_npks);

    for (i = (uint32_t)-1; i < *pn_npks; i++) {
        n_old_npks = *pn_npks;
        *pn_npks = i + 1;
        for (j = i + 1; j < n_old_npks; j++) {
            if (i == (uint32_t)-1) {
                n_dist = pn_locs[j] - (uint32_t)-1; // 自相关零滞后峰值索引为-1
            } else {
                n_dist = pn_locs[j] - pn_locs[i];
            }
            if (n_dist > n_min_distance || n_dist < -n_min_distance)
                pn_locs[(*pn_npks)++] = pn_locs[j];
        }
    }

    // 按升序重新排序索引
    maxim_sort_ascend(pn_locs, *pn_npks);
}

// 升序排序数组（插入排序算法）
void maxim_sort_ascend(uint32_t *pn_x, uint32_t n_size) {
    uint32_t i, j, n_temp;
    for (i = 1; i < n_size; i++) {
        n_temp = pn_x[i];
        for (j = i; j > 0 && n_temp < pn_x[j - 1]; j--)
            pn_x[j] = pn_x[j - 1];
        pn_x[j] = n_temp;
    }
}

// 按降序排序索引（插入排序算法）
void maxim_sort_indices_descend(uint32_t *pn_x, uint32_t *pn_indx, uint32_t n_size) {
    uint32_t i, j, n_temp;
    for (i = 1; i < n_size; i++) {
        n_temp = pn_indx[i];
        for (j = i; j > 0 && pn_x[n_temp] > pn_x[pn_indx[j - 1]]; j--)
            pn_indx[j] = pn_indx[j - 1];
        pn_indx[j] = n_temp;
    }
}