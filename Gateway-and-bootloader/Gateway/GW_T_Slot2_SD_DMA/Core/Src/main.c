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
#include "cmsis_os.h"
#include "aes.h"
#include "crc.h"
#include "dma.h"
#include "app_fatfs.h"
#include "rtc.h"
#include "spi.h"
#include "subghz.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "FLoRa api.h"
//#include "app_fatfs.h"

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
// In app_freertos.c or another .c file

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void MX_FREERTOS_Init(void);
/* USER CODE BEGIN PFP */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin){
//	printf("\t\t<>Pin\n");
	if((GPIO_Pin  == GPIO_PIN_12)||(GPIO_Pin  == GPIO_PIN_15))
	{
//		printf("Spi int\n");
		OnSPIRXRide(GPIO_Pin);
	}
//	printf("\t\t<>In the Interrupt\n");
	if(GPIO_Pin == GPIO_PIN_11)
	{
//		printf("\t\t<>In the ConfigReq_Pin\n");
		OnSPICOnfig();
	}



}

void HAL_SPI_TxRxCpltCallback(SPI_HandleTypeDef *hspi)
{



	if (hspi == &hspi1) {
//		printf("DoneSpiExp\n");
		OnSpiESpComp();
	}
}

void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi)
{
	if(hspi == &hspi2)
	{
		OnSpiR_TxComp();

	}
}
void HAL_SPI_RxCpltCallback(SPI_HandleTypeDef *hspi)
{
	if(hspi == &hspi2)
	{
		OnSpiR_RxComp();

	}
}
//const uint8_t UARTBUFFER_SIZE =64;
//
// uint8_t UARTBuffer[BUFFER_SIZE];
// uint8_t UARTbyte;
// uint8_t UARTindex = 0;
// uint8_t UARTAvialable = 0;

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	if (huart->Instance == USART1)
	{
//		printf("%d-%02X_", UARTBufferVra.UARTBufferIndex, UARTBufferVra.UARTBuffer[UARTBufferVra.UARTBufferIndex]);
		switch (UARTBufferVra.currentReceiveState)
		{
		case WAIT_FOR_SOF: // 0
			if (UARTBufferVra.UARTBuffer[0] == OTA_Pra_SOF)
			{
				UARTBufferVra.available = 0;
				UARTBufferVra.currentReceiveState = RECEIVE_TYPE;
				UARTBufferVra.UARTBufferIndex = 1;
			}
			HAL_UART_Receive_IT(&huart1, &UARTBufferVra.UARTBuffer[UARTBufferVra.UARTBufferIndex], 1); // type
			break;
		case RECEIVE_TYPE: // 1

			UARTBufferVra.currentReceiveState = RECEIVE_LENGTH;
			UARTBufferVra.UARTBufferIndex = 2;
			HAL_UART_Receive_IT(&huart1, &UARTBufferVra.UARTBuffer[UARTBufferVra.UARTBufferIndex], 2); // len
			break;
		case RECEIVE_LENGTH: // 2
			UARTBufferVra.UARTBufferIndex += 2;

			// 4
			UARTBufferVra.ExpectedDataLength = *(uint16_t *)&UARTBufferVra.UARTBuffer[2]; // 1
			if (UARTBufferVra.ExpectedDataLength <= OTA_Pra_DATA_MAX_SIZE)
			{

				UARTBufferVra.currentReceiveState = RECEIVE_DATA;
				HAL_UART_Receive_IT(&huart1, &UARTBufferVra.UARTBuffer[UARTBufferVra.UARTBufferIndex], UARTBufferVra.ExpectedDataLength);
			}
			else
			{
				UARTBufferVra.currentReceiveState = WAIT_FOR_SOF;
				UARTBufferVra.UARTBufferIndex = 0;
				HAL_UART_Receive_IT(&huart1, &UARTBufferVra.UARTBuffer[UARTBufferVra.UARTBufferIndex], 1);
			}

			break;
		case RECEIVE_DATA:
			UARTBufferVra.UARTBufferIndex += UARTBufferVra.ExpectedDataLength;
			HAL_UART_Receive_IT(&huart1, &UARTBufferVra.UARTBuffer[UARTBufferVra.UARTBufferIndex], 4);
			UARTBufferVra.currentReceiveState = RECEIVE_CRC;

			break;
		case RECEIVE_CRC: // 5 .. //5+4=9
			UARTBufferVra.currentReceiveState = RECEIVE_EOF;
			UARTBufferVra.UARTBufferIndex += 4;
			HAL_UART_Receive_IT(&huart1, &UARTBufferVra.UARTBuffer[UARTBufferVra.UARTBufferIndex], 1);

			break;
		case RECEIVE_EOF:
			if (UARTBufferVra.UARTBuffer[UARTBufferVra.UARTBufferIndex] == OTA_Pra_EOF)
			{
				// Process the received packet here or set a flag

				UARTBufferVra.available = 1;
			}
			// Reset the state machine for the next packet
			break;
		}

	}
}


