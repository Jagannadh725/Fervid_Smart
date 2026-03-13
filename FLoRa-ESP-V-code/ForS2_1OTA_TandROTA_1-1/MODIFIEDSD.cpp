#include <MODIFIEDSD.h>

static void logMessage(const char *message);
static void reinitializeSD();
static bool createFile(fs::FS &fs, const char *path);
static bool processReadChar(char character, char* buffer, uint16_t* currentIndex, size_t bufferSize);

/*
  * Brife Write in SD File
  * Note:- Maintaine the File Max Size based on the Payload limit of respective 
*/
void logMessage(const char* message) {
  if (EnableSDLog == 1) {
    Serial.println(message);
  }
}

void reinitializeSD() {
  SPI_1.end();
  SD.end();  // End current SD session
  SPI_1.begin(spiClk, spiMiso, spiMosi, SDSSPin);
  if (!SD.begin(SDSSPin, SPI_1)) {
    Serial.println("Wr: SD begin Failed");
  }
}

bool createFile(fs::FS& fs, const char* path) {
  File file = fs.open(path, FILE_WRITE);
  if (!file) {
    Serial.println("Wr: Failed to create file");
    return false;
  }
  Serial.println("Lg: Created new file");
  file.close();
  return true;
}
bool appendFile(fs::FS& fs, const char* path, const char* message) {
  Serial.printf("Appending to file: %s\n", path);
  unsigned long startTime = millis();
  const unsigned long timeoutMillis = 2000;  // 2 seconds timeout

  while (millis() - startTime < timeoutMillis) {
    // Check if the file exists
    if (!fs.exists(path)) {
      // If the file doesn't exist, create it
      if (!createFile(fs, path)) {
        Serial.println("Wr: Failed to create file");
        // Optional: Reinitialize the SD card if needed
        // reinitializeSD();
        continue;  // Retry creating the file
      }
    }

    // Try to open the file in append mode
    File file = fs.open(path, FILE_APPEND);
    if (!file) {
      Serial.println("Wr: Failed to open file for appending");
      continue;  // Retry opening the file
    }

    // Write the message to the file
    if (file.print(message)) {
      Serial.println("Lg: Data appended to file");
      file.close();
      return true;  // Data appended successfully
    } else {
      Serial.println("Wr: Failed to append data");
      file.close();
      continue;  // Retry appending the data
    }
  }

  return false;  // Operation failed within the timeout period
}



/*
 * Brife Write in SD File
 * Note:- Maintaine the File Max Size based on the Payload limit of respective
 */

bool WriteFile(fs::FS& fs, const char* path, const char* message) {
  Serial.printf("Lg: Write to file: %s\n", path);
  uint32_t startTime = millis();
  const uint32_t timeoutMillis = 2000;

  while (millis() - startTime < timeoutMillis) {
    File file = fs.open(path, FILE_WRITE);
    if (!file) {
      logMessage("Wr: Fail To open File");
      reinitializeSD();

      // Continue to the next iteration of the loop to retry
      continue;
    }

    if (file.print(message)) {
      logMessage("Lg: File Write Done");
      file.close();
      return true;
    } else {
      logMessage("Wr: File Write failed");
      file.close();
    }
  }

  return false;
}
void createDir(fs::FS& fs, const char* path) {
  Serial.printf("Creating Dir: %s\n", path);
  if (fs.mkdir(path)) {
    Serial.println("Dir created");
  } else {
    Serial.println("mkdir failed");
  }
}

void removeDir(fs::FS& fs, const char* path) {
  Serial.printf("Removing Dir: %s\n", path);
  if (fs.rmdir(path)) {
    Serial.println("Dir removed");
  } else {
    Serial.println("rmdir failed");
  }
}

static bool processReadChar(char character, char* buffer, uint16_t* currentIndex, size_t bufferSize) {
  
  if ((*currentIndex) >= (bufferSize - 1)) {
    (*currentIndex) = 0;  
    return 0;
  }

  // Append the character to the buffer and null-terminate
  buffer[(*currentIndex)] = character;
  (*currentIndex)++;
  buffer[(*currentIndex)] = '\0';
  return 1;
}

/*
  * Brife read SD File
*/

