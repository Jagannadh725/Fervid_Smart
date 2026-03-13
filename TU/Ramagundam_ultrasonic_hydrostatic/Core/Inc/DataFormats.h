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
//
#define OTA_FIRST_TIME_BOOT       ( 0xFFFFFFFF )      //First time boot
#define OTA_NORMAL_BOOT           ( 0xBEEFFEED )      //Normal Boot
#define OTA_REQUEST           	  ( 0xDEADBEEF )      //OTA request by application
#define OTA_LOAD_PREV_APP         ( 0xFACEFADE )      //App requests to load the previous version
#define OTA_Flash_NO_OF_SLOTS 2

/*
 * Slot table
 */
typedef struct
{
    uint8_t  is_this_slot_not_valid;  //Is this slot has a valid firmware/application?
    uint8_t  is_this_slot_active;     //Is this slot's firmware is currently running?
    uint8_t  should_we_run_this_fw;   //Do we have to run this slot's firmware?
    uint32_t fw_size;                 //Slot's firmware/application size
    uint32_t fw_crc;                  //Slot's firmware/application CRC
    uint32_t reserved1;
    uint32_t reserved2;
    uint32_t reserved3;
}__attribute__((packed)) OTA_Pra_SLOT_;

/*
 * General configuration
 */
typedef struct
{
    uint32_t  reboot_cause;
    uint32_t BootAddress;
    uint8_t whichSlot;
    OTA_Pra_SLOT_ slot_table[OTA_Flash_NO_OF_SLOTS];
}__attribute__((packed)) OTA_Pra_GNRL_CFG_;

/*
 * Format controller
 */
typedef enum{
	Fcrtl_TUPayloadAPI,//payload
	Fcrtl_TCPayloadAPI,
	Fcrtl_TUPayloadMAC,
	Fcrtl_TCPayloadMAC,
	Fcrtl_TUPayloadAKL,//akl form the gateway
	Fcrtl_TCPayloadAKL,
	Fcrtl_TCAKL,// AKL From the TC
	Fcrtl_TUConfig,    // Config form the gateway
	Fcrtl_TCConfig,
	Fcrtl_TUOTAConfig, // OTA Config form the gateway
	Fcrtl_TCOTAConfig,
	Fcrtl_TUConfigMACAKL,//  Config AKL form the gateway
	Fcrtl_TCConfigMACAKL,
	Fcrtl_TUOTAConfigMACAKL,//  OTA Config AKL form the gateway
	Fcrtl_TCOTAConfigMACAKL,
	Fcrtl_TUOTAHeader,	//  OTA Datachunk header form the gateway
	Fcrtl_TCOTAHeader,
	Fcrtl_TUOTAHeaderAKL,	//  OTA Datachunk header AKL form the gateway
	Fcrtl_TCOTAHeaderAKL,
	Fcrtl_TUconfigAklMAC// Config AKL from the End device
}FcrtlValues;

/*
 * Enum for Config status
 */
typedef enum{
	ConfigPerformDone,// Config TU done
	ConfigPerformInit,// Config TU init
	ConfigPerformDataInitFail,// Config TU check sum fail
	ConfigPerformIDFail,// Config TU config ID fail
	ConfigPerformFcrtFail,// Config TU check config F control fail
	ConfigPerformFportFail,// Config TU check config F port fail
	ConfigPerformFlashwriteFail,// Config TU check config flash write fail
}ConfigPerformStatus;


/*********************** struct ***********************/
//Generic Structures

//MAC:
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
} __attribute__((packed)) GFS_2_0_TU_Mac_Struct, GFS_3_0_TC_Mac_Struct, GFS_11_0_TU_Config_Mac, GFS_12_0_TC_Config_Mac, GFS_13_0_TU_OTA_Config_Mac, GFS_14_0_TC_OTA_Config_Mac;
// tu CONFIG akl mAC
typedef struct{
      uint16_t DeviceID;
      uint8_t Fcrt;
      uint8_t Fport;
      uint16_t APP_dataInT;
      uint8_t Hours;
      uint8_t Minutes;
      uint8_t Date;
      uint8_t ConfigStatus;
      uint16_t Txcount;
      uint16_t TxFcount;
      uint16_t dataInit;
} __attribute__((packed)) GFS_19_0_TU_COnfigAKLMac_Struct;
//Akl:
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
} __attribute__((packed)) GFS_4_0_TU_AKL_Struct, GFS_5_0_TC_AKL_Struct, GFS_6_0_Tc_to_TU_Akl_Struct;
//Terminal node Structures

