/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2022 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include "xianshispi.h"
#include "string.h"
#include "stmflash.h"
#include "MPU6050.H"

#define k1  HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_12)
#define k2  HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_13)
#define k3  HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_14)

#define BELL(a)	if(a){HAL_GPIO_WritePin(GPIOC,GPIO_PIN_15,GPIO_PIN_SET);}\
                     else {HAL_GPIO_WritePin(GPIOC,GPIO_PIN_15,GPIO_PIN_RESET);}


uchar mode;

uchar bz;

uint b;
					 
ulong adc_bit;

uint zhengh;	

volatile static char *res2;
extern uchar GPStab2[700];//∂®“ÂΩ” ’ ˝æ›ª∫¥Ê
extern uint GPSnum2;//∂®“ÂΩ” ’ ˝æ›ª∫¥Ê∏ˆ ˝
extern uchar GPSjieshou_bit2;//Ω” ’ÕÍ≥…±Í÷æŒª
uchar tabbuf[50];
uchar tabbuf2[50];		
ulong bufn,bufe;
ulong bufn2,bufe2;
double bufoutn,bufoute;
ulong bufoutn2,bufoute2;

uint ls_buf[5];
int ls_buf2[5];
int ls_buf3[5];

uchar GPS_buf[5][30];

uchar cun_bit;

uchar cun_num;

uchar send_bit;

short dat_x,dat_y,dat_z,dat_buf;

uchar zt;

int jiaoduh;

#define FLASH_SAVE_ADDR  0X0800F800


					 
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

void cun_hardler()
{
	uchar i;
	uchar x,y;
	uchar z;
	if(cun_bit==1)
	{
		
		ls_buf[cun_num]=adc_bit;
		ls_buf2[cun_num]=dat_x;
		ls_buf3[cun_num]=dat_y;
		
		for(z=0;z<30;z++)
		{
			GPS_buf[cun_num][z]=tabbuf[z];
		}	
		cun_bit=0;
		for(i=0;i<5;i++)
		{
			Test_Write(FLASH_SAVE_ADDR+i*4,ls_buf[i]);	
		}
		
		for(x=0;x<5;x++)
		{
			for(y=0;y<30;y++)
			{
				Test_Write(FLASH_SAVE_ADDR+24+(y*4)+(x*124),GPS_buf[x][y]);	
			}
			
		}
		
		Test_Write(FLASH_SAVE_ADDR+768,cun_num);
		
		for(i=0;i<5;i++)
		{
			Test_Write(FLASH_SAVE_ADDR+i*4+800,ls_buf2[i]);	
			Test_Write(FLASH_SAVE_ADDR+i*4+900,ls_buf3[i]);	
		}
		
		OLED_ShowString(0,6,"OKOK   ",1);
		HAL_Delay(1500);
		OLED_ShowString(0,6,"       ",1);
		cun_num++;
		if(cun_num>=5){cun_num=0;}
	}
}

void read_hardler()
{
	uchar i;
	uchar x,y;
	
	for(i=0;i<5;i++)
	{
		ls_buf[i]=STMFLASH_ReadHalfWord(FLASH_SAVE_ADDR+i*4);	
	}
	
	for(x=0;x<5;x++)
	{
		for(y=0;y<30;y++)
		{
			GPS_buf[x][y]=STMFLASH_ReadHalfWord(FLASH_SAVE_ADDR+24+(y*4)+(x*124));	
		}
		
	}
	
	for(i=0;i<5;i++)
	{
		ls_buf2[i]=STMFLASH_ReadHalfWord(FLASH_SAVE_ADDR+i*4+800);	
		ls_buf3[i]=STMFLASH_ReadHalfWord(FLASH_SAVE_ADDR+i*4+900);			
	}
	
	cun_num=STMFLASH_ReadHalfWord(FLASH_SAVE_ADDR+768);
}

void display_gps()
{
	uchar i;
	
	for(i=0;i<13;i++)
	{
		OLED_ShowChar(i*8,4,GPS_buf[mode-1][i]);
	}
	
	for(i=0;i<13;i++)
	{
		OLED_ShowChar(i*8,6,GPS_buf[mode-1][i+13]);
	}
}