bool readFile(fs::FS& fs, const char* path,char* buffer,size_t bufferSize) {

  uint32_t TimeIn = millis();
  char FilereadChar = '\0';
  uint16_t currentIndex = 0;

  memset(buffer, 0, bufferSize);

  
  while ((millis() - TimeIn) < 1000) {
    
    File file = fs.open(path);
    if (!file) {
      logMessage("Wr: Fail To open File");
      file.close();
      SD.end();
      SPI_1.begin(spiClk, spiMiso, spiMosi, SDSSPin);
      if (!SD.begin(SDSSPin)) {
        logMessage("Wr: SD begin Failed");
      }
    }else {
      
      TimeIn = millis();
      while (file.available()) {
        FilereadChar = file.read();
        if(!processReadChar(FilereadChar, buffer, &currentIndex, bufferSize)){
          memset(buffer, 0, bufferSize);
          logMessage("Wr: SD hold buffer Overflow");
          file.close();
          return 0;
        }

        if ((millis() - TimeIn) > 2000) {
          memset(buffer, 0, bufferSize);
          logMessage("Wr: Read TimeOut");
          file.close();
          return 0;
        }
        
      }

      file.close();

      break;
    }
  }
  return 1;
}

/*
  * Brife delete SD File
*/

void deleteFile(fs::FS& fs, const char* path) {
  // esp_task_wdt_reset();  //Watch dog timer Reset
  if (fs.remove(path)) {

    switch (EnableSDLog) {
      case 1:
        Serial.printf("Lg: Deleted %s\n", path);
        break;
    }

  } else {
    logMessage("Wr: File Not deleted");
  }
  // esp_task_wdt_reset();  //Watch dog timer Reset
}



uint8_t checkAndCreateDirectoryAndWrite(const char* basePath, uint16_t deviceID) 
{

    char folderPath[50]={0};
    char filePath[50]={0};

    // Check if SD is initialized; if not, try to initialize
    if (!SD.begin(SDSSPin)) {
        Serial.println("SD card is not initialized. Trying to initialize...");
        if (!SD.begin(SDSSPin)) {
            Serial.println("Failed to initialize SD card.");
            return 1;
        }
    }

    // Check if base path exists
    if (!SD.exists(basePath)) {
        Serial.printf("Base directory does not exist.%s\r\n",basePath);
        return 2;
    }

    // Create the new folder path
    snprintf(folderPath, sizeof(folderPath), "%s/%d", basePath, deviceID);

    // Check if deviceID folder exists, if not, create it
    if (!SD.exists(folderPath)) {
        if (!SD.mkdir(folderPath)) {
            Serial.println("Failed to create device folder.");
            return 3;
        }
        Serial.printf("Device folder created successfully. %s\r\n",folderPath);
    }


    return 0;
}

bool writeHeaderToSD(const OTA_Pra_HEADER_ header, uint16_t deviceID,uint8_t DeviceType) {
    char filePath[256];

    // Create the file path
    if(DeviceType == 4)
    {
      snprintf(filePath, sizeof(filePath), "/BinFile/TUBinFile/%d/HEADER.txt", deviceID);
    }
    else if(DeviceType == 5)
    {
      snprintf(filePath, sizeof(filePath), "/BinFile/TCBinFile/%d/HEADER.txt", deviceID);
    }
    

    // Initialize SD card
    if (!SD.begin(SDSSPin)) {
        Serial.println("SD card is not initialized.");
        return false;
    }

    // Open the file for writing
    File file = SD.open(filePath, FILE_WRITE);
    if (!file) {
        Serial.printf("Failed to open file for writing. %s\n\r",filePath);
        return false;
    }

    // Write the header structure to the file
    if (file.write((const uint8_t*)&header, sizeof(header)) != sizeof(header)) {
        Serial.printf("Failed to write header to file. %s\n\r",filePath);
        file.close();
        return false;
    }

    file.close();
    Serial.println("Header written to file successfully.");
    return true;
}

