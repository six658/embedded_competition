#include <stdio.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "IO_Project.h"
#include "temperature.h"
#include "adc_project.h"
#include "project.h"
#include "flash_project.h"
#include "hmi_uart.h"
#include "modual_change.h"
extern int task_temp;
extern int data_temp;
int a;
int SHU;
void taskio(void)
{
    GpioInit();
    IOTask();    
    uart_config();   
    READ_FLASH();
    PH.MODEL = 0x00;
    TIME.all_mode  = 0x00;
    TIME.CA_mode = 0x00;
    TIME.MG_mode= 0x00;
    TIME.KH_mode= 0x00;
    hmiData_init();
    printf("hdmidata init succ\n");
    run_stafge = 1;
    //mdelay(100);

    task_temp = 1;
    data_temp = 1;
    while(1)
    {
        if(PH.MODEL == 0x00&&TIME.all_mode != 0X11)////自动模式
        {
            phone_module();
        }
         orp_data[1]=OPR.REAL;
         ph_data[1] = PH.REAL;
                  orp_data[2]=OPR.REAL+1;
         ph_data[2] = PH.REAL+0.1;
                  orp_data[3]=OPR.REAL-2;
         ph_data[3] = PH.REAL-0.2;
                  orp_data[4]=OPR.REAL;
         ph_data[4] = PH.REAL;
                  orp_data[5]=OPR.REAL-1;
         ph_data[5] = PH.REAL-0.1;
                  orp_data[6]=OPR.REAL+1;
         ph_data[6] = PH.REAL;
                  orp_data[7]=OPR.REAL;
         ph_data[7] = PH.REAL+0.1;
                  orp_data[8]=OPR.REAL;
         ph_data[8] = PH.REAL-0.01;
                  orp_data[9]=OPR.REAL;
         ph_data[9] = PH.REAL+0.03;
                  orp_data[10]=OPR.REAL+3;
         ph_data[10] = PH.REAL;
                  orp_data[11]=OPR.REAL+2;
         ph_data[11] = PH.REAL;
                  orp_data[12]=OPR.REAL-1;
         ph_data[12] = PH.REAL+0.1;
                  orp_data[13]=OPR.REAL;
         ph_data[13] = PH.REAL+0.5;
                  orp_data[14]=OPR.REAL-1;
         ph_data[14] = PH.REAL;
                  orp_data[15]=OPR.REAL+3;
         ph_data[15] = PH.REAL-0.1;
                  orp_data[16]=OPR.REAL-1;
         ph_data[16] = PH.REAL;
                           orp_data[17]=OPR.REAL;
         ph_data[17] = PH.REAL-0.2;
                           orp_data[18]=OPR.REAL;
         ph_data[18] = PH.REAL-0.15;
                           orp_data[19]=OPR.REAL;
         ph_data[19] = PH.REAL;
                           orp_data[20]=OPR.REAL+1;
         ph_data[20] = PH.REAL;
                           orp_data[21]=OPR.REAL+3;
         ph_data[21] = PH.REAL-0.1;
                           orp_data[22]=OPR.REAL;
         ph_data[22] = PH.REAL;
                           orp_data[23]=OPR.REAL+2;
         ph_data[23] = PH.REAL+0.1;



        if(TM.Minute == 0 && run_stafge == 1)
        {
            orp_data[TM.Hour]=OPR.REAL;
            ph_data[TM.Hour] = PH.REAL;
            //orp控制程序
            // Motor_service_NOPH();
            if(PH.MODEL == 0x11) ////PH手动模式
            {
                Motor_open_time(3,PH.mule_time);
            }
            else if(PH.MODEL == 0x00)////自动模式
            {
                phone_module();
            }
            if(TIME.all_mode == 0X11)//滴定模式开
            {
                if(TIME.CA_mode == 0x11)
                {
                    printf("2233");
                    Motor_open_time(1,TIME.CA_time);
                    printf("4455");
                }
                if(TIME.MG_mode == 0x11)
                {
                    Motor_open_time(5,TIME.MG_time);
                }
                if(TIME.KH_mode == 0x11)
                {
                    Motor_open_time(6,TIME.KH_time);
                }
            }
            run_stafge = 0;
        }
        usleep(100);
    }
}

static void TASKEntry(void)
{
    osThreadAttr_t attr;

    attr.name = "taskio";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024 * 8;
    attr.priority = 25;

    if (osThreadNew((osThreadFunc_t)taskio, NULL, &attr) == NULL)
    {
        printf("Falied to create taskio!\n");
    }
}

APP_FEATURE_INIT(TASKEntry);