/*
 * DataFormats.h
 *
 *  Created on: Feb 7, 2024
 *      Author: fervi
 */

#ifndef INC_DATAFORMATS_H_
#define INC_DATAFORMATS_H_

/*********************** Headers ***********************/
#include "stdbool.h"
#include "main.h"


//#include "FLoRa api.h"
#include "DeviceParameters.h"



/*********************** enum ***********************/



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
	TCOTAHeaderAKL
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
	uint8_t packet_type;//0 Header,1 Data, 2 Abort
	uint16_t ChunkLength;
	uint8_t NumberOfSubChunks;
	uint8_t SubChunksMaxSize;
	uint8_t shuffleId;
	uint16_t DataInit;//Sum of the Above
	uint8_t Rev[5];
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
	uint16_t DataInit;//Sum of the Above
	uint8_t Rev[7];
}__attribute__((packed)) OTAChunkAKLPra;




#endif /* INC_DATAFORMATS_H_ */