void xianshi()
{
	if((mode==0)||(mode==1))
	{
		OLED_ShowCHinese(0,0,2,0,1);
        OLED_ShowChar(32,0,':');
        OLED_ShowChar(32+8,0,adc_bit/1000%10+'0');
        OLED_ShowChar(32+8*2,0,adc_bit/100%10+'0');
        OLED_ShowChar(32+8*3,0,adc_bit/10%10+'0');
        OLED_ShowChar(32+8*4,0,adc_bit/1%10+'0');
        OLED_ShowChar(32+8*5,0,'M');
        OLED_ShowChar(32+8*6,0,'V');
		
		OLED_ShowCHinese(0,2,4,0,1);
        OLED_ShowChar(64,2,':');
        OLED_ShowChar(64+8,2,zhengh/1000%10+'0');
        OLED_ShowChar(64+8*2,2,zhengh/100%10+'0');
        OLED_ShowChar(64+8*3,2,zhengh/10%10+'0');
        OLED_ShowChar(64+8*4,2,zhengh/1%10+'0');
        OLED_ShowChar(64+8*5,2,'M');
        OLED_ShowChar(64+8*6,2,'V');

		OLED_ShowString(0,4,"X:",1);
		if(dat_x>=0){OLED_ShowChar(16,4,' ');dat_buf=dat_x;}
		if(dat_x<0){OLED_ShowChar(16,4,'-');dat_buf=-dat_x;}
		OLED_ShowChar(24,4,dat_buf/100%10+'0');
		OLED_ShowChar(24+8,4,dat_buf/10%10+'0');
		OLED_ShowChar(24+8*2,4,dat_buf/1%10+'0');
		OLED_ShowString(64,4,"Y:",1);
		if(dat_y>=0){OLED_ShowChar(64+16,4,' ');dat_buf=dat_y;}
		if(dat_y<0){OLED_ShowChar(64+16,4,'-');dat_buf=-dat_y;}
		OLED_ShowChar(64+24,4,dat_buf/100%10+'0');
		OLED_ShowChar(64+24+8,4,dat_buf/10%10+'0');
		OLED_ShowChar(64+24+8*2,4,dat_buf/1%10+'0');
		
		OLED_ShowCHinese(0,6,2,2,1);
		OLED_ShowChar(32,6,':');
		OLED_ShowChar(32+8,6,jiaoduh/100%10+'0');
		OLED_ShowChar(32+8*2,6,jiaoduh/10%10+'0');
		OLED_ShowChar(32+8*3,6,jiaoduh/1%10+'0');
		
	}
	
	if(mode==3)
	{
		OLED_ShowCHinese(0,0,2,4,1);
		OLED_ShowChar(32,0,'1');
		
		//OLED_ShowCHinese(48,0,2,0,1);
        OLED_ShowChar(48,0,':');
        OLED_ShowChar(48+8,0,ls_buf[0]/1000%10+'0');
        OLED_ShowChar(48+8*2,0,ls_buf[0]/100%10+'0');
        OLED_ShowChar(48+8*3,0,ls_buf[0]/10%10+'0');
        OLED_ShowChar(48+8*4,0,ls_buf[0]/1%10+'0');
        OLED_ShowChar(48+8*5,0,'M');
        OLED_ShowChar(48+8*6,0,'V');
		
		display_gps();
		
		OLED_ShowString(0,2,"X:",1);
		if(ls_buf2[0]>=0){OLED_ShowChar(16,2,' ');dat_buf=ls_buf2[0];}
		if(ls_buf2[0]<0){OLED_ShowChar(16,2,'-');dat_buf=-ls_buf2[0];}
		OLED_ShowChar(24,2,dat_buf/100%10+'0');
		OLED_ShowChar(24+8,2,dat_buf/10%10+'0');
		OLED_ShowChar(24+8*2,2,dat_buf/1%10+'0');
		
		OLED_ShowString(64,2,"Y:",1);
		if(ls_buf3[0]>=0){OLED_ShowChar(64+16,2,' ');dat_buf=ls_buf3[0];}
		if(ls_buf3[0]<0){OLED_ShowChar(64+16,2,'-');dat_buf=-ls_buf3[0];}
		OLED_ShowChar(64+24,2,dat_buf/100%10+'0');
		OLED_ShowChar(64+24+8,2,dat_buf/10%10+'0');
		OLED_ShowChar(64+24+8*2,2,dat_buf/1%10+'0');
	}
	
	if(mode==4)
	{
		OLED_ShowCHinese(0,0,2,4,1);
		OLED_ShowChar(32,0,'2');
		
		//OLED_ShowCHinese(48,0,2,0,1);
        OLED_ShowChar(48,0,':');
        OLED_ShowChar(48+8,0,ls_buf[1]/1000%10+'0');
        OLED_ShowChar(48+8*2,0,ls_buf[1]/100%10+'0');
        OLED_ShowChar(48+8*3,0,ls_buf[1]/10%10+'0');
        OLED_ShowChar(48+8*4,0,ls_buf[1]/1%10+'0');
        OLED_ShowChar(48+8*5,0,'M');
        OLED_ShowChar(48+8*6,0,'V');
		display_gps();
		
		OLED_ShowString(0,2,"X:",1);
		if(ls_buf2[1]>=0){OLED_ShowChar(16,2,' ');dat_buf=ls_buf2[1];}
		if(ls_buf2[1]<0){OLED_ShowChar(16,2,'-');dat_buf=-ls_buf2[1];}
		OLED_ShowChar(24,2,dat_buf/100%10+'0');
		OLED_ShowChar(24+8,2,dat_buf/10%10+'0');
		OLED_ShowChar(24+8*2,2,dat_buf/1%10+'0');
		
		OLED_ShowString(64,2,"Y:",1);
		if(ls_buf3[1]>=0){OLED_ShowChar(64+16,2,' ');dat_buf=ls_buf3[1];}
		if(ls_buf3[1]<0){OLED_ShowChar(64+16,2,'-');dat_buf=-ls_buf3[1];}
		OLED_ShowChar(64+24,2,dat_buf/100%10+'0');
		OLED_ShowChar(64+24+8,2,dat_buf/10%10+'0');
		OLED_ShowChar(64+24+8*2,2,dat_buf/1%10+'0');
	}
	
	if(mode==5)
	{
		OLED_ShowCHinese(0,0,2,4,1);
		OLED_ShowChar(32,0,'3');
		
		//OLED_ShowCHinese(48,0,2,0,1);
        OLED_ShowChar(48,0,':');
        OLED_ShowChar(48+8,0,ls_buf[2]/1000%10+'0');
        OLED_ShowChar(48+8*2,0,ls_buf[2]/100%10+'0');
        OLED_ShowChar(48+8*3,0,ls_buf[2]/10%10+'0');
        OLED_ShowChar(48+8*4,0,ls_buf[2]/1%10+'0');
        OLED_ShowChar(48+8*5,0,'M');
        OLED_ShowChar(48+8*6,0,'V');
		display_gps();
		
		OLED_ShowString(0,2,"X:",1);
		if(ls_buf2[2]>=0){OLED_ShowChar(16,2,' ');dat_buf=ls_buf2[2];}
		if(ls_buf2[2]<0){OLED_ShowChar(16,2,'-');dat_buf=-ls_buf2[2];}
		OLED_ShowChar(24,2,dat_buf/100%10+'0');
		OLED_ShowChar(24+8,2,dat_buf/10%10+'0');
		OLED_ShowChar(24+8*2,2,dat_buf/1%10+'0');
		
		OLED_ShowString(64,2,"Y:",1);
		if(ls_buf3[2]>=0){OLED_ShowChar(64+16,2,' ');dat_buf=ls_buf3[2];}
		if(ls_buf3[2]<0){OLED_ShowChar(64+16,2,'-');dat_buf=-ls_buf3[2];}
		OLED_ShowChar(64+24,2,dat_buf/100%10+'0');
		OLED_ShowChar(64+24+8,2,dat_buf/10%10+'0');
		OLED_ShowChar(64+24+8*2,2,dat_buf/1%10+'0');
	}
	
	if(mode==6)
	{
		OLED_ShowCHinese(0,0,2,4,1);
		OLED_ShowChar(32,0,'4');
		
		//OLED_ShowCHinese(48,0,2,0,1);
        OLED_ShowChar(48,0,':');
        OLED_ShowChar(48+8,0,ls_buf[3]/1000%10+'0');
        OLED_ShowChar(48+8*2,0,ls_buf[3]/100%10+'0');
        OLED_ShowChar(48+8*3,0,ls_buf[3]/10%10+'0');
        OLED_ShowChar(48+8*4,0,ls_buf[3]/1%10+'0');
        OLED_ShowChar(48+8*5,0,'M');
        OLED_ShowChar(48+8*6,0,'V');
		display_gps();
		
		OLED_ShowString(0,2,"X:",1);
		if(ls_buf2[3]>=0){OLED_ShowChar(16,2,' ');dat_buf=ls_buf2[3];}
		if(ls_buf2[3]<0){OLED_ShowChar(16,2,'-');dat_buf=-ls_buf2[3];}
		OLED_ShowChar(24,2,dat_buf/100%10+'0');
		OLED_ShowChar(24+8,2,dat_buf/10%10+'0');
		OLED_ShowChar(24+8*2,2,dat_buf/1%10+'0');
		
		OLED_ShowString(64,2,"Y:",1);
		if(ls_buf3[3]>=0){OLED_ShowChar(64+16,2,' ');dat_buf=ls_buf3[3];}
		if(ls_buf3[3]<0){OLED_ShowChar(64+16,2,'-');dat_buf=-ls_buf3[3];}
		OLED_ShowChar(64+24,2,dat_buf/100%10+'0');
		OLED_ShowChar(64+24+8,2,dat_buf/10%10+'0');
		OLED_ShowChar(64+24+8*2,2,dat_buf/1%10+'0');
	}
	
	if(mode==7)
	{
		OLED_ShowCHinese(0,0,2,4,1);
		OLED_ShowChar(32,0,'5');
		
		//OLED_ShowCHinese(48,0,2,0,1);
        OLED_ShowChar(48,0,':');
        OLED_ShowChar(48+8,0,ls_buf[4]/1000%10+'0');
        OLED_ShowChar(48+8*2,0,ls_buf[4]/100%10+'0');
        OLED_ShowChar(48+8*3,0,ls_buf[4]/10%10+'0');
        OLED_ShowChar(48+8*4,0,ls_buf[4]/1%10+'0');
        OLED_ShowChar(48+8*5,0,'M');
        OLED_ShowChar(48+8*6,0,'V');
		display_gps();
		
		
		OLED_ShowString(0,2,"X:",1);
		if(ls_buf2[4]>=0){OLED_ShowChar(16,2,' ');dat_buf=ls_buf2[4];}
		if(ls_buf2[4]<0){OLED_ShowChar(16,2,'-');dat_buf=-ls_buf2[4];}
		OLED_ShowChar(24,2,dat_buf/100%10+'0');
		OLED_ShowChar(24+8,2,dat_buf/10%10+'0');
		OLED_ShowChar(24+8*2,2,dat_buf/1%10+'0');
		
		OLED_ShowString(64,2,"Y:",1);
		if(ls_buf3[4]>=0){OLED_ShowChar(64+16,2,' ');dat_buf=ls_buf3[4];}
		if(ls_buf3[4]<0){OLED_ShowChar(64+16,2,'-');dat_buf=-ls_buf3[4];}
		OLED_ShowChar(64+24,2,dat_buf/100%10+'0');
		OLED_ShowChar(64+24+8,2,dat_buf/10%10+'0');
		OLED_ShowChar(64+24+8*2,2,dat_buf/1%10+'0');
	}
        

}

