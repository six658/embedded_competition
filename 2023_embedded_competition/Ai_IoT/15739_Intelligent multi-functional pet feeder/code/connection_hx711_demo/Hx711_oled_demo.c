/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/*增加Hx711重力传感器demo
*Date：2023.5.30
*Author：Cxy
*/

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_i2c.h"
#include "iot_gpio.h"
#include "iot_errno.h"

#include "oled_ssd1306.h"
#include "hisignalling_protocol.h"

#define AHT20_BAUDRATE (400 * 1000)
#define AHT20_I2C_IDX 0


//校准参数
//因为不同的传感器特性曲线不是很一致，因此，每一个传感器需要矫正这里这个参数才能使测量值很准确。
//当发现测试出来的重量偏大时，增加该数值。
//如果测试出来的重量偏小时，减小改数值。
//该值可以为小数,可参考误差1g调整10
#define GapValue                    473   /*1310*/

unsigned long Sensor_Read(void);
double Get_Sensor_Read(void);
// unsigned long Sensor_Read1(void);
// double Get_Sensor_Read1(void);

double base_data = 0,hx711_weight = 0;
// double base_data1 = 0,hx711_weight1 = 0;

static void OledmentTask(const char *arg)
{
    (void)arg;
    OledInit();
    OledFillScreen(0);
    IoTI2cInit(AHT20_I2C_IDX, AHT20_BAUDRATE);

	/******初始化GPIO6为GPIO输出，控制左舵机*******/
	IoTGpioInit(6);
	IoSetFunc(6,0);
	IoTGpioSetDir(6,1);
	/******初始化GPIO7为GPIO输出，控制右舵机*******/
	// IoTGpioInit(7);
	// IoSetFunc(7,0);
	// IoTGpioSetDir(7,1);

	/******初始化GPIO11为GPIO上拉输入，为传感器DT引脚*********/
    IoTGpioInit(11);
    IoSetFunc(11,0);
    IoTGpioSetDir(11,0);
	IoSetPull(11,1);         //上拉
	/******初始化GPIO10为GPIO上拉输入，为传感器DT引脚*********/
    // IoTGpioInit(10);
    // IoSetFunc(10,0);
    // IoTGpioSetDir(10,0);
	// IoSetPull(10,1);         //上拉
    // hi_io_set_func(HI_IO_NAME_GPIO_11, HI_IO_FUNC_GPIO_11_GPIO);
    // hi_gpio_set_dir(HI_GPIO_IDX_11,HI_GPIO_DIR_IN);

	/******初始化GPIO12为GPIO推挽输出，为传感器SCK引脚********/
    IoTGpioInit(12);
    IoSetFunc(12,0);
    IoTGpioSetDir(12,1);
    IoTGpioSetOutputVal(12,0);
	/******初始化GPIO8为GPIO推挽输出，为传感器SCK引脚********/
    // IoTGpioInit(8);
    // IoSetFunc(8,0);
    // IoTGpioSetDir(8,1);
    // IoTGpioSetOutputVal(8,0);    
    // hi_io_set_func(HI_IO_NAME_GPIO_12, HI_IO_FUNC_GPIO_12_GPIO);
    // hi_gpio_set_dir(HI_GPIO_IDX_12,HI_GPIO_DIR_OUT);
    // hi_gpio_set_ouput_val(HI_IO_NAME_GPIO_12,0);    

//    OledShowString(20, 3, "Hello  World", 1); /* 屏幕第20列3行显示1行 */
    OledShowString(5, 1, "Cat Weight:", 1);
	// OledShowString(5, 3, "Dog Weight:", 1);

    // double base_data = 0,hx711_weight = 0;
	unsigned char buf[12] = {0};
	// unsigned char buf1[12] = {0};
    base_data = Get_Sensor_Read(); //获取基准值
	// base_data1 = Get_Sensor_Read1();
    while (1)
    {
		hx711_weight = (Get_Sensor_Read() - base_data) / GapValue; //获取重量
		// hx711_weight1 = (Get_Sensor_Read1() - base_data1) / GapValue;
		sprintf_s(buf, 12,"%.2f g ", hx711_weight);
		// sprintf_s(buf1, 12,"%.2f g ", hx711_weight1);
		// sprintf_s(WeightBuffer, 12,"%.2f g ", hx711_weight);			
		OledShowString(20,6, "          ",1);	
		OledShowString(20,2, buf,1);
		// OledShowString(20,4, buf1,1);		
		
		if (animal_status == leftEngineMove) {
			animal_status=0;

        //    printf("weight :   %.2f\r\n" ,hx711_weight);	 
			if (hx711_weight <= 80) //当质量小于一定值舵机打开，设置值为20 实际重量为80
			{
				IoTGpioSetOutputVal(6, 1);
				hi_udelay(500);
				IoTGpioSetOutputVal(6, 0);
				hi_udelay(20000 - 500);	
			} 
			// else {
			// 	IoTGpioSetOutputVal(6, 1);
			// 	hi_udelay(500);
			// 	IoTGpioSetOutputVal(6, 0);
			// 	hi_udelay(20000 - 500);	
			// }
		 }
		//  else if (animal_status == rightEngineMove) {
		// 	animal_status=0;
		// 	if (hx711_weight1 <= 80) //当质量小于一定值舵机打开，设置值为20 实际重量为80
		// 	{
		// 		IoTGpioSetOutputVal(7, 1);
		// 		hi_udelay(500);
		// 		IoTGpioSetOutputVal(7, 0);
		// 		hi_udelay(20000 - 500);	
		// 	}
		//  }
        usleep(1000);
	}    

}


