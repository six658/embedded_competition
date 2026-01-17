#include "pinctrl.h"
#include "gpio.h"
#include "soc_osal.h"
#include "app_init.h"
#include "cmsis_os2.h"
#include "platform_core_rom.h"
#include "step_motor.h"
#define DELAY_TIME_MS 1    // 延时时间，单位为毫秒

osThreadId_t task1_ID;

/*******************************************************************************
* 函 数 名       : step_motor_run
* 函数功能		 : 输出一个数据给ULN2003从而实现向步进电机发送一个脉冲
	    		   步进角为5.625/64度，如果需要转动一圈，那么需要360/5.625*64=4096个脉冲信号，
				   假如需要转动90度，需要的脉冲数=90*4096/360=1024脉冲信号。
				   如果任意角度对应多少脉冲呢？脉冲=angle*64/(8*5.625)
				   正好对应下面计算公式
				   (64*angle/45)*8，这个angle就是转动90度，45表示5.625*8，8代表8个脉冲，for循环。
* 输    入       : step：指定步进控制节拍，可选值4或8
				   dir：方向选择,1：顺时针,0：逆时针
				   speed：速度1-5
				   angle：角度选择0-360
				   sta：电机运行状态，1启动，0停止
* 输    出    	 : 无
*******************************************************************************/
void step_motor_run(uint16_t angle,uint8_t dir)
{
   
    uint8_t step = 4;
    //uint8_t dir = 0;
    uint8_t sta = 1;
    //步进电机初始化
        //配置引脚为普通的GPIO模式
    uapi_pin_set_mode(bule_line, HAL_PIO_FUNC_GPIO);       // 蓝线
    uapi_pin_set_mode(pink_line, HAL_PIO_FUNC_GPIO);       // 粉线
    uapi_pin_set_mode(yellow_line, HAL_PIO_FUNC_GPIO);     // 黄线
    uapi_pin_set_mode(orange_line, HAL_PIO_FUNC_GPIO);     // 橙线
        ////配置GPIO输出模式 
    uapi_gpio_set_dir(bule_line, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(pink_line, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(yellow_line, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(orange_line, GPIO_DIRECTION_OUTPUT);
	char i=0;
	uint16_t j=0;
    while(1)
    {
        if(sta==1)
        {
            if(dir==0)	//如果为逆时针旋转
            {
                for(j=0;j<64*angle/45;j++) 
                {
                    for(i=0;i<8;i+=(8/step))
                    {
                        switch(i)//8个节拍控制：A->AB->B->BC->C->CD->D->DA
                        {
                            case 0: uapi_gpio_set_val(bule_line, GPIO_LEVEL_HIGH);
                                    uapi_gpio_set_val(pink_line, GPIO_LEVEL_LOW);
                                    uapi_gpio_set_val(yellow_line, GPIO_LEVEL_LOW);
                                    uapi_gpio_set_val(orange_line, GPIO_LEVEL_LOW);
                                    break;
                            case 1: uapi_gpio_set_val(bule_line, GPIO_LEVEL_HIGH);
                                    uapi_gpio_set_val(pink_line, GPIO_LEVEL_HIGH);
                                    uapi_gpio_set_val(yellow_line, GPIO_LEVEL_LOW);
                                    uapi_gpio_set_val(orange_line, GPIO_LEVEL_LOW);
                                    break;
                            case 2: uapi_gpio_set_val(bule_line, GPIO_LEVEL_LOW);
                                    uapi_gpio_set_val(pink_line, GPIO_LEVEL_HIGH);
                                    uapi_gpio_set_val(yellow_line, GPIO_LEVEL_LOW);
                                    uapi_gpio_set_val(orange_line, GPIO_LEVEL_LOW);
                                    break;
                            case 3: uapi_gpio_set_val(bule_line, GPIO_LEVEL_LOW);
                                    uapi_gpio_set_val(pink_line, GPIO_LEVEL_HIGH);
                                    uapi_gpio_set_val(yellow_line, GPIO_LEVEL_HIGH);
                                    uapi_gpio_set_val(orange_line, GPIO_LEVEL_LOW);
                                    break;
                            case 4: uapi_gpio_set_val(bule_line, GPIO_LEVEL_LOW);
                                    uapi_gpio_set_val(pink_line, GPIO_LEVEL_LOW);
                                    uapi_gpio_set_val(yellow_line, GPIO_LEVEL_HIGH);
                                    uapi_gpio_set_val(orange_line, GPIO_LEVEL_LOW);
                                    break;
                            case 5: uapi_gpio_set_val(bule_line, GPIO_LEVEL_LOW);
                                    uapi_gpio_set_val(pink_line, GPIO_LEVEL_LOW);
                                    uapi_gpio_set_val(yellow_line, GPIO_LEVEL_HIGH);
                                    uapi_gpio_set_val(orange_line, GPIO_LEVEL_HIGH);
                                    break;
                            case 6: uapi_gpio_set_val(bule_line, GPIO_LEVEL_LOW);
                                    uapi_gpio_set_val(pink_line, GPIO_LEVEL_LOW);
                                    uapi_gpio_set_val(yellow_line, GPIO_LEVEL_LOW);
                                    uapi_gpio_set_val(orange_line, GPIO_LEVEL_HIGH);
                                    break;
                            case 7: uapi_gpio_set_val(bule_line, GPIO_LEVEL_HIGH);
                                    uapi_gpio_set_val(pink_line, GPIO_LEVEL_LOW);
                                    uapi_gpio_set_val(yellow_line, GPIO_LEVEL_LOW);
                                    uapi_gpio_set_val(orange_line, GPIO_LEVEL_HIGH);
                                    break;
                        }
                        osDelay(DELAY_TIME_MS);	
                        	
                    }	
                    
                }
                sta=0;
                
            }

            else	//如果为顺时针旋转
            {
                for(j=0;j<64*angle/45;j++)
                {
                    for(i=0;i<8;i+=(8/step))
                    {
                        switch(i)//8个节拍控制：A->AB->B->BC->C->CD->D->DA
                        {
                            case 0: uapi_gpio_set_val(bule_line, GPIO_LEVEL_LOW);
                                    uapi_gpio_set_val(pink_line, GPIO_LEVEL_HIGH);
                                    uapi_gpio_set_val(yellow_line, GPIO_LEVEL_HIGH);
                                    uapi_gpio_set_val(orange_line, GPIO_LEVEL_LOW);
                                    break;
                            case 1: uapi_gpio_set_val(bule_line, GPIO_LEVEL_HIGH);
                                    uapi_gpio_set_val(pink_line, GPIO_LEVEL_HIGH);
                                    uapi_gpio_set_val(yellow_line, GPIO_LEVEL_HIGH);
                                    uapi_gpio_set_val(orange_line, GPIO_LEVEL_LOW);
                                    break;
                            case 2: uapi_gpio_set_val(bule_line, GPIO_LEVEL_HIGH);
                                    uapi_gpio_set_val(pink_line, GPIO_LEVEL_HIGH);
                                    uapi_gpio_set_val(yellow_line, GPIO_LEVEL_LOW);
                                    uapi_gpio_set_val(orange_line, GPIO_LEVEL_LOW);
                                    break;
                            case 3: uapi_gpio_set_val(bule_line, GPIO_LEVEL_HIGH);
                                    uapi_gpio_set_val(pink_line, GPIO_LEVEL_HIGH);
                                    uapi_gpio_set_val(yellow_line, GPIO_LEVEL_LOW);
                                    uapi_gpio_set_val(orange_line, GPIO_LEVEL_HIGH);
                                    break;
                            case 4: uapi_gpio_set_val(bule_line, GPIO_LEVEL_HIGH);
                                    uapi_gpio_set_val(pink_line, GPIO_LEVEL_LOW);
                                    uapi_gpio_set_val(yellow_line, GPIO_LEVEL_LOW);
                                    uapi_gpio_set_val(orange_line, GPIO_LEVEL_HIGH);
                                    break;
                            case 5: uapi_gpio_set_val(bule_line, GPIO_LEVEL_HIGH);
                                    uapi_gpio_set_val(pink_line, GPIO_LEVEL_LOW);
                                    uapi_gpio_set_val(yellow_line, GPIO_LEVEL_HIGH);
                                    uapi_gpio_set_val(orange_line, GPIO_LEVEL_HIGH);
                                    break;
                            case 6: uapi_gpio_set_val(bule_line, GPIO_LEVEL_LOW);
                                    uapi_gpio_set_val(pink_line, GPIO_LEVEL_LOW);
                                    uapi_gpio_set_val(yellow_line, GPIO_LEVEL_HIGH);
                                    uapi_gpio_set_val(orange_line, GPIO_LEVEL_HIGH);
                                    break;
                            case 7: uapi_gpio_set_val(bule_line, GPIO_LEVEL_LOW);
                                    uapi_gpio_set_val(pink_line, GPIO_LEVEL_HIGH);
                                    uapi_gpio_set_val(yellow_line, GPIO_LEVEL_HIGH);
                                    uapi_gpio_set_val(orange_line, GPIO_LEVEL_HIGH);
                                    break;
                        }
                        osDelay(DELAY_TIME_MS);		
                        	
                    }	
                    
                }
                sta=0;	
                
            }		
        }
        else
        {
            uapi_gpio_set_val(bule_line, GPIO_LEVEL_LOW);
            uapi_gpio_set_val(pink_line, GPIO_LEVEL_LOW);
            uapi_gpio_set_val(yellow_line, GPIO_LEVEL_LOW);
            uapi_gpio_set_val(orange_line, GPIO_LEVEL_LOW);	
            break;
        }		
        
    }
}