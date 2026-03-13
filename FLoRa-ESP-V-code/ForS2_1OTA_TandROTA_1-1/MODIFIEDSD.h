#ifndef MODIFIEDSD_h
#define MODIFIEDSD_h

#include <Arduino.h>
#include "FS.h"
#include <SPI.h>
#include "SD.h"

#include "OTAConfig.h"


#define EnableSDLog 1

//Pins
#define SDSSPin  10  //SDSSPin
#define spiClk   12   // SCK (clock)
#define spiMiso  13  // MISO (Master-In Slave-Out)
#define spiMosi  11  // MOSI (Master-Out Slave-In)

extern SPIClass SPI_1;


bool appendFile(fs::FS& fs, const char* path, const char* message);
bool WriteFile(fs::FS& fs, const char* path, const char* message) ;
void createDir(fs::FS& fs, const char* path);
void removeDir(fs::FS& fs, const char* path);
bool readFile(fs::FS& fs, const char* path,char* buffer,size_t bufferSize);
void deleteFile(fs::FS& fs, const char* path);
uint8_t checkAndCreateDirectoryAndWrite(const char* basePath, uint16_t deviceID);
bool writeDataChunkToSD(const uint8_t sof,const uint8_t packet_type,const uint8_t eof,uint8_t *data,const uint16_t data_len,const uint32_t crc,const uint16_t deviceID,const uint16_t chunkId,uint8_t DeviceType);
bool writeHeaderToSD(const OTA_Pra_HEADER_ header, uint16_t deviceID,uint8_t DeviceType);

//
bool saveConfigDataBinary(const ConfigBuffer* configData, const char* filePath) ;
bool loadConfigDataBinary(ConfigBuffer* configData, const char* filePath);
bool ReadText(const char* path,char* buffer,size_t bufferSize);
#endif

