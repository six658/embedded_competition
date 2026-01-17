


#ifndef __BSP_ILI9341_4LINE_H__
#define __BSP_ILI9341_4LINE_H__
#include "spi.h"
#include "gpio.h"
#include "pinctrl.h"
#include "osal_debug.h"
#include "osal_task.h"
#include "font.h"
typedef struct  
{										    
	uint16_t width;			
	uint16_t height;		
	uint16_t id;				
	uint8_t	wramcmd;		
	uint8_t  setxcmd;		
	uint8_t  setycmd;		
}_ILI9341_dev; 	  

#define L2R_U2D  0 
#define L2R_D2U  1 
#define R2L_U2D  2 
#define R2L_D2U  3 
 
#define U2D_L2R  4 
#define U2D_R2L  5 
#define D2U_L2R  6 
#define D2U_R2L  7 

typedef enum
{
  SCAN_Vertical= 0U,  
  SCAN_Horizontal     
} Screen_ShowDIR;

#define WHITE         	 0xFFFF
#define BLACK         	 0x0000	  
#define BLUE         		 0x001F  
#define BRED             0XF81F
#define GRED 			 			 0XFFE0
#define GBLUE						 0X07FF
#define RED           	 0xF800
#define MAGENTA       	 0xF81F
#define GREEN         	 0x07E0
#define CYAN          	 0x7FFF
#define YELLOW        	 0xFFE0
#define BROWN 			 		 0XBC40 
#define BRRED 					 0XFC07 
#define GRAY  					 0X8430 

#define DARKBLUE      	 0X01CF	
#define LIGHTBLUE      	 0X7D7C	
#define GRAYBLUE       	 0X5458 

#define LIGHTGREEN     	 0X841F 
//#define LIGHTGRAY        0XEF5B 
#define LGRAY 			 0XC618 

#define LGRAYBLUE        0XA651 
#define LBBLUE           0X2B12 



void ILI9341_Init(void);	
void ILI9341_Clear(uint16_t Color);	
void ILI9341_SetCursor(uint16_t Xpos, uint16_t Ypos);	
void ILI9341_SetArea(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);	

void ILI9341_WR_REG(uint8_t);
void ILI9341_WR_DATA(uint8_t);
void ILI9341_WriteReg(uint8_t ili9341_Reg, uint8_t ili9341_RegValue);

void ILI9341_WriteRAM_Prepare(void);
void ILI9341_WriteRAM(uint16_t RGB_Code);		  
void ILI9341_Display_Dir(Screen_ShowDIR ShowDIR);	

void LCD_DrawRect(uint16_t _usX, uint16_t _usY, uint16_t _usHeight, uint16_t _usWidth, uint16_t _usColor);	
void LCD_DrawCircle(uint16_t _usX, uint16_t _usY, uint16_t _usRadius, uint16_t _usColor);	
void _HW_FillFrame(uint16_t sx,uint16_t sy,uint16_t ex,uint16_t ey,uint16_t color);
void app_spi_init_pin(void);
void app_spi_master_init_config(void);
uint32_t LCD_ShowChar(uint16_t x, uint16_t y, uint8_t num, uint8_t size, uint8_t mode);
void LCD_ShowString(uint16_t x, uint16_t y,uint16_t len,uint8_t size, uint8_t *p);
void LCD_DrawPicture(uint16_t StartX, uint16_t StartY, uint16_t Xend, uint16_t Yend, uint8_t *pic);
void _HW_DrawPoint(uint16_t x, uint16_t y, uint16_t color);


uint32_t LCD_ShowCharBold(uint16_t x, uint16_t y, uint8_t num, uint8_t size, uint8_t mode);
void LCD_ShowStringBold(uint16_t x, uint16_t y, uint16_t len, uint8_t size, uint8_t *p);

void LCD_DrawFillCircle(uint16_t x0, uint16_t y0, uint16_t r, uint16_t color);

#endif 
