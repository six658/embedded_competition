#include "modual_change.h"
#include "time.h"
#include "IO_Project.h"
#include "hmi_uart.h"
#include "project.h"
#include "mqtt_switch_val.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifiiot_errno.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "wifiiot_adc.h"
#include "wifiiot_uart.h"

#include "temperature.h"
#include "flash_project.h"


float k,b,k1,k2,b1,b2,s1,s2,sumA ,sumB,X,TD0 = 0;
float sumC,sumD,kk,bb,s11,s22,k11,k22,b11,b22,XX = 0;
float sumE,sumF,s111,s222,k111,k222,b111,b222,kkk,bbb,XXX = 0;
int first_stage1= 0,first_stage2= 0,first_stage3 = 0 ,STEP,STEP22,STEP3,first_stagePH= 0;
float x1,x2,x3,x4,x5,x6,x7,x8,x9,x10,y1,y2,y3,y4,y5,y6,y7,y8,y9,y10,i,n1   = 0;
float xx1,xx2,xx3,xx4,xx5,xx6,xx7,xx8,xx9,xx10,yy1,yy2,yy3,yy4,yy5,yy6,yy7,yy8,yy9,yy10,o= 0,nn = 0;
float c1,c2,c3,c4,c5,c6,c7,c8,c9,c10,d1,d2,d3,d4,d5,d6,d7,d8,d9,d10,u,m = 0;
float Q ,M1,M2,M3,M4,M5,N1,N2,N3,N4,N5,E,sumQ,sumW,sQ,sW,OOO,RRR,O1,O2,R1,R2,XXXX = 0;
float T3 = 10;float T1,T;
float T4;
	
int back_data;

int auto_flag = 0;

int faly_aba(int in_data)
{
    if(in_data >= 0)
    {
        back_data = in_data;
        return back_data;
    }
    else
    {
        back_data = -in_data;
        return back_data;
    }
}

