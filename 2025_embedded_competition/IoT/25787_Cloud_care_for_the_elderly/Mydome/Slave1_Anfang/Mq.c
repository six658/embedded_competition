#include "pinctrl.h"
#include "securec.h"
#include "errcode.h"
#include "osal_addr.h"
#include "cmsis_os2.h"
#include "debug_print.h"
#include "soc_osal.h"
#include "app_init.h"
#include "common_def.h"
#include "soc_osal.h"
#include "math.h"


float MQ2_GetPPM(uint16_t ADC_vol)
{
	static float lastC = 0;
	float C = 0,reC = 0;
	float vol = (float)ADC_vol/ 1000.0;
	float RS = (5-vol)/vol;
	float R0 = 6.64;
	C = pow(21.72*R0/RS,2.1101f);
	if(C > 0.5)
		reC = C;
	else
	{
		reC = lastC;
		lastC = C;
	}
	return reC;
}


float MQ7_GetPPM(uint16_t ADC_vol)
{
    float vol =  (float)ADC_vol/ 1000.0;
    float RS = (5-vol)/vol * 0.5;
    float Mq7_R0 =3;
    float ppm = 98.322f * pow(RS/Mq7_R0, -1.458f);
    return  ppm;
}
