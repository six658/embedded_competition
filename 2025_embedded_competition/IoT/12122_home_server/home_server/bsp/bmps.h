#ifndef HAL_BSP_SSD1306_BMPS_H
#define HAL_BSP_SSD1306_BMPS_H

#define smartTemp 1            // 智能温度计
extern unsigned char bmp_16X32_number[10][64];
extern unsigned char bmp_8X16_number[10][16];
extern unsigned char bmp_16X16_dian[32];
extern unsigned char bmp_16X16_sheShiDu[32];
extern unsigned char bmp_16X16_baifenhao[32];
extern unsigned char bmp_48X48_1_mi_yan_xiao[288];
extern unsigned char bmp_48X48_2_wei_xiao[288];
extern unsigned char bmp_48X48_3_wu_biao_qing[288];
extern unsigned char bmp_48X48_4_nan_guo[288];
extern unsigned char bmp_48X48_5_ku_qi[288];
void show_temp_page(float val);
void show_humi_page(float val);
#endif