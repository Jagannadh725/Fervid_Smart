/*
 * FLoRa api.h
 *
 *  Created on: Jun 26, 2023
 *      Author: fervi
 */

#ifndef RADIO_FLORA_API_H_
#define RADIO_FLORA_API_H_




/*General */
#include "math.h"
#include "stdio.h"
#include "string.h"
#include "stdint.h"


#include "main.h"
#include "adc.h"
#include "aes.h"
#include "crc.h"
#include "rtc.h"
#include "spi.h"
#include "subghz.h"
#include "usart.h"
#include "gpio.h"

/**/
#include "OTA_Flash_Config.h"
#include "DeviceParameters.h"
#include "DataFormats.h"
#include "radio_driver.h"

/*  macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

#define RF_Payload_FREQUENCY                        865800000 /* Hz */
#define RF_AKT_FREQUENCY                            865400000 /* Hz */
#define TX_OUTPUT_POWER                             22        /* dBm */
//#define LORA_BANDWIDTH                              0         /* Hz for SPI bytes*/
//#define LORA_SPREADING_FACTOR                       9
//#define LORA_CODINGRATE                             1
#define LORA_PREAMBLE_LENGTH                        4         /* Same for Tx and Rx */
#define LORA_SYMBOL_TIMEOUT                         5         /* Symbols */
#define LORA_Radio_Setting							1// BW=125,SF=11,CR=4/5

/*---------------------------------*/
#define  TIMEOUT_VALUE								1000//in msec
#define   UART_Timeout 								 500
/*--------------Flash-------------------*/
#define Flash_PageAdds 0x0803F800
#define PageNumber 127

// key







//

/* Variable -------------------------------------------------------------*/



/*
 * Data Transfer track
 */
typedef struct{
	uint32_t TT;uint32_t TSD;uint32_t TSF;uint32_t GAV;uint32_t GANV;uint32_t TCAV;uint32_t TCANV;uint32_t CV;uint32_t CNV;uint32_t CAS;
}FLoRa_RTC_BKPR_Holder;

typedef enum {
	Status_Null = 0,
	Status_TxDone,
	Status_RxDone,
	Status_TxTimeOut,
	Status_RxTimeOut,
	Status_RxError,
	Status_CAD_Clear,
	Status_CAD_Detected,
	Status_Sleep,
	Status_Reset,		// Power offed or Press reset when it is not in sleep
	Status_StopSleep
} FLoRa_Mode;


typedef struct
{
	uint8_t rxSize;
  uint32_t rxTimeout;
  uint8_t rxBuffer[RX_BUFFER_SIZE];
} FLoRa_RxTxPa;

/*-------------AES--------------------*/











/* -------------------------- Function --------------------------*/
/*BKPR RTC */
void FLoRa_GetRTC_BKPR(FLoRa_RTC_BKPR_Holder* BKPR_Holder);
void FLoRa_SetRTC_BKPR(FLoRa_RTC_BKPR_Holder* BKPR_Holder);
/* Sleep */
void FLoRa_Enter_Standby_Mode(uint16_t SleepTime,uint8_t WakeupPinConfig);

/* AES Encryption/Decryption */
void FLoRa_AES_Init(uint32_t AESkey[4]);
void FLoRa_Decrypt16Bytes(uint32_t Key0, uint32_t Key1, uint32_t Key2, uint32_t Key3, uint8_t *DataPr);
void FLoRa_Encrypt16Bytes(uint32_t Key0, uint32_t Key1, uint32_t Key2, uint32_t Key3, uint8_t *DataPr);

/* Radio Configuration and Operation */
void FLoRa_GPIO_Init_Rf(void);
void FLoRa_Init(void);
void FLoRa_AKT_Init(void);
void FLoRa_DioIrq(RadioIrqMasks_t radioIrq);
void FLoRa_ClearActiveStatus(void);
FLoRa_Mode FLoRa_GetActiveStatus(void);
void FLoRA_CAD(void);
void FLoRa_Tx(uint8_t *Data, uint8_t size);
void FLoRa_Rx(FLoRa_RxTxPa *const RxTxPa);
void FLoRa_GetRxPayload( FLoRa_RxTxPa * RxTxPa,PacketStatus_t* packetStatus);

void FLoRa_Standby(void);


/* Utility and Debugging */
#ifdef __GNUC__
#define PUTCHAR_PROTOTYPE int __io_putchar(int ch)
#else
#define PUTCHAR_PROTOTYPE int fputc(int ch, FILE *f)
#endif

 #endif /* RADIO_FLORA_API_H_ */
