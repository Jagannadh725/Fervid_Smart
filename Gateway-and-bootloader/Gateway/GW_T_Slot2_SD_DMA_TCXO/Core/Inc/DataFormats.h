/*
 * DataFormats.h
 *
 *  Created on: Feb 7, 2024
 *      Author: fervi
 */

#ifndef INC_DATAFORMATS_H_
#define INC_DATAFORMATS_H_

/*********************** Headers ***********************/



//#include "FLoRa api.h"
#include "DeviceParameters.h"

/*********************** Macro ***********************/
#define akldataBufferlength 50
#define ConfigBufferLength 50
#define ConfigBufferSize 22
#define LoraBufferlength 200

#define ESPSPIDataSize 36
#define ESPTimePkSize 10

#define LoRaDataSize 34
#define LoRaDataHalfSize 16
#define EspALKLength 4

/*********************** enum ***********************/

//SPI transfer
typedef enum {
	SPI_TRF_Reside = 10,
	SPI_TRF_Pending,
	SPI_TRF_Complited,
	SPI_AKL_Wating,
	SPI_AKL_Complited
} SPITRFStatus;

/*
 * Format controller
 */
typedef enum{
	TUPayloadAPI,//payload
	TCPayloadAPI,
	TUPayloadMAC,
	TCPayloadMAC,
	TUPayloadAKL,//akl form the gateway
	TCPayloadAKL,
	TCAKL,// AKL From the TC
	TUConfig,    // Config form the gateway
	TCConfig,
	TUOTAConfig, // OTA Config form the gateway
	TCOTAConfig,
	TUConfigMACAKL,//  Config AKL form the gateway
	TCConfigMACAKL,
	TUOTAConfigMACAKL,//  OTA Config AKL form the gateway
	TCOTAConfigMACAKL,
	TUOTAHeader,	//  OTA Datachunk header form the gateway
	TCOTAHeader,
	TUOTAHeaderAKL,	//  OTA Datachunk header AKL form the gateway
	TCOTAHeaderAKL,
	OTAAKLUpdate
}FcrtlValues;





/*********************** struct ***********************/
/*********************** Data format ***********************/
/*
 * Playload App
 */
typedef struct
{
  uint16_t DeviceID;
  uint8_t Fcrtl;
  uint8_t Fport;//0
  uint8_t devicetype;
  uint16_t AKL;
  uint8_t rev[7];
  uint16_t Datainit;
  } __attribute__((packed)) FLoRa_APPOTAAKLToServer_Struct ;
/*
 * Playload App
 */
typedef struct
{
  uint16_t DeviceID;
  uint8_t Fcrtl;
  uint8_t Fport;//0
  uint8_t Flag1;
  uint16_t Sensor1;
  uint16_t  Sensor2;
  uint16_t  Sensor3;
  uint8_t Flag2;
  uint16_t BatVal1;
  uint16_t BatVal2;
  } __attribute__((packed)) FLoRa_APP_Struct_Port0 ;

/*
 * Playload Mac
 */
typedef struct{
      uint16_t DeviceID;
      uint8_t Fcrt;
      uint8_t Fport;
      uint16_t APP_dataInT;
      uint8_t Hours;
      uint8_t Minutes;
      uint8_t Date;
      uint8_t Month;
      uint16_t Txcount;
      uint16_t TxFcount;
      uint16_t dataInit;
} __attribute__((packed)) FLoRa_MAC_Struct;


/*
 * Playload Akl
 */
typedef struct{
      uint16_t DeviceID;
      uint8_t Fcrt;
      uint8_t Fport;
      uint8_t dataInTBool;
      uint8_t Hours;
      uint8_t Minutes;
      uint8_t Date;
      uint8_t Month;
      uint8_t year;
      uint8_t Rev[4];
      uint16_t DataInit;
} __attribute__((packed)) FLoRa_AKL_Struct;