unsigned long Sensor_Read(void)
{
	unsigned long count = 0;
	unsigned char i = 0;
	IotGpioValue input = 0;
	//usleep(1);
    //SCK时钟线拉低 空闲时时钟线保持低电位
	IoTGpioSetOutputVal(12, 0);
    // IoTGpioGetInputVal(11, &input);             //DT
	hi_udelay(1);	
	IoTGpioGetInputVal(11, &input);
    // IoTGpioSetOutputVal(12, 0);     
	//等待AD转换结束
	while(input)
    {
        IoTGpioGetInputVal(11, &input);
    }
	for(i = 0; i < 24; i++)
	{
		//时钟线拉高 开始发送时钟脉冲
		IoTGpioSetOutputVal(12, 1);
		hi_udelay(1);
		//左移位 右侧补零 等待接收数据
		count = count << 1;
		//时钟线拉低
		IoTGpioSetOutputVal(12, 0);
		hi_udelay(1);
		//读取一位数据
        IoTGpioGetInputVal(11, &input);
		if(input){
			count++;
        }
	}
	//第25个脉冲
	IoTGpioSetOutputVal(12, 1);
	hi_udelay(1);
	count = count ^ 0x800000;	
	//第25个脉冲结束
	IoTGpioSetOutputVal(12, 0);	
	hi_udelay(1);	
	return count;
}

double Get_Sensor_Read(void)
{
  	double sum = 0;    // 为了减小误差，一次取出10个值后求平均值。
  	for (int i = 0; i < 10; i++) // 循环的越多精度越高，当然耗费的时间也越多
    	sum += Sensor_Read();  // 累加
  	return (sum/10); // 求平均值进行均差

}

// unsigned long Sensor_Read1(void)
// {
// 	unsigned long count = 0;
// 	unsigned char i = 0;
// 	IotGpioValue input = 0;
// 	//usleep(1);
//     //SCK时钟线拉低 空闲时时钟线保持低电位
// 	IoTGpioSetOutputVal(8, 0);
//     // IoTGpioGetInputVal(11, &input);             //DT
// 	hi_udelay(1);	
// 	IoTGpioGetInputVal(10, &input);
//     // IoTGpioSetOutputVal(12, 0);     
// 	//等待AD转换结束
// 	while(input)
//     {
//         IoTGpioGetInputVal(10, &input);
//     }
// 	for(i = 0; i < 24; i++)
// 	{
// 		//时钟线拉高 开始发送时钟脉冲
// 		IoTGpioSetOutputVal(8, 1);
// 		hi_udelay(1);
// 		//左移位 右侧补零 等待接收数据
// 		count = count << 1;
// 		//时钟线拉低
// 		IoTGpioSetOutputVal(8, 0);
// 		hi_udelay(1);
// 		//读取一位数据
//         IoTGpioGetInputVal(10, &input);
// 		if(input){
// 			count++;
//         }
// 	}
// 	//第25个脉冲
// 	IoTGpioSetOutputVal(8, 1);
// 	hi_udelay(1);
// 	count = count ^ 0x800000;	
// 	//第25个脉冲结束
// 	IoTGpioSetOutputVal(8, 0);	
// 	hi_udelay(1);	
// 	return count;
// }

// double Get_Sensor_Read1(void)
// {
//   	double sum = 0;    // 为了减小误差，一次取出10个值后求平均值。
//   	for (int i = 0; i < 10; i++) // 循环的越多精度越高，当然耗费的时间也越多
//     	sum += Sensor_Read1();  // 累加
//   	return (sum/10); // 求平均值进行均差

// }

static void OledDemo(void)
{
    osThreadAttr_t attr;
    attr.name = "OledmentTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 4096; /* 任务大小4096 */
    attr.priority = osPriorityNormal;

    if (osThreadNew(OledmentTask, NULL, &attr) == NULL) {
        printf("[OledDemo] Falied to create OledmentTask!\n");
    }
}

APP_FEATURE_INIT(OledDemo);