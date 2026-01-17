#include "stdio.h"
#include "string.h"
#include "i2c.h"
#include "securec.h"
#include "osal_debug.h"
#include "sht20/hal_bsp_sht20.h"
#include "hal_bsp_lcd/bsp_ili9341_4line.h"
#include "pinctrl.h"
#include "gpio.h"
#include "platform_core_rom.h"
#include "soc_osal.h"
#include "app_init.h"
#include "cmsis_os2.h"
#include "common_def.h"
#include "adc.h"
#include "adc_porting.h"
#include "wifi/http.h"
#include "wifi/wifista.h"
#include "uart.h"
#include "wifi/weather.h"
#include "stdio.h"
#include "string.h"
#include "soc_osal.h"
#include "securec.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "sht20/hal_bsp_ssd1306.h"
#include "sht20/bsp_init.h"
#include "app_init.h"
#include "osal_task.h"
#include "watchdog.h"

osThreadId_t Task1_ID; // 任务1设置为低优先级任务
osThreadId_t Task2_ID; // 任务1设置为低优先级任务
osThreadId_t Timer_ID; // 定时器ID
osThreadId_t Timer2_ID; // 定时器ID
osThreadId_t MAIN_ID; //
osThreadId_t JIANK_task_ID; //
osThreadId_t weather_task_ID; //


static int time_lcd=0;
static int stime_lcd = 0;				//设置界面检测是否有按键动作
// float Temp = 0;
// float Humi = 0;

int adc_min=3700;
int adc_max=4300;

char strnum[10]="";
char character[]="";
char R_DatBuf[10]={0};
char T_DatBuf[10]={0};

char clock_disp[10]={0};
char time_disp[10]={0};
char date_disp[15]={0};
char adc_disp[10]={0};

int max = 12;		//12小时制 24小时制
int year =2025;
int month =1;
int day = 1;
int hour = 0;
int min = 0;
int sec = 0;
int seca = 0;
int daya = 0;
int week= 0;
char E_week[]="";
char APM[]="";

//暂存设置的时间
int year1 =0;
int month1 =0;
int day1 = 0;
int hour1 = 0;
int min1 = 0;
int max1 =0;
int nhour1 = 0;
int nmin1 = 0;

int set_oled=0;	//0普通面板 1时间设置面板 2闹钟设置面板
int set_num=1;		//
int O_clock = 1;	//闹钟开关  0关闭 1打开
int S_clock = 0;	//贪睡开关  0关闭 1打开
int nhour = 0;		//闹钟时间
int nmin = 0;
int Shour = 0;		//贪睡时间
int Smin = 0;
int button1_time = 0;//按键1按下时长
int button2_time = 0;//按键2按下时长
int button3_time = 0;//按键3按下时长
int button4_time = 0;//按键4按下时长

int sxTriangle;//记录设置光标位置
int INIT_S=0;//记录初始化完成

#define BUTTON1_SET		(uapi_gpio_get_val(GPIO_00)==1&&uapi_gpio_get_val(GPIO_12)==0&&uapi_gpio_get_val(GPIO_13)==0&&uapi_gpio_get_val(GPIO_14)==0)
#define BUTTON2_SET		(uapi_gpio_get_val(GPIO_00)==0&&uapi_gpio_get_val(GPIO_12)==1&&uapi_gpio_get_val(GPIO_13)==0&&uapi_gpio_get_val(GPIO_14)==0)
#define BUTTON3_SET		(uapi_gpio_get_val(GPIO_00)==0&&uapi_gpio_get_val(GPIO_12)==0&&uapi_gpio_get_val(GPIO_13)==1&&uapi_gpio_get_val(GPIO_14)==0)
#define BUTTON4_SET		(uapi_gpio_get_val(GPIO_00)==0&&uapi_gpio_get_val(GPIO_12)==0&&uapi_gpio_get_val(GPIO_13)==0&&uapi_gpio_get_val(GPIO_14)==1)
#define BUTTON1_RESET	uapi_gpio_get_val(GPIO_00)==0
#define BUTTON2_RESET	uapi_gpio_get_val(GPIO_12)==0
#define BUTTON3_RESET	uapi_gpio_get_val(GPIO_13)==0
#define BUTTON4_RESET	uapi_gpio_get_val(GPIO_14)==0

uint8_t car_mode = 0;
void main_task(void *argument)
{
    unused(argument);
    while (1) {
        SHT20_ReadData(&Temp, &Humi);
#if (DEIVER_BOARD)
        
#endif
		oled_show();
        uapi_gpio_toggle(GPIO_13);
        osal_msleep(300);
    }
}
void recv_task(void *argument)
{
    unused(argument);
    while (1) {
        if (uart2_recv.recv_flag) {
            recv_uart_hex();
        }
        osal_msleep(2);
    }
}



/* 外设初始化 */
void my_peripheral_init(void)
{
    user_led_init();
    user_beep_init();
    SSD1306_Init(); // OLED 显示屏初始化
    SSD1306_CLS();  // 清屏
	SSD1306_OFF();
#if (DEIVER_BOARD)
#endif
    uapi_watchdog_disable();
    app_uart_init_config();
}

void timer1_callback(void *argument)
{
    unused(argument);
    time_lcd++;
}