bool writeDataChunkToSD(const uint8_t sof,const uint8_t packet_type,const uint8_t eof,uint8_t *data,const uint16_t data_len,const uint32_t crc,const uint16_t deviceID,const uint16_t chunkId,uint8_t DeviceType){
    char filePath[80] ={0};

    // Create the file path
    if(DeviceType == 4)
    {
      snprintf(filePath, sizeof(filePath), "/BinFile/TUBinFile/%d/Data_%u.txt", deviceID, chunkId);
    }
    else if(DeviceType == 5)
    {
      snprintf(filePath, sizeof(filePath), "/BinFile/TCBinFile/%d/Data_%u.txt", deviceID, chunkId);
    }
    

    // Initialize SD card
    if (!SD.begin(SDSSPin)) {
        Serial.println("SD card is not initialized.");
        return false;
    }

    // Open the file for writing
    File file = SD.open(filePath, FILE_WRITE);
    if (!file) {
        Serial.printf("Failed to open file for writing.%s\n\r",filePath);
        return false;
    }

    // Write the chunk data structure to the file (excluding the data pointer)
  if (file.write(sof) == 1)
  {
    
    if (file.write(packet_type) == 1)
    {
      if (file.write((uint8_t *)&data_len, sizeof(data_len)) == sizeof(data_len))
      {
        if (file.write(data, data_len) == data_len)
        {
          if (file.write((uint8_t *)&crc, sizeof(crc)) == sizeof(crc))
          {
            
            if (file.write(eof) == 1)
            {
              file.close();
              Serial.println("Chunk data written to file successfully.");
              return true;
            }
          }
        }
      }
    }
  }

    file.close();
    Serial.printf("Chunk data Falied to write %s\n\r",filePath);
    return false;
}

bool loadConfigDataBinary(ConfigBuffer* configData, const char* filePath) {
    // Check if SD is initialized properly
    if (!SD.begin(SDSSPin)) {
        Serial.println("SD initialization failed!");
        return false;  // SD card not initialized
    }

    // Open the file for reading
    File file = SD.open(filePath, FILE_READ);
    if (!file) {
        Serial.println("Failed to open file for reading");
        return false;  // File open failed
    }

    // Read the ConfigBuffer structure in binary form
    if (file.read((uint8_t*)configData, sizeof(ConfigBuffer)) != sizeof(ConfigBuffer)) {
        Serial.println("Read failed or incomplete");
        file.close();  // Ensure to close the file even if read fails
        return false;  // Read operation failed or incomplete
    }

    // Close the file
    file.close();


    Serial.println("Config data loaded from binary format successfully.");
    return true;  // Data read and file closed successfully
}

bool saveConfigDataBinary(const ConfigBuffer* configData, const char* filePath) {
    // Check if SD is initialized properly
    if (!SD.begin(SDSSPin)) {
        Serial.println("SD initialization failed!");
        return false;  // SD card not initialized
    }

    // Open the file for writing
    File file = SD.open(filePath, FILE_WRITE);
    if (!file) {
        Serial.println("Failed to open file for writing");
        return false;  // File open failed
    }

    // Write the ConfigBuffer structure in binary form
    size_t bytesWritten = file.write((const uint8_t*)configData, sizeof(ConfigBuffer));
    if (bytesWritten != sizeof(ConfigBuffer)) {
        Serial.println("Write failed or incomplete");
        file.close();  // Ensure to close the file even if write fails
        return false;  // Write operation failed or incomplete
    }

    // Close the file
    file.close();


    Serial.println("Config data saved in binary format successfully.");
    return true;  // Data written and file closed successfully
}


bool ReadText(const char* path,char* buffer,size_t bufferSize) {
    // Check if SD is initialized properly
    if (!SD.begin(SDSSPin)) {
        Serial.println("SD initialization failed!");
        return false;  // SD card not initialized
    }

    // Open the file for reading
    File file = SD.open(path, FILE_READ);
    if (!file) {
        Serial.println("Failed to open file for reading");
        return false;  // File open failed
    }

    // Read the ConfigBuffer structure in binary form
    if (!file.read((uint8_t*)buffer, bufferSize)) {
        Serial.println("Read failed or incomplete");
        file.close();  // Ensure to close the file even if read fails
        return false;  // Read operation failed or incomplete
    }

    // Close the file
    file.close();


    
    return true;  // Data read and file closed successfully
}
