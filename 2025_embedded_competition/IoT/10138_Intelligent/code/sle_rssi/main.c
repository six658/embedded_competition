#include "common_def.h"
#include "pinctrl.h"
#include "uart.h"
#include "soc_osal.h"
#include "app_init.h"
#include "securec.h"
#include "sle_errcode.h"
#include "sle_connection_manager.h"
#include "sle_device_discovery.h"




#include "app_init.h"
#include "stdio.h"
#include "string.h"
#include "i2c.h"
#include "cmsis_os2.h"


#include "Sle_Server/sle_server.h"
#include "Sle_Server/OLED.h"


osThreadId_t task1_ID; // 任务1



void SLE_Init(const char *arg)
{
    unused(arg);
    
   sle_server_init();
   OLED_Init();
   OLED_ShowString(50,10,"LOCK",OLED_8X16);
   OLED_ShowString(1,30,"distance:",OLED_8X16);
   OLED_ShowString(110,30,"cm",OLED_8X16);
   OLED_Update();
   while(1)
   {
    sle_read_remote_device_rssi(0);//测试时改为0，实际使用时为1，即无钥匙设备需要第二个连接星闪客户端
     osDelay(20);
       OLED_ShowNum(80,30,Correct_distance,3,OLED_8X16);
     OLED_Update();


   }
   

   

   
    
   

}


static void blink_entry(void)
{
    printf("Enter blink_entry()!\r\n");

    osThreadAttr_t attr;
    attr.name = "Task1";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 0x1000;
    attr.priority = osPriorityNormal;

    task1_ID = osThreadNew((osThreadFunc_t)SLE_Init, NULL, &attr);
    if (task1_ID != NULL) {
        printf("ID = %d, Create Task1_ID is OK!\r\n", task1_ID);
    }
}

/* Run the sample. */
app_run(blink_entry);