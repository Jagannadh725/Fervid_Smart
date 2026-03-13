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
#include "aes.h"
#include "crc.h"
#include "dma.h"
#include "rtc.h"
#include "spi.h"
#include "subghz.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "FLoRa api.h"
#include "OTA_Upload.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
//Macros for the Buffer
#define AklHoldSize 4
//For SPI
#define BufferLength 500
#define Buffer_data_size	34
#define SPISendDataSize 36

//
#define ResetAfter 86399980UL
#define GraceTimeLimit 30000UL
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
/*********************** enum ***********************/
//SPI Transfers
typedef enum {
	Spi_init = 0,
	SPI_SendData,
	SPI_DataSended,
	SPI_WantingAKL,
	SPI_RecivedAKL,
	SPI_Error
} SPI_Status;

//UART
typedef enum {
	InterruptInit, InterruptRaised, InterruptClear
} InterruptStatus;

/*********************** Struct ***********************/

//Data buffer
typedef struct {
	uint8_t Run_The_SPI; //1 Can Send to T,0 Can't Send to T
	SPI_Status status;
	uint16_t insert_idx;
	uint16_t extract_idx;
	uint8_t Recive32[Buffer_data_size];
	uint8_t TxLoRaData[BufferLength][Buffer_data_size];
	uint16_t SPI_failcount;
} Buff_Data_pra;
typedef struct {
	uint8_t SendTo[36];
	uint8_t Recive[6];
} SPIPara;
typedef struct {
	InterruptStatus UARTDataStatus;
} UARTDataPra;

UARTDataPra UARTDataVar = { 0 };
FLoRa_RTC_BKPR_Holder RTC_BKPR_values;
FLoRa_RxTxPa RxTxPa;
Buff_Data_pra FLoRa_Spi_Vra;
SPIPara SPITxVra;

// test
#define SPIAKLRecive 6
uint8_t TestSPISend[Buffer_data_size];
uint8_t TestSPIRec[SPIAKLRecive];
uint32_t StartGraceTimeFor24RST = 0;
uint32_t T_BusyTimeHold = 0;

UARTBufferPra UARTBufferVra = { 0 };

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void PerformUART();
void GPIO_Init_Rf();
uint16_t DataInitCal(uint8_t *Data);
void SPIOverRunClear(SPI_HandleTypeDef *hspi);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {

	if (GPIO_Pin == GPIO_PIN_15) {
		UARTDataVar.UARTDataStatus = InterruptRaised;
		printf("\n\t\tInterruptRaised\r\n");
	}
}

void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi) {
	if (hspi == &hspi2) {
		if (FLoRa_Spi_Vra.status == SPI_SendData) {
			FLoRa_Spi_Vra.status = SPI_WantingAKL;
//				HAL_SPI_Receive_DMA(&hspi2, SPITxVra.Recive, sizeof(SPITxVra.Recive));
		}
	}
}

void HAL_SPI_RxCpltCallback(SPI_HandleTypeDef *hspi) {
	if (hspi == &hspi2) {
		if (FLoRa_Spi_Vra.status == SPI_WantingAKL) {
			FLoRa_Spi_Vra.status = SPI_RecivedAKL;
//				HAL_GPIO_WritePin(spi2_cs_GPIO_Port, spi2_cs_Pin, GPIO_PIN_SET);
		}
	}
}