void key()
{
	if((k1==0)&&(bz==0)){bz=1;mode++;OLED_Clear();}
	if(mode>=8){mode=0;}

	if((k2==0)&&(bz==0)&&(mode==0)){HAL_Delay(150);zhengh++;}
	if((k3==0)&&(bz==0)&&(mode==0)){HAL_Delay(150);zhengh--;}	

	
	if((k2==0)&&(bz==0)&&(mode==1)){bz=1;jiaoduh++;}
	if((k3==0)&&(bz==0)&&(mode==1)){bz=1;jiaoduh--;}
	
	if((k1==1)&&(k2==1)&&(k3==1)){bz=0;}
}

void hardler()
{
	if(adc_bit>zhengh){BELL(1);cun_bit=1;}
	if(zt==1){cun_bit=1;}
	
	if((zt==0)&&(adc_bit<=zhengh)){BELL(0);}
}

void hardler2()
{
	if(dat_x>jiaoduh){BELL(1);zt=1;}
	if(dat_x<-jiaoduh){BELL(1);zt=1;}
	 
	if(dat_y>jiaoduh){BELL(1);zt=1;}
	if(dat_y<-jiaoduh){BELL(1);zt=1;}	
	
	if((dat_x<=jiaoduh)&&(dat_x>=-jiaoduh)&&(dat_y<=jiaoduh)&&(dat_y>=-jiaoduh)){zt=0;}	
	
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if(htim == &htim3)
    {
		b++;
		if(b>=1000)
		{
			b=0;
			send_bit=1;
		}
    }
}


