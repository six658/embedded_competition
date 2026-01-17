

#ifndef HAL_BSP_SSD1306_H
#define HAL_BSP_SSD1306_H

#include "cmsis_os2.h"
#define I2C_MASTER_ADDRESS 0x0
#define SSD1306_I2C_ADDR 0X3c    
#define SSD1306_I2C_IDX 1        
#define SSD1306_I2C_SPEED 100000 
#define TEXT_SIZE_8 8
#define TEXT_SIZE_16 16


typedef enum {
    OLED_TEXT8_COLUMN_0,
    OLED_TEXT8_COLUMN_1,
    OLED_TEXT8_COLUMN_2,
    OLED_TEXT8_COLUMN_3,
    OLED_TEXT8_COLUMN_5,
    OLED_TEXT8_COLUMN_6,
    OLED_TEXT8_COLUMN_7,
    OLED_TEXT8_COLUMN_8,
    OLED_TEXT8_COLUMN_9,
    OLED_TEXT8_COLUMN_10,
    OLED_TEXT8_COLUMN_11,
    OLED_TEXT8_COLUMN_12,
    OLED_TEXT8_COLUMN_13,
    OLED_TEXT8_COLUMN_14,
    OLED_TEXT8_COLUMN_15,
} te_oled_text8_column_t;


typedef enum {
    OLED_TEXT16_COLUMN_0,
    OLED_TEXT16_COLUMN_1,
    OLED_TEXT16_COLUMN_2,
    OLED_TEXT16_COLUMN_3,
    OLED_TEXT16_COLUMN_4,
    OLED_TEXT16_COLUMN_5,
    OLED_TEXT16_COLUMN_6,
    OLED_TEXT16_COLUMN_7,
    OLED_TEXT16_COLUMN_8,
    OLED_TEXT16_COLUMN_9,
    OLED_TEXT16_COLUMN_10,
    OLED_TEXT16_COLUMN_11,
    OLED_TEXT16_COLUMN_12,
    OLED_TEXT16_COLUMN_13,
    OLED_TEXT16_COLUMN_14,
    OLED_TEXT16_COLUMN_15,
    OLED_TEXT16_COLUMN_16,
    OLED_TEXT16_COLUMN_17,
    OLED_TEXT16_COLUMN_18,
    OLED_TEXT16_COLUMN_19,
    OLED_TEXT16_COLUMN_20,
    OLED_TEXT16_COLUMN_21,
} te_oled_text16_column_t;


typedef enum {
    
    OLED_TEXT8_LINE_0 = 0,
    OLED_TEXT8_LINE_1,
    OLED_TEXT8_LINE_2,
    OLED_TEXT8_LINE_3,
    OLED_TEXT8_LINE_4,
    OLED_TEXT8_LINE_5,
    OLED_TEXT8_LINE_6,
    OLED_TEXT8_LINE_7,
} te_oled_text8_line;


typedef enum {
    
    OLED_TEXT16_LINE_0 = 0,
    OLED_TEXT16_LINE_1,
    OLED_TEXT16_LINE_2,
    OLED_TEXT16_LINE_3,
} te_oled_text16_line;


uint32_t ssd1306_init(void);

void ssd1306_set_position(unsigned char x, unsigned char y);

void ssd1306_fill(unsigned char fill_data);

void ssd1306_cls(void);

void ssd1306_on(void);

void ssd1306_off(void);

void ssd1306_show_str(uint8_t x, uint8_t y, char *, uint8_t text_size);


void ssd1306_draw_bmp(uint8_t xmove, uint8_t ymove, uint8_t width, uint8_t height, uint8_t *bmp);
#endif 