void FLoRa_Run() {
//		printf("\n\t\t--- In Flora Run ---\n");
	switch (FLoRa_GetActiveStatus()) {

	case Status_RxDone: // Received Data From the End Device
		printf("\n\t\t--- Rx Done ---\n");

		FLoRa_ClearActiveStatus();
		PacketStatus_t packetStatus;
		FLoRa_GetRxPayload(&RxTxPa, &packetStatus);

		switch (RxTxPa.rxSize) {
		case 32: // If size is 32 then filling in the buffer

			FLoRa_Decrypt16Bytes(Ntwskey0, Ntwskey1, Ntwskey2, Ntwskey3,
					&RxTxPa.rxBuffer[16]);
			FLoRa_MAC_Struct *MAC_Ptr = (FLoRa_MAC_Struct*) &RxTxPa.rxBuffer[16];
			uint16_t DataIni = DataInitCal(&RxTxPa.rxBuffer[16]);
			if (DataIni == MAC_Ptr->dataInit) {
				memset(FLoRa_Spi_Vra.TxLoRaData[FLoRa_Spi_Vra.insert_idx], 0,
						sizeof(FLoRa_Spi_Vra.TxLoRaData[FLoRa_Spi_Vra.insert_idx]));
				memcpy(FLoRa_Spi_Vra.TxLoRaData[FLoRa_Spi_Vra.insert_idx],
						RxTxPa.rxBuffer, 32);

				printf(
						"\t\tDevice ID %u\n\nLg Data From End  Rssi = %d SNR = %d\n",
						(uint16_t) ((FLoRa_Spi_Vra.TxLoRaData[FLoRa_Spi_Vra.insert_idx][17]
								<< 8)
								| FLoRa_Spi_Vra.TxLoRaData[FLoRa_Spi_Vra.insert_idx][16]),
						packetStatus.Params.LoRa.RssiPkt,
						packetStatus.Params.LoRa.SnrPkt);
				printf("Lg:- Received 32 bytes data and MAC is decrypted\n");
				FLoRa_Spi_Vra.TxLoRaData[FLoRa_Spi_Vra.insert_idx][32] =
						(uint8_t) abs(packetStatus.Params.LoRa.RssiPkt);
				FLoRa_Spi_Vra.TxLoRaData[FLoRa_Spi_Vra.insert_idx][33] =
						(int8_t) packetStatus.Params.LoRa.SnrPkt;

				for (uint16_t id = 0; id < 34; id++) {
					printf("%02X,",
							FLoRa_Spi_Vra.TxLoRaData[FLoRa_Spi_Vra.insert_idx][id]);
				}
				printf("\n");

				//Updating the buffer index
				printf(
						"Lg:- Updating the Insert index Before insert_idx %u extract_idx %u, ",
						FLoRa_Spi_Vra.insert_idx, FLoRa_Spi_Vra.extract_idx);
				FLoRa_Spi_Vra.insert_idx = (FLoRa_Spi_Vra.insert_idx + 1)
						% BufferLength;
				if (FLoRa_Spi_Vra.insert_idx == FLoRa_Spi_Vra.extract_idx) {
					FLoRa_Spi_Vra.extract_idx = (FLoRa_Spi_Vra.extract_idx + 1)
							% BufferLength;
				}
				printf("After insert_idx %u extract_idx %u\n",
						FLoRa_Spi_Vra.insert_idx, FLoRa_Spi_Vra.extract_idx);
			} else {
				printf(
						"\t\t### Received data MAC DataInit is not match Cal %u Rec %u ###\n",
						DataIni, MAC_Ptr->dataInit);
			}

			printf("=> Done\n");
			break;
		default:
			printf("######## Size is not 32 it is %u ########", RxTxPa.rxSize);
			break;
		}

		FLoRa_Rx(&RxTxPa);
		break;
	case Status_RxTimeOut:
		FLoRa_ClearActiveStatus();
		printf("\t>>RxTimeOut<<\n\n");

		FLoRa_Rx(&RxTxPa);

		break;
	case Status_RxError:
		FLoRa_ClearActiveStatus();

		printf("\t>>RxError<<\n\n");

		//		  FLoRa_EnterStandbyMode(1500,&RTC_BKPR_values);
		FLoRa_Rx(&RxTxPa);
		break;

	default:
//			printf("Status:%d\n",FLoRa_GetActiveStatus());

		break;
	}
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
	if (huart->Instance == USART1) {
		//		printf("%d-%02X_", UARTBufferVra.UARTBufferIndex, UARTBufferVra.UARTBuffer[UARTBufferVra.UARTBufferIndex]);
		switch (UARTBufferVra.currentReceiveState) {
		case WAIT_FOR_SOF: // 0
			if (UARTBufferVra.UARTBuffer[0] == OTA_Pra_SOF) {
				UARTBufferVra.available = 0;
				UARTBufferVra.currentReceiveState = RECEIVE_TYPE;
				UARTBufferVra.UARTBufferIndex = 1;
			}
			HAL_UART_Receive_IT(&huart1,
					&UARTBufferVra.UARTBuffer[UARTBufferVra.UARTBufferIndex],
					1); // type
			break;
		case RECEIVE_TYPE: // 1

			UARTBufferVra.currentReceiveState = RECEIVE_LENGTH;
			UARTBufferVra.UARTBufferIndex = 2;
			HAL_UART_Receive_IT(&huart1,
					&UARTBufferVra.UARTBuffer[UARTBufferVra.UARTBufferIndex],
					2); // len
			break;
		case RECEIVE_LENGTH: // 2
			UARTBufferVra.UARTBufferIndex += 2;

			// 4
			UARTBufferVra.ExpectedDataLength =
					*(uint16_t*) &UARTBufferVra.UARTBuffer[2]; // 1
			if (UARTBufferVra.ExpectedDataLength <= OTA_Pra_DATA_MAX_SIZE) {
				UARTBufferVra.currentReceiveState = RECEIVE_DATA;
				HAL_UART_Receive_IT(&huart1,
						&UARTBufferVra.UARTBuffer[UARTBufferVra.UARTBufferIndex],
						UARTBufferVra.ExpectedDataLength);
			} else {
				UARTBufferVra.currentReceiveState = WAIT_FOR_SOF;
				UARTBufferVra.UARTBufferIndex = 0;
				HAL_UART_Receive_IT(&huart1,
						&UARTBufferVra.UARTBuffer[UARTBufferVra.UARTBufferIndex],
						1);
			}

			break;
		case RECEIVE_DATA:

			UARTBufferVra.UARTBufferIndex += UARTBufferVra.ExpectedDataLength;
			HAL_UART_Receive_IT(&huart1,
					&UARTBufferVra.UARTBuffer[UARTBufferVra.UARTBufferIndex],
					4); // TODO
			UARTBufferVra.currentReceiveState = RECEIVE_CRC;

			break;
		case RECEIVE_CRC: // 5 .. //5+4=9
			UARTBufferVra.currentReceiveState = RECEIVE_EOF;
			UARTBufferVra.UARTBufferIndex += 4;
			HAL_UART_Receive_IT(&huart1,
					&UARTBufferVra.UARTBuffer[UARTBufferVra.UARTBufferIndex],
					1);

			break;
		case RECEIVE_EOF:
			if (UARTBufferVra.UARTBuffer[UARTBufferVra.UARTBufferIndex]
					== OTA_Pra_EOF) {
				// Process the received packet here or set a flag

				UARTBufferVra.available = 1;
			}
			// Reset the state machine for the next packet
			break;
		}
	}
}

