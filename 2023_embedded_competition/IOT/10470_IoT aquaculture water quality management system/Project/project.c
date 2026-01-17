#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "adc_project.h"
#include "IO_Project.h"
#include "project.h"
#include "temperature.h"
#include "hmi_uart.h"
#include "timer_cnt.h"
#include "flash_project.h"
#include "mqtt_switch_val.h"
extern float WENDU_SET;
extern float _temperature;
struct PH_DATA PH;
struct ORP_DATA OPR;
struct TIME_DATA TM;
volatile unsigned int systime;//系统时间
volatile unsigned int time_add;//系统时间

volatile unsigned int TM_MIN;//系统时间
volatile unsigned int TM_SEC;//系统时间

uint32_t dmaadc[2] ={0,0};//电压读取值

int data_id = 0;

int data_temp = 0;


int read_stage = 0;
int read_stage2 = 0;

int run_stafge = 0;
//struct RTC_TimeTypeDef Nowdate;
//struct RTC_TimeTypeDef Setdate;

int time_zhong = 0;
int x,ii,j,zhong,i2,j2,zhong2;
float ph_readdata[20] = {0};
float orp_readdata[20] = {0};
float ph_readdata2[20] = {0};
float orp_readdata2[20] = {0};
unsigned int cnt_temp = 0;
unsigned int tm_sec = 0;

struct sys_time Nowdate;
struct sys_time Setdate;


//当应用层不定义该函数时，系统默认时间为SDK发布时间，当RTC设置时间小于SDK发布时间则设置无效