void send(uint8_t dat)
{
    while(__HAL_UART_GET_FLAG(&huart1,UART_FLAG_TXE)==0);
    huart1.Instance->DR=dat;
    while(__HAL_UART_GET_FLAG(&huart1,UART_FLAG_TC)==0);
}


void send_buf(uint8_t *p)
{
    while((*p)!='\0')
    {
        send(*p);
        p++;
    }
}

void send_hardler()
{
	if(send_bit==1)
	{
		send_bit=0;
		send_buf("Weigth:");
		send(adc_bit/1000%10+'0');
		send(adc_bit/100%10+'0');
		send(adc_bit/10%10+'0');
		send(adc_bit/1%10+'0');
		send('M');
		send('V');
		send_buf("\r\n");
		send_buf("X:");
		if(dat_x>=0){send(' ');dat_buf=dat_x;}
		if(dat_x<0){send('-');dat_buf=-dat_x;}
		send(dat_buf/100%10+'0');
		send(dat_buf/10%10+'0');
		send(dat_buf/1%10+'0');
		send_buf("Y:");
		if(dat_y>=0){send(' ');dat_buf=dat_y;}
		if(dat_y<0){send('-');dat_buf=-dat_y;}
		send(dat_buf/100%10+'0');
		send(dat_buf/10%10+'0');
		send(dat_buf/1%10+'0');
		send_buf("\r\n");
		send_buf(tabbuf);
	}
}