/*
* OTA Configuration created by the ESP from the downloaded Bin file
*/
typedef struct
{
  uint16_t DeviceID;
  uint8_t  FCrtl;// FCrtl
  uint8_t RxMode;
  uint32_t CrC;
  uint32_t Size;
  uint32_t Rev2;
}__attribute__((packed)) ConfigDataOTA;

/*
* TU Configuration
*/
typedef struct{
    uint16_t DeviceId;
    uint8_t Fcrtl;
    uint8_t Fport;

	uint16_t DeviceIdConfig;
	uint8_t RxTimeOut;
	uint16_t SleepTime;
	uint8_t DeciveactiveTimeout;
	uint8_t NumTry_CAD_Value;
	uint8_t Radio_UplinkConfigID_Radio_DownlinkConfigID;
	uint8_t TCGateway;
	uint8_t WakeupPinConfig;

	uint16_t DataInit;
}__attribute__((packed)) FLoRa_TU_Config;

/*
 * OTA Header chunk
 */
typedef struct
{
	uint16_t DeviceID;
	uint8_t Fcrt;//1 AKL, 2 OTA requiest, 3 OTA Chunk
	uint8_t Fport;
	uint8_t packet_type;//0 Header,1 Data, 2 Abort
	uint16_t ChunkLength;
	uint8_t NumberOfSubChunks;
	uint8_t SubChunksMaxSize;
	uint8_t shuffleId;
	uint8_t Rev[4];
	uint16_t DataInit;//Sum of the Above
}__attribute__((packed)) OTAChunkPra;


/*
 * OTA Header chunk AKL
 */

typedef struct
{
	uint16_t DeviceID;
	uint8_t Fcrt;
	uint8_t previousHeaderChunkStatus;
	uint8_t ThisHeaderStatus;
	uint8_t HeaderNumber;
	uint8_t DataChunkNumber;
	uint8_t Rev[7];
	uint16_t DataInit;//Sum of the Above

}__attribute__((packed)) OTAChunkAKLPra;


/****************************** Struct ******************************/
//Data buffer
typedef struct {

	uint16_t dataInt;
	uint16_t extract_idx;
	uint16_t insert_idx;
	uint8_t LoRaData[LoraBufferlength][ESPSPIDataSize];
} DataHandler;

//AKL buffer
typedef struct {
	uint16_t insert_idx;
	uint16_t extract_idx;
	uint8_t akldata[akldataBufferlength][16];
}AKLPra;

//Config
typedef struct
{
  uint8_t IsOTA;
  uint8_t Status; // 0 clear, 1 need to send, 2 Successfully sended
  uint8_t RxMode; //0 TU, 1 TC
  uint16_t DataInit;
  uint16_t DeviceID;
  uint8_t ConfigDate[16];
} __attribute__((packed)) ConfigBuffer;
//Config Buffer
typedef struct {
	SPITRFStatus Configstatus;
	uint8_t ConfigUnAklTucount;
	uint8_t ConfigUnAklTccount;
	uint8_t ConfigUnAklTCLastSendID;
	ConfigBuffer Config[ConfigBufferLength];  // data send to end devices received from the server
}ConfigPra;
//SPi hold
typedef struct {
	SPITRFStatus status;
//	uint16_t TimeoutCount;
	uint8_t SnedToTx[ESPSPIDataSize];  // just sending a comman value to conform proper transfer of the data in SPI line
	uint8_t RecivedFromTx[ESPSPIDataSize];
	uint16_t R_SPIFailedCount ;
} RxSpipara;

typedef struct {
	SPITRFStatus status;
	uint8_t SnedToESP[ESPSPIDataSize];  // just sending a comman value to conform proper transfer of the data in SPI line
	uint8_t RecivedFromESP[ESPTimePkSize];
	uint16_t ESP_SPIFailedCount ;
} ESPSpipara;

/****************************** Function ******************************/
void OnSPIRXRide(uint16_t GPIO_PIN);

void OnSpiESpComp();

void OnSPICOnfig();

void OnSpiR_TxComp();
void OnSpiR_RxComp();


#endif /* INC_DATAFORMATS_H_ */