void Motor_service_NOPH(void)
{
    if (OPR.LAST >= -50 )
    {

    if (first_stage3 == 0 )
       {
       T1 = 5;
       first_stage3 =1 ;
       }
	else if(first_stage3 != 0)
	{
	if (u == 0) {c1 = T1;d1 = OPR.LAST-(-50)  ; u += 1;}
	else if (u == 1) {c2 = T1;d2 = OPR.LAST-(-50); u += 1;}
	else if (u == 2) {c3 = T1;d3 = OPR.LAST-(-50); u += 1;}
	else if (u == 3) {c4 = T1;d4 = OPR.LAST-(-50); u += 1;}
	else if (u == 4) {c5 = T1;d5 = OPR.LAST-(-50); u += 1;}
	else if (u == 5) {c6 = T1;d6 = OPR.LAST-(-50); u += 1;}
	else if (u == 6) {c7 = T1;d7 = OPR.LAST-(-50); u += 1;}
	else if (u == 7) {c8 = T1;d8 = OPR.LAST-(-50); u += 1;}
	else if (u == 8) {c9 = T1;d9 = OPR.LAST-(-50); u += 1;}
	else if (u == 9) {c10 = T1;d10 = OPR.LAST-(-50); u = 0;STEP3 = 1;}

	if(STEP3 == 0 )
			{
			if(u == 1) m = 1;
			else if(u == 2)m = 2;
			else if(u == 3)m = 3;
			else if(u == 4)m = 4;
			else if(u == 5)m = 5;
			else if(u == 6)m = 6;
			else if(u == 7)m = 7;
			else if(u == 8)m = 8;
			else if(u == 9)m = 9;
			}
	else if(STEP3 == 1) {m = 10;}

        sumE = c1 + c2 + c3 + c4 + c5 + c6 + c7 + c8 + c9 + c10;
        sumF = d1 + d2 + d3 + d4 + d5 + d6  +d7 + d8 + d9 + d10;
        s111 = (c1*d1)+(c2*d2)+(c3*d3)+(c4*d4)+(c5*d5)+(c6*d6)+(c7*d7)+(c8*d8)+(c9*d9)+(c10*d10);
        s222 = (c1*c1)+(c2*c2)+(c3*c3)+(c4*c4)+(c5*c5)+(c6*c6)+(c7*c7)+(c8*c8)+(c9*c9)+(c10*c10);
        k111 = m*s111 - sumE*sumF ;
        k222 = m *s222 - sumE*sumE;
        b111 = s222 * sumF - sumE *s111;
        b222 = m*s222 - sumE*sumE;
        if(k222 != 0 && b222 != 0)
        {
        kkk = k111/k222;
        bbb = b111/b222;
        }
     if(m == 1){T1 = 2*T1;}
     else if(m>=2)
         {
                     if(kkk >= 0)
					           {
											T1 += 5;					           
					           }
										 else if(kkk < 0)
										 {
											XXX = (-bbb)/kkk;
					           T1 = XXX; 
										 }
										 
          }
				 
	  }

     if (T1 <= 1 ){T1 = 1;}
     else if (T1 >= 60) {T1 = 60;}
		 if (T1 == 45) T1 = 44;
     Motor_open_time(2,15);
     Motor_open_time(1,T1);
    }



    else if (OPR.LAST < (-50))
  {
    if (first_stage1 == 0)
    {
        T = 5;
        first_stage1 = 1 ;
    }

    else if(first_stage1 != 0)
	  {
		if (i == 0) {x1 = T;y1 = OPR.LAST-(-50); i += 1;}
		else if (i == 1) {x2 = T;y2 = OPR.LAST-(-50); i += 1;}
		else if (i == 2) {x3 = T;y3 = OPR.LAST-(-50);  i += 1;}
		else if (i == 3) {x4 = T;y4 = OPR.LAST-(-50); i += 1;}
		else if (i == 4) {x5 = T; y5 = OPR.LAST-(-50); i += 1;}
		else if (i == 5) {x6 = T;y6 = OPR.LAST-(-50); i += 1;}
		else if (i == 6) {x7 = T;y7 = OPR.LAST-(-50); i += 1;}
		else if (i == 7) {x8 = T;y8 = OPR.LAST-(-50); i += 1;}
		else if (i == 8) {x9 = T;y9 = OPR.LAST-(-50); i += 1;}
		else if (i == 9) {x10 = T;y10 = OPR.LAST-(-50); i = 0;STEP = 1;}
		if(STEP == 0 )
		{
				if(i == 1) n1 = 1;
				else if(i == 2)n1 = 2;
				else if(i == 3)n1 = 3;
				else if(i == 4)n1 = 4;
				else if(i == 5)n1 = 5;
				else if(i == 6)n1 = 6;
				else if(i == 7)n1 = 7;
				else if(i == 8)n1 = 8;
				else if(i == 9)n1 = 9;
		}
		else if(STEP == 1) {n1 = 10;}

		sumA = x1 + x2 + x3 + x4 + x5 + x6 + x7 + x8 + x9 + x10;
		sumB = y1 + y2 + y3 + y4 + y5 + y6 + y7 + y8 + y9 + y10;

    s1 = (x1*y1)+(x2*y2)+(x3*y3)+(x4*y4)+(x5*y5)+(x6*y6)+(x7*y7)+(x8*y8)+(x9*y9)+(x10*y10);
    s2 = (x1*x1)+(x2*x2)+(x3*x3)+(x4*x4)+(x5*x5)+(x6*x6)+(x7*x7)+(x8*x8)+(x9*x9)+(x10*x10);

    k1 = n1*s1 - sumA*sumB ;
    k2 = n1 *s2 - sumA*sumA;
    b1 = s2 * sumB - sumA *s1;
    b2 = n1*s2 - sumA*sumA;
		
    if(k2 != 0 && b2 != 0)
      {
      k = k1/k2;
      b = b1/b2;
      }

    if(n1 == 1){T = 2*T;}
    else if(n1>=2)
         {
                     if(k < 0)
					           {
					           X = (-b)/k;
					           T = X;
					           }
										 else if(kkk >= 0)
					           {
											T += 5;					           
					           }
          }
	  }
			
    if (T <= 1 )T = 1;
    else if (T >= 60) T = 60;
		if (T == 40) T = 39;
    Motor_open_time(2,20);
    Motor_open_time(1,T);
    
  }
}
//自动模式
void auto_control(void)
{
    if(PH.REAL < 8.25)
 		{
 			if (first_stagePH == 0)
     {
         T4 = 10;
         first_stagePH = 1 ;
     }

     else if(first_stagePH != 0)
 		{
 	  if (Q == 0) {M1 = T4;N1 = (8.25 - PH.REAL); Q += 1;}
 		else if (Q == 1) {M2 = T4;N2 =(8.25 - PH.REAL); Q += 1;}
 		else if (Q == 2) {M3 = T4;N3 = (8.25 - PH.REAL);  Q += 1;}
 		else if (Q == 3) {M4 = T4;N4 =(8.25 - PH.REAL); Q += 1;}
 		else if (Q == 4) {M5 = T4;N5 = (8.25 - PH.REAL); Q = 0;STEP22 = 1;}
 		
 		if(STEP22 == 0 )
 		{
 				if(Q == 1) E = 1;
 				else if(Q == 2)E = 2;
 				else if(Q == 3)E = 3;
 			  else if(Q == 4)E = 4;
 		}
 		else if(STEP22 == 1) {E = 5;}

 		sumQ = M1 + M2 + M3 + M4 + M5 ;
 		sumW = N1 + N2 + N3 + N4 + N5 ;

     sQ = (M1*N1)+(M2*N2)+(M3*N3)+(M4*N4)+(M5*N5);
     sW = (M1*M1)+(M2*M2)+(M3*M3)+(M4*M4)+(M5*M5);

     O1 = E*sQ - sumQ*sumW ;
     O2 = E *sW - sumQ*sumQ;
     R1 = sW * sumW - sumQ *sQ;
     R2 = E*sW - sumQ*sumQ;
 		if(O2 != 0 && R2 != 0)
       {
       OOO = O1/O2;
       RRR = R1/R2;
       }

     if(E == 1){T4 = 2*T4;}
     else if(E>=2)
          {
                      if(OOO < 0)
 					           {
 					           XXXX = (-RRR)/OOO;
 					           T4 = XXXX;
 					           }
 										 else if(OOO >= 0)
 					           {
 										 T4 += 3;
 										 }
           }
 		}
 		
 		if (T4 <= 1 ){T4 = 1;}
     else if (T4 >= 30) {T4 = 30;}
 		Motor_open_time(3,T4);
 	}
}