/* USER CODE END 0 */

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void) {

	/* USER CODE BEGIN 1 */
	RxTxPa.rxTimeout = 7000;

	uint32_t Wrong = 0, Right = 0, SPI_RecivedAKLCount = 0;
	/* USER CODE END 1 */

	/* MCU Configuration--------------------------------------------------------*/

	/* Reset of all peripherals, Initializes the Flash interface and the Systick. */
	HAL_Init();

	/* USER CODE BEGIN Init */

	/* USER CODE END Init */

	/* Configure the system clock */
	SystemClock_Config();

	/* USER CODE BEGIN SysInit */
	//  FLoRa_GPIO_Init_Rf();
	/* USER CODE END SysInit */

	/* Initialize all configured peripherals */
	MX_GPIO_Init();
	MX_DMA_Init();
	MX_AES_Init();
	MX_USART2_UART_Init();
	MX_SUBGHZ_Init();
	MX_RTC_Init();
	MX_SPI2_Init();
	MX_USART1_UART_Init();
	MX_CRC_Init();
	/* USER CODE BEGIN 2 */
	HAL_CRYP_DeInit(&hcryp);

	HAL_UART_Receive_IT(&huart1, &UARTBufferVra.UARTBuffer[0], 1); // Ready to receive next byte
	HAL_GPIO_WritePin(T_RST_GPIO_Port, T_RST_Pin, GPIO_PIN_RESET);
	HAL_Delay(30);
	HAL_GPIO_WritePin(T_RST_GPIO_Port, T_RST_Pin, GPIO_PIN_SET);
	printf("\t\t--- GW_R V2 --- \n");

	memset(&FLoRa_Spi_Vra, 0, sizeof(FLoRa_Spi_Vra));
	FLoRa_Spi_Vra.Run_The_SPI = 1;

	//    FLoRa_PWR_setup(&hrtc);

	FLoRa_Init();

	//  FLoRa_setup();
	//	HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_RESET);
	//	HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_RESET);
	FLoRa_Rx(&RxTxPa);
	printf("Lg:- Set to the Uplink Rx mode with Timeout %lu msec\n",
			RxTxPa.rxTimeout);
	printf("Active Status:%d\n", FLoRa_GetActiveStatus());
	//	uint8_t Count = 0;
	uint32_t HoldTime = 0;
	T_BusyTimeHold = HAL_GetTick();
	uint32_t RunTime = 0;
	/* USER CODE END 2 */

	/* Infinite loop */
	/* USER CODE BEGIN WHILE */
	while (1) {
		/* USER CODE END WHILE */

		/* USER CODE BEGIN 3 */
		if ((HAL_GetTick() - RunTime) > 1000) {
			RunTime = HAL_GetTick();
			printf("\n\n\t\tRUNTIME %lu\n\n", (HAL_GetTick() / 60000));
		}
		if ((HAL_GetTick() - T_BusyTimeHold) > 3600000) {
			HAL_GPIO_WritePin(T_RST_GPIO_Port, T_RST_Pin, GPIO_PIN_RESET);
			HAL_Delay(30);
			HAL_GPIO_WritePin(T_RST_GPIO_Port, T_RST_Pin, GPIO_PIN_SET);
			T_BusyTimeHold = HAL_GetTick();
		}
		if ((HAL_GetTick() > ResetAfter) && (StartGraceTimeFor24RST == 0)) {
			printf("\n\t\tStartGraceTimeFor24RST Started \n");
			StartGraceTimeFor24RST = HAL_GetTick();
		}
		if (StartGraceTimeFor24RST == 0) {
			HoldTime = HAL_GetTick();
			while ((HAL_GetTick() - HoldTime) < 100) {
				FLoRa_Run();
			}
		}

		if ((FLoRa_Spi_Vra.Run_The_SPI != 0)
				&& (FLoRa_Spi_Vra.insert_idx != FLoRa_Spi_Vra.extract_idx))	//If the data is available in the buffer
				{
			if (StartGraceTimeFor24RST != 0) {
				if ((HAL_GetTick() - StartGraceTimeFor24RST) > GraceTimeLimit) {
					printf(
							"\n\t\tStartGraceTimeFor24RST over Resting 24RST Started\n");

					HAL_NVIC_SystemReset();
				}
			}

			if (HAL_GPIO_ReadPin(T_Busy_GPIO_Port, T_Busy_Pin)
					== GPIO_PIN_SET) {
				T_BusyTimeHold = HAL_GetTick();
				printf(
						"\t\t--- Sending to T Module insert_idx %u extract_idx %u ---\n",
						FLoRa_Spi_Vra.insert_idx, FLoRa_Spi_Vra.extract_idx);

				uint32_t timeout = 0;
				memset(SPITxVra.Recive, 0, sizeof(SPITxVra.Recive));

				memcpy(SPITxVra.SendTo,
						FLoRa_Spi_Vra.TxLoRaData[FLoRa_Spi_Vra.extract_idx],
						sizeof(FLoRa_Spi_Vra.TxLoRaData[FLoRa_Spi_Vra.extract_idx]));

				uint16_t DataInti = 0;
				for (uint8_t id = 0; id < Buffer_data_size; id++) {
					DataInti +=
							FLoRa_Spi_Vra.TxLoRaData[FLoRa_Spi_Vra.extract_idx][id];
				}

				// byte-splitting the DataInti
				SPITxVra.SendTo[Buffer_data_size] = (DataInti >> 8) & 0xFF;
				SPITxVra.SendTo[Buffer_data_size + 1] = (DataInti) & 0xFF;

				printf(
						"Lg: Sending = %02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X\n",
						SPITxVra.SendTo[0], SPITxVra.SendTo[1],
						SPITxVra.SendTo[2], SPITxVra.SendTo[3],
						SPITxVra.SendTo[4], SPITxVra.SendTo[5],
						SPITxVra.SendTo[6], SPITxVra.SendTo[7],
						SPITxVra.SendTo[8], SPITxVra.SendTo[9],
						SPITxVra.SendTo[10], SPITxVra.SendTo[11],
						SPITxVra.SendTo[12], SPITxVra.SendTo[13],
						SPITxVra.SendTo[14], SPITxVra.SendTo[15],
						SPITxVra.SendTo[16], SPITxVra.SendTo[17],
						SPITxVra.SendTo[18], SPITxVra.SendTo[19],
						SPITxVra.SendTo[20], SPITxVra.SendTo[21],
						SPITxVra.SendTo[22], SPITxVra.SendTo[23],
						SPITxVra.SendTo[24], SPITxVra.SendTo[25],
						SPITxVra.SendTo[26], SPITxVra.SendTo[27],
						SPITxVra.SendTo[28], SPITxVra.SendTo[29],
						SPITxVra.SendTo[30], SPITxVra.SendTo[31],
						SPITxVra.SendTo[32], SPITxVra.SendTo[33],
						SPITxVra.SendTo[34], SPITxVra.SendTo[35]);

				if ((DataInti <= 0) || (DataInti >= 0x2178))// Value should between the 0 to (16*254)
						{
					printf("Er: Data is wrong updating the index init=%u\n",
							DataInti);
				}

				//Generating Interrupt to the T module
				HAL_GPIO_WritePin(SpiReq_GPIO_Port, SpiReq_Pin, GPIO_PIN_RESET);
				HAL_GPIO_WritePin(SpiReq_GPIO_Port, SpiReq_Pin, GPIO_PIN_SET);
				// Started the SPI transfer
				FLoRa_Spi_Vra.status = SPI_SendData;
				HAL_GPIO_WritePin(spi2_cs_GPIO_Port, spi2_cs_Pin,
						GPIO_PIN_RESET);
				HAL_Delay(1); // Give time to GW Tx mode set the spi configuration

				if (HAL_SPI_Transmit_DMA(&hspi2, SPITxVra.SendTo,
						sizeof(SPITxVra.SendTo)) != HAL_OK) // Sending the Data
						{
					SPIOverRunClear(&hspi2);
				}
				timeout = HAL_GetTick();

				while (FLoRa_Spi_Vra.status != SPI_WantingAKL) {
					if ((HAL_GetTick() - timeout) > 120) {
						printf("Wr:SPI TimeOut\n");
						HAL_GPIO_WritePin(spi2_cs_GPIO_Port, spi2_cs_Pin,
								GPIO_PIN_SET);
						break;
					}
				}

				if (FLoRa_Spi_Vra.status == SPI_WantingAKL) {
					// Done Sending the data
					HAL_GPIO_WritePin(spi2_cs_GPIO_Port, spi2_cs_Pin,
							GPIO_PIN_SET);
					for (uint8_t timepass = 0; timepass <= 40; timepass++) // Waiting for the T module process
							{

						timepass++;
						timepass--;
					}
					HAL_GPIO_WritePin(spi2_cs_GPIO_Port, spi2_cs_Pin,
							GPIO_PIN_RESET); //Waiting to receive the AKL for the send Data to the T module
					if (HAL_SPI_Receive_DMA(&hspi2, SPITxVra.Recive,
							sizeof(SPITxVra.Recive)) != HAL_OK) {
						SPIOverRunClear(&hspi2);
					}
					timeout = HAL_GetTick();

					while (FLoRa_Spi_Vra.status != SPI_RecivedAKL) {
						if ((HAL_GetTick() - timeout) > 400) {
							printf("Wr:SPI TimeOut\n");
							HAL_GPIO_WritePin(spi2_cs_GPIO_Port, spi2_cs_Pin,
									GPIO_PIN_SET);
							break;
						}
					}
					if (FLoRa_Spi_Vra.status == SPI_RecivedAKL) { //Done receiving the AKL
						FLoRa_Spi_Vra.status = SPI_RecivedAKL;
						HAL_GPIO_WritePin(spi2_cs_GPIO_Port, spi2_cs_Pin,
								GPIO_PIN_SET);

					} else {
						SPIOverRunClear(&hspi2);
					}

				} else {
					SPIOverRunClear(&hspi2);
				}

				HAL_GPIO_WritePin(spi2_cs_GPIO_Port, spi2_cs_Pin, GPIO_PIN_SET); // Stop Spi transfer

				if (FLoRa_Spi_Vra.status == SPI_RecivedAKL) // AKL Received
						{
					printf(
							"Lg: AKL From the T module %02X,%02X,%02X,%02X,%02X,%02X\n",
							SPITxVra.Recive[0], SPITxVra.Recive[1],
							SPITxVra.Recive[2], SPITxVra.Recive[3],
							SPITxVra.Recive[4], SPITxVra.Recive[5]);

					if ((SPITxVra.SendTo[Buffer_data_size] == SPITxVra.Recive[0])
							&& (SPITxVra.SendTo[Buffer_data_size + 1]
									== SPITxVra.Recive[1])) { // If the DataInit from the AKl received and send DataInit are matched
						printf(
								"Lg:- Updating the extract index Before insert_idx %u extract_idx %u, ",
								FLoRa_Spi_Vra.insert_idx,
								FLoRa_Spi_Vra.extract_idx);
						FLoRa_Spi_Vra.extract_idx = (FLoRa_Spi_Vra.extract_idx
								+ 1) % BufferLength;
						printf("After insert_idx %u extract_idx %u\n",
								FLoRa_Spi_Vra.insert_idx,
								FLoRa_Spi_Vra.extract_idx);

						Right++;
						FLoRa_Spi_Vra.SPI_failcount = 0;
						printf(
								"SPI_RecivedAKL right %lu Wrong %lu SPI_RecivedAKLCount %lu\n",
								Right, Wrong, SPI_RecivedAKLCount);
					} else {
						SPIOverRunClear(&hspi2);
						FLoRa_Spi_Vra.SPI_failcount++;
						Wrong++;
						printf(
								"\t\t ### AKL not matched SPI_RecivedAKL right %lu Wrong %lu SPI_RecivedAKLCount %lu ###\n",
								Right, Wrong, SPI_RecivedAKLCount);
					}
				} else {
					//            	SPIOverRunClear(&hspi2);
					SPI_RecivedAKLCount++;
					FLoRa_Spi_Vra.SPI_failcount++;
					printf(
							"\t\t ### AKL is not received SPI_RecivedAKL right %lu Wrong %lu SPI_RecivedAKLCount %lu ###\n",
							Right, Wrong, SPI_RecivedAKLCount);
				}

				if ((FLoRa_Spi_Vra.SPI_failcount > 10000)) {
					printf(
							"\t\t### SPI communication failed reseting the R module ###\n");
					HAL_NVIC_SystemReset();
				}

			}

		} else {
			T_BusyTimeHold = HAL_GetTick();
			if (StartGraceTimeFor24RST != 0) {
				printf("\n\t\tResting 24RST Started\n");
				HAL_NVIC_SystemReset();
			}

		}
		PerformUART();
	}
	/* USER CODE END 3 */
}

