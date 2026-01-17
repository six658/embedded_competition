#ifndef CHINESE_FONTS_H
#define CHINESE_FONTS_H

#include <stdint.h>

// 16x16 Chinese characters

extern const uint8_t tem[32];
extern const uint8_t du[32];
extern const uint8_t hum[32];
extern const uint8_t lig[32];
extern const uint8_t ht[32];
extern const uint8_t ra[32];
extern const uint8_t dar[32];
extern const uint8_t wei[32];
extern const uint8_t jin[32];
extern const uint8_t hai[32];
extern const uint8_t ba[32];

extern const uint8_t tang[32];//唐
extern const uint8_t ao[32];//傲
extern const uint8_t yu[32];//宇
extern const uint8_t qin[32];//覃
extern const uint8_t zhao[32];//朝
extern const uint8_t jun[32];//君
extern const uint8_t wu[32];//
extern const uint8_t biao[32];
extern const uint8_t song[32];
extern const uint8_t yang[32];
extern const uint8_t jian[32];
extern const uint8_t su[32];
extern const uint8_t mo[32];
extern const uint8_t han[32];
extern const uint8_t huang[32];
extern const uint8_t wen[32];
extern const uint8_t jie[32];
// Function to draw Chinese characters
void DrawChineseChar(uint8_t x, uint8_t y, const uint8_t* font);

#endif // CHINESE_FONTS_H 