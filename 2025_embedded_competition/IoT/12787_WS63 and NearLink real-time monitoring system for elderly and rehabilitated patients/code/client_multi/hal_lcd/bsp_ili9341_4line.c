


#include "bsp_ili9341_4line.h"


#define SPI_SLAVE_NUM 1
#define SPI_BUS_CLK 32000000
#define SPI_FREQUENCY 30
#define SPI_FRAME_FORMAT_STANDARD 0
#define SPI_WAIT_CYCLES 0x10
#define SPI_RST_MASTER_PIN 6
#define SPI_DO_MASTER_PIN 9
#define SPI_CLK_MASTER_PIN 7
#define SPI_DC_MASTER_PIN 11
#define SPI_MASTER_PIN_MODE 3
#define SPI_MASTER_BUS_ID 0


uint16_t POINT_COLOR = BLACK; 
uint16_t BACK_COLOR = WHITE;	
static uint8_t DFT_SCAN_DIR = SCAN_Horizontal; 

static _ILI9341_dev ILI9341dev;		  

void app_spi_init_pin(void)
{
	uapi_pin_set_mode(GPIO_05, PIN_MODE_4);
	uapi_gpio_set_dir(GPIO_05, GPIO_DIRECTION_OUTPUT);
	uapi_gpio_set_val(GPIO_05, GPIO_LEVEL_HIGH);

	uapi_pin_set_mode(SPI_RST_MASTER_PIN, HAL_PIO_FUNC_GPIO);
	uapi_gpio_set_dir(SPI_RST_MASTER_PIN, GPIO_DIRECTION_OUTPUT);
	uapi_gpio_set_val(SPI_RST_MASTER_PIN, GPIO_LEVEL_HIGH);

 	uapi_pin_set_mode(SPI_DC_MASTER_PIN,HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(SPI_DC_MASTER_PIN, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(SPI_DC_MASTER_PIN, GPIO_LEVEL_HIGH);

    uapi_pin_set_mode(SPI_DO_MASTER_PIN, SPI_MASTER_PIN_MODE);
    uapi_pin_set_mode(SPI_CLK_MASTER_PIN,SPI_MASTER_PIN_MODE);
    uapi_pin_set_ds(SPI_CLK_MASTER_PIN, PIN_DS_7); 
}

void app_spi_master_init_config(void)
{
    spi_attr_t config = {0};
    spi_extra_attr_t ext_config = {0};

    config.is_slave = false;
    config.slave_num = SPI_SLAVE_NUM;
    config.bus_clk = SPI_BUS_CLK;
    config.freq_mhz = SPI_FREQUENCY;
    config.clk_polarity = SPI_CFG_CLK_CPOL_1;
    config.clk_phase = SPI_CFG_CLK_CPHA_1;
    config.frame_format = SPI_CFG_FRAME_FORMAT_MOTOROLA_SPI;
    config.spi_frame_format = HAL_SPI_FRAME_FORMAT_STANDARD;
  	
    config.frame_size = HAL_SPI_FRAME_SIZE_8;
    config.tmod = HAL_SPI_TRANS_MODE_TX;
    config.sste =0;

    ext_config.qspi_param.wait_cycles = SPI_WAIT_CYCLES;
    int ret = uapi_spi_init(SPI_MASTER_BUS_ID, &config, &ext_config);
    if (ret != 0) {
        printf("spi init fail %0x\r\n", ret);
    }
}

uint32_t HAL_SPI_Transmit(spi_bus_t bus,  uint8_t *txdata,uint32_t data_len ,uint32_t timeout)
{ 
	uint8_t *buffer=txdata;
	spi_xfer_data_t data = {0};

	data.tx_buff = buffer;
    data.tx_bytes = data_len;
	uapi_spi_master_write(bus, &data, timeout);  
	return 0;
}

inline void ILI9341_WR_REG(uint8_t REG)
{ 
	uint8_t txdata[]={REG};
	uapi_gpio_set_val(SPI_DC_MASTER_PIN, GPIO_LEVEL_LOW);
	
	HAL_SPI_Transmit(SPI_MASTER_BUS_ID,txdata,1, 0xffffffff);  

	uapi_gpio_set_val(SPI_DC_MASTER_PIN, GPIO_LEVEL_HIGH);	
	
}

inline void ILI9341_WR_DATA(uint8_t DATA)
{				
	uint8_t txdata[]={DATA};				

	HAL_SPI_Transmit(SPI_MASTER_BUS_ID,txdata,1, 0xffffffff);  
}		

inline void ILI9341_WriteReg(uint8_t ILI9341_Reg, uint8_t ILI9341_RegValue)
{	
	ILI9341_WR_REG(ILI9341_Reg);
	ILI9341_WR_DATA(ILI9341_RegValue);
}	

inline void ILI9341_WriteRAM_Prepare(void)
{
 	ILI9341_WR_REG(ILI9341dev.wramcmd);
}	 

inline void ILI9341_WriteRAM(uint16_t DAT)
{							    
	uint8_t TempBufferD[2] = {DAT >> 8, DAT};

	HAL_SPI_Transmit(SPI_MASTER_BUS_ID, TempBufferD, 2, 0xffffffff);

}

inline void ILI9341_SetCursor(uint16_t Xpos, uint16_t Ypos)
{	 
	uint8_t TempBufferX[2] = {Xpos >> 8, Xpos & 0XFF};
	uint8_t TempBufferY[2] = {Ypos >> 8, Ypos & 0XFF};
	
	ILI9341_WR_REG(ILI9341dev.setxcmd); 
	
	HAL_SPI_Transmit(SPI_MASTER_BUS_ID, TempBufferX, 2, 0xffffffff);			
		
	ILI9341_WR_REG(ILI9341dev.setycmd);
	
	HAL_SPI_Transmit(SPI_MASTER_BUS_ID, TempBufferY, 2, 0xffffffff);		
} 

static uint16_t old_x0=0xFFFF, old_x1=0xFFFF, old_y0=0xFFFF, old_y1=0xFFFF;

inline void ILI9341_SetArea(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{	 
  uint8_t arguments[4];
  
  if (x0 != old_x0 || x1 != old_x1)
  {
    arguments[0] = x0 >> 8;
    arguments[1] = x0 & 0xFF;
    arguments[2] = x1 >> 8;
    arguments[3] = x1 & 0xFF;
		
		ILI9341_WR_REG(ILI9341dev.setxcmd); 
		HAL_SPI_Transmit(SPI_MASTER_BUS_ID, arguments, 4, 0xffffffff);
		
    old_x0 = x0;
    old_x1 = x1;
  }
  
  if (y0 != old_y0 || y1 != old_y1)
  {
    arguments[0] = y0 >> 8;
    arguments[1] = y0 & 0xFF;
    arguments[2] = y1 >> 8;
    arguments[3] = y1 & 0xFF;
		
		ILI9341_WR_REG(ILI9341dev.setycmd); 
		HAL_SPI_Transmit(SPI_MASTER_BUS_ID, arguments, 4, 0xffffffff);
		
    old_y0 = y0;
    old_y1 = y1;
  }	
} 

void ILI9341_Display_Dir(Screen_ShowDIR ShowDIR)
{
	uint16_t regval=0x08; 
	uint8_t dirreg=0;
	
	if(ShowDIR == SCAN_Vertical)	
	{
		ILI9341dev.width=240;
		ILI9341dev.height=320;
 
		ILI9341dev.wramcmd=0X2C;
		ILI9341dev.setxcmd=0X2A;
		ILI9341dev.setycmd=0X2B;  
    DFT_SCAN_DIR=L2R_U2D;		
		
		switch(DFT_SCAN_DIR)
		{
			case L2R_U2D:
				regval|=(0<<7)|(0<<6)|(0<<5); 
				break;
			case R2L_D2U:
				regval|=(1<<7)|(1<<6)|(0<<5); 
				break;	 
		}
	}else 
	{	  				
		ILI9341dev.width=320;
		ILI9341dev.height=240;
 
		ILI9341dev.wramcmd=0X2C;
		ILI9341dev.setxcmd=0X2A;
		ILI9341dev.setycmd=0X2B;  
		DFT_SCAN_DIR=D2U_L2R;	
		
		switch(DFT_SCAN_DIR)
		{
			case U2D_R2L:
				regval|=(0<<7)|(1<<6)|(1<<5); 
				break;
			case D2U_L2R:
				regval|=(1<<7)|(0<<6)|(1<<5); 
				break;
		}
	}
	dirreg=0X36; 
  regval|=0x00;	
	ILI9341_WriteReg(dirreg,regval);
	
	ILI9341_WR_REG(ILI9341dev.setxcmd); 
	ILI9341_WR_DATA(0);ILI9341_WR_DATA(0);
	ILI9341_WR_DATA((ILI9341dev.width-1)>>8);ILI9341_WR_DATA((ILI9341dev.width-1)&0XFF);
	ILI9341_WR_REG(ILI9341dev.setycmd); 
	ILI9341_WR_DATA(0);ILI9341_WR_DATA(0);
	ILI9341_WR_DATA((ILI9341dev.height-1)>>8);ILI9341_WR_DATA((ILI9341dev.height-1)&0XFF);  	
}

void ILI9341_Init(void)
{ 
  
	uapi_gpio_set_val(SPI_RST_MASTER_PIN, 0);	
	osDelay(1);
	uapi_gpio_set_val(SPI_RST_MASTER_PIN, 1);	
	osDelay(10);
	
	ILI9341_WR_REG(0xCF);  
	ILI9341_WR_DATA(0x00); 
	ILI9341_WR_DATA(0xC1); 
	ILI9341_WR_DATA(0X30); 
	
	ILI9341_WR_REG(0xED);  
	ILI9341_WR_DATA(0x64); 
	ILI9341_WR_DATA(0x03); 
	ILI9341_WR_DATA(0X12); 
	ILI9341_WR_DATA(0X81); 
	
	ILI9341_WR_REG(0xE8);  
	ILI9341_WR_DATA(0x85); 
	ILI9341_WR_DATA(0x10); 
	ILI9341_WR_DATA(0x7A); 
	
	ILI9341_WR_REG(0xCB);  
	ILI9341_WR_DATA(0x39); 
	ILI9341_WR_DATA(0x2C); 
	ILI9341_WR_DATA(0x00); 
	ILI9341_WR_DATA(0x34); 
	ILI9341_WR_DATA(0x02); 
	
	ILI9341_WR_REG(0xF7);  
	ILI9341_WR_DATA(0x20); 
	
	ILI9341_WR_REG(0xEA);  
	ILI9341_WR_DATA(0x00); 
	ILI9341_WR_DATA(0x00); 
	
	ILI9341_WR_REG(0xC0);    
	ILI9341_WR_DATA(0x1B);   
	
	ILI9341_WR_REG(0xC1);    
	ILI9341_WR_DATA(0x01);   
	
	ILI9341_WR_REG(0xC5);    
	ILI9341_WR_DATA(0x30); 	 
	ILI9341_WR_DATA(0x30); 	 
	
	ILI9341_WR_REG(0xC7);    
	ILI9341_WR_DATA(0XB7); 
	
	ILI9341_WR_REG(0x36);    
	ILI9341_WR_DATA(0x48);	 
	
	ILI9341_WR_REG(0x3A);   
	ILI9341_WR_DATA(0x55); 
	
	ILI9341_WR_REG(0xB1);   
	ILI9341_WR_DATA(0x00);   
	ILI9341_WR_DATA(0x10);   
	
	ILI9341_WR_REG(0xB6);    
	ILI9341_WR_DATA(0x0A); 
	ILI9341_WR_DATA(0xA2); 
	
	ILI9341_WR_REG(0xF2);    
	ILI9341_WR_DATA(0x00); 
	
	ILI9341_WR_REG(0x26);    
	ILI9341_WR_DATA(0x01); 
	
	ILI9341_WR_REG(0xE0);    
	ILI9341_WR_DATA(0x0F); 
	ILI9341_WR_DATA(0x2A); 
	ILI9341_WR_DATA(0x28); 
	ILI9341_WR_DATA(0x08); 
	ILI9341_WR_DATA(0x0E); 
	ILI9341_WR_DATA(0x08); 
	ILI9341_WR_DATA(0x54); 
	ILI9341_WR_DATA(0XA9); 
	ILI9341_WR_DATA(0x43); 
	ILI9341_WR_DATA(0x0A); 
	ILI9341_WR_DATA(0x0F); 
	ILI9341_WR_DATA(0x00); 
	ILI9341_WR_DATA(0x00); 
	ILI9341_WR_DATA(0x00); 
	ILI9341_WR_DATA(0x00); 
	
	ILI9341_WR_REG(0XE1);    
	ILI9341_WR_DATA(0x00); 
	ILI9341_WR_DATA(0x15); 
	ILI9341_WR_DATA(0x17); 
	ILI9341_WR_DATA(0x07); 
	ILI9341_WR_DATA(0x11); 
	ILI9341_WR_DATA(0x06); 
	ILI9341_WR_DATA(0x2B); 
	ILI9341_WR_DATA(0x56); 
	ILI9341_WR_DATA(0x3C); 
	ILI9341_WR_DATA(0x05); 
	ILI9341_WR_DATA(0x10); 
	ILI9341_WR_DATA(0x0F); 
	ILI9341_WR_DATA(0x3F); 
	ILI9341_WR_DATA(0x3F); 
	ILI9341_WR_DATA(0x0F); 
	
	ILI9341_WR_REG(0x2B); 
	ILI9341_WR_DATA(0x00);
	ILI9341_WR_DATA(0x00);
	ILI9341_WR_DATA(0x01);
	ILI9341_WR_DATA(0x3f);
	
	ILI9341_WR_REG(0x2A); 
	ILI9341_WR_DATA(0x00);
	ILI9341_WR_DATA(0x00);
	ILI9341_WR_DATA(0x00);
	ILI9341_WR_DATA(0xef);	
	
	ILI9341_WR_REG(0x35);	
	ILI9341_WR_DATA(0x00);
	
	ILI9341_WR_REG(0x11);	
	ILI9341_WR_REG(0x21);	
	osDelay(12);
	ILI9341_WR_REG(0x29); 
  	ILI9341_Display_Dir(DFT_SCAN_DIR);	
	ILI9341_Clear(WHITE);

}  

void ILI9341_Clear(uint16_t color)
{
	uint8_t TempBufferD[2] = {color >> 8, color};
	uint32_t index=0;      
	uint32_t totalpoint=ILI9341dev.width;
	totalpoint*=ILI9341dev.height; 	

	ILI9341_SetCursor(0x00,0x00);	
	ILI9341_WriteRAM_Prepare();     

	for(index=0;index < totalpoint;index++)
	{
		HAL_SPI_Transmit(SPI_MASTER_BUS_ID, TempBufferD, 2, 0xffffffff); 		
	}

	
}

void _HW_DrawPoint(uint16_t x,uint16_t y,uint16_t color)
{	
	uint8_t TempBufferX[2] = {x >>8, x & 0XFF};
	uint8_t TempBufferY[2] = {y >>8, y & 0XFF};
	uint8_t TempBufferD[2] = {color >> 8, color};
	
	ILI9341_WR_REG(ILI9341dev.setxcmd); 
	
	HAL_SPI_Transmit(SPI_MASTER_BUS_ID, TempBufferX, 2, 0xffffffff);		
	
	ILI9341_WR_REG(ILI9341dev.setycmd); 
	
	HAL_SPI_Transmit(SPI_MASTER_BUS_ID, TempBufferY, 2, 0xffffffff);		
	
	ILI9341_WR_REG(ILI9341dev.wramcmd); 
	
	HAL_SPI_Transmit(SPI_MASTER_BUS_ID, TempBufferD, 2, 0xffffffff);		
}	

void _HW_FillFrame(uint16_t sx,uint16_t sy,uint16_t ex,uint16_t ey,uint16_t color)
{  
	uint16_t i = 0,j = 0;
	uint16_t xlen = 0;
	xlen= ex - sx + 1;	   
	
	uint8_t TempBuffer[2] = {color >> 8, color};	
	
	for(i=sy;i<=ey;i++)
	{
	 	ILI9341_SetCursor(sx,i);      				
		ILI9341_WriteRAM_Prepare();     			
		for(j=0;j<xlen;j++) 
		{
			HAL_SPI_Transmit(SPI_MASTER_BUS_ID, TempBuffer, 2, 0xffffffff);
		}
	}
} 
 

void _HW_DrawLine(uint16_t _usX1,uint16_t _usY1,uint16_t _usX2,uint16_t _usY2,uint16_t _usColor)
{
	int32_t dx,dy;
	int32_t tx ,ty;
	int32_t inc1,inc2;
	int32_t d,iTag;
	int32_t x,y;
	
	_HW_DrawPoint(_usX1,_usY1,_usColor);
	
	if (_usX1==_usX2 && _usY1==_usY2) {return;}

	iTag =0;
	
	if (_usX2 >=_usX1) {dx=_usX2-_usX1;}
	else {dx =_usX1-_usX2;}

	
	if (_usY2 >=_usY1) {dy = _usY2-_usY1;}
	else {dy = _usY1-_usY2;}

	if (dx < dy)   
	{
		uint16_t temp;
		iTag = 1;
		temp = _usX1; _usX1 = _usY1; _usY1 = temp;
		temp = _usX2; _usX2 = _usY2; _usY2 = temp;
		temp = dx; dx = dy; dy = temp;
	}
	
	tx = _usX2 > _usX1 ? 1 : -1;    
	ty = _usY2 > _usY1 ? 1 : -1;
	x = _usX1;
	y = _usY1;
	inc1 = 2 * dy;
	inc2 = 2 * (dy - dx);
	d = inc1 - dx;
	while (x != _usX2)     
	{
		if (d < 0) {d += inc1;}
		else {y += ty ; d += inc2 ;}
		
		if (iTag) { _HW_DrawPoint(y,x,_usColor);}
		else {_HW_DrawPoint(x,y,_usColor);}
		
		x += tx ;
	}	
}   

void LCD_DrawRect(uint16_t _usX, uint16_t _usY, uint16_t _usHeight, uint16_t _usWidth, uint16_t _usColor)
{	
	_HW_DrawLine(_usX, _usY, _usX + _usWidth - 1, _usY, _usColor);	
	_HW_DrawLine(_usX, _usY + _usHeight - 1, _usX + _usWidth - 1, _usY + _usHeight - 1, _usColor);	

	_HW_DrawLine(_usX, _usY, _usX, _usY + _usHeight - 1, _usColor);	
	_HW_DrawLine(_usX + _usWidth - 1, _usY, _usX + _usWidth - 1, _usY + _usHeight, _usColor);		
}

void LCD_DrawCircle(uint16_t _usX, uint16_t _usY, uint16_t _usRadius, uint16_t _usColor)
{
	int32_t  D;			
	uint32_t  CurX;		
	uint32_t  CurY;		

	D = 3 - (_usRadius << 1);
	CurX = 0;
	CurY = _usRadius;

	while (CurX <= CurY)
	{
		_HW_DrawPoint(_usX + CurX, _usY + CurY, _usColor);
		_HW_DrawPoint(_usX + CurX, _usY - CurY, _usColor);
		_HW_DrawPoint(_usX - CurX, _usY + CurY, _usColor);
		_HW_DrawPoint(_usX - CurX, _usY - CurY, _usColor);
		_HW_DrawPoint(_usX + CurY, _usY + CurX, _usColor);
		_HW_DrawPoint(_usX + CurY, _usY - CurX, _usColor);
		_HW_DrawPoint(_usX - CurY, _usY + CurX, _usColor);
		_HW_DrawPoint(_usX - CurY, _usY - CurX, _usColor);

		if (D < 0)
		{
			D += (CurX << 2) + 6;
		}
		else
		{
			D += ((CurX - CurY) << 2) + 10;
			CurY--;
		}
		CurX++;
	}
}

uint32_t LCD_ShowChar(uint16_t x, uint16_t y, uint8_t num, uint8_t size, uint8_t mode)
{
	uint8_t temp, t1, t;
	uint16_t y0 = y;
	uint8_t csize = (size / 8 + ((size % 8) ? 1 : 0)) * (size / 2); 
	num = num - ' ';			// 得到偏移后的值（ASCII字库是从空格开始取模，所以-' '就是对应字符的字库）
	for (t = 0; t < csize; t++)
	{
		if (size == 12)
			temp = asc2_1206[num][t]; 
		else if (size == 16)
			temp = asc2_1608[num][t]; 
		else if (size == 24)
			temp = asc2_2412[num][t]; 
		else
			return 1; 
		for (t1 = 0; t1 < 8; t1++)
		{
			if (temp & 0x80)
				_HW_DrawPoint(x, y, POINT_COLOR);
			else if (mode == 0)
				_HW_DrawPoint(x, y, BACK_COLOR);
			temp <<= 1;
			y++;
			if (y >= ILI9341dev.height)
				return 1; 
			if ((y - y0) == size)
			{
				y = y0;
				x++;
				if (x >= ILI9341dev.width)
					return 1; 
				break;
			}
		}
	}
		return 0; 
}


uint32_t LCD_ShowCharBold(uint16_t x, uint16_t y, uint8_t num, uint8_t size, uint8_t mode)
{
	uint8_t temp, t1, t;
	uint16_t y0 = y;
	uint8_t csize = (size / 8 + ((size % 8) ? 1 : 0)) * (size / 2); 
	num = num - ' ';			// 得到偏移后的值（ASCII字库是从空格开始取模，所以-' '就是对应字符的字库）
	for (t = 0; t < csize; t++)
	{
		if (size == 12)
			temp = asc2_1206[num][t]; 
		else if (size == 16)
			temp = asc2_1608[num][t]; 
		else if (size == 24)
			temp = asc2_2412[num][t]; 
		else
			return 1; 
		for (t1 = 0; t1 < 8; t1++)
		{
			if (temp & 0x80)
			{
				
				_HW_DrawPoint(x, y, POINT_COLOR);
				_HW_DrawPoint(x+1, y, POINT_COLOR);
				_HW_DrawPoint(x, y+1, POINT_COLOR);
				_HW_DrawPoint(x+1, y+1, POINT_COLOR);
			}
			else if (mode == 0)
			{
				_HW_DrawPoint(x, y, BACK_COLOR);
				_HW_DrawPoint(x+1, y, BACK_COLOR);
				_HW_DrawPoint(x, y+1, BACK_COLOR);
				_HW_DrawPoint(x+1, y+1, BACK_COLOR);
			}
			temp <<= 1;
			y++;
			if (y >= ILI9341dev.height)
				return 1; 
			if ((y - y0) == size)
			{
				y = y0;
				x++;
				if (x >= ILI9341dev.width)
					return 1; 
				break;
			}
		}
	}
		return 0; 
}


void LCD_ShowString(uint16_t x, uint16_t y,uint16_t len, uint8_t size, uint8_t *p)
{
	uint16_t i=0;
	uint16_t width=240,height=320,x0;
	x0=x;
	while ((i<len)&&(*p <= '~') && (*p >= ' ')) 
	{
		i++;
		if (x >= width)
		{
			x = x0;
			y += size;
		}
		if (y >= height)
			break; 
		LCD_ShowChar(x, y, *p, size, 0);
		x += size / 2;
		p++;
	}
}


void LCD_ShowStringBold(uint16_t x, uint16_t y, uint16_t len, uint8_t size, uint8_t *p)
{
	uint16_t i=0;
	uint16_t width=240,height=320,x0;
	x0=x;
	while ((i<len)&&(*p <= '~') && (*p >= ' ')) 
	{
		i++;
		if (x >= width)
		{
			x = x0;
			y += size;
		}
		if (y >= height)
			break; 
		LCD_ShowCharBold(x, y, *p, size, 0);
		x += size / 2;
		p++;
	}
}


void ILI9341_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
	uint8_t cmd=0x2A;
	uint8_t TempBufferD1[] = {x0 >> 8, x0 & 0xFF,x1 >> 8,x1 & 0xFF};
	ILI9341_WR_REG(cmd);
	if (HAL_SPI_Transmit(SPI_MASTER_BUS_ID, TempBufferD1, 4, 0xffffffff) != ERRCODE_SUCC) return;
    
	cmd=0X2B;
	uint8_t TempBufferD2[] = {y0 >> 8, y0 & 0xFF,y1 >> 8,y1 & 0xFF};
  	ILI9341_WR_REG(cmd);  
 		if (HAL_SPI_Transmit(SPI_MASTER_BUS_ID, TempBufferD2, 4, 0xffffffff) != ERRCODE_SUCC) return;
}

void LCD_DrawPoint_pic( uint16_t color)
{
	uint8_t TempBuffer[2] = {color >> 8, color};	
	HAL_SPI_Transmit(SPI_MASTER_BUS_ID, TempBuffer, 2, 0xffffffff); 		

}


void LCD_DrawPicture(uint16_t StartX, uint16_t StartY, uint16_t Xend, uint16_t Yend, uint8_t *pic)
{
	uint16_t i = 0, j = 0;
	uint16_t *bitmap = (uint16_t *)pic;
	for (j = 0; j < Yend - StartY; j++)
	{
			ILI9341_SetCursor(StartX , StartY + j);	
			ILI9341_WriteRAM_Prepare();     
		for (i = 0; i < Xend - StartX; i++)
		{
			LCD_DrawPoint_pic(*bitmap++);		
		}
	}
}


void LCD_DrawFillCircle(uint16_t x0, uint16_t y0, uint16_t r, uint16_t color)
{
    int x = 0, y = r;
    int d = 3 - 2 * r;
    while (x <= y) {
        
        _HW_FillFrame(x0 - x, y0 - y, x0 + x, y0 - y, color);
        _HW_FillFrame(x0 - y, y0 - x, x0 + y, y0 - x, color);
        _HW_FillFrame(x0 - y, y0 + x, x0 + y, y0 + x, color);
        _HW_FillFrame(x0 - x, y0 + y, x0 + x, y0 + y, color);
        if (d < 0) {
            d += 4 * x + 6;
        } else {
            d += 4 * (x - y) + 10;
            y--;
        }
        x++;
    }
}