/**
 * @brief System Clock Configuration
 * @retval None
 */
void SystemClock_Config(void) {
	RCC_OscInitTypeDef RCC_OscInitStruct = { 0 };
	RCC_ClkInitTypeDef RCC_ClkInitStruct = { 0 };

	/** Configure LSE Drive Capability
	 */
	HAL_PWR_EnableBkUpAccess();
	__HAL_RCC_LSEDRIVE_CONFIG(RCC_LSEDRIVE_LOW);

	/** Configure the main internal regulator output voltage
	 */
	__HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

	/** Initializes the CPU, AHB and APB buses clocks
	 */
	RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_LSI
			| RCC_OSCILLATORTYPE_LSE | RCC_OSCILLATORTYPE_MSI;
	RCC_OscInitStruct.LSEState = RCC_LSE_ON;
	RCC_OscInitStruct.MSIState = RCC_MSI_ON;
	RCC_OscInitStruct.MSICalibrationValue = RCC_MSICALIBRATION_DEFAULT;
	RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_11;
	RCC_OscInitStruct.LSIDiv = RCC_LSI_DIV1;
	RCC_OscInitStruct.LSIState = RCC_LSI_ON;
	RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
	if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
		Error_Handler();
	}

	/** Configure the SYSCLKSource, HCLK, PCLK1 and PCLK2 clocks dividers
	 */
	RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK3 | RCC_CLOCKTYPE_HCLK
			| RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
	RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_MSI;
	RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
	RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
	RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
	RCC_ClkInitStruct.AHBCLK3Divider = RCC_SYSCLK_DIV1;

	if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK) {
		Error_Handler();
	}
}