//

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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
  MX_DMA_Init();
  MX_SPI2_Init();
  MX_AES_Init();
  MX_RTC_Init();
  MX_SUBGHZ_Init();
  MX_USART2_UART_Init();
  MX_SPI1_Init();
  MX_USART1_UART_Init();
  MX_CRC_Init();
  MX_FATFS_Init();
  /* USER CODE BEGIN 2 */
  HAL_UART_Receive_IT(&huart1, &UARTBufferVra.UARTBuffer[0], 1); // Ready to receive next byte
  printf("GW-t V2 \n");
  HAL_GPIO_WritePin(T_busy_GPIO_Port, T_busy_Pin, GPIO_PIN_SET);//free
//	for(uint16_t 0; id )
//	HAL_Delay(1000);
//	vTaskSuspend(ToEspHandle);
//	vTaskSuspend(SendAKLEDHandle);m
//
//	Disable_GPIO_Interrupt(GPIO_PIN_12);//
//	Disable_GPIO_Interrupt(GPIO_PIN_15);//


//  printf("\n\t\t\tLg: Testing the SD\r\n");
//  uint8_t dataBuffer[2000]={0};
//  char fileName[100]={0};
//  uint16_t id = 1;
//  while(1){
//  	sprintf(fileName,"/BinFile/TUBinFile/1/Data_%u.txt",id);
//  	printf("\nReading From the %s\n",fileName);
//      if(!readingFromthefile(fileName,dataBuffer , sizeof(dataBuffer)))
//      {
////      	break;
//      	printf("Reading fail\n");
//      }
//      else
//      {
//      	id++;
//      }
//  }
  /* USER CODE END 2 */

  /* Call init function for freertos objects (in cmsis_os2.c) */
  MX_FREERTOS_Init();

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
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

  /** Configure LSE Drive Capability
  */
  HAL_PWR_EnableBkUpAccess();
  __HAL_RCC_LSEDRIVE_CONFIG(RCC_LSEDRIVE_LOW);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_LSI|RCC_OSCILLATORTYPE_LSE
                              |RCC_OSCILLATORTYPE_MSI;
  RCC_OscInitStruct.LSEState = RCC_LSE_ON;
  RCC_OscInitStruct.MSIState = RCC_MSI_ON;
  RCC_OscInitStruct.MSICalibrationValue = RCC_MSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_11;
  RCC_OscInitStruct.LSIDiv = RCC_LSI_DIV1;
  RCC_OscInitStruct.LSIState = RCC_LSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure the SYSCLKSource, HCLK, PCLK1 and PCLK2 clocks dividers
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK3|RCC_CLOCKTYPE_HCLK
                              |RCC_CLOCKTYPE_SYSCLK|RCC_CLOCKTYPE_PCLK1
                              |RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_MSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.AHBCLK3Divider = RCC_SYSCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM1 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM1)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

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
	  printf("IN the Error_Handler\n");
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