void jieshou_hardler2()
{	
	uchar i;

	if(GPSjieshou_bit2==1)
	{
		GPSjieshou_bit2=0;	
		res2=strstr((const char*)GPStab2,"$GNRMC");
		if(res2)
		{				
			if((*(res2+18)=='A')&&(*(res2+19)==','))
			{
					
				if(mode==2)
				{
					 OLED_ShowChar(0,4,*(res2+31));
					 OLED_ShowChar(8,4,':');

//					 OLED_ShowChar(8+8,4,*(res2+20));
//					 OLED_ShowChar(8+8*2,4,*(res2+21));
//					 OLED_ShowChar(8+8*3,4,*(res2+22));
//					 OLED_ShowChar(8+8*4,4,*(res2+23));

//					 OLED_ShowChar(8+8*5,4,*(res2+24));

//					 OLED_ShowChar(8+8*6,4,*(res2+25));
//					 OLED_ShowChar(8+8*7,4,*(res2+26));
//					 OLED_ShowChar(8+8*8,4,*(res2+27));
//					 OLED_ShowChar(8+8*9,4,*(res2+28));
//					 OLED_ShowChar(8+8*10,4,*(res2+29));
//					 
					 OLED_ShowChar(0,6,*(res2+45));//œ‘ ææ≠Œ≥∂»
					 OLED_ShowChar(8,6,':');

//					 OLED_ShowChar(8+8,6,*(res2+33));
//					 OLED_ShowChar(8+8*2,6,*(res2+34));
//					 OLED_ShowChar(8+8*3,6,*(res2+35));
//					 OLED_ShowChar(8+8*4,6,*(res2+36));	
//					 OLED_ShowChar(8+8*5,6,*(res2+37));	
//					 
//					 OLED_ShowChar(8+8*6,6,*(res2+38));			 

//					 OLED_ShowChar(8+8*7,6,*(res2+39));	
//					 OLED_ShowChar(8+8*8,6,*(res2+40));	
//					 OLED_ShowChar(8+8*9,6,*(res2+41));	
//					 OLED_ShowChar(8+8*10,6,*(res2+42));	
//					 OLED_ShowChar(8+8*11,6,*(res2+43));				
//				}
	 
					 bufn=(*(res2+20)-'0')*10+(*(res2+21)-'0')*1;
					 bufoutn=(*(res2+22)-'0')*1000000+(*(res2+23)-'0')*100000+(*(res2+25)-'0')*10000+(*(res2+26)-'0')*1000+(*(res2+27)-'0')*100+(*(res2+28)-'0')*10+(*(res2+29)-'0')*1;
					 bufoutn=(bufn*100000)+(bufoutn/60.0);
					 bufoutn2=bufoutn*100;
					 
					 bufe=(*(res2+33)-'0')*100+(*(res2+34)-'0')*10+(*(res2+35)-'0')*1;
					 bufoute=(*(res2+36)-'0')*1000000+(*(res2+37)-'0')*100000+(*(res2+39)-'0')*10000+(*(res2+40)-'0')*1000+(*(res2+41)-'0')*100+(*(res2+42)-'0')*10+(*(res2+43)-'0')*1;
					 bufoute=(bufe*100000)+(bufoutn/60.0);
					 bufoute2=bufoute*100;
					 
					 OLED_ShowChar(8+8,4,bufoutn2/1000000000%10+'0');
					 OLED_ShowChar(8+8*2,4,bufoutn2/100000000%10+'0');
					 OLED_ShowChar(8+8*3,4,bufoutn2/10000000%10+'0');	
					 OLED_ShowChar(8+8*4,4,'.');					 
					 OLED_ShowChar(8+8*5,4,bufoutn2/1000000%10+'0');
					 OLED_ShowChar(8+8*6,4,bufoutn2/100000%10+'0');
					 OLED_ShowChar(8+8*7,4,bufoutn2/10000%10+'0');
					 OLED_ShowChar(8+8*8,4,bufoutn2/1000%10+'0');
					 OLED_ShowChar(8+8*9,4,bufoutn2/100%10+'0');
					 OLED_ShowChar(8+8*10,4,bufoutn2/10%10+'0');
					 OLED_ShowChar(8+8*11,4,bufoutn2/1%10+'0');
					 
					 OLED_ShowChar(8+8,6,bufoute2/1000000000%10+'0');
					 OLED_ShowChar(8+8*2,6,bufoute2/100000000%10+'0');
					 OLED_ShowChar(8+8*3,6,bufoute2/10000000%10+'0');
					 OLED_ShowChar(8+8*4,6,'.');					 
					 OLED_ShowChar(8+8*5,6,bufoute2/1000000%10+'0'); 
					 OLED_ShowChar(8+8*6,6,bufoute2/100000%10+'0');
					 OLED_ShowChar(8+8*7,6,bufoute2/10000%10+'0');
					 OLED_ShowChar(8+8*8,6,bufoute2/1000%10+'0');
					 OLED_ShowChar(8+8*9,6,bufoute2/100%10+'0');
					 OLED_ShowChar(8+8*10,6,bufoute2/10%10+'0');
					 OLED_ShowChar(8+8*11,6,bufoute2/1%10+'0');
					 
				 }
				 for(i=0;i<26;i++)
				 {
					tabbuf[i]=(*(res2+20+i));
					
					
				 } 
				 
				 tabbuf2[0]=*(res2+31);
				 tabbuf2[1]=':';
				 tabbuf2[2]=bufoutn2/1000000000%10+'0';
				 tabbuf2[3]=bufoutn2/100000000%10+'0';
				 tabbuf2[4]=bufoutn2/10000000%10+'0';
				 tabbuf2[5]='.';
				 tabbuf2[6]=bufoutn2/1000000%10+'0';
				 tabbuf2[7]=bufoutn2/100000%10+'0';
				 tabbuf2[8]=bufoutn2/10000%10+'0';
				 tabbuf2[9]=bufoutn2/1000%10+'0';
				 tabbuf2[10]=bufoutn2/100%10+'0';
				 tabbuf2[11]=bufoutn2/10%10+'0';
				 tabbuf2[12]=bufoutn2/1%10+'0';
				 tabbuf2[13]=*(res2+45);
				 tabbuf2[14]=':';
				 tabbuf2[15]=bufoute2/1000000000%10+'0';
				 tabbuf2[16]=bufoute2/100000000%10+'0';
				 tabbuf2[17]=bufoute2/10000000%10+'0';
				 tabbuf2[18]='.';
				 tabbuf2[19]=bufoute2/1000000%10+'0';
				 tabbuf2[20]=bufoute2/100000%10+'0';
				 tabbuf2[21]=bufoute2/10000%10+'0';
				 tabbuf2[22]=bufoute2/1000%10+'0';
				 tabbuf2[23]=bufoute2/100%10+'0';
				 tabbuf2[24]=bufoute2/10%10+'0';
				 tabbuf2[25]=bufoute2/1%10+'0';
					 
			}
			
			res2=0;
		}
	}
}