void SysTick_Delay_ms(float ms)
{
	ms*=0.1;
	osDelay(ms);
}

void clock_dis(void)		//闹钟数据处理转为字符串
{
	clock_disp[0]=nhour/10 + 0x30 ;
	clock_disp[1]=nhour%10 + 0x30 ;
	if (max==12&&nhour>12){
		clock_disp[0] = (nhour-12)/10 + 0x30;
		clock_disp[1] = (nhour-12)%10 + 0x30;
	}
	clock_disp[2]=':';
	clock_disp[3]=nmin/10 + 0x30 ;
	clock_disp[4]=nmin%10 + 0x30 ;
	clock_disp[5]='\0';
}

void time_dis(void)		//时间数据处理转为字符串
{
	time_disp[0] = hour/10 + 0x30;
	time_disp[1] = hour%10 + 0x30;
	if (max==12&&hour>12){
		time_disp[0] = (hour-12)/10 + 0x30;
		time_disp[1] = (hour-12)%10 + 0x30;
	}
	time_disp[2]=':';
	time_disp[3]=min/10 + 0x30 ;
	time_disp[4]=min%10 + 0x30 ;
	time_disp[5]=':';
	time_disp[6]=sec/10 + 0x30 ;
	time_disp[7]=sec%10 + 0x30 ;
	time_disp[8]='\0';
	
	date_disp[0]=year/1000+ 0x30;
	date_disp[1]=(year%1000)/100+ 0x30;
	date_disp[2]=(year%100)/10+ 0x30;
	date_disp[3]=year%10+ 0x30;
	date_disp[4]='/';
	date_disp[5]=month/10 + 0x30 ;
	date_disp[6]=month%10 + 0x30 ;
	date_disp[7]='/';
	date_disp[8]=day/10 + 0x30 ;
	date_disp[9]=day%10 + 0x30 ;
    date_disp[10]='\0';
}

void dat_dis(void)	//温湿度数据处理转为字符串
{
	Temp*=100;
    T_DatBuf[0]='T';
    T_DatBuf[1]=':';
	T_DatBuf[2]= Temp/1000 + 0x30;
	T_DatBuf[3]= ((int)Temp%1000)/100 + 0x30;
	T_DatBuf[4]= '.';
	T_DatBuf[5]= ((int)Temp%100)/10 + 0x30;
	T_DatBuf[6]= (int)Temp%10 + 0x30;
    T_DatBuf[7]='C';
    T_DatBuf[8]='\0';
	
	Humi*=100;
    R_DatBuf[0]='R';
    R_DatBuf[1]=':';
	R_DatBuf[2]= Humi/1000 + 0x30;
	R_DatBuf[3]= ((int)Humi%1000)/100 + 0x30;
	R_DatBuf[4]= '.';
	R_DatBuf[5]= ((int)Humi%100)/10 + 0x30;
	R_DatBuf[6]= (int)Humi%10 + 0x30;
    R_DatBuf[7]='%';
    R_DatBuf[8]='\0';
}

void icon_set(void)		//底部图标
{
	if(set_oled==1){
		strcpy(character, "<");
		// LCD_ShowString(0, 24, strlen(character), 24, (uint8_t *)character);
	}else if(set_oled==2){
		strcpy(character, ">");
		// LCD_ShowString(0, 24, strlen(character), 24, (uint8_t *)character);
	}
	
	strcpy(character, "-");
	// LCD_ShowString(0, 24, strlen(character), 24, (uint8_t *)character);
	
	strcpy(character, "+");
	// LCD_ShowString(0, 24, strlen(character), 24, (uint8_t *)character);
	
	if(set_oled==1){
		strcpy(character, ">");
		// LCD_ShowString(0, 24, strlen(character), 24, (uint8_t *)iccharacteron);
	}
}

void timewifiset(void)	//联网时间校准
{
	year=(dateset_Id[0]-'0')*1000+(dateset_Id[1]-'0')*100+(dateset_Id[2]-'0')*10+(dateset_Id[3]-'0');
	if(dateset_Id[6]=='/'){
		month=(dateset_Id[5]-'0');
		if(dateset_Id[8]=='\0'){
			day=(dateset_Id[7]-'0');
		}else{
			day=(dateset_Id[7]-'0')*10+dateset_Id[8]-'0';
		}
	}else{
		month=(dateset_Id[5]-'0')*10+dateset_Id[6]-'0';
		if(dateset_Id[9]=='\0'){
			day=(dateset_Id[8]-'0');
		}else{
			day=(dateset_Id[8]-'0')*10+dateset_Id[9]-'0';
		}
	}
	if(timeres_Id[1]==':'){
		hour=timeres_Id[0]-'0';
		min=(timeres_Id[2]-'0')*10+timeres_Id[3]-'0';
		sec=(timeres_Id[5]-'0')*10+timeres_Id[6]-'0';
	}else{
		hour=(timeres_Id[0]-'0')*10+timeres_Id[1]-'0';
		min=(timeres_Id[3]-'0')*10+timeres_Id[4]-'0';
		sec=(timeres_Id[6]-'0')*10+timeres_Id[7]-'0';
	}
}

