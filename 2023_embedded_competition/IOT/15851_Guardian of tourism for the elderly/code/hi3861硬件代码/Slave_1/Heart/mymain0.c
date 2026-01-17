/*************************************************************************************
STM32F103-30102:
	VCC<->3.3V
	GND<->GND
	SCL<->PB7
	SDA<->PB8
	IM<->PB9
0.96inch OLED :
	VCC<->3.3V
	GND<->GND
	SCL<->PA5
	SDA<->PA6
	RST<->PA3
	DC<->PA4
	CS<->PA2
USB-TTL:
	5V<->5V
	GND<->GND
	RXD<->PA9
	TXD<->PA10
**************************************************************************************/
#include <stdio.h>
#include <unistd.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "hi_gpio.h"
#include "iot_gpio_ex.h"
// #include "wifiiot_watchdog.h"
#include "hi_i2c.h"
#include "iot_gpio.h"
#include "i2c.h"
// #include "oled_ssd1306.h"

#include "max30102.h" 
#include "algorithm.h"
#include "watchdog.h"
#include "myiic.h"

#define IOT_PWM_PORT_PWM0 0
#define PWM_DUTY_50 (50)
#define PWM_FREQ_4K (4000)
#define BUZZER_WORK_TIME 5
#define THRESHOLD 10 // 设置阈值为10

IotGpioValue max3012_interrupt(void)
{
	IotGpioValue val = {0};

    IoTGpioGetInputVal(PIN_INT, &val);

	return val;
}

#define MAX30102_INT max3012_interrupt()
                 

uint32_t aun_ir_buffer[500]; //IR LED sensor data
int32_t n_ir_buffer_length;    //data length
uint32_t aun_red_buffer[500];    //Red LED sensor data
int32_t n_sp02; //SPO2 value
int8_t ch_spo2_valid;   //indicator to show if the SP02 calculation is valid
int32_t n_heart_rate;   //heart rate value
int8_t  ch_hr_valid;    //indicator to show if the heart rate calculation is valid
uint8_t uch_dummy;
uint8_t dis_hr=0,dis_spo2=0;


static int32_t pre_heartrate=255;
static int32_t pre_n_sp02=255; //暂存旧心率跟血氧值

static char     line[32] = {0};
extern int ispee;
extern int flagepee;
#define MAX_BRIGHTNESS 255

// #ifdef  OLED_DISPLAY
// void dis_DrawCurve(uint32_t* data,uint8_t x);
// #endif

