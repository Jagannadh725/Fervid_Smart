/*
 * OTA_Flash_Config.h
 *
 *  Created on: Nov 28, 2023
 *      Author: fervi
 */

#ifndef INC_OTA_FLASH_CONFIG_H_
#define INC_OTA_FLASH_CONFIG_H_

//Application Pages
#define AppStartPg 24
#define AppNbPg  53
#define AppFLASH_BASE 0x0800C000

//Slot -1 Pages
#define Sloat1StartPg 77
#define Sloat1NbPg  50
#define Sloat1FLASH_BASE 0x08026800

//Data parameter Pages

#define DataParStartPg 127
#define DataParNbPg  1
#define DataParFLASH_BASE 0x0803F800

//Config Pages
#define CONFIG_FLASH_ADDR 0x0800B800
#define ConfigStartPg 23
#define  ConfigNbPg  1

#define max_retries 10 // Maximum number of retries to write in flash

#endif /* INC_OTA_FLASH_CONFIG_H_ */



