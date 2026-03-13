/*
 * Senser_interface.h
 *
 *  Created on: Jan 5, 2024
 *      Author: fervi
 */

#ifndef INC_SENSER_INTERFACE_H_
#define INC_SENSER_INTERFACE_H_

#include "FLoRa api.h"

void Sensor_Read(uint8_t *Data,DeviceParameters *DeviceVariablePtr);

#endif /* INC_SENSER_INTERFACE_H_ */