void heartrateTask(void)
{ 
	// (void)arg;
	//variables to calculate the on-board LED brightness that reflects the heartbeats
	uint32_t un_min, un_max, un_prev_data;  
	int i;
	int32_t n_brightness;
	float f_temp;
	uint8_t temp[6]={0,0,0,0,0,0};
	// uint8_t dis_hr=0,dis_spo2=0;

	IIC_Init();

	max30102_init();

	// printf("\r\n MAX30102  %s %s\r\n", __DATE__,__TIME__);

	un_min=0x3FFFF;
	un_max=0;
	
	n_ir_buffer_length=500; //buffer length of 100 stores 5 seconds of samples running at 100sps
	//read the first 500 samples, and determine the signal range
    for(i=0;i<n_ir_buffer_length;i++)
    {
		while(MAX30102_INT==1);   //wait until the interrupt pin asserts	
		max30102_FIFO_ReadBytes(REG_FIFO_DATA,temp);
		aun_red_buffer[i] =  (long)((long)((long)temp[0]&0x03)<<16) | (long)temp[1]<<8 | (long)temp[2];    // Combine values to get the actual number
		aun_ir_buffer[i] = (long)((long)((long)temp[3] & 0x03)<<16) |(long)temp[4]<<8 | (long)temp[5];   // Combine values to get the actual number

        if(un_min>aun_red_buffer[i])
            un_min=aun_red_buffer[i];    //update signal min
        if(un_max<aun_red_buffer[i])
            un_max=aun_red_buffer[i];    //update signal max
    }
	un_prev_data=aun_red_buffer[i];
	//calculate heart rate and SpO2 after first 500 samples (first 5 seconds of samples)
    maxim_heart_rate_and_oxygen_saturation(aun_ir_buffer, n_ir_buffer_length, aun_red_buffer, &n_sp02, &ch_spo2_valid, &n_heart_rate, &ch_hr_valid); 
	     
	while(1)
	{
		i=0;
        un_min=0x3FFFF;
        un_max=0;
		
		//dumping the first 100 sets of samples in the memory and shift the last 400 sets of samples to the top
        for(i=100;i<500;i++)      
        {
            aun_red_buffer[i-100]=aun_red_buffer[i];
            aun_ir_buffer[i-100]=aun_ir_buffer[i];
            
            //update the signal min and max
            if(un_min>aun_red_buffer[i])
            un_min=aun_red_buffer[i];
            if(un_max<aun_red_buffer[i])
            un_max=aun_red_buffer[i];
        }
		//take 100 sets of samples before calculating the heart rate.	
        for(i=400;i<500;i++)
        {
            un_prev_data=aun_red_buffer[i-1];
			while(MAX30102_INT==1);   //wait until the interrupt pin asserts			
			max30102_FIFO_ReadBytes(REG_FIFO_DATA,temp);
			aun_red_buffer[i] =  (long)((long)((long)temp[0]&0x03)<<16) | (long)temp[1]<<8 | (long)temp[2];    // Combine values to get the actual number
			aun_ir_buffer[i] = (long)((long)((long)temp[3] & 0x03)<<16) |(long)temp[4]<<8 | (long)temp[5];   // Combine values to get the actual number
													                                                                                                                                                                                                                                                                                                                                                           
           
		}   
        maxim_heart_rate_and_oxygen_saturation(aun_ir_buffer, n_ir_buffer_length, aun_red_buffer, &n_sp02, &ch_spo2_valid, &n_heart_rate, &ch_hr_valid);
        if (n_heart_rate != 999 && n_sp02 != 999 && n_heart_rate != -999 && n_sp02 != -999) {
			if (ch_hr_valid == 1 && ch_spo2_valid == 1 && n_heart_rate < 120 && n_sp02 < 101) {
				if ((pre_heartrate == 255 || abs(n_heart_rate - pre_heartrate) <= 15) && (pre_n_sp02 == 255 || abs(n_sp02 - pre_n_sp02) <= 15)) {
					dis_hr = n_heart_rate;
					dis_spo2 = n_sp02;
					pre_heartrate = n_heart_rate;
					pre_n_sp02 = n_sp02;
				} else {
					dis_hr = pre_heartrate;
					dis_spo2 = pre_n_sp02;
				}
			} else {
				dis_hr = pre_heartrate;
				dis_spo2 = pre_n_sp02; 
			}
			osDelay(20);
			// printf("HR=%i, \r\n", dis_hr); 
            // printf("HRvalid=%i,\r\n ", ch_hr_valid);
            // printf("SpO2=%i,\r\n ", dis_spo2);
            // printf("SPO2Valid=%i\r\n", ch_spo2_valid);
        }
		// if ((dis_hr < 0 || dis_hr > 100) && dis_hr != 255) {
		// 	ispee = 3;
		// 	flagepee = 3;
		// 	printf("heard ispee:%d\n",ispee);
		// 	IoTPwmStart(IOT_PWM_PORT_PWM0,PWM_DUTY_50,PWM_FREQ_4K);
        //     printf("蜂鸣器开始工作\n");
        //     // 启动定时器，定时停止蜂鸣器工作
        //     sleep(BUZZER_WORK_TIME);
        //     hi_pwm_stop(IOT_PWM_PORT_PWM0);
        //     printf("蜂鸣器停止工作\n");
		// 	ispee = 0;
		// 	printf("heard ispee:%d\n",ispee);
		// 	}
        // if(dis_spo2<90)
		// {
		// 	ispee = 3;
		// 	printf("heard ispee:%d\n",ispee);
		// 	IoTPwmStart(IOT_PWM_PORT_PWM0,PWM_DUTY_50,PWM_FREQ_4K);
        //     printf("heart蜂鸣器开始工作\n");
        //     // 启动定时器，定时停止蜂鸣器工作
        //     sleep(BUZZER_WORK_TIME);
        //     hi_pwm_stop(IOT_PWM_PORT_PWM0);
        //     printf("heart蜂鸣器停止工作\n");
		// 	ispee = 0;
		// 	printf("heard ispee:%d\n",ispee);
		// }
		
	}
	return NULL;
}

