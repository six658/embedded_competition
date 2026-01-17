/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2023 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "spi.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "EPD_Test.h"
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "EPD_3in52.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
uint8_t RxData = 0 ;                     //接收单字节
uint8_t RxBuffer[100];              //存储接收字符串
uint8_t RxIndex = 0;                //接收计数

extern int choose_day;
extern int choose_course;
int page = 0;//0:首页 1:课表 2:课表选择 3:换课界面 0-3
int DU_times = 0;//记录局刷次数,每5次局刷调用一次全刷
extern int choose;
int old_page = 0;
int old_day = 0;
int old_course = 0;
int old_course_chosen = 0;

extern int hour;
extern int min;
extern int temp;
extern int humi;
extern int day_condition;//周几;
extern int light;
int jug = 0;//0:时钟更新(每分钟都要更新) 1:按键更新
int rcv = 0;//是否接收到更新 0:未接受到 1:接收到
// int sleep_condition = 0;//是否睡眠 0-未睡眠 1-睡眠状态

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void key_value_handle()
{
  switch (strlen(RxBuffer)) {
  case 1://按钮触发
    jug = 1;
    int compare_value = 0;
    compare_value = strcmp((char*)RxBuffer, "0");

    // 确定显示页面
    switch (compare_value) {
      case 1:
        page--;
        break;
      case 3:
        page++;
        break;
    }

    if (page < 0)
      page = 0;
    else if (page > 3)
      page = 3;
    if (page == 0)//将要显示首页
    {
      jug = 0;//调用长数据显示模式,而不再调用按钮显示
    }
    
    switch (page) {
      case 2:
        switch (compare_value) {
          case 2:
            choose_course--;
            break;
          case 6:
            choose_course++;
            break;
          case 5:
            choose_day--;
            break;
          case 7:
            choose_day++;
            break;
        }

        // 防溢出
        if (choose_course < 0)
          choose_course = 0;
        else if (choose_course > 3)
          choose_course = 3;

        if (choose_day < 0)
          choose_day = 0;
        else if (choose_day > 4)
          choose_day = 4;
        break;

      case 3:
        switch (compare_value) {
          case 2:
            choose--;
            break;
          case 6:
            choose++;
            break;
        }

        
        // 防溢出
        if (choose < 0)
          choose = 0;
        else if (choose > 5)
          choose = 5;
        break;
    }
    break;

  default://接收到时间数据
    sscanf(RxBuffer,"%d:%d:%d:%d:%d:%d!",&hour,&min,&day_condition,&temp,&humi,&light);
    if (page == 0)//正在首页上
    {
      jug = 0;
      
    }
    rcv = 1;//接收到数据
    break;
}

	
  

  
}	
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART3)
    {
        if (RxData != '!') // 接收到的字符不是换行符时
        {
            RxBuffer[RxIndex++] = RxData; // 存储接收到的字符
        }
        else
        {
            RxBuffer[RxIndex] = '\0'; // 字符串结束符
					printf("receive data: %s\r\n", RxBuffer);
			      key_value_handle();
					printf("Course: %d\r\n", choose_course);
					printf("Day   : %d\r\n", choose_day);
            RxIndex = 0; // 重置索引
          
        }
        
        HAL_UART_Receive_IT(&huart3, &RxData, 1); // 继续开启接收中断
    }
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_SPI1_Init();
  MX_USART1_UART_Init();
  MX_USART3_UART_Init();
  /* USER CODE BEGIN 2 */
  printf("opening\n\r");
  
  opening();

  
  HAL_UART_Receive_IT(&huart3,&RxData,1);						//接收中断开启函数

  
  
  Home_display();
  // DEV_Delay_ms(2000);

  // Home_display();
  // DEV_Delay_ms(1000);
  // Select_display();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */
    
    /* USER CODE BEGIN 3 */
    switch (jug)
    {
    case 1://按键确实触发需要唤醒
      
      
        if (page != old_page || choose_course != old_course || choose_day != old_day || choose != old_course_chosen)
      {
        switch (page)
        {
        case 0:
          Home_display();//回到主页面,现默认进行一次全数据传输,会令jug = 0,不再需要jug = 0;
          // jug = 0;
          break;
        case 1:
          Timetable_display(1);
          break;
        case 2:
          Timetable_display(2);
          break;
        case 3:
          Select_display(choose_day,choose_course);
          break;
        default:
          break;
        }
        old_page = page;
        old_course = choose_course;
        old_day = choose_day;
        old_course_chosen = choose;
      }

      break;
    
    }

    if ((jug == 0 || page == 0) && rcv == 1)
    {
      
      Home_display();
      old_page = 0;
      rcv = 0;
    }
    
    HAL_Delay(50);


  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 72;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