//#include "arm_math.h"
   void FFT_Analysis(float *input) {
//       arm_rfft_fast_instance_f32 fft;
//       arm_rfft_fast_init_f32(&fft, 512); // 512?FFT
//       arm_rfft_fast_f32(&fft, input, output, 0);
   }
   
   // ?????????
void Read_Accel(float *accel) {
    uint8_t buffer[6];
//    HAL_I2C_Mem_Read(&hi2c1, MPU6050_ADDR, ACCEL_XOUT_H, 1, buffer, 6, 100);
    
    // ???16???
    int16_t ax = (buffer[0] << 8) | buffer[1];
    int16_t ay = (buffer[2] << 8) | buffer[3];
    int16_t az = (buffer[4] << 8) | buffer[5];
    
    // ???g?(±2g??,???16384 LSB/g)
    accel[0] = ax / 16384.0;
    accel[1] = ay / 16384.0;
    accel[2] = az / 16384.0;
}

// ??????????(??:X?)
void Send_Waveform(float accel_x) {
    char buffer[32];
    int length = sprintf(buffer, "%.2f\n", accel_x);
    HAL_UART_Transmit(&huart1, (uint8_t*)buffer, length, 100);
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */
  

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  MX_TIM4_Init();
  MX_USART1_UART_Init();
  MX_ADC1_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */

    OLED_Init();

    OLED_ShowString(0,0,"OKOK",1);

    zhengh=1500;

    HAL_TIM_Base_Start_IT(&htim3);
    HAL_TIM_Base_Start(&htim4);

    __HAL_UART_ENABLE_IT(&huart1,UART_IT_RXNE);
	
	__HAL_UART_ENABLE_IT(&huart2,UART_IT_RXNE);
	
	__HAL_UART_ENABLE_IT(&huart2,UART_IT_IDLE);
	
	HAL_ADC_Start(&hadc1);
	
	read_hardler();
	
	InitMPU6050();
	
	jiaoduh=60;
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
    while (1)
    {
		adc_bit=HAL_ADC_GetValue(&hadc1);
		adc_bit=adc_bit*3300/4096;
		
		dat_x=GetData(ACCEL_XOUT_H);
		dat_x/=164;
		dat_y=GetData(ACCEL_YOUT_H);
		dat_y/=164;
		dat_z=GetData(ACCEL_ZOUT_H);
		dat_z/=164;
		
		hardler2();
        xianshi();
        key();
        hardler();
		jieshou_hardler2();
		cun_hardler();
		send_hardler();
		
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the CPU, AHB and APB busses clocks 
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI_DIV2;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL16;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
  /** Initializes the CPU, AHB and APB busses clocks 
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV8;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
    /* User can add his own implementation to report the HAL error return state */

  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{ 
  /* USER CODE BEGIN 6 */
    /* User can add his own implementation to report the file name and line number,
       tex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