int yeara(int a)		//计算平年、闰年
{
    unused(a);
	if (year%4==0&&year%100!=0){
		return 1;
	}else if(year%400==0){
		return 1;
	}else{
		return 0;
	}
}

void cmonth(void) //如果日期超过该月最大日期，则修改
{
	switch (month){ 
	case 4:  
	case 6:  
	case 9:  
	case 11:  
		if (day>=31){
			day=30;
		}
	break;
	case 2:
		if (yeara(year)){
			if (day>=30){
				day=29;
			}
		}else{
			if (day>=29){
				day=28;
			}
		}
	break;
	}
}

void time_sub(void)		//时间设置减一
{
	switch (set_num){
	case 1:
		year--;
	break;
	case 2:
		month--;
		cmonth();
		if(month<1){
			month=12;
		}
	break;
	case 3:
		day--;
		switch (month) {
		case 1:  
		case 3:  
		case 5:  
		case 7:  
		case 8:  
		case 10:  
		case 12:  
			if(day<1){
				day=31;
			}
		break;  
		case 4:  
		case 6:  
		case 9:  
		case 11:  
			if(day<1){
				day=30;
			}
		break;
		case 2:
			if (yeara(year)){
				if(day<1){
					day=29;
				}
			}else{
				if(day<1){
					day=28;
				}
			}
		break;
		}
	break;
	case 4:
		if(hour==0){
			hour=23;
		}else{
			hour--;
		}
		if (max==12){
			if (hour>12){
				strcpy(APM, "PM");
			}else{
				strcpy(APM, "AM");
			}
			//_HW_FillFrame(0,0,0,0,WHITE);
			//LCD_ShowString(4,0,strlen(APM),24,(uint8_t *)APM);
		}
	break;
	case 5:
		min--;
		if(min>=60){
			min=59;
		}
	break;
	}
	time_dis();
	time_disp[5]='\0';
	if(set_num<=3){
		// LCD_ShowString(0, 24, strlen(date_disp), 24, (uint8_t *)date_disp);
	}else{
		// LCD_ShowString(0, 24, strlen(time_disp), 24, (uint8_t *)time_disp);
	}
	stime_lcd=time_lcd;
}

void time_add(void)		//时间设置加一
{
	switch (set_num){
	case 1:
		year++;
	break;
	case 2:
		month++;
		cmonth();
		if(month>=13){
			month=1;
		}
	break;
	case 3:
		day++;
		switch (month) {
		case 1:  
		case 3:  
		case 5:  
		case 7:  
		case 8:  
		case 10:  
		case 12:  
			if (day>=32){
				day=1;
			}
		break;  
		case 4:  
		case 6:  
		case 9:  
		case 11:  
			if (day>=31){
				day=1;
			}
		break;
		case 2:
			if (yeara(year)){
				if (day>=30){
					day=1;
				}
			}else{
				if (day>=29){
					day=1;
				}
			}
		break;
		}
	break;
	case 4:
		hour++;
		if(hour>=24){
			hour=0;
		}
		if (max==12){
			if (hour>12){
				strcpy(APM, "PM");
			}else{
				strcpy(APM, "AM");
			}
			//_HW_FillFrame(0,0,0,0,WHITE);
			//LCD_ShowString(4,0,strlen(APM),24,(uint8_t *)APM);
		}
	break;
	case 5:
		min++;
		if(min>=60){
			min=0;
		}
	break;
	}
	time_dis();
	time_disp[5]='\0';
	if(set_num<=3){
		// LCD_ShowString(0, 24, strlen(date_disp), 24, (uint8_t *)date_disp);
	}else{
		// LCD_ShowString(0, 24, strlen(time_disp), 24, (uint8_t *)time_disp);
	}
	stime_lcd=time_lcd;
}

void clock_sub(void)		//闹钟设置减一
{
	switch (set_num){
	case 1:
		nhour--;
		if(nhour>=24){
			nhour=23;
		}
		if (max==12){
			if (hour>12){
				strcpy(APM, "PM");
			}else{
				strcpy(APM, "AM");
			}
			//_HW_FillFrame(0,0,0,0,WHITE);
			//LCD_ShowString(4,0,strlen(APM),24,(uint8_t *)APM);
		}
	break;
	case 2:
		nmin--;
		if(nmin>=60){
			nmin=59;
		}
	break;
	}
	clock_dis();
	// LCD_ShowString(0, 24, strlen(clock_disp), 24, (uint8_t *)clock_disp);
	stime_lcd=time_lcd;
}

void clock_add(void)		//闹钟设置加一
{
	switch (set_num){
	case 1:
		nhour++;
		if(nhour>=24){
			nhour=0;
		}
		if (max==12){
			if (hour>12){
				strcpy(APM, "PM");
			}else{
				strcpy(APM, "AM");
			}
			//_HW_FillFrame(0,0,0,0,WHITE);
			//LCD_ShowString(4,0,strlen(APM),24,(uint8_t *)APM);
		}
	break;
	case 2:
		nmin++;
		if(nmin>=60){
			nmin=0;
		}
	break;
	}
	clock_dis();
	// LCD_ShowString(0, 24, strlen(clock_disp), 24, (uint8_t *)clock_disp);
	stime_lcd=time_lcd;
}

