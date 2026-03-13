/*
 * OTA_Flash_Config.h
 *
 *  Created on: Nov 28, 2023
 *      Author: fervi
 */

#ifndef INC_OTA_FLASH_CONFIG_H_
#define INC_OTA_FLASH_CONFIG_H_

//Slot -1 Pages
#define Sloat1StartPg 22
#define Sloat1NbPg  53
#define Sloat1FLASH_BASE 0x0800B000

//Slot -2 Pages
#define Sloat2StartPg 75
#define Sloat2NbPg  53
#define Sloat2FLASH_BASE 0x08025800

//Config Pages
#define CONFIG_FLASH_ADDR 0x0800A800
#define ConfigStartPg 21
#define  ConfigNbPg  1

#define max_retries 10 // Maximum number of retries to write in flash

#endif /* INC_OTA_FLASH_CONFIG_H_ */