/* USER CODE BEGIN 4 */
void PerformUART() {
	if (UARTDataVar.UARTDataStatus == InterruptRaised) {
		UARTDataVar.UARTDataStatus = InterruptClear;

		Disable_GPIO_Interrupt(GPIO_PIN_15);

		printf("\n\t\t\t--- Processing the UART Data ---\n");

		uint32_t timein = HAL_GetTick();

		while (!UARTBufferVra.available) {
			if ((HAL_GetTick() - timein) > 10000) {
				printf("\t\t### PerformUART TimeOut ###\n");
				break;
			}
			HAL_Delay(1);
		}

		if (UARTBufferVra.available) {
			printf("Lg:- UART = ");
			for (uint16_t id = 0; id < UARTBufferVra.UARTBufferIndex; id++) {
				printf("%02X,", UARTBufferVra.UARTBuffer[id]);
			}
			printf("\n");

			OTA_Pra_COMMAND_ *ProcessUARTBuff =
					(OTA_Pra_COMMAND_*) UARTBufferVra.UARTBuffer;
			if (ProcessUARTBuff->packet_type == OTA_Value_PACKET_TYPE_CMD) {
				if (ProcessUARTBuff->cmd == OTA_Value_CMD_Intimated) {
					printf("Lg:- Received OTA Intimated Command\r\n");
					OTA_Pra_GNRL_CFG_ *cfg_holdPr =
							(OTA_Pra_GNRL_CFG_*) (CONFIG_FLASH_ADDR);
					OTA_Pra_GNRL_CFG_ cfg;
					memcpy(&cfg, cfg_holdPr, sizeof(OTA_Pra_GNRL_CFG_));
					cfg.reboot_cause = OTA_REQUEST;
					if (OTA_Write_cfg_to_flash(&cfg) != HAL_OK) {
						printf("\t\t###cConfig_Write error ###\n");
					} else {
						printf(
								"\t\t### OTA Request Verified Rebooting!!! ###\n");
						HAL_NVIC_SystemReset();
					}
				}
			} else if (ProcessUARTBuff->packet_type == CMD_SPISTOP) //> SPI STOP CMD
					{

				FLoRa_Spi_Vra.Run_The_SPI = 0;
				printf("\t\t-->Received the STOP SPI from the ESP\n");
				char *Resp = "RxIsStoppedSPI\r\n";
				if (HAL_UART_Transmit(&huart1, (uint8_t*) Resp, strlen(Resp),
						1000) == HAL_OK) {
					printf("Done sending RxIsStoppedSPI AKL to ESP\n");
				} else {
					printf(
							"\t\t### Failed to send RxIsStoppedSPI AKL to ESP ###\n");
				}
			} else if (ProcessUARTBuff->packet_type == CMD_SPISTART) //> SPI start CMD
					{
				FLoRa_Spi_Vra.Run_The_SPI = 1;
				printf("\t\t-->Received the start SPI from the ESP\n");
				char *Resp = "RxStartedSPI\r\n";
				if (HAL_UART_Transmit(&huart1, (uint8_t*) Resp, strlen(Resp),
						1000) == HAL_OK) {
					printf("tDone sending RxStartedSPI AKL to ESP\n");
				} else {
					printf(
							"\t\t### Failed to send RxStartedSPI AKL to ESP ###\n");
				}
			} else if (ProcessUARTBuff->packet_type == CMD_HDReset) //> SPI start CMD
					{

				printf("\t\t-->Received the Reset from the ESP\n");
				char *Resp = "OK\r\n";
				if (HAL_UART_Transmit(&huart1, (uint8_t*) Resp, strlen(Resp),
						1000) == HAL_OK) {
					printf("\tDone sending RxStartedSPI AKL to ESP\n");
				} else {
					printf(
							"\t\t### Failed to send RxStartedSPI AKL to ESP ###\n");
				}
				HAL_NVIC_SystemReset();
			} else if (ProcessUARTBuff->packet_type
					== CMD_StartGraceTimeFor24RST) //> SPI start CMD
					{

				printf(
						"\t\t-->Received the StartGraceTimeFor24RST from the ESP\n");
				char *Resp = "OK\r\n";
				if (HAL_UART_Transmit(&huart1, (uint8_t*) Resp, strlen(Resp),
						1000) == HAL_OK) {
					printf("\tDone sending RxStartedSPI AKL to ESP\n");
				} else {
					printf(
							"\t\t### Failed to send RxStartedSPI AKL to ESP ###\n");
				}
				StartGraceTimeFor24RST = HAL_GetTick();

			}

		}
		// Clearing the UART buffer
		memset(&UARTBufferVra.UARTBuffer, 0, sizeof(UARTBufferVra.UARTBuffer));
		UARTBufferVra.UARTBufferIndex = 0;
		UARTBufferVra.currentReceiveState = WAIT_FOR_SOF;
		HAL_UART_Receive_IT(&huart1, &UARTBufferVra.UARTBuffer[0], 1); // Ready to receive next byte

		printf("\t\tLg: Processing the UART Data End\n");

		Enable_GPIO_Interrupt(GPIO_PIN_15);
	}
}
uint16_t DataInitCal(uint8_t *Data) {
	uint16_t Rtn = 0;
	for (uint8_t id = 0; id < 14; id++) {
		Rtn += Data[id];
	}
	return Rtn;
}

void SPIOverRunClear(SPI_HandleTypeDef *hspi) {
	uint8_t dummy_receive;
	// Read SPI buffer until it's empty
	while (__HAL_SPI_GET_FLAG(hspi, SPI_FLAG_RXNE)) {
		HAL_SPI_Receive(hspi, &dummy_receive, 1, 0);
	}

	// Check for SPI errors like overrun and clear them
	if (__HAL_SPI_GET_FLAG(hspi, SPI_FLAG_OVR)) {
		__HAL_SPI_CLEAR_OVRFLAG(hspi);
	}

	HAL_SPI_DeInit(hspi);
	HAL_SPI_Init(hspi);
}
/* USER CODE END 4 */

/**
 * @brief  This function is executed in case of error occurrence.
 * @retval None
 */
void Error_Handler(void) {
	/* USER CODE BEGIN Error_Handler_Debug */
	/* User can add his own implementation to report the HAL error return state */
	__disable_irq();
	while (1) {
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
