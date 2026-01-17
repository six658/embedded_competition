#include <stdio.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "dht11.h"

u8 ledflag=0;
u8 temp=0;  	    
u8 humi=0;


static void DHT11_Task(void)
{  

    while(DHT11_Init())	//DHT11初始化	
	{
		printf("DHT11 Init Error!!\r\n");
 		usleep(100000);
	}		
    printf("DHT11 Init Successful!!");
    while (1)
    {
       if( DHT11_Read_Data(&temp,&humi)==0)	//读取温湿度值
        {   
          if((temp!= 0)||(humi!=0))
          {
//             ledflag++;
//             printf("Temperature = %d\r\n",temp);
//             printf("Humidity = %d%%\r\n",humi);
          }
        }
        //延时100ms
//        IoTGpioSetOutputVal(WIFI_IOT_GPIO_IDX_2, ledflag%2);
        usleep(1000000);
    }
}

static void DHT11ExampleEntry(void)
{
    osThreadAttr_t attr;

    attr.name = "DHT11_Task";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024 ;
    attr.priority = 25;

    if (osThreadNew((osThreadFunc_t)DHT11_Task, NULL, &attr) == NULL)
    {
        printf("Falied to create DHT11_Task!\n");
    }
}




APP_FEATURE_INIT(DHT11ExampleEntry);