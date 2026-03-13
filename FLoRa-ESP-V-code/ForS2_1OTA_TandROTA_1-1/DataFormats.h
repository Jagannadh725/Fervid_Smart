/*
 * DataFormats.h
 *
 * Created on: Feb 7, 2024
 * Author: fervi
 */

#ifndef INC_DATAFORMATS_H_
#define INC_DATAFORMATS_H_

/*********************** Headers ***********************/
// Include only the necessary headers
// Ensure that any header included here does not redeclare anything declared in this file.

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

// SPI transfer
typedef enum {
    SPI_TRF_Reside = 10,
    SPI_TRF_Pending,
    SPI_TRF_Complited,
    SPI_AKL_Wating,
    SPI_AKL_Complited
} SPITRFStatus;

// Format controller
typedef enum {
    TUPayloadAPI,        // payload
    TCPayloadAPI,
    TUPayloadMAC,
    TCPayloadMAC,
    TUPayloadAKL,        // akl form the gateway
    TCPayloadAKL,
    TCAKL,               // AKL From the TC
    TUConfig,            // Config form the gateway
    TCConfig,
    TUOTAConfig,         // OTA Config form the gateway
    TCOTAConfig,
    TUConfigMACAKL,      // Config AKL form the gateway
    TCConfigMACAKL,
    TUOTAConfigMACAKL,   // OTA Config AKL form the gateway
    TCOTAConfigMACAKL,
    TUOTAHeader,         // OTA Datachunk header form the gateway
    TCOTAHeader,
    TUOTAHeaderAKL,      // OTA Datachunk header AKL form the gateway
    TCOTAHeaderAKL
} FcrtlValues;

/*********************** struct ***********************/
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
// Data format
typedef struct {
    uint16_t DeviceID;
    uint8_t Fcrtl;
    uint8_t Fport;       // 0
    uint8_t Flag1;
    uint16_t Sensor1;
    uint16_t Sensor2;
    uint16_t Sensor3;
    uint8_t Flag2;
    uint16_t BatVal1;
    uint16_t BatVal2;
} __attribute__((packed)) FLoRa_APP_Struct_Port0;

typedef struct {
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

typedef struct {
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

// OTA Configuration created by the ESP from the downloaded Bin file
typedef struct {
    uint16_t DeviceID;
    uint8_t FCrtl;       // FCrtl
    uint8_t RxMode;
    uint32_t CrC;
    uint32_t Size;
    uint16_t Rev1;
    uint16_t datainit;
} __attribute__((packed)) ConfigDataOTA;

typedef struct {
    uint16_t DeviceID;
    uint8_t Fcrt;        // 1 AKL, 2 OTA request, 3 OTA Chunk
    uint8_t packet_type; // 0 Header, 1 Data, 2 Abort
    uint16_t ChunkLength;
    uint8_t NumberOfSubChunks;
    uint8_t SubChunksMaxSize;
    uint8_t shuffleId;
    uint16_t DataInit;   // Sum of the Above
    uint8_t Rev[5];
} __attribute__((packed)) OTAChunkPra;

typedef struct {
    uint16_t DeviceID;
    uint8_t Fcrt;
    uint8_t previousHeaderChunkStatus;
    uint8_t ThisHeaderStatus;
    uint8_t HeaderNumber;
    uint8_t DataChunkNumber;
    uint16_t DataInit;   // Sum of the Above
    uint8_t Rev[7];
} __attribute__((packed)) OTAChunkAKLPra;

//Buffer 

typedef struct
{
  bool IsOTA;
  uint8_t Status; // 0 clear, 1 need to send, 2 Successfully sended
  uint8_t RxMode; //0 TU, 1 TC
  uint16_t DataInit;
  uint16_t DeviceID;
  uint8_t ConfigDate[16];
} __attribute__((packed)) ConfigBuffer;

#endif /* INC_DATAFORMATS_H_ */