//Sensor:
typedef struct{
  uint16_t DeviceID;
  uint8_t Fcrtl;
  uint8_t Fport;
  uint8_t Flag1;
  float Sensor1;
  uint16_t Sensor2;
  uint8_t Flag2;
  uint16_t BatVal1;
  uint16_t BatVal2;
  } __attribute__((packed)) GFS_0_0_TU_Struct;

//Config:
typedef struct{
    uint16_t DeviceId;
   	uint8_t Fcrtl;
    uint8_t Fport;
	uint16_t data1;//
	uint8_t data2;//
	uint16_t SleepTime;
	uint8_t DeciveactiveTimeout;//
	uint8_t NumTry_CAD_Value;
	uint8_t Radio_UplinkConfigID_Radio_DownlinkConfigID;//
	uint8_t TCGateway;
	uint8_t WakeupPinConfig;
	uint16_t DataInit;
}__attribute__((packed)) GFS_7_0_TU_Config;
//Terminal control node Structures

//TC Pump Status payload:
typedef struct{
    uint16_t TC_ID;
    uint8_t Fcrt;
    uint8_t Fport;
    uint16_t TU_ID;
    uint16_t High;
    uint8_t Action;
    uint8_t Pump_id;
    uint8_t PumpStatus;
    uint8_t Rev[3];
    uint16_t Datainit;
}__attribute__((packed)) GFS_1_0_TC_Pump_Status_struct;

//Config:
typedef struct{
    uint16_t TC_ID;
    uint8_t Fcrt;
    uint8_t Fport;//0
    uint16_t TU_List_id;
    uint16_t High;
    uint16_t Low;
    uint8_t Mode;
    uint8_t Pump_ID;
    uint8_t Pump0_action;// Pump_Status
    uint8_t Pump1_action;// Pump_Status
    uint16_t Datainit;
}__attribute__((packed)) GFS_8_0_TC_list_config;
//OTA

//OTA chunk Header:
typedef struct
{
	uint16_t DeviceID;
	uint8_t Fcrt;
	uint8_t packet_type;//0 Header,1 Data, 2 Abort
	uint16_t ChunkLength;
	uint8_t NumberOfSubChunks;
	uint8_t SubChunksMaxSize;
	uint8_t shuffleId;
	uint16_t DataInit;//Sum of the Above
	uint8_t Rev[5];
}__attribute__((packed)) GFS_15_0_TUOTAChunkPra, GFS_16_0_TCOTAChunkPra;

//OTA chunk AKL:
typedef struct{
	uint16_t DeviceID;
	uint8_t Fcrt;
	uint8_t previousHeaderChunkStatus;
	uint8_t ThisHeaderStatus;
	uint8_t HeaderNumber;
	uint8_t DataChunkNumber;
	uint16_t DataInit;//Sum of the Above
	uint8_t Rev[7];
}__attribute__((packed)) GFS_17_0_TUOTAChunkAKLPra, GFS_18_0_TUOTAChunkAKLPra;

//OTA header:
typedef struct
{
  uint16_t DeviceID;
  uint8_t  FCrtl;
  uint8_t RxMode;
  uint32_t CrC;
  uint32_t Size;
  uint16_t Rev1;
  uint16_t datainit;
}__attribute__((packed)) GFS_9_0_TU_OTA_Config, GFS_10_0_TC_OTA_Config;



//WakeupSource
typedef enum {
	WAKEUP_Nothing = 0,
	WAKEUP_GPIO1,
	WAKEUP_GPIO2,
	WAKEUP_GPIO3,
    WAKEUP_RTC,
    WAKEUP_RESET,
    WAKEUP_STANDBY,
} WakeupSource;



#endif /* INC_DATAFORMATS_H_ */
