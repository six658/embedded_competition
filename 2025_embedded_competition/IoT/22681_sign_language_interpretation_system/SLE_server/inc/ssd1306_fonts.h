#ifndef SSD1306_FONTS_H
#define SSD1306_FONTS_H

#ifdef __cplusplus
extern "C" {
#endif



extern const unsigned char g_f6X8[][6];
extern const unsigned char g_f8X16[];

typedef struct {
    const unsigned char FontWidth; 
    unsigned char FontHeight;      
    const unsigned short *data;   
} FontDef;

extern FontDef Font_7x10;
extern FontDef Font_6x8;
extern FontDef Font_11x18;
extern FontDef Font_16x26;
extern FontDef Font_5x8;

#ifdef __cplusplus
}
#endif

#endif 