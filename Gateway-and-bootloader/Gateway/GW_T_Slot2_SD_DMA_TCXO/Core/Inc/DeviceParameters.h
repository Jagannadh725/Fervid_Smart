/*
 * DeviceParameters.h
 *
 *  Created on: Feb 13, 2024
 *      Author: fervi
 */

#ifndef INC_DEVICEPARAMETERS_H_
#define INC_DEVICEPARAMETERS_H_

#include "stdbool.h"
#include "main.h"

typedef enum
{
	TUDeviceType = 0,
	TCDeviceType
}DeviceTypeEnum;
typedef enum
{
    OTAdevicetypeinit = 0,
	ESPModule = 1,
	TXModule,
	RxModule,
	TU,
	TC
}OTAdevicetype;

#define TU_Link_list_len  10

#define DivecePraFlashIdentifier 0x1194D7F7

#define DefaultRxTimeOut  (uint16_t)5000
#define DefaultSleepTime (uint16_t)900
#define DefaultDeciveactiveTimeout (uint16_t)60
#define DefaultDeviceType (uint8_t)TCDeviceType
#define DefaultDeviceID  (uint16_t)0x01
#define DefaultNumTry (uint8_t)2
#define DefaultCAD_Value (uint8_t)2
#define DefaultTCGateway (uint8_t)0

#define DefaultWakeupPinConfig (uint8_t)0
#define DefaultRadio_UplinkConfigID (uint8_t)0
#define DefaultRadio_DownlinkConfigID (uint8_t)1

#define Appskey0  0x2B7E1516
#define Appskey1  0x28AED2A6
#define Appskey2  0xABF71588
#define Appskey3  0x28AED2A6

#define Ntwskey0  0x01234567
#define Ntwskey1  0x89ABCDEF
#define Ntwskey2  0x01234567
#define Ntwskey3  0x89ABCDEF

static const uint8_t Default_TU_list[10][9] = {
	    { 0x0a, 0x00, 0x64, 0x00, 0x0a, 0x00, 0x01, 0x01, 0x02 },
	    { 0x0b, 0x00, 0x65, 0x00, 0x0b, 0x00, 0x00, 0x02, 0x03 },
	    { 0x0c, 0x00, 0x66, 0x00, 0x0c, 0x00, 0x01, 0x03, 0x04 },
	    { 0x0d, 0x00, 0x67, 0x00, 0x0d, 0x00, 0x00, 0x04, 0x05 },
	    { 0x0e, 0x00, 0x68, 0x00, 0x0e, 0x00, 0x01, 0x05, 0x06 },
	    { 0x0f, 0x00, 0x69, 0x00, 0x0f, 0x00, 0x00, 0x06, 0x07 },
	    { 0x10, 0x00, 0x6a, 0x00, 0x10, 0x00, 0x01, 0x07, 0x08 },
	    { 0x11, 0x00, 0x6b, 0x00, 0x11, 0x00, 0x00, 0x08, 0x09 },
	    { 0x12, 0x00, 0x6c, 0x00, 0x12, 0x00, 0x01, 0x09, 0x0a },
	    { 0x13, 0x00, 0x6d, 0x00, 0x13, 0x00, 0x00, 0x0a, 0x0b }
	};

typedef struct{
	uint32_t FlashIdentifier;

	uint32_t APPKey[4];
	uint32_t MACKey[4];

	uint16_t RxTimeOut;

	uint16_t SleepTime;
	uint16_t DeviceId;

	uint8_t DeciveactiveTimeout;

	uint8_t NumTry;//In config upper 4 bits
	uint8_t CAD_Value;//In config Lower 4 bits

	uint8_t Radio_UplinkConfigID;//In config upper 4 bits
	uint8_t Radio_DownlinkConfigID;//In config Lower 4 bits

	uint8_t TCGateway;//In config upper 4 bits
	uint8_t DeviceType;//In config Lower 4 bits //TU = 0or TC = 1

	uint8_t WakeupPinConfig;

	//
	uint32_t Rev[10];
	//
	uint8_t Tulinklist_Buffer[TU_Link_list_len][9];

}__attribute__((packed)) DeviceParameters;




#endif /* INC_DEVICEPARAMETERS_H_ */
