#include "./BSP/TIME/time.h"
#include "demo.h"
#include "./BSP/KEY/key.h"
#include "./BSP/LED/led.h"
#include "./SYSTEM/delay/delay.h"
uint16_t t;
TIM_HandleTypeDef g_tim5_handle;      /* 定时器x句柄 */
void btim_tim5_int_init(uint16_t arr, uint16_t psc)
{
    g_tim5_handle.Instance = BTIM_TIM5_INT;                      /* 通用定时器x */
    g_tim5_handle.Init.Prescaler = psc;                          /* 分频 */
    g_tim5_handle.Init.CounterMode = TIM_COUNTERMODE_UP;         /* 递增计数模式 */
    g_tim5_handle.Init.Period = arr;                             /* 自动装载值 */
    HAL_TIM_Base_Init(&g_tim5_handle);
    HAL_TIM_Base_Start_IT(&g_tim5_handle);   /* 使能定时器x和定时器x更新中断 */
}



void HAL_TIM_Base_MspInit(TIM_HandleTypeDef *htim)
{

     if (htim->Instance == BTIM_TIM5_INT)
    {
        BTIM_TIM5_INT_CLK_ENABLE();                      /* 使能TIMx时钟 */
        HAL_NVIC_SetPriority(BTIM_TIM5_INT_IRQn, 1, 3);  /* 设置中断优先级，抢占优先级1，子优先级3 */
        HAL_NVIC_EnableIRQ(BTIM_TIM5_INT_IRQn);          /* 开启ITMx中断 */
    }
}


void BTIM_TIM5_INT_IRQHandler(void)
{
    HAL_TIM_IRQHandler(&g_tim5_handle);
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    
    if (htim->Instance == BTIM_TIM5_INT)
    {
        if(HAL_GPIO_ReadPin(GPIOD, GPIO_PIN_10))
        {
              demo_run();                         /* 运行示例程序 */
                while(t<300)
            {
                  delay_ms(1000);
                  t++;
            }
            
        }
        if(HAL_GPIO_ReadPin(GPIOD, GPIO_PIN_9))
        {
             demo_run_yl();                         /* 运行示例程序 */
                while(t<300)
            {
                  delay_ms(1000);
                  t++;
            }
           
        }
        
    }
    
}
