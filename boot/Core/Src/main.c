/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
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
#include "can.h"
#include "crc.h"
#include "iwdg.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "user.h"
#include <math.h> // 添加 math.h 头文件

#define MAX_MOTOR_NUM 16  // 定义系统支持的最大电机数
// 定义 M_PI 常量（如果未定义）
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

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

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/**
 * @brief  4. CAN 数据包解析任务
 * 处理从上位机或其他设备发来的CAN指令。
 */
void Task_CAN_Process(void)
{
    // 轮询4个接收缓冲区
    for(int i = 0; i < 4; i++) {
        // 如果读指针 != 写指针，说明有新数据
        if(RxMessRead[i] != RxMessWrite[i]) {
            RxCanId = RxMessage[i][RxMessRead[i]].Header.StdId; // 获取CAN ID
            CanRxLength = RxMessage[i][RxMessRead[i]].Header.DLC; // 获取数据长度
            
						if( RxCanId == 254 )
						{
							// 调用 command.c 中的解析函数处理数据
							CommandParse(RxMessage[i][RxMessRead[i]].Data, CanRxLength, i);
						}
            
            // 移动读指针 (环形缓冲区)
            RxMessRead[i] = (RxMessRead[i] + 1) % RxMessLength;
        }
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
// 强制设置向量表指向 Bootloader 起始地址
  SCB->VTOR = 0x08000000;
	IWDG->KR = 0xAAAA; // 第一时间喂狗，防止 App 带过来的狗咬死 Bootloader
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
  MX_CAN_Init();
  MX_IWDG_Init();
  MX_CRC_Init();
  /* USER CODE BEGIN 2 */
	
	DriveInit(); // 底层驱动初始化
	ReadDevInfo();// 得到当前伺服的ID号
	HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, LED_ON);
	HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, LED_ON);
	HAL_GPIO_WritePin(LED3_GPIO_Port, LED3_Pin, LED_ON);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
		
		while( ( HAL_GetTick() < 200) || (DevInfoCur.AppUpgradeFlag == 1) )
		//while (1)
		{
		
			    // 轮询4个接收缓冲区
			for(int i = 0; i < 4; i++) {
					// 如果读指针 != 写指针，说明有新数据
					if(RxMessRead[i] != RxMessWrite[i]) {
							RxCanId = RxMessage[i][RxMessRead[i]].Header.StdId; // 获取CAN ID
							CanRxLength = RxMessage[i][RxMessRead[i]].Header.DLC; // 获取数据长度
							
							if( RxCanId == 254 )
							{
								// 调用 command.c 中的解析函数处理数据
								CommandParse(RxMessage[i][RxMessRead[i]].Data, CanRxLength, i);
							}
							
							// 移动读指针 (环形缓冲区)
							RxMessRead[i] = (RxMessRead[i] + 1) % RxMessLength;
					}
			}
			// 喂独立看门狗
			HAL_IWDG_Refresh(&hiwdg);
			
		}

		// 运行app
		HAL_Delay(10);
		HAL_IWDG_Refresh(&hiwdg);
		IapLoadApp(APP_START_ADDRESS);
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

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI|RCC_OSCILLATORTYPE_LSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.LSIState = RCC_LSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI_DIV2;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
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
  while(1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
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
