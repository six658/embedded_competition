#ifndef __SSD1306_H
#define __SSD1306_H

#include <stdint.h>
#include "SSD1306_Data.h"

/*参数宏定义*********************/

/*FontSize参数取值*/
/*此参数值不仅用于判断，而且用于计算横向字符偏移，默认值为字体像素宽度*/
#define OLED_8X16 8
#define OLED_6X8 6

/*IsFilled参数数值*/
#define OLED_UNFILLED 0
#define OLED_FILLED 1

/*********************参数宏定义*/

/*函数声明*********************/

/*初始化函数*/
void OLED_Init(void);

/*更新函数*/
void OLED_Update(void);
void OLED_UpdateArea(short X, short Y, unsigned char Width, unsigned char Height);

/*显存控制函数*/
void OLED_Clear(void);
void OLED_ClearArea(short X, short Y, unsigned char Width, unsigned char Height);
void OLED_Reverse(void);
void OLED_ReverseArea(short X, short Y, unsigned char Width, unsigned char Height);

/*显示函数*/
void OLED_ShowChar(short X, short Y, char Char, unsigned char FontSize);
void OLED_ShowString(short X, short Y, char *String, unsigned char FontSize);
void OLED_ShowNum(short X, short Y, unsigned int Number, unsigned char Length, unsigned char FontSize);
void OLED_ShowSignedNum(short X, short Y, int Number, unsigned char Length, unsigned char FontSize);
void OLED_ShowHexNum(short X, short Y, unsigned int Number, unsigned char Length, unsigned char FontSize);
void OLED_ShowBinNum(short X, short Y, unsigned int Number, unsigned char Length, unsigned char FontSize);
void OLED_ShowFloatNum(short X, short Y, double Number, unsigned char IntLength, unsigned char FraLength, unsigned char FontSize);
void OLED_ShowImage(short X, short Y, unsigned char Width, unsigned char Height, const unsigned char *Image);
void OLED_Printf(short X, short Y, unsigned char FontSize, char *format, ...);

/*绘图函数*/
void OLED_DrawPoint(short X, short Y);
unsigned char OLED_GetPoint(short X, short Y);
void OLED_DrawLine(short X0, short Y0, short X1, short Y1);
void OLED_DrawRectangle(short X, short Y, unsigned char Width, unsigned char Height, unsigned char IsFilled);
void OLED_DrawTriangle(short X0, short Y0, short X1, short Y1, short X2, short Y2, unsigned char IsFilled);
void OLED_DrawCircle(short X, short Y, unsigned char Radius, unsigned char IsFilled);
void OLED_DrawEllipse(short X, short Y, unsigned char A, unsigned char B, unsigned char IsFilled);
void OLED_DrawArc(short X, short Y, unsigned char Radius, short StartAngle, short EndAngle, unsigned char IsFilled);

#endif
