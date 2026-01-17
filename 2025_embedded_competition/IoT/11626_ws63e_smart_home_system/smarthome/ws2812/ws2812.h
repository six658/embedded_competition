#ifndef WS2812_H
#define WS2812_H

void ws2812b_xuancai(void);
void ws2812b_send_color_8(uint32_t *colors);
void generate_rainbow_colors(uint32_t *colors, uint16_t time_counter);
void ws2812b_send_color(uint32_t color);
#endif