void phone_module(void)
{
	if(led_switch_con.star_time_val.star_time_hour_val == TM.SET_Hour&&\
		led_switch_con.star_time_val.star_time_min_val== TM.SET_Minute&&\
		led_switch_con.star_time_val.star_time_sec_val== TM.SET_Second)auto_flag=1;
		printf("set_time %d:%d:%d , %d,%d,%d\n",led_switch_con.star_time_val.star_time_hour_val,\
		led_switch_con.star_time_val.star_time_min_val,led_switch_con.star_time_val.star_time_sec_val,\
		TM.SET_Hour,TM.SET_Minute,TM.SET_Second);
	while(auto_flag)
	{
		switch1 = 1;
		printf("end_time %d:%d:%d , %d,%d,%d\n",led_switch_con.end_time_val.end_time_hour_val,\
		led_switch_con.end_time_val.end_time_min_val,led_switch_con.end_time_val.end_time_sec_val,\
		TM.SET_Hour,TM.SET_Minute,TM.SET_Second);

		if(led_switch_con.end_time_val.end_time_hour_val == TM.SET_Hour&&\
		led_switch_con.end_time_val.end_time_min_val== TM.SET_Minute&&\
		led_switch_con.end_time_val.end_time_sec_val== TM.SET_Second)
		{
			switch1 = 0;
			auto_flag=0;
		}
	}
}