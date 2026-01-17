#include "guang.h"
void guang(void)
{
    uint16_t data_1= 0;
    uint16_t data_2 = 0;
    uint16_t data_3 = 0;
    uint16_t data_4 = 0;
    int Light_value1;	//存放从PB1读取的数值(左上)
    int Light_value2;	//存放从PA6读取的数值(右上)
    int Light_value3;	//存放从PB0读取的数值(左下)
    int Light_value4;	//存放从PA7读取的数值(右下)

    int left_error = 0;		//存放左半平面光度
    int right_error = 0;	//存放右半平面光度
    int up_error = 0;		//存放上半面光度
    int down_error = 0;

    int vertical_error = 0; //存放光亮程度在竖直方向上的误差值
    int level_error = 0;
    
    uapi_adc_init(ADC_CLOCK_500KHZ);  
    uapi_adc_power_en(AFE_SCAN_MODE_MAX_NUM, true); 
    uapi_adc_open_channel(0);
    
    uapi_adc_open_channel(1);
    uapi_adc_open_channel(2);
    uapi_adc_open_channel(3);
    adc_port_read(0,&data_1);
    adc_port_read(1,&data_2);
    adc_port_read(2,&data_3);
    adc_port_read(3,&data_4);
    osal_printk("data1: %d mv\r\n", data_1);
    osal_printk("data2: %d mv\r\n", data_2);
    osal_printk("data3: %d mv\r\n", data_3);
    osal_printk("data4: %d mv\r\n", data_4);


    uint16_t voltage_1 =(data_1*100)  / 4095;
    uint16_t voltage_2 =(data_2*100)  / 4095;
    uint16_t voltage_3 =(data_3*100)  / 4095;
    uint16_t voltage_4 =(data_4*100)  / 4095;

    Light_value1 = 100 - voltage_1;
    Light_value2 = 100 - voltage_2;
    Light_value3 = 100 - voltage_3;
    Light_value4 = 100 - voltage_4;

   osal_printk("voltage_1: %d mv\r\n", voltage_1);
    osal_printk("voltage_2: %d mv\r\n", voltage_2);
    osal_printk("voltage_3: %d mv\r\n", voltage_3);
    osal_printk("voltage_4: %d mv\r\n", voltage_4);
    up_error = (Light_value1 + Light_value2)/2;		//上半面光度总和求平均值
	down_error = (Light_value3 + Light_value4)/2;	//下半面光度总和求平均值
	left_error = (Light_value1 + Light_value3)/2;	//左半面光度总和求平均值
	right_error = (Light_value2 + Light_value4)/2;	//右半面光度总和求平均值

    
	
	vertical_error = up_error - down_error;			//计算上半边面与下半边面的光度误差
	level_error = left_error - right_error;		
    uapi_adc_deinit();	//计算左半边面与右半边面的光度误差
    //osDelay(20);
    if(level_error>=3)		//当左边光度值比右边大于等于3时，读取舵机当前角度，令舵机向左边转
	{
		bj_init_driver_lr_right(4);
        
	}
	if(level_error<=-3)		//当左边光度值比右边小于等于3时，读取舵机当前角度，令舵机向右边转
	{
		bj_init_driver_lr_left(4);
       
	}
	if(level_error>=-3 && level_error<=3)	//当左边光度值和右边光照度相差不大时，停在当前角度
	{
  
	}
    if(vertical_error>=3)	//当上边光度值比下边大于等于3时，读取舵机当前角度，令舵机向上边转
	{
		bj_init_driver_of_off(4);  
	}
	if(vertical_error<=-3)	//当上边光度值比下边小于等于3时，读取舵机当前角度，令舵机向下边转
	{
		bj_init_driver_of_on(4);
       
        
	}
	if(vertical_error>=-3 && vertical_error<=3)	//当上边光度值和下边光照度相差不大时，停在当前角度
	{
		
	}

}
