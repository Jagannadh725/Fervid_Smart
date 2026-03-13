/*
 * OTAEndDevice.h
 *
 *  Created on: Feb 7, 2024
 *      Author: fervi
 */

#ifndef INC_OTAENDDEVICE_H_
#define INC_OTAENDDEVICE_H_

/*********************** HEADER ***********************/
#include "DeviceParameters.h"
#include "DataFormats.h"
#include "FLoRa api.h"
/*********************** Mecro ***********************/
// LCG parameters (using Numerical Recipes values for demonstration)
#define LCG_A 1664525
#define LCG_C 1013904223
#define LCG_M 4294967296  // 2^32, using a 32-bit unsigned integer for the state

#define SF12_MAX_SIZE 51
#define SF9_MAX_SIZE 115
#define SF7_MAX_SIZE 242

/*********************** Enum ***********************/
typedef enum {
	OTAEnd_Int,
	OTAEnd_Done,
	OTAEnd_SDInitFailed,
	OTAEnd_StartCMDAKLFailed,
	OTAEnd_HeaderAKLTimeOut,
	OTAEnd_ChunkAKLTimeOut,
}OTAEndDeviceStatus;

typedef enum
{
    even,      // First all even, then odd
    odd,       // First all odd, then even
    eveneven,  // First two even, then next two odd, continue
    oddodd,    // First two odd, then next two even, continue
    alternate, // Alternate between even and odd
    reverse,   // Reverse order

} ReorderCombination;

typedef enum
{
    ChunkSuccessfullySend,
    ChunkAKLFailed,
    ChunkSendTimeOut
} SendChunkStatus;

/*********************** struct ***********************/
//OTA



/*********************** Function ***********************/
OTAEndDeviceStatus OTAEndDeviceperform( const ConfigBuffer Config_Data, uint8_t *OTAConfigData);

#endif /* INC_OTAENDDEVICE_H_ */