void Travel_time(void)		//走时部分
{
	sec+=1;
	if (sec>=60){
		min+=sec/60;
		sec%=60;
		if(O_clock==1&&S_clock!=1){
			Smin=nmin;
		}
		if (min>=60){
			hour+=min/60;
			min%=60;
			if (hour>=24){
				hour=0;
				day+=1;
				timewifiset();//每日凌晨校准时间
				sec+=1;//补齐校准延迟
				switch (month) {
				case 1:  
				case 3:  
				case 5:  
				case 7:  
				case 8:  
				case 10:  
				case 12:  
					if (day>=32){
						day=1;
						month+=1;
					}
				break;  
				case 4:  
				case 6:  
				case 9:  
				case 11:  
					if (day>=31){
						day=1;
						month+=1;
					}
				break;
				case 2:
					if (yeara(year)){
						if (day>=30){
							day=1;
							month+=1;
						}
					}else{
						if (day>=29){
							day=1;
							month+=1;
						}
					}
				break;
				}
				if (month>=13){
					month=1;
					year+=1;
				}
			}
		}
	}
}

static void BUZZER_GPIO_Init(void)
{
    // 配置引脚为普通GPIO模式
    uapi_pin_set_mode(GPIO_10, HAL_PIO_FUNC_GPIO);
    // 配置GPIO为输出模式 低电平
    uapi_gpio_set_dir(GPIO_10, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(GPIO_10, GPIO_LEVEL_LOW);
}

static void BUZZER_Rang(void)
{
    uapi_gpio_toggle(GPIO_10);
    osDelay(6);
    uapi_gpio_toggle(GPIO_10);
    osDelay(6);
}

void adc_callback(uint8_t ch, uint32_t *buffer, uint32_t length, bool *next) 
{ 
    // 不使用next指针
    UNUSED(next);
    UNUSED(length);
	int adc =buffer[0]*2;
	if(adc>(adc_max+40)){
		adc_max=buffer[0];
	}else if(adc<adc_min-40){
		adc_min=buffer[0];
	}

	adc=(adc-(adc_min-40))/((adc_max+40)-(adc_min-40));
    // 打印通道号和电压值
    printf("channel: %d, voltage: %dmv\n", ch, adc);
	if(adc==100){
		adc_disp[0]=adc/100+ 0x30;
		adc_disp[1]=(adc%100)/10+ 0x30;
		adc_disp[2]=adc%10+ 0x30;
		adc_disp[3]='\0';
	}else{
		adc_disp[0]=adc/10+ 0x30;
		adc_disp[1]=adc%10+ 0x30;
		adc_disp[2]='\0';
	}
	LCD_ShowString(160,30,strlen(adc_disp),24,(uint8_t *)adc_disp);
}

int cweek(void)		//计算星期
{
	uint32_t a,b,days=0;
	if(year>0){
		if(year%100!=0&&year<2000){//计算上一个世纪年至2000年总天数
		a=(year-2000)/100-1;
		}else{
			a=(year-2000)/100;
		}
		b=a/4;//计算上一个世纪年至2000年的世纪年里闰年的数量
		a=a-b;//世纪年里平年的数量
		b*=36525;//计算闰年总天数
		a*=36524;//平年总数
		days=a+b;
		a=year/100;
		b=a*100;
		a=year-b-1;
		if(year%100!=0&&a%4==0){//计算世纪年至今年上一年的闰年的数量
			b=a/4+1;
		}else{
			b=a/4;
		}
		a=a-b+1;//平年的数量
		b*=366;//计算闰年总天数 
		a*=365;//平年总天数 
		days=a+b+days;//不含今年的总天数 
		if (month >= 2) {//不含本月的总天数 
			if (year % 4 == 0&&year % 100 != 0) {
				days += 29;
			}else if(year % 400 == 0){
				days += 29;
			}else {
				days += 28;
			}
		}
		switch (month) {
		case 1:
			break;
		case 2:
			days += 31;
			break;
		case 3:
			days += 31;
			break;
		case 4:
			days += 31*2;
			break;
		case 5:
			days += 31 * 2;
			days += 30;
			break;
		case 6:
			days += 31 *3;
			days += 30;
			break;
		case 7:
			days += 31 *3;
			days += 30 *2;
			break;
		case 8:
			days += 31 *4;
			days += 30 *2;
			break;
		case 9:
			days += 31 *5;
			days += 30 *2;
			break;
		case 10:
			days += 31 *5;
			days += 30 *3;
			break;
		case 11:
			days += 31 *6;
			days += 30 *3;
			break;
		case 12:
			days += 31 *6;
			days += 30 *4;
			break;
		}
		days+=day+4;//总天数 
		days%=7;
	}
	else{
		days=8;
	}
	return days;
}

static void button1_callback(pin_t pin, uintptr_t param)	//12、24小时制转换
{
    UNUSED(pin);
    UNUSED(param);
	if(INIT_S==1){
		osal_printk("Button1 pressed.\r\n");
		if(set_oled==0&&button1_time<5){	//因按键下降沿中断检测，会在退出闹钟设置时翻转12/24小时制，所以检测第一次松按键不触发
			if(max==12){
				max=24;
				time_dis();
				//_HW_FillFrame(4,0,24,24,WHITE);
				// LCD_ShowString(0, 24, strlen(time_disp[0]), 24, (uint8_t *)time_disp[0]);
				// LCD_ShowString(0, 24, strlen(time_disp[1]), 24, (uint8_t *)time_disp[1]);
			}else{
				max=12;
				if (hour>12){
					time_dis();
					strcpy(APM, "PM");
					//_HW_FillFrame(0,0,0,0,WHITE)
					// LCD_ShowString(0, 24, strlen(time_disp[0]), 24, (uint8_t *)time_disp[0]);
					// LCD_ShowString(0, 24, strlen(time_disp[1]), 24, (uint8_t *)time_disp[1]);
				}else{
					strcpy(APM, "AM");
				}
				//LCD_ShowString(4,0,strlen(APM),24,(uint8_t *)APM);
			}
		}else{
			button1_time=0;
		}
	}
}

static void button2_callback(pin_t pin, uintptr_t param)	//闹钟没响时：打开、关闭闹钟    闹钟响时：贪睡
{
    UNUSED(pin);
    UNUSED(param);
	if(INIT_S==1){
		osal_printk("Button2 pressed.\r\n");
		if(set_oled==0&&(O_clock != 1||hour != Shour||min != Smin)){
			if(O_clock==0){
				O_clock=1;
				Smin=70;
				// LCD_DrawPicture(160,0,184,24, (uint8_t *)gImage_clock);
			}else{
				O_clock=0;
				//_HW_FillFrame(43,0,24,24,WHITE);
			}
		}else if(set_oled==0&&O_clock == 1&&hour == Shour&&min == Smin){
			S_clock=1;
			// LCD_DrawPicture(160,0,184,24, (uint8_t *)gImage_sleep);
			Smin+=5;
			if (Smin>=60){
				Smin%=60;
				Shour+=1;
				if(Shour>=24){
					Shour=0;
				}
			}
		}
	}
}

static void button3_callback(pin_t pin, uintptr_t param)
{
    UNUSED(pin);
    UNUSED(param);
	if(INIT_S==1){
    	osal_printk("Button3 pressed.\r\n");
	}
}

static void button4_callback(pin_t pin, uintptr_t param)
{
    UNUSED(pin);
    UNUSED(param);
	if(INIT_S==1){
    	osal_printk("Button4 pressed.\r\n");
	}
}

void BUTTON_Init(void)
{
	uapi_pin_set_mode(GPIO_00, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_pull(GPIO_00, PIN_PULL_TYPE_DOWN);
    uapi_gpio_set_dir(GPIO_00, GPIO_DIRECTION_INPUT);    
    uapi_gpio_register_isr_func(GPIO_00, GPIO_INTERRUPT_FALLING_EDGE, button1_callback);

	uapi_pin_set_mode(GPIO_12, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_pull(GPIO_12, PIN_PULL_TYPE_DOWN);
    uapi_gpio_set_dir(GPIO_12, GPIO_DIRECTION_INPUT);    
    uapi_gpio_register_isr_func(GPIO_12, GPIO_INTERRUPT_FALLING_EDGE, button2_callback);

	uapi_pin_set_mode(GPIO_13, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_pull(GPIO_13, PIN_PULL_TYPE_DOWN);
    uapi_gpio_set_dir(GPIO_13, GPIO_DIRECTION_INPUT);    
    uapi_gpio_register_isr_func(GPIO_13, GPIO_INTERRUPT_FALLING_EDGE, button3_callback);

	uapi_pin_set_mode(GPIO_14, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_pull(GPIO_14, PIN_PULL_TYPE_DOWN);
    uapi_gpio_set_dir(GPIO_14, GPIO_DIRECTION_INPUT);    
    uapi_gpio_register_isr_func(GPIO_14, GPIO_INTERRUPT_FALLING_EDGE, button4_callback);

	osDelay(500);
	INIT_S=1;
}

void timer2_callback(void *argument)
{
    unused(argument);
    if (set_oled==0&&O_clock == 1&&hour == Shour&&min == Smin&&INIT_S==1) {
		if (sec < 10) {
		//每秒拉低一次蜂鸣器电平
			BUZZER_Rang();
			//_HW_FillFrame(96,37,16,32,WHITE);		//分、秒之间的冒号闪烁效果
		}else if (sec >= 10 && sec < 20) {
			//每秒拉低两次蜂鸣器电平
			for(int i=0;i<2;i++){
				BUZZER_Rang();
			}
			//_HW_FillFrame(96,37,16,32,WHITE);		//分、秒之间的冒号闪烁效果
		}else if (sec >= 20&& sec < 30) {
			//每秒拉低四次蜂鸣器电平
			for(int i=0;i<4;i++){
				BUZZER_Rang();
			}
			//_HW_FillFrame(96,37,16,32,WHITE);		//分、秒之间的冒号闪烁效果
		}else if (sec >= 30) {
			//每秒拉低八次蜂鸣器电平
			for(int i=0;i<4;i++){
				BUZZER_Rang();
			}
			//_HW_FillFrame(96,37,16,32,WHITE);		//分、秒之间的冒号闪烁效果
			for(int i=0;i<4;i++){
				BUZZER_Rang();
			}
		}
	}
	printf("O_clock=%d,hour=%d,Shour=%d,min=%d,Smin=%d,seca=%d,sec=%d\r\n",O_clock,hour,Shour,min,Smin,seca,sec);
}

void MAIN(void)
{
    app_spi_init_pin(); // 初始化
    app_spi_master_init_config();
    ILI9341_Init();
	LCD_DrawPicture(0,0,320,24, (uint8_t *)gImage_open);
	BUZZER_GPIO_Init();
    BUZZER_Rang();
	uapi_adc_init(ADC_CLOCK_500KHZ);
    uapi_adc_power_en(AFE_SCAN_MODE_MAX_NUM, true);
    adc_scan_config_t config = {
        .type = 0,
        .freq = 1,
    };
	BUTTON_Init();
    SHT20_Init();
	timewifiset();
	time_lcd=90;
    while (1) {
        //0普通面板
		if(set_oled==0)
		{
			CHANGE_POINT_COLOR(BLACK);
			if (max==12){
				if (hour>12){
					strcpy(APM, "PM");
				}else{
					strcpy(APM, "AM");
				}
				//_HW_FillFrame(4,0,24,24,WHITE);
				LCD_ShowString(4,0,strlen(APM),24,(uint8_t *)APM);
			}
			if(O_clock==1){
				LCD_DrawPicture(160,0,184,24, (uint8_t *)gImage_clock);
			}else if(S_clock==1){
				LCD_DrawPicture(160,0,184,24, (uint8_t *)gImage_sleep);
			}
			if(week<8&&daya!=day){	//日期变化时更改星期
				daya=day;
				week++;
				if (week==7){
					week=0;
				}
				switch (week) {
				case 0:
					strcpy(E_week, "Mon");
				break;
				case 1:  
					strcpy(E_week, "Tue");
				break;
				case 2:  
					strcpy(E_week, "Wed");
				break;
				case 3:  
					strcpy(E_week, "Thu");
				break;
				case 4:  
					strcpy(E_week, "Fri");
				break;
				case 5: 
					strcpy(E_week, "Sat"); 
				break;
				case 6:  
					strcpy(E_week, "Sun");
				break;
				}
				//ILI9341_Clear(WHITE);
			}
			LCD_ShowString(83,0,strlen(E_week),24,(uint8_t *)E_week);

			if(time_lcd>=100){
				time_lcd-=100;
				Travel_time();
				time_dis();
				ILI9341_Clear(WHITE);
				LCD_ShowString(0, 24, strlen(time_disp), 24, (uint8_t *)time_disp);
				LCD_ShowString(0, 48, strlen(date_disp), 24, (uint8_t *)date_disp);
				printf("\n%d-%d-%d,%d:%d:%d\n",year,month,day,hour,min,sec);
				
				//电池电量显示
				uapi_adc_auto_scan_ch_enable(ADC_CHANNEL_1, config, adc_callback);
       			uapi_adc_auto_scan_ch_disable(ADC_CHANNEL_1);

				//温湿度显示
				SHT20_ReadData(&Temp, &Humi);
				printf("temperature = %d  humidity = %d\r\n", (int)Temp, (int)Humi);
				dat_dis();
				if(Temp>3000){			//温度大于30度时红色显示、小于18度时蓝色显示	
					CHANGE_POINT_COLOR(RED);
				}else if(Temp<1800){
					CHANGE_POINT_COLOR(BLUE);
				}
				LCD_ShowString(4,110,strlen(T_DatBuf),24,(uint8_t *)T_DatBuf);
				CHANGE_POINT_COLOR(BLACK);

				if(Humi<4000||Humi>6500){		//湿度小于40%或大于65%时红色显示
					CHANGE_POINT_COLOR(RED);
				}
				LCD_ShowString(92,110,strlen(R_DatBuf),24,(uint8_t *)R_DatBuf);
				CHANGE_POINT_COLOR(BLACK);
				
				// LCD_ShowString(4,200,strlen(cpubset_Id),24,(uint8_t *)cpubset_Id);
				// LCD_ShowString(4,200,strlen(cpumset_Id),24,(uint8_t *)cpumset_Id);
				// LCD_ShowString(4,200,strlen(cpucset_Id),24,(uint8_t *)cpucset_Id);
				// LCD_ShowString(4,200,strlen(cpuwset_Id),24,(uint8_t *)cpuwset_Id);
				// LCD_ShowString(4,200,strlen(gpubset_Id),24,(uint8_t *)gpubset_Id);
				// LCD_ShowString(4,200,strlen(gpumset_Id),24,(uint8_t *)gpumset_Id);
				// LCD_ShowString(4,170,strlen(gpucset_Id),24,(uint8_t *)gpucset_Id);
				// LCD_ShowString(4,200,strlen(gpuwset_Id),24,(uint8_t *)gpuwset_Id);

				if (BUTTON1_SET){	//判断闹钟设置按键是否按下
					if(button1_time==2){
						set_oled=2;
						//LCD_Fill(0,0,LCD_W,LCD_H,WHITE);
						clock_dis();
						//LCD_ShowString(40,37,clock_disp,BLACK,WHITE,32,0);
						if (max==12){
							if (hour>12){
								strcpy(APM, "PM");
							}else{
								strcpy(APM, "AM");
							}
							//LCD_Fill(0,0,LCD_W,LCD_H,WHITE);
							LCD_ShowString(4,0,strlen(APM),24,(uint8_t *)APM);
						}
						stime_lcd=0;
						nhour1=nhour;
						nmin1=nmin;
						max1=max;
					}else{
						button1_time+=1;
					}
				}else if (BUTTON1_RESET&&button1_time!=0){
					button1_time=0;
				}
				
				if (BUTTON2_SET){	//判断贪睡按键是否按下
					if(button2_time==2){
						button2_time=0;
						if ((O_clock == 1&&hour == Shour&&min == Smin)||S_clock==1) {	//判断是否启动闹钟
							//LCD_ShowPicture(43,0,24,24,gImage_clock);
							Smin=70;
							S_clock=0;
						}
					}else{
						button2_time+=1;
					}
				}else if (BUTTON2_RESET&&button2_time!=0){
					button2_time=0;
				}
				
				if (BUTTON3_SET){	//
					if(button3_time==2){
						button3_time=0;
						//set_oled=3;
					}else{
						button3_time+=1;
					}
				}else if (BUTTON3_RESET&&button3_time!=0){
					button3_time=0;
				}
				
				if (BUTTON4_SET){	//判断时间设置按键是否按下
					if(button4_time==2){
						set_oled=1;
						ILI9341_Clear(WHITE);
						dat_dis();
						// LCD_ShowString(0, 24, strlen(date_disp), 24, (uint8_t *)date_disp);
						stime_lcd=0;
						year1=year;
						month1=month;
						day1=day;
						hour1=hour;
						min1=min;
					}else{
						button4_time++;
					}
				}else if (BUTTON4_RESET&&button4_time!=0){
					button4_time=0;
				}
			}
		}
		
		//1时间设置面板
		else if(set_oled==1)		
		{
			// strcpy(character, "时间设置");
			// LCD_ShowString(0, 24, strlen(character), 24, (uint8_t *)character);
			icon_set();
			switch (set_num){
			case 1:
				sxTriangle = 16;
			break;
			case 2:
				sxTriangle = 80;
			break;
			case 3:
				sxTriangle = 128;
			break;
			case 4:
				sxTriangle = 40;
			break;
			case 5:
				sxTriangle = 88;
			break;
			}
			//LCD_ShowPicture(sxTriangle,65,32,5,gImage_line);
			
			if(button4_time==0&&BUTTON4_SET){	//下一个、确认	//判断刚刚按键4是否松开
				set_num++;
				//LCD_ShowPicture(sxTriangle,65,32,5,gImage_white);
				if(set_num==6){
					set_num=1;
					set_oled=0;
					stime_lcd=1234;
				}else if(set_num==4){
					//ILI9341_Clear(gImage_white);
					icon_set();
					time_dis();
					time_disp[5]='\0';
					//LCD_ShowString(0, 24, strlen(time_disp), 24, (uint8_t *)time_disp);
				}
				button4_time=1;				//记录未松开按键4
			}else if(button4_time!=0&&BUTTON4_RESET){
				button4_time=0;			//记录已松开按键4
			}
			
			if(BUTTON1_SET&&button1_time==0){		//上一个、返回	//判断刚刚按键1是否松开
				set_num--;
				//LCD_ShowPicture(sxTriangle,65,32,5,gImage_white);
				if(set_num==3){
					//ILI9341_Clear(WHITE);
					icon_set();
					time_dis();
					//LCD_ShowString(0, 24, strlen(time_disp), 24, (uint8_t *)time_disp);
				}
				if(set_num==0){
					set_oled=0;
					stime_lcd=0;
				}
				button1_time=1;				//记录未松开按键1
			}else if(button1_time!=0&&BUTTON1_RESET){
				button1_time=0;				//记录已松开按键1
			}
			
			while (BUTTON2_SET){		//当前数减一
				if(button2_time>=20){
					time_sub();
					SysTick_Delay_ms(120);
				}else{
					SysTick_Delay_ms(5);
					button2_time++;
				}
			}
			if(BUTTON2_RESET&&button2_time<200&&button2_time>0){
				time_sub();
			}
			button2_time=0;
			
			while (BUTTON3_SET){		//当前数加一
				if(button3_time>=20){
					time_add();
					SysTick_Delay_ms(120);
				}else{
					SysTick_Delay_ms(5);
					button3_time++;
				}
			}
			if(BUTTON3_RESET&&button3_time<200&&button3_time>0){
				time_add();
			}
			button3_time=0;
			
			if(time_lcd-stime_lcd>=100000){
				set_oled=0;
				stime_lcd=0;
			}
			if(set_oled!=1){
				if(stime_lcd!=1234){
					year=year1;
					month=month1;
					day=day1;
					hour=hour1;
					min=min1;
					sec+=time_lcd/100-1;
					Travel_time();
					time_lcd=time_lcd%100;
				}else{
					sec=0;
					time_lcd=0;
					stime_lcd=0;
					daya=0;
					week= cweek();
				}
				Smin=70;
				//ILI9341_Clear(WHITE);
			}
		}
		
		//2闹钟设置面板
		else if(set_oled==2)		
		{
			// strcpy(character, "闹钟设置");
			// LCD_ShowString(0, 24, strlen(character), 24, (uint8_t *)character);
			icon_set();
			switch (set_num){
			case 1:
				//LCD_ShowPicture(40,70,32,5,gImage_line);
			break;
			case 2:
				//LCD_ShowPicture(88,70,32,5,gImage_line);
			break;
			}
			
			if (BUTTON1_SET&&button1_time==0){		//下一个、确认  //判断刚刚按键1是否松开
				button1_time=5;				//记录未松开按键1
				set_num++;
				stime_lcd=time_lcd;
				if(set_num==3){
					set_num=1;
					set_oled=0;
					stime_lcd=1234;			//手动保存退出
				}else{
					// LCD_ShowPicture(40,70,32,5,gImage_white);
				}
			}else if (BUTTON1_RESET){
				button1_time=0;					//记录已松开按键1
			}
			
			while (BUTTON2_SET){		//当前数减一
				if(button2_time>=20){	//长按一秒连续减一
					clock_sub();
					SysTick_Delay_ms(120);
				}else{
					SysTick_Delay_ms(5);
					button2_time++;
					
				}
			}
			if(BUTTON2_RESET&&button2_time<200&&button2_time>0){
				clock_sub();
			}
			button2_time=0;
			
			while (BUTTON3_SET){	//当前数加一
				if(button3_time>=20){		//长按一秒连续加一
					clock_add();
					SysTick_Delay_ms(120);
				}else{
					SysTick_Delay_ms(5);
					button3_time++;
				}
			}
			if(BUTTON3_RESET&&button3_time<200&&button3_time>0){
				clock_add();
			}
			button3_time=0;
			
			//100秒无动作自动返回
			if(time_lcd-stime_lcd>=100000){
				stime_lcd=0;
				set_oled=0;
			}
			
			//返回0界面
			if(set_oled!=2){
				if(stime_lcd!=1234){//判断是否为手动保存退出
					nhour=nhour1;
					nmin=nmin1;
				}else{
					O_clock=1;
				}
				//ILI9341_Clear(WHITE);
				Shour=nhour;
				Smin=70;
				sec+=time_lcd/100-1;
				Travel_time();
				time_lcd=time_lcd%100;
				daya=0;
				week= cweek();
			}
		}
    }
}

static int JIANK_task(const char *arg)
{
    unused(arg);
    // 连接到WiFi
    wifi_connect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD);
	// 发送HTTP GET请求获取电脑性能数据
    http_CGRD_get(NULL);
    return 0;
}

static int weather_task(const char *arg)
{
    unused(arg);
	//等待wifi连接
	osDelay(1000);
    // 发送HTTP GET请求获取天气
    http_client_get(NULL);
    return 0;
}



static void base_table_demo(void)
{
     printf("Enter voicecar_demo()!\r\n");
    my_peripheral_init();
    osThreadAttr_t attr;
    attr.name = "Task1";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 0x1000;
    attr.priority = osPriorityNormal;

    Task1_ID = osThreadNew((osThreadFunc_t)main_task, NULL, &attr);
    if (Task1_ID != NULL) {
        printf("ID = %d, Create Task1_ID is OK!\r\n", Task1_ID);
    }
    Task2_ID = osThreadNew((osThreadFunc_t)recv_task, NULL, &attr);
    if (Task1_ID != NULL) {
        printf("ID = %d, Create Task2_ID is OK!\r\n", Task2_ID);
    }

	Timer_ID = osTimerNew(timer1_callback, osTimerPeriodic, NULL, NULL); // 创建定时器
    if (Timer_ID != NULL) {
        printf("ID = %d, Create Timer_ID is OK!\n", Timer_ID);
        osStatus_t timerStatus =
            osTimerStart(Timer_ID, 1U); // 开始定时器， 并赋予定时器的定时值（在ws63中，1U=10ms，100U=1S）
        if (timerStatus != osOK) {
            printf("timer is not startRun !\n");
        }
    }

	Timer2_ID = osTimerNew(timer2_callback, osTimerPeriodic, NULL, NULL); // 创建定时器
    if (Timer2_ID != NULL) {
        printf("ID = %d, Create Timer2_ID is OK!\n", Timer2_ID);
        osStatus_t timerStatus =
            osTimerStart(Timer2_ID, 100U); // 开始定时器， 并赋予定时器的定时值（在ws63中，1U=10ms，100U=1S）
        if (timerStatus != osOK) {
            printf("timer is not startRun !\n");
        }
    }

    // MAIN_ID = osThreadNew((osThreadFunc_t)MAIN, NULL, &attr);
    // if (MAIN_ID != NULL) {
    //     printf("ID = %d, Create MAIN_ID is OK!\r\n", MAIN_ID);
    // }

	weather_task_ID = osThreadNew((osThreadFunc_t)weather_task, NULL, &attr);
    if (weather_task_ID != NULL) {
        printf("ID = %d, Create weather_task_ID is OK!\r\n", weather_task_ID);
    }

	JIANK_task_ID = osThreadNew((osThreadFunc_t)JIANK_task, NULL, &attr);
    if (JIANK_task_ID != NULL) {
        printf("ID = %d, Create JIANK_task_ID is OK!\r\n", JIANK_task_ID);
    }
	
}

app_run(base_table_demo);