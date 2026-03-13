/*
 * DeviceParameters.h
 *
 *  Created on: Feb 13, 2024
 *      Author: fervi
 */

#ifndef INC_DEVICEPARAMETERS_H_
#define INC_DEVICEPARAMETERS_H_

typedef enum
{
	TUDeviceType = 0,
	TCDeviceType
}DeviceTypeEnum;

#define DivecePraFlashIdentifier   0x1194D7FF  // 0x1194D7FF

#define DefaultRxTimeOut  (uint16_t)2500
#define DefaultSleepTime (uint16_t) 300
#define DefaultDeciveactiveTimeout (uint16_t)60
#define DefaultDeviceType (uint8_t)TUDeviceType
#define DefaultDeviceID  (uint16_t)5
#define DefaultNumTry (uint8_t)3
#define DefaultCAD_Value (uint8_t)2
#define DefaultTCGateway (uint8_t)0//0

#define DefaultWakeupPinConfig (uint8_t)0
#define DefaultRadio_UplinkConfigID (uint8_t)0
#define DefaultRadio_DownlinkConfigID (uint8_t)1

#define DefaultData1 10000
#define DefaultData2 1 //Switching UltraSonic

#define Appskey0  0x2B7E1516
#define Appskey1  0x28AED2A6
#define Appskey2  0xABF71588
#define Appskey3  0x28AED2A6

#define Ntwskey0  0x01234567
#define Ntwskey1  0x89ABCDEF
#define Ntwskey2  0x01234567
#define Ntwskey3  0x89ABCDEF



typedef struct{
	uint32_t FlashIdentifier;

	uint32_t APPKey[4];
	uint32_t MACKey[4];

	uint16_t RxTimeOut;

	uint16_t SleepTime;
	uint16_t DeviceId;

	uint16_t data1;
	uint8_t data2;

	uint8_t DeciveactiveTimeout;

	uint8_t NumTry;//In config upper 4 bits
	uint8_t CAD_Value;//In config Lower 4 bits

	uint8_t Radio_UplinkConfigID;//In config upper 4 bits
	uint8_t Radio_DownlinkConfigID;//In config Lower 4 bits

	uint8_t TCGateway;//In config upper 4 bits
	uint8_t DeviceType;//In config Lower 4 bits //TU = 0or TC = 1

	uint8_t WakeupPinConfig;

}__attribute__((packed)) DeviceParameters;



#endif /* INC_DEVICEPARAMETERS_H_ */
