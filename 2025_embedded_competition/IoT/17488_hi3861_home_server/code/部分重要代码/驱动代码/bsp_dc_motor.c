/**
 ****************************************************************************************************
 * @file        bsp_dc_motor.c
 * @author      普中科技
 * @version     V1.0
 * @date        2024-06-05
 * @brief       直流电机实验
 * @license     Copyright (c) 2024-2034, 深圳市普中科技有限公司
 ****************************************************************************************************
 * @attention
 *
 * 实验平台:普中-Hi3861
 * 在线视频:https://space.bilibili.com/2146492485
 * 公司网址:www.prechin.cn
 * 购买地址:
 *
 */

#include "bsp_dc_motor.h"
void MOTOR1_FWD()//正转
{
	MOTOR1_FWD_SET(); 
	MOTOR1_RVS_CLR();
}
void MOTOR1_RVS()//反转
{
	MOTOR1_FWD_CLR(); 	
	MOTOR1_RVS_SET(); 	
}
void MOTOR1_STOP()//停止
{
  MOTOR1_FWD_CLR(); 
	MOTOR1_RVS_CLR(); 
}


void MOTOR2_FWD()//正转
{
	MOTOR2_FWD_SET(); 
	MOTOR2_RVS_CLR();
}      
void MOTOR2_RVS()//反转
{
	MOTOR2_FWD_CLR(); 	
	MOTOR2_RVS_SET(); 	
}
void MOTOR2_STOP()//停止
{
  MOTOR2_FWD_CLR(); 
	MOTOR2_RVS_CLR(); 
}

//LED初始化
void MOTOR_FWD_RVS_GPIO_CFG(void)
{
    hi_gpio_init();                                            // GPIO初始化
    hi_io_set_pull(MOTOR1_FWD_GPIO_PIN, HI_IO_PULL_DOWN);        // 设置GPIO下拉
    hi_io_set_func(MOTOR1_FWD_GPIO_PIN, MOTOR1_FWD_GPIO_FUN);  // 设置IO为GPIO功能
    hi_gpio_set_dir(MOTOR1_FWD_GPIO_PIN, HI_GPIO_DIR_OUT);     // 设置GPIO为输出模式

    hi_io_set_pull(MOTOR1_RVS_GPIO_PIN, HI_IO_PULL_DOWN);        // 设置GPIO下拉
    hi_io_set_func(MOTOR1_RVS_GPIO_PIN, MOTOR1_RVS_GPIO_FUN);  // 设置IO为GPIO功能
    hi_gpio_set_dir(MOTOR1_RVS_GPIO_PIN, HI_GPIO_DIR_OUT);     // 设置GPIO为输出模式

    hi_io_set_pull(MOTOR2_FWD_GPIO_PIN, HI_IO_PULL_DOWN);        // 设置GPIO下拉
    hi_io_set_func(MOTOR2_FWD_GPIO_PIN, MOTOR2_FWD_GPIO_FUN);  // 设置IO为GPIO功能
    hi_gpio_set_dir(MOTOR2_FWD_GPIO_PIN, HI_GPIO_DIR_OUT);     // 设置GPIO为输出模式

    hi_io_set_pull(MOTOR2_RVS_GPIO_PIN, HI_IO_PULL_DOWN);        // 设置GPIO下拉
    hi_io_set_func(MOTOR2_RVS_GPIO_PIN, MOTOR2_RVS_GPIO_FUN);  // 设置IO为GPIO功能
    hi_gpio_set_dir(MOTOR2_RVS_GPIO_PIN, HI_GPIO_DIR_OUT);     // 设置GPIO为输出模式
}






// //直流电机初始化
// void dc_motor_init(void)
// {
//     hi_gpio_init();                                            // GPIO初始化
//     hi_io_set_pull(DC_MOTOR_PIN, HI_IO_PULL_DOWN);             // 设置GPIO下拉
//     hi_io_set_func(DC_MOTOR_PIN, DC_MOTOR_GPIO_FUN);           // 设置IO为GPIO功能
//     hi_gpio_set_dir(DC_MOTOR_PIN,  );            // 设置GPIO为输出模式
// }

