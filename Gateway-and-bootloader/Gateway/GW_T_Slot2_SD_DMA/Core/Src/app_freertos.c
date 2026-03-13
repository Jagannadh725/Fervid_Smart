/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * File Name          : app_freertos.c
 * Description        : Code for freertos applications
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2023 STMicroelectronics.
 * All rights reserved.  
 *x`
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "OTA_Upload.h"
#include "OTAEndDevice.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
#define ResetAfter 86400000UL
#define GraceTimeLimit 30000UL

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

const uint8_t RecivedFromTxComp[LoRaDataSize];

ConfigPra ConfigVra ={0};
AKLPra AKLVRA={0};

DataHandler DataVar;
RxSpipara RxSpiVar;
ESPSpipara ESPSpiVar;

//
UARTBufferPra UARTBufferVra ={0};

uint8_t txbuffer[] = { 0x01, 0x0A, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09,
		0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15,
		0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x0A, 0x1F, 0x0A };

//Test
uint32_t Rigth = 0, Wrong = 0, FunctionFailed = 0;
uint32_t ESPRigth = 0, ESPWrong = 0, ESPFunctionFailed = 0;
//RTC
RTC_TimeTypeDef sTime = {0};
RTC_DateTypeDef sDate = {0};

//
uint32_t StartGraceTimeFor24RST = 0;
uint32_t RunTime = 0;


/* USER CODE END Variables */
osThreadId ToEspHandle;
uint32_t ToEspBuffer[ 500 ];
osStaticThreadDef_t ToEspControlBlock;
osThreadId FromGWRxHandle;
uint32_t FromGWRxBuffer[ 5000 ];
osStaticThreadDef_t FromGWRxControlBlock;
osThreadId ConfigBuffHandle;
osMutexId myMutexHandle;

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
void SENDAKLENDDevice();
void SPIOverRunClear_SPI2();
uint16_t DataInitCal(uint8_t *Data,uint8_t len) ;
void SPI_Reset(SPI_HandleTypeDef *hspi)
{
    // Deinitialize the SPI peripheral
    if (HAL_SPI_DeInit(hspi) != HAL_OK) {
        // Handle the deinitialization error
    }

    // Reinitialize the SPI peripheral
    if (HAL_SPI_Init(hspi) != HAL_OK) {
        // Handle the initialization error
    }
}

/* USER CODE END FunctionPrototypes */

void StartToEsp(void const * argument);
void StartFromGWRx(void const * argument);
void StartConfigBuff(void const * argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/* GetIdleTaskMemory prototype (linked to static allocation support) */
void vApplicationGetIdleTaskMemory( StaticTask_t **ppxIdleTaskTCBBuffer, StackType_t **ppxIdleTaskStackBuffer, uint32_t *pulIdleTaskStackSize );

/* USER CODE BEGIN GET_IDLE_TASK_MEMORY */
static StaticTask_t xIdleTaskTCBBuffer;
static StackType_t xIdleStack[configMINIMAL_STACK_SIZE];
bool extract_data(const volatile uint8_t *buffer, size_t buffer_size, uint8_t * extracted, size_t extracted_size);
void vApplicationGetIdleTaskMemory(StaticTask_t **ppxIdleTaskTCBBuffer, StackType_t **ppxIdleTaskStackBuffer, uint32_t *pulIdleTaskStackSize) {
	*ppxIdleTaskTCBBuffer = &xIdleTaskTCBBuffer;
	*ppxIdleTaskStackBuffer = &xIdleStack[0];
	*pulIdleTaskStackSize = configMINIMAL_STACK_SIZE;
	/* place for user code */
}
/* USER CODE END GET_IDLE_TASK_MEMORY */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

	ConfigVra.ConfigUnAklTCLastSendID = ConfigBufferLength;
  /* USER CODE END Init */
  /* Create the mutex(es) */
  /* definition and creation of myMutex */
  osMutexDef(myMutex);
  myMutexHandle = osMutexCreate(osMutex(myMutex));

  /* USER CODE BEGIN RTOS_MUTEX */
	/* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
	/* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
	/* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
	/* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* definition and creation of ToEsp */
  osThreadStaticDef(ToEsp, StartToEsp, osPriorityIdle, 0, 500, ToEspBuffer, &ToEspControlBlock);
  ToEspHandle = osThreadCreate(osThread(ToEsp), NULL);

  /* definition and creation of FromGWRx */
  osThreadStaticDef(FromGWRx, StartFromGWRx, osPriorityNormal, 0, 5000, FromGWRxBuffer, &FromGWRxControlBlock);
  FromGWRxHandle = osThreadCreate(osThread(FromGWRx), NULL);

  /* definition and creation of ConfigBuff */
  osThreadDef(ConfigBuff, StartConfigBuff, osPriorityIdle, 0, 256);
  ConfigBuffHandle = osThreadCreate(osThread(ConfigBuff), NULL);

  /* USER CODE BEGIN RTOS_THREADS */

	vTaskSuspend(FromGWRxHandle);
//	vTaskSuspend(SendAKLEDHandle);
	vTaskSuspend(ConfigBuffHandle);
	/* add threads, ... */
  /* USER CODE END RTOS_THREADS */

}

/* USER CODE BEGIN Header_StartToEsp */
/**
 * @brief  Function implementing the ToEsp thread.
 * @param  argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartToEsp */
void StartToEsp(void const * argument)
{
  /* USER CODE BEGIN StartToEsp */
	/* Infinite loop */
	for(;;)
	{


		if (osMutexWait(myMutexHandle, osWaitForever) == osOK)
		{
			if((HAL_GetTick()-RunTime)>1000)
			{
				RunTime = HAL_GetTick();
				printf("\n\n\t\tRUNTIME %lu\n\n",(HAL_GetTick() / 60000));
			}
			if ((HAL_GetTick() > ResetAfter) && (StartGraceTimeFor24RST == 0)) {
				printf("\n\t\tStartGraceTimeFor24RST Started \n");
				StartGraceTimeFor24RST = HAL_GetTick();
				HAL_GPIO_WritePin(T_busy_GPIO_Port, T_busy_Pin, GPIO_PIN_RESET);//busy
			}
			//>> If There is Data to send to Esp
			if(DataVar.insert_idx != DataVar.extract_idx)
			{
				if(StartGraceTimeFor24RST != 0)
				{
					if ((HAL_GetTick() - StartGraceTimeFor24RST) > GraceTimeLimit) {
						printf("\n\t\tStartGraceTimeFor24RST over Resting 24RST Started\n");
						HAL_NVIC_SystemReset();
					}
				}

				printf(".");

				//>> Checking the ESP is Busy or Free
				if(HAL_GPIO_ReadPin(Slave_Busy_pin_GPIO_Port, Slave_Busy_pin_Pin) == GPIO_PIN_RESET)
				{
					HAL_GPIO_WritePin(T_busy_GPIO_Port, T_busy_Pin, GPIO_PIN_RESET);//busy
					//>> Clearing the Hold buffers and saving the respective
					memset(ESPSpiVar.SnedToESP,0,sizeof(ESPSpiVar.SnedToESP));
					memset(ESPSpiVar.RecivedFromESP,0,sizeof(ESPSpiVar.RecivedFromESP));
					memcpy(ESPSpiVar.SnedToESP, DataVar.LoRaData[DataVar.extract_idx],sizeof(DataVar.LoRaData[DataVar.extract_idx]));

					printf("\t\t << In the Data Send to the ESP module \n");
					printf("Lg: Send to ESP.  ToBeSend %u,NextIndex %u\n",DataVar.extract_idx,DataVar.insert_idx);


					//>> Generated the Interrupt
					ESPSpiVar.status = SPI_TRF_Reside;

					HAL_GPIO_WritePin(Slave_req_Pin_GPIO_Port, Slave_req_Pin_Pin,GPIO_PIN_SET );
					HAL_GPIO_WritePin(Slave_req_Pin_GPIO_Port, Slave_req_Pin_Pin,GPIO_PIN_RESET );

					bool SPIFunSts  = false;//Used to find the SPI function are executed or not

					//>> Waiting For Esp Synchronized
					uint8_t handshaking[2];
					if(HAL_SPI_Receive(&hspi1,handshaking,2,100) == HAL_OK)
					{
						uint8_t dummy_receive = 0;
						// Read SPI buffer until it's empty
						while(__HAL_SPI_GET_FLAG(&hspi1, SPI_FLAG_RXNE))
						{
							HAL_SPI_Receive(&hspi1, &dummy_receive, 1, 100);
						}

						// Check for SPI errors like overrun and clear them
						if (__HAL_SPI_GET_FLAG(&hspi1, SPI_FLAG_OVR))
						{
							__HAL_SPI_CLEAR_OVRFLAG(&hspi1);
						}

						//>> Sending Data To the Esp
						if(HAL_SPI_Transmit(&hspi1,ESPSpiVar.SnedToESP ,sizeof(ESPSpiVar.SnedToESP),100) == HAL_OK)
						{
							if(HAL_SPI_Receive(&hspi1, ESPSpiVar.RecivedFromESP, sizeof(ESPSpiVar.RecivedFromESP), 100) == HAL_OK)
							{
								SPIFunSts = true;
								uint8_t dummy_receive = 0;
								// Read SPI buffer until it's empty
								while(__HAL_SPI_GET_FLAG(&hspi1, SPI_FLAG_RXNE))
								{
									HAL_SPI_Receive(&hspi1, &dummy_receive, 1, 1000);
								}

								// Check for SPI errors like overrun and clear them
								if (__HAL_SPI_GET_FLAG(&hspi1, SPI_FLAG_OVR))
								{
									__HAL_SPI_CLEAR_OVRFLAG(&hspi1);
								}
							}
							else
							{
								SPIFunSts  = false;
								uint8_t dummy_receive = 0;
								// Read SPI buffer until it's empty
								while(__HAL_SPI_GET_FLAG(&hspi1, SPI_FLAG_RXNE))
								{
									HAL_SPI_Receive(&hspi1, &dummy_receive, 1, 1000);
								}

								// Check for SPI errors like overrun and clear them
								if (__HAL_SPI_GET_FLAG(&hspi1, SPI_FLAG_OVR))
								{
									__HAL_SPI_CLEAR_OVRFLAG(&hspi1);
								}
							}

						}
						else
						{
							SPIFunSts  = false;
							uint8_t dummy_receive = 0;
							// Read SPI buffer until it's empty
							while(__HAL_SPI_GET_FLAG(&hspi1, SPI_FLAG_RXNE))
							{
								HAL_SPI_Receive(&hspi1, &dummy_receive, 1, 1000);
							}

							// Check for SPI errors like overrun and clear them
							if (__HAL_SPI_GET_FLAG(&hspi1, SPI_FLAG_OVR))
							{
								__HAL_SPI_CLEAR_OVRFLAG(&hspi1);
							}
						}
					}
					else
					{
						SPIFunSts  = false;
						uint8_t dummy_receive = 0;
						// Read SPI buffer until it's empty
						while(__HAL_SPI_GET_FLAG(&hspi1, SPI_FLAG_RXNE))
						{
							HAL_SPI_Receive(&hspi1, &dummy_receive, 1, 1000);
						}

						// Check for SPI errors like overrun and clear them
						if (__HAL_SPI_GET_FLAG(&hspi1, SPI_FLAG_OVR))
						{
							__HAL_SPI_CLEAR_OVRFLAG(&hspi1);
						}
					}

					//>> Getting the SPI function Status
					if(SPIFunSts)
					{

						ESPSpiVar.status = SPI_TRF_Complited;

					}
					else
					{

						ESPSpiVar.ESP_SPIFailedCount++;
						ESPFunctionFailed++;
						printf("\tEr:SPI1 with ESP Func Field  ESPRight %lu, ESPWrong %lu ESPFunctionfailed %lu\n",ESPRigth,ESPWrong,ESPFunctionFailed);
						printf(" %02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,", DataVar.LoRaData[DataVar.extract_idx][0], DataVar.LoRaData[DataVar.extract_idx][1], DataVar.LoRaData[DataVar.extract_idx][2], DataVar.LoRaData[DataVar.extract_idx][3], DataVar.LoRaData[DataVar.extract_idx][4],
								DataVar.LoRaData[DataVar.extract_idx][5], DataVar.LoRaData[DataVar.extract_idx][6], DataVar.LoRaData[DataVar.extract_idx][7], DataVar.LoRaData[DataVar.extract_idx][8], DataVar.LoRaData[DataVar.extract_idx][9],
								DataVar.LoRaData[DataVar.extract_idx][10], DataVar.LoRaData[DataVar.extract_idx][11], DataVar.LoRaData[DataVar.extract_idx][12], DataVar.LoRaData[DataVar.extract_idx][13], DataVar.LoRaData[DataVar.extract_idx][14],
								DataVar.LoRaData[DataVar.extract_idx][15]);
						printf("%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X\n",
								DataVar.LoRaData[DataVar.extract_idx][16], DataVar.LoRaData[DataVar.extract_idx][17], DataVar.LoRaData[DataVar.extract_idx][18], DataVar.LoRaData[DataVar.extract_idx][19],
								DataVar.LoRaData[DataVar.extract_idx][20], DataVar.LoRaData[DataVar.extract_idx][21], DataVar.LoRaData[DataVar.extract_idx][22], DataVar.LoRaData[DataVar.extract_idx][23], DataVar.LoRaData[DataVar.extract_idx][24],
								DataVar.LoRaData[DataVar.extract_idx][25], DataVar.LoRaData[DataVar.extract_idx][26], DataVar.LoRaData[DataVar.extract_idx][27], DataVar.LoRaData[DataVar.extract_idx][28], DataVar.LoRaData[DataVar.extract_idx][29],
								DataVar.LoRaData[DataVar.extract_idx][30], DataVar.LoRaData[DataVar.extract_idx][31], DataVar.LoRaData[DataVar.extract_idx][32], DataVar.LoRaData[DataVar.extract_idx][33], DataVar.LoRaData[DataVar.extract_idx][34], DataVar.LoRaData[DataVar.extract_idx][35]);


					}


					//>> SPI transfer successfully completed
					if(ESPSpiVar.status == SPI_TRF_Complited)
					{
						//>> Checking SPI transfer AKL
						if ((ESPSpiVar.RecivedFromESP[3] == DataVar.LoRaData[DataVar.extract_idx][ESPSPIDataSize - 1])&& (ESPSpiVar.RecivedFromESP[2] == DataVar.LoRaData[DataVar.extract_idx][ESPSPIDataSize - 2]))
						{
							//>> SPI transfer AKL verified



							ESPSpiVar.ESP_SPIFailedCount = 0;
							ESPRigth++;
							printf("Lg:SPI1 with ESP AKl Is Verified updating the index  ESPRight %lu, ESPWrong %lu ESPFunctionfailed %lu\n",ESPRigth,ESPWrong,ESPFunctionFailed);

							//>> Updating the ToBeSend of data
							DataVar.extract_idx = (DataVar.extract_idx + 1) % LoraBufferlength;


							printf("Lg: Received Time %02d:%02d:%02d %02d-%02d-%02d\n",ESPSpiVar.RecivedFromESP[4],ESPSpiVar.RecivedFromESP[5],ESPSpiVar.RecivedFromESP[6],ESPSpiVar.RecivedFromESP[7],ESPSpiVar.RecivedFromESP[8],ESPSpiVar.RecivedFromESP[9]);

							if(HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BCD)!= HAL_OK)
							{
								printf("Er: RTC get time failed\n");
							}

							if(HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BCD)!= HAL_OK)
							{
								printf("Er: RTC get date failed\n");
							}
							printf("Lg: RTC = %02d:%02d:%02d %02d-%02d-%02d\n",sTime.Hours,sTime.Minutes,sTime.Seconds,sDate.Date,sDate.Month,sDate.Year);

							//>> Saving the RTC Time gated from the ESP

							if((sTime.Hours != ESPSpiVar.RecivedFromESP[4]) || (sTime.Minutes != ESPSpiVar.RecivedFromESP[5]) || (sDate.Date != ESPSpiVar.RecivedFromESP[7]) || (sDate.Month != ESPSpiVar.RecivedFromESP[8]) || (sDate.Year != ESPSpiVar.RecivedFromESP[9]))
							{
								sTime.Hours = ESPSpiVar.RecivedFromESP[4];
								sTime.Minutes = ESPSpiVar.RecivedFromESP[5];
								sTime.Seconds = ESPSpiVar.RecivedFromESP[6];
								sTime.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
								sTime.StoreOperation = RTC_STOREOPERATION_RESET;
								sDate.Date = ESPSpiVar.RecivedFromESP[7];
								sDate.Month = ESPSpiVar.RecivedFromESP[8];
								sDate.Year = ESPSpiVar.RecivedFromESP[9];
								if (HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BCD) != HAL_OK)
								{
									printf("Er: RTC set time failed\n");
								}
								else {
									printf("Lg: RTC set Done\n");
								}


								if (HAL_RTC_SetDate(&hrtc, &sDate, RTC_FORMAT_BCD) != HAL_OK)
								{
									printf("Er: RTC set date failed\n");
								}
								else {
									printf("Lg: RTC set Done\n");
								}

							}
						}
						else
						{
							//>> SPI transfer AKL not verified
							SPI_Reset(&hspi1);

							ESPSpiVar.ESP_SPIFailedCount++;
							ESPWrong++;
							printf("\tER:SPI1 with ESP AKL Failed  ESPRight %lu, ESPWrong %lu ESPFunctionfailed %lu\n",ESPRigth,ESPWrong,ESPFunctionFailed);

						}
						if(ESPSpiVar.ESP_SPIFailedCount > 5000)
						{
							printf("\t\t### SPI communication To the ESP module failed reseting the T module ###\n");
							HAL_NVIC_SystemReset();
						}

					}
					printf("\t\t << End the Data Send to the ESP module \n");
					if(StartGraceTimeFor24RST == 0 )
					{
						HAL_GPIO_WritePin(T_busy_GPIO_Port, T_busy_Pin, GPIO_PIN_SET);//free
					}
					else
					{
						HAL_GPIO_WritePin(T_busy_GPIO_Port, T_busy_Pin, GPIO_PIN_RESET);//busy
					}

				}



			}
			else
			{
				if(StartGraceTimeFor24RST !=0 )
				{
					printf("\n\t\tResting 24RST Started\n");
					HAL_NVIC_SystemReset();
				}
			}

			 osMutexRelease(myMutexHandle);
		}
		if(StartGraceTimeFor24RST == 0 )
		{
			HAL_GPIO_WritePin(T_busy_GPIO_Port, T_busy_Pin, GPIO_PIN_SET);//free
		}
		else
		{
			HAL_GPIO_WritePin(T_busy_GPIO_Port, T_busy_Pin, GPIO_PIN_RESET);//busy
		}

		osDelay(100);
	}
  /* USER CODE END StartToEsp */
}

/* USER CODE BEGIN Header_StartFromGWRx */
/**
 * @brief Function implementing the FromGWRx thread.
 * @param argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartFromGWRx */
void StartFromGWRx(void const * argument)
{
  /* USER CODE BEGIN StartFromGWRx */
	/* Infinite loop */
	for (;;) {
		//>> Checking is if the getting Any UART Data Request Form the ESP


        if (UARTBufferVra.Interrupt == 1)
        {
        	//>> Suspend All other Events
        	UARTBufferVra.Interrupt = 0;
        	vTaskSuspend(ToEspHandle);


        	Disable_GPIO_Interrupt(GPIO_PIN_12);//
        	Disable_GPIO_Interrupt(GPIO_PIN_15);//


            printf("\n\t\t\t<< Processing the UART Data >>\n");

            //>> Waiting For UART Data to available
            uint32_t timein = HAL_GetTick();
            while(!UARTBufferVra.available)
            {
            	if((HAL_GetTick()-timein)>10000)
            	{
            		printf("\t\t### UART perform TimeOut ###\n");
            		break;

            	}
            	HAL_Delay(1);
            }

            //>> UART Data is available
            if(UARTBufferVra.available)
            {
            	printf("Lg:- UART = ");
            	for(uint16_t id = 0; id<UARTBufferVra.UARTBufferIndex;id++)
            	{
            		printf("%02X,",UARTBufferVra.UARTBuffer[id]);
            	}

            	printf("\n");
            	//>> Check is it OTA request
                OTA_Pra_COMMAND_ *ProcessUARTBuff = (OTA_Pra_COMMAND_ *)UARTBufferVra.UARTBuffer;
                if (ProcessUARTBuff->packet_type == OTA_Value_PACKET_TYPE_CMD)
                {
                    if (ProcessUARTBuff->cmd == OTA_Value_CMD_Intimated)
                    {
                        printf("Lg:- Received OTA Intimated Command\n");
                        OTA_Pra_GNRL_CFG_ *cfg_holdPr = (OTA_Pra_GNRL_CFG_ *)(CONFIG_FLASH_ADDR);
                        OTA_Pra_GNRL_CFG_ cfg;
                        memcpy(&cfg, cfg_holdPr, sizeof(OTA_Pra_GNRL_CFG_));
                        cfg.reboot_cause = OTA_REQUEST;
                        if (OTA_Write_cfg_to_flash(&cfg) != HAL_OK)
                        {
                            printf("\t\t### Config_Write error ###\n");
                        }
                        else
                        {
                        	//>> Going to Boot-loader
                            printf("Lg:- OTA Request Verified Rebooting!!!\n");
                            HAL_NVIC_SystemReset();
                        }
                    }
                }
				else if (ProcessUARTBuff->packet_type == CMD_HDReset)//> SPI start CMD
				{

					printf("\t\t-->Received the Reset from the ESP\n");
					char* Resp = "OK\r\n";
					if(HAL_UART_Transmit(&huart1, (uint8_t*)Resp, strlen(Resp), 1000)==HAL_OK)
					{
						printf("\tDone sending T StartedSPI AKL to ESP\n");
					}
					else
					{
						printf("\t\t### Failed to send T StartedSPI AKL to ESP ###\n");
					}
					HAL_NVIC_SystemReset();
				}

            }

            //>> Clearing the UART Hold buffer
        	memset(&UARTBufferVra.UARTBuffer,0,sizeof(UARTBufferVra.UARTBuffer));
        	UARTBufferVra.UARTBufferIndex = 0;
        	UARTBufferVra.currentReceiveState = WAIT_FOR_SOF;
        	HAL_UART_Receive_IT(&huart1, &UARTBufferVra.UARTBuffer[0], 1); // Ready to receive next byte

        	//>> Resume All other Events
            printf("Lg: Processing the UART Data End\n");

            Enable_GPIO_Interrupt(GPIO_PIN_12);
            Enable_GPIO_Interrupt(GPIO_PIN_15);
            vTaskResume(ToEspHandle);

        }
        //>> Checking is if the getting Any SPI Data Request Form the R module
		else if (RxSpiVar.status == SPI_TRF_Reside) {
			uint32_t timeout = 0;
			//>> Clearing the Hold buffer and Lora and AKl buffer respectively

			memset(&RxSpiVar.RecivedFromTx, 0, sizeof(RxSpiVar.RecivedFromTx));
			memset(txbuffer,0,sizeof(txbuffer));

//			HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_SET);
//			HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_SET);

			//>> Waiting to receive SPI data from the T module
			RxSpiVar.status = SPI_TRF_Pending;
			uint16_t HoldDataInt =0;
//			DataVar.dataInt = 0;
			if( HAL_SPI_Receive_DMA(&hspi2, RxSpiVar.RecivedFromTx, ESPSPIDataSize)!= HAL_OK)
			{
				SPIOverRunClear_SPI2();
			}

			timeout = HAL_GetTick();

			while(RxSpiVar.status != SPI_TRF_Complited)
			{
				if((HAL_GetTick()-timeout)>120)
				{
					printf("Wr:SPI TimeOut\n");

					break;
				}
//
			}

			if(RxSpiVar.status == SPI_TRF_Complited)
			{
				//>> SPI Data Receive from the R module completed

				//>> Generating SPI transfer AKL
				for (uint8_t i = 0; i < LoRaDataSize; i++) {
					HoldDataInt += RxSpiVar.RecivedFromTx[i];
				}

				txbuffer[0] = (HoldDataInt >> 8) & 0xFF;
				txbuffer[1] = HoldDataInt & 0xFF;
				txbuffer[2] = 1;
				txbuffer[3] = 1;
				txbuffer[4] = 1;
				txbuffer[5] = 1;



			 	uint8_t dummy_receive = 0;
			 	// Read SPI buffer until it's empty
			 	while(__HAL_SPI_GET_FLAG(&hspi2, SPI_FLAG_RXNE))
			 	{
			 		HAL_SPI_Receive(&hspi2, &dummy_receive, 1, 0);
			 	}

			 	// Check for SPI errors like overrun and clear them
			 	if (__HAL_SPI_GET_FLAG(&hspi2, SPI_FLAG_OVR))
			 	{
			 		__HAL_SPI_CLEAR_OVRFLAG(&hspi2);
			 	}

			 	RxSpiVar.status = SPI_AKL_Wating;
				//>> Sending SPI transfer AKL to the R module
				if(HAL_SPI_Transmit_DMA(&hspi2, txbuffer,6)!= HAL_OK)
				{
					SPIOverRunClear_SPI2();
				}
				timeout = HAL_GetTick();

				while(RxSpiVar.status != SPI_AKL_Complited)
				{
					if((HAL_GetTick()-timeout)>120)
					{
						printf("Wr:SPI TimeOut\n");

						break;
					}
	//
				}
				if(RxSpiVar.status == SPI_AKL_Complited)
				{


					printf("\t\t-- Data Receive From the R module --\n");

					printf("Lg: R module SPI transfer AKL at %lu, Datainti Cal %02X,%02X Rec %02X,%02X\n", HAL_GetTick(),txbuffer[0],txbuffer[1],RxSpiVar.RecivedFromTx[LoRaDataSize],RxSpiVar.RecivedFromTx[LoRaDataSize+1]);

					//>> Verifying the DataInit (Kind of CRC) of SPI communication
					if((HoldDataInt != 0) && (RxSpiVar.RecivedFromTx[LoRaDataSize] == txbuffer[0])&&(RxSpiVar.RecivedFromTx[LoRaDataSize+1] == txbuffer[1]))
					{
						if (osMutexWait(myMutexHandle, osWaitForever) == osOK)
						{
							memset(&DataVar.LoRaData[DataVar.insert_idx], 0, sizeof(DataVar.LoRaData[DataVar.insert_idx]));
							memset(&AKLVRA.akldata[AKLVRA.insert_idx], 0, sizeof(AKLVRA.akldata[AKLVRA.insert_idx]));

							Rigth++;
							RxSpiVar.R_SPIFailedCount = 0;
							//>> Storing Received Data in the LoRa buffer

							memcpy(DataVar.LoRaData[DataVar.insert_idx], RxSpiVar.RecivedFromTx, (ESPSPIDataSize-2));

							//SPI DataInit For AKL
							DataVar.LoRaData[DataVar.insert_idx][LoRaDataSize] = txbuffer[0];
							DataVar.LoRaData[DataVar.insert_idx][LoRaDataSize+1] = txbuffer[1];

							//>> Generate The AKL to the End Device
							memset(AKLVRA.akldata[AKLVRA.insert_idx], 0, sizeof(AKLVRA.akldata[AKLVRA.insert_idx]));

							FLoRa_MAC_Struct* Mac_Struct_pr = (FLoRa_MAC_Struct*)&DataVar.LoRaData[DataVar.insert_idx][16];//For Easy access

							FLoRa_AKL_Struct* Akl_Struct_pr = (FLoRa_AKL_Struct*)&AKLVRA.akldata[AKLVRA.insert_idx] ;//For Easy access
				 			if(ConfigVra.ConfigUnAklTucount || ConfigVra.ConfigUnAklTccount)
				 			{
				 	            for(uint8_t id = 0; id < ConfigBufferLength; id++)
				 	            {
					            	if(ConfigVra.Config[id].DeviceID == Mac_Struct_pr->DeviceID)
					            	{
					            		printf("Lg: Received Config TU\n");
					            		if (memcmp(DataVar.LoRaData[DataVar.insert_idx],ConfigVra.Config[id].ConfigDate , 16) == 0)
					            		{
					            			printf("Lg: TU %u Config AKL matched\n",ConfigVra.Config[id].DeviceID);
					            			memset(&ConfigVra.Config[id] ,0,sizeof(ConfigVra.Config[id]));
					            		}
					            		else
					            		{
					            			printf("Lg: TU %u Config AKL not matched\n",ConfigVra.Config[id].DeviceID);
					            			printf("Config = \n");
					            			for(uint8_t idx = 0; idx<16; idx++)
					            			{
					            				printf("%02X,",ConfigVra.Config[id].ConfigDate[idx]);
					            			}
					            			printf("\n");
					            			printf("In Data = \n");
					            			for(uint8_t idx = 0; idx<16; idx++)
					            			{
					            				printf("%02X,",DataVar.LoRaData[DataVar.insert_idx][idx]);
					            			}
					            			printf("\n");
					            		}

							            ConfigVra.ConfigUnAklTucount = 0;
							            ConfigVra.ConfigUnAklTccount = 0;

							            for(uint8_t id = 0; id < ConfigBufferLength; id++)
							            {
							            	if(ConfigVra.Config[id].Status == 1)
							            	{
								            	if(ConfigVra.Config[id].RxMode == 1)
								            	{
								            		ConfigVra.ConfigUnAklTccount++;
								            	}
								            	else if(ConfigVra.Config[id].RxMode == 0)
								            	{
								            		ConfigVra.ConfigUnAklTucount++;
								            	}

							            	}

							            }
							            printf("Lg: TuConifg %u TC config %u\n",ConfigVra.ConfigUnAklTucount,ConfigVra.ConfigUnAklTccount);
							            break;
					            	}

				 	            }
				 			}



							Akl_Struct_pr->DeviceID = Mac_Struct_pr->DeviceID;

							//>> Verifying the DataInit of Application pay-load of the end device
							uint16_t dataIntRecived = 0;
							for (uint8_t i = 0; i < 16; i++) {
								dataIntRecived += DataVar.LoRaData[DataVar.insert_idx][i];
							}


							Akl_Struct_pr->Fcrt = (Mac_Struct_pr->Fcrt == TUPayloadMAC)?TUPayloadAKL:TCPayloadAKL ;// AKL frametype
							Akl_Struct_pr->dataInTBool = (dataIntRecived == (Mac_Struct_pr->APP_dataInT));

							printf("Lg:- Generating AKL data Rec %u Cal %u\n",Mac_Struct_pr->APP_dataInT,dataIntRecived);

							if(!Akl_Struct_pr->dataInTBool)
							{
								printf("\t\t### Received Data of ID %u Datainit is not verified ###\n",Akl_Struct_pr->DeviceID);
							}

							//>> updating the nextindex of the LoRa buffer
						    DataVar.insert_idx  = (DataVar.insert_idx  + 1) %  LoraBufferlength;
						    if (DataVar.insert_idx  == DataVar.extract_idx)
						    {
						        DataVar.extract_idx = (DataVar.extract_idx + 1) % LoraBufferlength;
						    }

							printf("Lg:R SPI Data transfer insert_idx %u extract_idx %u Right %lu, Wrong %lu Functionfailed %lu, \n",
									DataVar.insert_idx,DataVar.extract_idx,Rigth,Wrong,FunctionFailed);


							if(HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BCD)!= HAL_OK)
							{

								printf("Er: RTC get time failed\n");
							}
							if(HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BCD) != HAL_OK)
							{
								printf("Er: RTC get date failed\n");
							}


							Akl_Struct_pr->Hours = sTime.Hours ;
							Akl_Struct_pr->Minutes = sTime.Minutes ;
							Akl_Struct_pr->Date = sDate.Date ;
							Akl_Struct_pr->Month = sDate.Month ;
							Akl_Struct_pr->year = sDate.Year;

							Akl_Struct_pr->DataInit = DataInitCal(AKLVRA.akldata[AKLVRA.insert_idx],14);


							//>> updating the nextindex of the AKL buffer
						    AKLVRA.insert_idx  = (AKLVRA.insert_idx  + 1) %  akldataBufferlength;
						    if (AKLVRA.insert_idx  == AKLVRA.extract_idx)
						    {
						        AKLVRA.extract_idx = (AKLVRA.extract_idx + 1) % akldataBufferlength;
						    }

						    SENDAKLENDDevice();
							osMutexRelease(myMutexHandle);
						}

					}
					else
					{
						SPIOverRunClear_SPI2();
						//>> Not Verified the DataInit (Kind of CRC) of SPI communication
						RxSpiVar.R_SPIFailedCount++;
						Wrong++;
						//Storing in the buffer
						printf("\t\t### R SPI Akl Verified Failed Right %lu, Wrong %lu Functionfailed %lu Failed count %hu ###\n",
								Rigth,Wrong,FunctionFailed,RxSpiVar.R_SPIFailedCount);

						printf("Lg: Receiving From the RX\n%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X ", RxSpiVar.RecivedFromTx[0], RxSpiVar.RecivedFromTx[1], RxSpiVar.RecivedFromTx[2], RxSpiVar.RecivedFromTx[3], RxSpiVar.RecivedFromTx[4],
								RxSpiVar.RecivedFromTx[5], RxSpiVar.RecivedFromTx[6], RxSpiVar.RecivedFromTx[7], RxSpiVar.RecivedFromTx[8], RxSpiVar.RecivedFromTx[9],
								RxSpiVar.RecivedFromTx[10], RxSpiVar.RecivedFromTx[11], RxSpiVar.RecivedFromTx[12], RxSpiVar.RecivedFromTx[13], RxSpiVar.RecivedFromTx[14],
								RxSpiVar.RecivedFromTx[15]);
						printf("%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X\n",
								RxSpiVar.RecivedFromTx[16], RxSpiVar.RecivedFromTx[17], RxSpiVar.RecivedFromTx[18], RxSpiVar.RecivedFromTx[19],
								RxSpiVar.RecivedFromTx[20], RxSpiVar.RecivedFromTx[21], RxSpiVar.RecivedFromTx[22], RxSpiVar.RecivedFromTx[23], RxSpiVar.RecivedFromTx[24],
								RxSpiVar.RecivedFromTx[25], RxSpiVar.RecivedFromTx[26], RxSpiVar.RecivedFromTx[27], RxSpiVar.RecivedFromTx[28], RxSpiVar.RecivedFromTx[29],
								RxSpiVar.RecivedFromTx[30], RxSpiVar.RecivedFromTx[31], RxSpiVar.RecivedFromTx[32], RxSpiVar.RecivedFromTx[33], RxSpiVar.RecivedFromTx[34], RxSpiVar.RecivedFromTx[35]);



					}
				}
				else
				{
					SPIOverRunClear_SPI2();
					printf("\t\t### Failed R SPI AKL ###\n");
					FunctionFailed++;
					//Storing in the buffer
					printf("\t\t### SPI Func transmit Failed  Right %lu, Wrong %lu Function failed %lu ###\n",
							Rigth,Wrong,FunctionFailed);
					RxSpiVar.R_SPIFailedCount++;

				}
			}
			else
			{
				SPIOverRunClear_SPI2();
				printf("\t\t### Failed RXSPI Data ###\n");
				FunctionFailed++;
				//Storing in the buffer
				printf("\t\t### SPI Func Receive Failed  Right %lu, Wrong %lu Functionfailed %lu ###\n",
						Rigth,Wrong,FunctionFailed);
				RxSpiVar.R_SPIFailedCount++;
			}

			if(RxSpiVar.R_SPIFailedCount > 10000)
			{
				printf("\t\t### SPI communication from the R module failed reseting the T module ###\n");
				HAL_NVIC_SystemReset();
			}
		}
        printf("\t\t-- End the Data Receive From the R module --\n");
		vTaskSuspend(NULL);
	}
  /* USER CODE END StartFromGWRx */
}

/* USER CODE BEGIN Header_StartConfigBuff */
/**
* @brief Function implementing the ConfigBuff thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartConfigBuff */
void StartConfigBuff(void const * argument)
{
  /* USER CODE BEGIN StartConfigBuff */
  /* Infinite loop */
  for(;;)
  {

	  //>>
	  if(ConfigVra.Configstatus == SPI_TRF_Reside)
	  {
		  ConfigVra.Configstatus = SPI_TRF_Pending;
		  ConfigBuffer ConfigReceive = {0};
		  uint8_t* dataPtr = (uint8_t*)&ConfigReceive;
		  if(HAL_SPI_Receive(&hspi1, dataPtr, sizeof(ConfigBuffer), 100)== HAL_OK)
		  {
		        // Check for overrun error
		        if (__HAL_SPI_GET_FLAG(&hspi1, SPI_FLAG_OVR)) {
		            __HAL_SPI_CLEAR_OVRFLAG(&hspi1);
		            HAL_SPI_DeInit(&hspi1);   // Deinitialize the SPI
		            HAL_SPI_Init(&hspi1);     // Reinitialize the SPI
		        }
		        uint8_t AKL[2] = {0};
		        uint16_t sum = 0;


                for (uint8_t i = 0; i < sizeof(ConfigReceive.ConfigDate); i++) {
                	sum += ConfigReceive.ConfigDate[i];
                }
                sum += ConfigReceive.IsOTA;
                sum += ConfigReceive.RxMode;
                sum += ConfigReceive.DeviceID;

		        AKL[1] = (uint8_t)(sum >> 8);  // High byte
		        AKL[0] = (uint8_t)(sum & 0xFF);  // Low byte
		        // Send ACK
		        if(HAL_SPI_Transmit(&hspi1, AKL, sizeof(AKL), 100)==HAL_OK)
		        {
			        if (ConfigReceive.DataInit == sum)
			        {
			        	ConfigReceive.Status = 1;  // 1 Need to send, 2 Sended, 0 cleared AKL
			            //Saving in the Config Buffer
			            uint8_t IdxClearBuff = ConfigBufferLength;
			            uint8_t IdxSameID = ConfigBufferLength;
			            uint8_t IdxTUSend = ConfigBufferLength;
			            uint8_t IdxTCSend = ConfigBufferLength;
			            uint8_t IdxTUNotSend = ConfigBufferLength;

			            // Iterate over the data array
			            for (uint8_t x = 0; x < ConfigBufferLength; x++) {
			              // Check each condition

			              if ((IdxSameID >= ConfigBufferLength) && (ConfigVra.Config[x].DeviceID == ConfigReceive.DeviceID)) {
			                IdxSameID = x;
			                printf("\t\t << In the Config Buffer\n");
			                printf("Lg: IdxSameID %hu\n", IdxSameID);
			                // break;
			              }
			              if ((IdxClearBuff >= ConfigBufferLength) && (ConfigVra.Config[x].Status == 0)) {
			                IdxClearBuff = x;
			                printf("Lg: IdxClearBuff %hu\n", IdxClearBuff);
			              }
			              if ((IdxTUSend >= ConfigBufferLength) && ((ConfigVra.Config[x].RxMode == 0) && (ConfigVra.Config[x].RxMode == 2))) {
			                IdxTUSend = x;
			                printf("Lg: IdxTUSend %hu\n", IdxTUSend);
			              }
			              if ((IdxTCSend >= ConfigBufferLength) && ((ConfigVra.Config[x].RxMode == 1) && (ConfigVra.Config[x].RxMode == 2))) {
			                IdxTCSend = x;
			                printf("Lg: IdxTCSend %hu\n", IdxTCSend);
			              }
			              if ((IdxTUNotSend >= ConfigBufferLength) && ((ConfigVra.Config[x].RxMode == 0) && (ConfigVra.Config[x].RxMode == 1))) {
			                IdxTUNotSend = x;
			                printf("Lg: IdxTUNotSend %hu\n", IdxTUNotSend);
			              }
			            }

			            uint8_t SelectedId = 0;
			            if (IdxSameID != ConfigBufferLength) {
			              SelectedId = IdxSameID;
			            } else if (IdxClearBuff != ConfigBufferLength) {
			              SelectedId = IdxClearBuff;
			            } else if (IdxTUSend != ConfigBufferLength) {
			              SelectedId = IdxTUSend;
			            } else if (IdxTCSend != ConfigBufferLength) {
			              SelectedId = IdxTCSend;
			            } else if (IdxTUNotSend != ConfigBufferLength) {
			              SelectedId = IdxTUNotSend;
			            }

			            memcpy(&ConfigVra.Config[SelectedId], &ConfigReceive, sizeof(ConfigBuffer));

			            ConfigVra.ConfigUnAklTucount = 0;
			            ConfigVra.ConfigUnAklTccount = 0;

			            for(uint8_t id = 0; id < ConfigBufferLength; id++)
			            {
			            	if(ConfigVra.Config[id].Status == 1)
			            	{
				            	if(ConfigVra.Config[id].RxMode == 1)
				            	{
				            		ConfigVra.ConfigUnAklTccount++;
				            	}
				            	else if(ConfigVra.Config[id].RxMode == 0)
				            	{
				            		ConfigVra.ConfigUnAklTucount++;
				            	}

			            	}

			            }

			            printf("Lg: Config AKL Verified\nSelectedId = %hu, ",SelectedId);
			            printf("IsOTA = %u, ",ConfigVra.Config[SelectedId].IsOTA);
			            printf("DeviceID = %u, ",ConfigVra.Config[SelectedId].DeviceID);
			            printf("RxMode = %hu, ",ConfigVra.Config[SelectedId].RxMode);
			            printf("DataInit = %u, ",ConfigVra.Config[SelectedId].DataInit);
			            printf("Cal DataInit = %u, ",sum);
			            printf("ConfigDate = ");

				        for (uint8_t i = 0; i < (sizeof(ConfigReceive.ConfigDate)); ++i) {
				            printf("%02X,",ConfigReceive.ConfigDate[i]);
				        }
				        printf("\n");
				        printf("ConfigUnAklTccount %hu,ConfigUnAklTucount %hu\n",ConfigVra.ConfigUnAklTccount,ConfigVra.ConfigUnAklTucount);

//				        if(ConfigVra.ConfigUnAklTccount)
//				        {
//				        	xTaskNotifyGive(SendAKLEDHandle);
//				        }

			        }
			        else
			        {
				        // Check for overrun error
				        if (__HAL_SPI_GET_FLAG(&hspi1, SPI_FLAG_OVR)) {
				            __HAL_SPI_CLEAR_OVRFLAG(&hspi1);
				            HAL_SPI_DeInit(&hspi1);   // Deinitialize the SPI
				            HAL_SPI_Init(&hspi1);     // Reinitialize the SPI
				            printf("Er: Config SPI AKL not correct\n");
				        }
				        printf("Er: Config SPI AKL not correct\n");
			            printf("IsOTA = %u, ",ConfigReceive.IsOTA);
			            printf("DeviceID = %u, ",ConfigReceive.DeviceID);
			            printf("RxMode = %hu, ",ConfigReceive.RxMode);
			            printf("DataInit = %hu, ",ConfigReceive.DataInit);
			            printf("Cal DataInit = %u, ",sum);
			            printf("ConfigDate = ");

				        for (uint8_t i = 0; i < (sizeof(ConfigReceive.ConfigDate)); ++i) {
				            printf("%02X,",ConfigReceive.ConfigDate[i]);
				        }
				        printf("\n");



			        }



		        }
		        else
		        {
			        // Check for overrun error
			        if (__HAL_SPI_GET_FLAG(&hspi1, SPI_FLAG_OVR)) {
			            __HAL_SPI_CLEAR_OVRFLAG(&hspi1);
			            HAL_SPI_DeInit(&hspi1);   // Deinitialize the SPI
			            HAL_SPI_Init(&hspi1);     // Reinitialize the SPI
			            printf("Er: Config SPI AKL Function failed\n");
			        }
		            printf("IsOTA = %u, ",ConfigReceive.IsOTA);
		            printf("DeviceID = %u, ",ConfigReceive.DeviceID);
		            printf("RxMode = %hu, ",ConfigReceive.RxMode);
		            printf("DataInit = %hu, ",ConfigReceive.DataInit);
		            printf("Cal DataInit = %u, ",sum);
		            printf("ConfigDate = ");

			        for (uint8_t i = 0; i < (sizeof(ConfigReceive.ConfigDate)); ++i) {
			            printf("%02X,",ConfigReceive.ConfigDate[i]);
			        }
			        printf("\n");

			        printf(" Er: Config SPI AKL Function failed\n");

		        }


		  }
		  else
		  {
		        // Check for overrun error
		        if (__HAL_SPI_GET_FLAG(&hspi1, SPI_FLAG_OVR)) {
		            __HAL_SPI_CLEAR_OVRFLAG(&hspi1);
		            HAL_SPI_DeInit(&hspi1);   // Deinitialize the SPI
		            HAL_SPI_Init(&hspi1);     // Reinitialize the SPI
		            printf("Er: Config SPI Receive Function failed\n");
		        }
		        printf("Er: Config SPI Receive Function failed\n");
		  }
	  }
	  printf("\t\t << End the Config Buffer\n");
	  vTaskSuspend(NULL);
  }
  /* USER CODE END StartConfigBuff */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

bool extract_data(const volatile uint8_t *buffer, size_t buffer_size, uint8_t * extracted, size_t extracted_size) {
    size_t start_index = 0;
    size_t end_index = 0;
    bool start_found = false;
    bool end_found = false;


    printf("\nIn extract_data ");
    // Iterate through the buffer to find the start and end markers
    for (size_t i = 0; i < buffer_size; ++i) {
    	printf("%02X,",buffer[i]);
        if (buffer[i] == 0xAA) {
            start_index = i + 1; // Skip the start marker itself
            start_found = true;
        } else if (buffer[i] == 0xBB && start_found) {
            end_index = i;
            end_found = true;
            break; // Stop after finding the end marker
        }
    }

    if (start_found && end_found && (start_index < end_index)) {
    	printf(" UART Now\n");
        size_t data_length = end_index - start_index;
        if (data_length > 0 && data_length <= extracted_size) {
            // Copy the data between markers
            memcpy(extracted, (const void *)&buffer[start_index], data_length);
            extracted_size = data_length;
            printf(" UART Data fount\n");
            return true;
        }
    }
    return false; // Data extraction failed
}



void OnSPICOnfig(){
//    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    ConfigVra.Configstatus = SPI_TRF_Reside;
    // Notify the task

	BaseType_t CheckYieldConfig;
	CheckYieldConfig  = xTaskResumeFromISR(ConfigBuffHandle);
	portYIELD_FROM_ISR(CheckYieldConfig);
//	printf("\n\t#\n");

}

void OnSpiESpComp(){
	ESPSpiVar.status = SPI_TRF_Complited;
}

void OnSpiR_TxComp(){
	RxSpiVar.status = SPI_AKL_Complited;
}

void OnSpiR_RxComp(){
	RxSpiVar.status = SPI_TRF_Complited;
}
void OnSPIRXRide(uint16_t GPIO_Pin) {
	//  printf("Spireq\n");
	if(GPIO_Pin  == GPIO_PIN_12)
	{
		RxSpiVar.status = SPI_TRF_Reside;
	}
	else if(GPIO_Pin  == GPIO_PIN_15)
	{
		UARTBufferVra.Interrupt = 1;
	}

	BaseType_t CheckYieldRX;
	CheckYieldRX = xTaskResumeFromISR(FromGWRxHandle);
	portYIELD_FROM_ISR(CheckYieldRX);
}

 uint16_t DataInitCal(uint8_t *Data,uint8_t len) {
    uint16_t Rtn = 0;
    for (uint8_t id = 0; id < len; id++) {
        Rtn += Data[id];
    }
    return Rtn;
 }
 void SPIOverRunClear_SPI2()
 {
 	uint8_t dummy_receive;
 	// Read SPI buffer until it's empty
 	while(__HAL_SPI_GET_FLAG(&hspi2, SPI_FLAG_RXNE))
 	{
 		HAL_SPI_Receive(&hspi2, &dummy_receive, 1, 0);
 	}

 	// Check for SPI errors like overrun and clear them
 	if (__HAL_SPI_GET_FLAG(&hspi2, SPI_FLAG_OVR))
 	{
 		__HAL_SPI_CLEAR_OVRFLAG(&hspi2);
 	}

 	HAL_SPI_DeInit(&hspi2);
 	HAL_SPI_Init(&hspi2);
 }

 void SENDAKLENDDevice()
 {
 		uint8_t sendConfigId = ConfigBufferLength;
 		uint8_t In16bytes[16] = {0};
 		//>> Check is there any AKL or Config to Send the End device
 		if(AKLVRA.insert_idx != AKLVRA.extract_idx)
 		{
 			printf("\t\t << In the Send AKL to the End device AKlnextindex %u AklToBeSend %u\n",AKLVRA.insert_idx,AKLVRA.extract_idx);
 			FLoRa_AKL_Struct* Akl_Struct_pr = (FLoRa_AKL_Struct*)&AKLVRA.akldata[AKLVRA.extract_idx] ;//For Easy access
 			printf("\nDeviceID = %u\n",Akl_Struct_pr->DeviceID);
 			//>> Checking is there any Config data for this End device
 			if(ConfigVra.ConfigUnAklTucount || ConfigVra.ConfigUnAklTccount)
 			{
 	            for(uint8_t id = 0; id < ConfigBufferLength; id++)
 	            {
 	            	if((ConfigVra.Config[id].Status == 1))
 	            	{
 	            		if((ConfigVra.Config[id].DeviceID)==(Akl_Struct_pr->DeviceID))
 	            		{
 	            			sendConfigId = id;
 	            			if(ConfigVra.Config[id].RxMode==1)
 	            			{
 	            				ConfigVra.ConfigUnAklTCLastSendID = id;
 	            			}
 	            			break;
 	            		}
 	            	}
 	            }
 			}


 			//>> Init the LoRa RF AKL channel parameters
 			FLoRa_AKT_Init();

 			//>> Encryption AKL data
 			uint16_t uintArrayLength = 16;
 			uint8_t EnData[uintArrayLength];
 			memset(EnData, 0, sizeof(EnData));

 			if(sendConfigId != ConfigBufferLength)
 			{
 				printf("Lg: Configuration for the End Device detected \n");
 				Akl_Struct_pr->Fcrt = (ConfigVra.Config[sendConfigId].RxMode == 0)? TUConfigMACAKL:TCConfigMACAKL;//OTA Request
 				memcpy(In16bytes,ConfigVra.Config[sendConfigId].ConfigDate,16);
 		        if(ConfigVra.Config[sendConfigId].IsOTA ==1)
 		        {
 		        	Akl_Struct_pr->Fcrt = (ConfigVra.Config[sendConfigId].RxMode == 0)? TUOTAConfigMACAKL:TCOTAConfigMACAKL;

 		          	FLoRa_Encrypt16Bytes(Ntwskey0, Ntwskey1, Ntwskey2, Ntwskey3,In16bytes);
 		        	printf("Lg: End Device OTA detected. Encrypted OTA Config Data with network key\n");
 		        }
 		       Akl_Struct_pr->DataInit = DataInitCal(AKLVRA.akldata[AKLVRA.extract_idx],14);
 			}

 			//AKL Unencryption
 			printf("Lg: BufferId %u UnEnAkl = %02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X\n",AKLVRA.extract_idx,AKLVRA.akldata[AKLVRA.extract_idx][0], AKLVRA.akldata[AKLVRA.extract_idx][1], AKLVRA.akldata[AKLVRA.extract_idx][2], AKLVRA.akldata[AKLVRA.extract_idx][3], AKLVRA.akldata[AKLVRA.extract_idx][4],
 					AKLVRA.akldata[AKLVRA.extract_idx][5], AKLVRA.akldata[AKLVRA.extract_idx][6], AKLVRA.akldata[AKLVRA.extract_idx][7], AKLVRA.akldata[AKLVRA.extract_idx][8], AKLVRA.akldata[AKLVRA.extract_idx][9],
 					AKLVRA.akldata[AKLVRA.extract_idx][10], AKLVRA.akldata[AKLVRA.extract_idx][11], AKLVRA.akldata[AKLVRA.extract_idx][12], AKLVRA.akldata[AKLVRA.extract_idx][13], AKLVRA.akldata[AKLVRA.extract_idx][14],
 					AKLVRA.akldata[AKLVRA.extract_idx][15]);
 			uint32_t AESkey[4] ={0};
 			AESkey[0] = Ntwskey0;  //Network key
 			AESkey[1] = Ntwskey1;
 			AESkey[2] = Ntwskey2;
 			AESkey[3] = Ntwskey3;
 			FLoRa_AES_Init(AESkey);
 			if (HAL_CRYP_Encrypt(&hcryp,(uint32_t*)AKLVRA.akldata[AKLVRA.extract_idx],uintArrayLength, (uint32_t*) EnData, TIMEOUT_VALUE)== HAL_OK) {
 				/* Display encrypted Data */
 				printf("Encrypt done\n");

 			} else {
 				/* Processing Error */
 				printf("Encrypt Failed\n");
 			}

 			HAL_CRYP_DeInit(&hcryp);
 			memcpy(AKLVRA.akldata[AKLVRA.extract_idx], EnData,sizeof(EnData));
 			printf("Lg: EnAkl = %02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X\n", AKLVRA.akldata[AKLVRA.extract_idx][0], AKLVRA.akldata[AKLVRA.extract_idx][1], AKLVRA.akldata[AKLVRA.extract_idx][2], AKLVRA.akldata[AKLVRA.extract_idx][3], AKLVRA.akldata[AKLVRA.extract_idx][4],
 					AKLVRA.akldata[AKLVRA.extract_idx][5], AKLVRA.akldata[AKLVRA.extract_idx][6], AKLVRA.akldata[AKLVRA.extract_idx][7], AKLVRA.akldata[AKLVRA.extract_idx][8], AKLVRA.akldata[AKLVRA.extract_idx][9],
 					AKLVRA.akldata[AKLVRA.extract_idx][10], AKLVRA.akldata[AKLVRA.extract_idx][11], AKLVRA.akldata[AKLVRA.extract_idx][12], AKLVRA.akldata[AKLVRA.extract_idx][13], AKLVRA.akldata[AKLVRA.extract_idx][14],
 					AKLVRA.akldata[AKLVRA.extract_idx][15]);

 			//>> Is there any a Config data for this End device
 			if(sendConfigId != ConfigBufferLength)
 			{
 				printf("Lg: Sending Config to End Device of Buffer ID %u,Device ID %u\n",sendConfigId,Akl_Struct_pr->DeviceID);
 				uint8_t tempHold32[32] ={0};
 				//>> Join the Respective AKL Data and Config Data and Send To LoRa End device
 				memcpy(tempHold32, In16bytes, 16);
 				memcpy(&tempHold32[16],AKLVRA.akldata[AKLVRA.extract_idx],16);
 				FLoRa_Tx(tempHold32,sizeof(tempHold32));

 		        printf("Lg: Done sending Counfig ConfigUnAklTccount %hu,ConfigUnAklTucount %hu\n",ConfigVra.ConfigUnAklTccount,ConfigVra.ConfigUnAklTucount);

 		        //>> If it any a OTA request
 		        if(ConfigVra.Config[sendConfigId].IsOTA == 1)
 		        {

 		        	vTaskSuspend(ToEspHandle);
 		        	printf("ToEspHandle vTaskSuspend\n");

 		        	vTaskSuspend(ConfigBuffHandle);
 		        	printf("ConfigBuffHandle vTaskSuspend\n");

 		        	Disable_GPIO_Interrupt(GPIO_PIN_11);//
 		        	printf("Disable_GPIO_Interrupt GPIO_PIN_11\n");

 		        	Disable_GPIO_Interrupt(GPIO_PIN_12);//
 		        	printf("Disable_GPIO_Interrupt GPIO_PIN_12\n");

 		        	Disable_GPIO_Interrupt(GPIO_PIN_15);//
 		        	printf("Disable_GPIO_Interrupt GPIO_PIN_15\n");

 		        	//>> Perform End OTA
 		        	uint16_t OTAENDStatus = OTAEndDeviceperform(ConfigVra.Config[sendConfigId],tempHold32);
 		        	//Generating AKL for the OTA
					uint8_t AKLOTAdata[ESPSPIDataSize]={0};
					FLoRa_APPOTAAKLToServer_Struct* OTAServerAKLPtr = (FLoRa_APPOTAAKLToServer_Struct*)&AKLOTAdata;
					OTAServerAKLPtr->DeviceID = ConfigVra.Config[sendConfigId].DeviceID;
					OTAServerAKLPtr->Fcrtl = OTAAKLUpdate;
					OTAServerAKLPtr->Fport = 0;
					OTAServerAKLPtr->devicetype = ConfigVra.Config[sendConfigId].RxMode?TC:TU;
					OTAServerAKLPtr->AKL = OTAENDStatus;
					OTAServerAKLPtr->Datainit = DataInitCal(AKLOTAdata,14);

					for(uint8_t id = 16;id<32;id++)
					{
						AKLOTAdata[id] = 1;
					}

					DataVar.dataInt = 0;
					for (uint8_t i = 0; i < LoRaDataSize; i++) {
						DataVar.dataInt += AKLOTAdata[i];
					}
					AKLOTAdata[LoRaDataSize] = (DataVar.dataInt >> 8) & 0xFF;
					AKLOTAdata[LoRaDataSize+1] = DataVar.dataInt & 0xFF;
					memcpy(DataVar.LoRaData[DataVar.insert_idx], AKLOTAdata, ESPSPIDataSize);
					//>> updating the nextindex of the LoRa buffer
				    DataVar.insert_idx  = (DataVar.insert_idx  + 1) %  LoraBufferlength;
				    if (DataVar.insert_idx  == DataVar.extract_idx)
				    {
				        DataVar.extract_idx = (DataVar.extract_idx + 1) % LoraBufferlength;
				    }

					//>> Checking the OTA stauts
 		        	if(OTAENDStatus == OTAEnd_Done)
 		        	{
 		        		printf("Lg: Deleting the Config in the Buffer");
 		        		memset(&ConfigVra.Config[sendConfigId],0,sizeof(ConfigBuffer));
 		        	}

 		        	Enable_GPIO_Interrupt(GPIO_PIN_11);//
 		            Enable_GPIO_Interrupt(GPIO_PIN_12);
 		            Enable_GPIO_Interrupt(GPIO_PIN_15);
 		            vTaskResume(ToEspHandle);
 		            vTaskResume(ConfigBuffHandle);
 		        }

 			}
 			else
 			{
 				//>> Send Only AKL data of the Respective End Device
 				printf("Lg: Sending AKL to End Device of \n");
 				FLoRa_Tx(AKLVRA.akldata[AKLVRA.extract_idx],sizeof(AKLVRA.akldata[AKLVRA.extract_idx]));
 				printf("Lg: Send AKL to End Device Done\n");
 			}

 			//>> Updating the ToBeSend index of the AKL buffer
 			AKLVRA.extract_idx = (AKLVRA.extract_idx + 1) % akldataBufferlength;
 		}

 		printf("\t\t << End the Send AKL to the End device AKlnextindex %u AklToBeSend %u\n",AKLVRA.insert_idx,AKLVRA.extract_idx);

 }

/* USER CODE END Application */
