#include <stdio.h>
#include <unistd.h>
#include <ohos_init.h>
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_time.h"
#include "iot_gpio_ex.h"
#include "hx_711.h"

unsigned long Weight_Maopi, HX711_Buffer, Weight_Shiwu;


void Init_Hx711(void)
{
    IoTGpioInit(HX711_SCK);
    IoTGpioInit(HX711_DT);
    IoSetFunc(IOT_IO_NAME_GPIO_13, IOT_IO_FUNC_GPIO_13_GPIO);
    IoSetFunc(IOT_IO_NAME_GPIO_14, IOT_IO_FUNC_GPIO_14_GPIO);
	IoTGpioSetDir(HX711_SCK, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(HX711_DT, IOT_GPIO_DIR_IN);
    IoSetPull(HX711_DT, IOT_IO_PULL_UP);
}

uint8_t getLevel(unsigned int id)
{
    IotGpioValue value=IOT_GPIO_VALUE1;
    IoTGpioGetInputVal(HX711_DT,&value);
    return value;
}

/*
初始化Hx711模块 ，设置引脚SCK和DT 输出输入  类似IIC 用引脚模拟iic
*/


unsigned long HX711_Read(void)	//增益128
{
	unsigned long count;     //储存变量
	unsigned char i;         //接收位数
	_Bool Flag = 0;           //没啥用
 
    IotGpioValue value=IOT_GPIO_VALUE1;

	IoTGpioSetOutputVal(HX711_DT, 1);
	usleep(1);
//高一微秒
    IoTGpioSetOutputVal(HX711_SCK, 0);
	usleep(1);
//低一微秒

  	count=0;            //清除储存变量
  	while(getLevel(HX711_DT));  //等待数据引脚DT响应高电平
  	for(i=0;i<24;i++) //循环读取24位数据  hx711芯片是24位ADC储存芯片
	{ 
	  	IoTGpioSetOutputVal(HX711_SCK, 1); 
		hi_udelay(1);
	  	count=count<<1; 
		IoTGpioSetOutputVal(HX711_SCK, 0); 
		hi_udelay(1);
	  	if(getLevel(HX711_DT))
        {
            count++;
        }

		//发送时钟信号 并且移位 如果读取电平为高，当前的count的位数为1，否则默认为0

	} 
 	IoTGpioSetOutputVal(HX711_SCK, 1); 
	count ^= 0x800000;   /*
	
	^是异或，位运算的一种，相同为0不同为1 a=3，二进制表示是00000011 b=4，二进制表示是00000100 a=a^b,a的值为：00000111 b=b^a,b的值为：00000011，即是a的初值3 a=a^b,a的值为：00000100，即是b的初值4 实现交换  
	 这里相当于是count ^= 0x800000  =  count=count^0x800000，
	 如果count=FFFFFF,拆散开来为二进制的1111 1111 1111 1111 1111 1111
	 0x800000=1000 0000 0000 0000 0000 0000
	 count=count^0x800000=1111 1111 1111 1111 1111 1111^1000 0000 0000 0000 0000 0000=1000 0000 0000 0000 0000 0000;

*/
	hi_udelay(1);
	IoTGpioSetOutputVal(HX711_SCK, 0); 
	hi_udelay(1);
	//质低时钟，等待下次发送
	return(count); //返回count的值
}

void Get_Maopi(void)
{
    Weight_Maopi = HX711_Read(); //赋值hx711获取的值count给maopi
} 
/*
可以理解为获取没有东西时候的重量  重量初始化
*/

long Get_Weight(void)
{
	HX711_Buffer = HX711_Read();
	Weight_Shiwu = HX711_Buffer;
	Weight_Shiwu = Weight_Shiwu - Weight_Maopi;				//获取实物的AD采样数值。  用现在的重量-之前初始化的重量
	Weight_Shiwu = (long)((float)Weight_Shiwu/GapValue); //实物的重量=数值/GapValue
	return Weight_Shiwu; //返回实物的重量
}


//  static void EncoderControlTask(void)
//  {
//      osThreadAttr_t attr;
 
//      attr.name = "LedCntrolDemo";
//      attr.attr_bits = 0U;
//      attr.cb_mem = NULL;
//      attr.cb_size = 0U;
//      attr.stack_mem = NULL;
//      attr.stack_size = 1024; // 堆栈大小为1024，stack size 1024
//      attr.priority = osPriorityNormal;
//      if (osThreadNew((osThreadFunc_t)WeightTask, NULL, &attr) == NULL) {
//          printf("[LedExample] Failed to create LedTask!\n");
//      }
//  }
 
//  APP_FEATURE_INIT(EncoderControlTask);