void Data_updata(void)
{
    printf("dec\n");
    int temp2 = 0;
    int temp3 = 0;
    int temp4 = 0;
    data_id = 0;
    GetVoltage1();
    GetVoltage2();
    while(1)
    {
        if(data_temp)
        {
            motor_switch();
            cnt_temp++;
            temp2 = cnt_temp%1;
            temp3 = cnt_temp%3;
            // printf("%d\n",temp2);
            // printf("%d\n",temp3);
 //           printf("data-cnt:%d",timer_cnt);
            if (cnt_temp >= 10)
            {               
                TM.SET_Second+=1;
                tm_sec +=1;
                printf("tm_sec1 %d\n",tm_sec);
                if(TM.SET_Second>=60)
                {
                    TM.SET_Minute += 1;
                    TM.SET_Second = 0;
                }
                if(TM.SET_Minute>=60)
                {
                    TM.SET_Hour += 1;
                    TM.SET_Minute = 0;
                }
                 if(TM.SET_Hour>=24)
                {

                    TM.SET_Hour = 0;
                }
                TM.Minute = TM.SET_Minute;
                TM.Second = TM.SET_Second;
                TM.Hour = TM.SET_Hour;
                TM_MIN = TM.Minute;
				TM_SEC = TM.Second;
                // printf("real time %d:%d:%d\n",TM.SET_Hour,TM.SET_Minute,TM.SET_Second);
                if(TM.Minute == 59 ) run_stafge = 1;
                cnt_temp = 0;
                temp4++;
                if(temp4>=5)
                {
                    //READ_FLASH();
                    hmiData_init();
                    temp4 = 0;
                }
            }

            if(temp2 == 0)
            {
                // printf("cnt_temp \n");
                dmaadc[0] = (uint32_t)(GetVoltage1()/3.3*4096);
                dmaadc[1] = (uint32_t)(GetVoltage2()/3.3*4096);
                // printf("adc1 %d,adc2 %d",dmaadc[0],dmaadc[1] );
                ph_readdata[data_id] = dmaadc[0];
                orp_readdata[data_id] = dmaadc[1];
                data_id=data_id+1;
                // printf("2323");
                // printf("data_id %d",data_id);
                if(data_id>=19)
                {
                    // printf("3333");
                    for(i2=0;i2<20;i2++)
                    {   
                        for(j2=i2+1;j2<20;j2++)
                        {
                            if(ph_readdata[i2]>ph_readdata[j2])     //如果前一个数比后一个大，则调换值
                            {
                                zhong=ph_readdata[i2];
                                ph_readdata[i2]=ph_readdata[j2];
                                ph_readdata[j2]=zhong;
                            }
                        }
                    }
                    for(i2=0;i2<20;i2++)
                    {
                        for(j2=i2+1;j2<20;j2++)
                        {
                            if(orp_readdata[i2]>orp_readdata[j2])     //如果前一个数比后一个大，则调换值
                            {
                                zhong=orp_readdata[i2];
                                orp_readdata[i2]=orp_readdata[j2];
                                orp_readdata[j2]=zhong;
                            }
                        }
                    }
                    PH.REAL = ((ph_readdata[0]+ph_readdata[1]+ph_readdata[2]+ph_readdata[3]+ph_readdata[4]+ph_readdata[5]+ph_readdata[6]+ph_readdata[7]+ph_readdata[8]+ph_readdata[9]+
                                ph_readdata[10]+ph_readdata[11]+ph_readdata[12]+ph_readdata[13]+ph_readdata[14]+ph_readdata[15]+ph_readdata[16]+ph_readdata[17]+ph_readdata[18]+ph_readdata[19])/20- 1490) * -0.0077 + 7.054+ PH.SET;
                    OPR.REAL = ((orp_readdata[0]+orp_readdata[1]+orp_readdata[2]+orp_readdata[3]+orp_readdata[4]+orp_readdata[5]+orp_readdata[6]+orp_readdata[7]+orp_readdata[8]+orp_readdata[9]+
                                orp_readdata[10]+orp_readdata[11]+orp_readdata[12]+orp_readdata[13]+orp_readdata[14]+orp_readdata[15]+orp_readdata[16]+orp_readdata[17]+orp_readdata[18]+orp_readdata[19])/20) * 3300/4096 + OPR.SET;
                    // printf("ph_suan %f opr_suan %fOPR.SET %f",PH.REAL,OPR.REAL,OPR.SET);
                    for(int i = 0;i<20;i++)
                    {
                        ph_readdata[i] = 0;
                        orp_readdata[i] = 0;
                    }
                    data_id = 0;
                }

            }

            if(temp3 == 0)
            {
                // printf("cnt_temp3 \n");
                temperature_test();
                DATA_SEND();
                one_second_send(TM.SET_Hour,TM.SET_Minute,_temperature,PH.REAL,OPR.REAL);
                // printf("TM.SET_Hour %d,TM.SET_Minute %d,_temperature %f,PH.REAL %f,OPR.REAL %f",TM.SET_Hour,TM.SET_Minute,_temperature,PH.REAL,OPR.REAL);
                //////存储59分时数据///////
                if(TM.Minute == 59 && TM.Second < 10)//59分钟
                {
                    OPR.LAST = OPR.REAL;
                    PH.LAST = PH.REAL;
                }
            }
        }
        // printf("cde\n");

      usleep(100000);
    }
}


void Data_init(void)
{

    PH.MODEL = 0X11; //开启   ////0x11 关闭

    OPR.BEST = -70;
    OPR.WEI = -200;
printf("OPR.WEI123 :%d",OPR.WEI);
    WENDU_SET = 0;

    TM.SET_Hour = 12;
    TM.SET_Minute = 12;
    TM.SET_Second = 12;
    printf("data init %d:%d:%d\n",TM.SET_Hour,TM.SET_Minute,TM.SET_Second);

}
void TIME_SET(void)
{
    Setdate.hour = 0;
    Setdate.min = 0;
    Setdate.sec = 0;

    printf("%d:%d:%d\n",TM.SET_Hour,TM.SET_Minute,TM.SET_Second);
    printf("set_sys_time:%d:%d:%d\n",Setdate.hour,Setdate.min,Setdate.sec);
    printf("set_sys_time:%d:%d:%d\n",Nowdate.hour,Nowdate.min,Nowdate.sec);

}
static void TASKPRoject(void)
{
    osThreadAttr_t attr;

    attr.name = "Data_updata";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024 * 10;
    attr.priority = 27;

    if (osThreadNew((osThreadFunc_t)Data_updata, NULL, &attr) == NULL)
    {
        printf("Falied to create Data_updata!\n");
    }
}

APP_FEATURE_INIT(TASKPRoject);