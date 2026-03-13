#include "OTAESPRAK.h"

OTAdevicetype devicetype = OTAdevicetypeinit;
int espfirmwareSizeFromJson = 0;
char espfirmwareURLFromJson[256] = {0};
const char *configURL = "https://raw.githubusercontent.com/ShashankBoddu/OTA/"
                        "main/encrypted_config.txt";
static uint32_t FrwCRC = 0;
OTA_Pra_WhichFlashSloat FrwSlotNum = OTA_Value_FlashSloatNum;
uint16_t DeviceID = 0;

// OTA Function
static boolean openFileAndGetHandle(const char *filename,
                                    char *fileHandleBuffer,
                                    size_t bufferLength);
static boolean parseConfigFile(const char *fileHandle, uint16_t FileSize);

static OTAUpdateStatus performOTAUpdateOfESP(const char *filename,
                                             uint32_t ESPfirmwareSize);
static boolean sendATCommand(const char *command, const char *VerfiedWith,
                             unsigned long timeout, boolean debug);
static int waitForConnectResponseAndGetLength();
static int readDataChunk(uint8_t *dataBuffer, int MaxsizeToRead);

// UART Function

static int send_ota_intimated();
static int send_ota_start();
static int send_ota_end();
static int send_ota_Abort();
static int send_ota_header(meta_info *ota_info);
static int send_ota_data(uint8_t *data, uint16_t data_len);
static OTAUpdateStatus
performOTAUpdateInRAK(const char *filename, uint32_t RAKfirmwareSize,
                      OTAdevicetype WhichRAK, uint32_t RAKFrwCRC,
                      OTA_Pra_WhichFlashSloat FrwSlotNum);
// AES Funcion
static void hexStringToByteArray(const char *hexString, uint8_t *byteArray,
                                 int byteArraySize);

// EndDevice
static OTAUpdateStatus performOTAUpdateInEndDevice(const char *filename,
                                                   uint32_t RAKfirmwareSize,
                                                   OTAdevicetype WhichRAK,
                                                   uint32_t RAKFrwCRC,
                                                   uint8_t *ConfigArray);

static uint32_t calc_crcBin(const uint8_t *data, size_t length,
                            uint32_t previous_crc);

static void Checking_CRC(uint32_t *cumulative_crc, uint32_t RAKfirmwareSize,
                         char *fileHandle, uint8_t *dataBuffer);
//
void initializeSerials(HardwareSerial &debugSerial, HardwareSerial &GSMSerial) {
  SerialUART1 = debugSerial;
  m66Serial = GSMSerial;
}

// Convert hex string to byte array
static void hexStringToByteArray(const char *hexString, uint8_t *byteArray,
                                 int byteArraySize) {
  for (int i = 0; i < byteArraySize; i++) {
    sscanf(hexString + 2 * i, "%2hhx", &byteArray[i]);
  }
}
// Decrypt data
static void decrypt_data(uint8_t *input, size_t input_len, uint8_t *key,
                         uint8_t *iv, uint8_t *output) {
  mbedtls_aes_context aes;
  mbedtls_aes_init(&aes);
  mbedtls_aes_setkey_dec(&aes, key, 128);
  mbedtls_aes_crypt_cbc(&aes, MBEDTLS_AES_DECRYPT, input_len, iv, input,
                        output);
  mbedtls_aes_free(&aes);
}

/**/
void SwitchingUART(OTAdevicetype WhichRAK) {
  switch (WhichRAK) {
  case TXModule:
    SerialUART1.printf("UART-1 is switching to set TxModule, Try\r\n");
    delay(250);
    switchUART1Pins(1); // 1 for T module
    delay(250);
    if (SerialUART1.available()) {
      SerialUART1.readString();
    }
    digitalWrite(UART1_T_GPIO, HIGH);
    delay(50);
    digitalWrite(UART1_T_GPIO, LOW);
    break;
  case RxModule:
    SerialUART1.printf("UART-1 is switching to RxModuleTry \r\n");
    delay(250);
    switchUART1Pins(2); // 2 for R module
    delay(250);
    if (SerialUART1.available()) {
      SerialUART1.readString();
    }
    digitalWrite(UART1_R_GPIO, HIGH);
    delay(50);
    digitalWrite(UART1_R_GPIO, LOW);
    break;
  }
}
/*
1. Tx
2. Rx
3. Debug
*/
void switchUART1Pins(int set) {
  SerialUART1.end(); // End current UART1 session
  delay(250);
  // Switch UART1 pins based on the set
  if (set == 1) {
    SerialUART1.begin(BAUD_RATE, SERIAL_8N1, UART1_T_RX, UART1_T_TX);
  } else if (set == 2) {
    SerialUART1.begin(BAUD_RATE, SERIAL_8N1, UART1_R_RX, UART1_R_TX);
  } else if (set == 3) {
    SerialUART1.begin(BAUD_RATE, SERIAL_8N1, UART1_debug_RX, UART1_debug_TX);
  }
  delay(250);
}

static OTAUpdateStatus performOTAUpdateOfESP(const char *filename,
                                             uint32_t ESPfirmwareSize) {
  SerialUART1.printf("In performOTAUpdate firmwareSize %d", ESPfirmwareSize);
  SerialUART1.println();

  if (!Update.begin(ESPfirmwareSize)) {
    SerialUART1.println("Not enough space to start OTA");
    Update.abort();
    return OTA_SC_ESP_LowFlash;
  }

  char fileHandle[50] = {0};
  if (!openFileAndGetHandle(filename, fileHandle, sizeof(fileHandle))) {
    SerialUART1.println("Failed to open file");
    Update.abort();
    return OTA_SC_ESP_FailToOpenBin;
  }

  uint8_t *dataBuffer = (uint8_t *)malloc(espchunkSize);
  if (dataBuffer == NULL) {
    SerialUART1.println("Failed to allocate memory for data buffer");
    Update.abort();
    return OTA_SC_ESP_DataBuffFail;
  }
  memset(dataBuffer, 0, espchunkSize);

  // checking the CRC of the Bin
  uint32_t cumulative_crc = 0xFFFFFFFF;
  Checking_CRC(&cumulative_crc, ESPfirmwareSize, fileHandle, dataBuffer);

  // Close the file
  char ATQFCLOSE[30] = {0};
  snprintf(ATQFCLOSE, sizeof(ATQFCLOSE), "AT+QFCLOSE=%s", fileHandle);
  sendATCommand(ATQFCLOSE, "OK", 5000, true);
  SerialUART1.printf("Clac_crc = %lu Recv_crc = %lu\r\n", cumulative_crc,
                     FrwCRC);

  if (FrwCRC == cumulative_crc) {
    memset(fileHandle, 0, sizeof(fileHandle));
    if (!openFileAndGetHandle(filename, fileHandle, sizeof(fileHandle))) {
      SerialUART1.println("Failed to open file");
      free(dataBuffer);
      Update.abort();
      return OTA_SC_ESP_FailToOpenBin;
    } else {
      int totalBytesRead = 0;
      while (totalBytesRead < ESPfirmwareSize) {
        int remainingBytes = ESPfirmwareSize - totalBytesRead;
        int readLength = min(espchunkSize, remainingBytes);

        char readCommand[50] = {0};
        snprintf(readCommand, sizeof(readCommand), "AT+QFREAD=%s,%d",
                 fileHandle, readLength);
        m66Serial.print(readCommand); // Send the AT command
        m66Serial.print("\r\n");
        m66Serial.flush();

        int bytesExpected = waitForConnectResponseAndGetLength();
        if (bytesExpected <= 0) {
          SerialUART1.println(
              "Failed to receive valid CONNECT response or no data to read");
          free(dataBuffer);
          Update.abort();
          return OTA_SC_ESP_ChunkReadSizMismatching;
        } else if (bytesExpected > espchunkSize) {
          SerialUART1.printf(
              "Failed to receive valid CONNECT response. Read length is "
              "greater than the  espchunkSize BytesExpected %d\r\n",
              bytesExpected);
          free(dataBuffer);
          Update.abort();
          return OTA_SC_ESP_ChunkReadSizMismatching;
        }

        // Read file data
        m66Serial.flush();
        delay(10);
        int bytesReadThisChunk = readDataChunk(dataBuffer, bytesExpected);

        // Write to flash
        if (Update.write(dataBuffer, bytesReadThisChunk) !=
            bytesReadThisChunk) {
          SerialUART1.println("Error writing to flash");
          free(dataBuffer);
          Update.abort();
          return OTA_SC_ESP_FailToFlash;
        }
        totalBytesRead += bytesReadThisChunk;
        SerialUART1.printf("[%d/%d] %.1f%%\n", totalBytesRead / espchunkSize,
                           ESPfirmwareSize / espchunkSize,
                           (100.0 * totalBytesRead / ESPfirmwareSize));
      }
    }
  } else {
    free(dataBuffer);
    Update.abort();
    return OTA_SC_ESP_CRCFail;
  }

  // Close the file

  snprintf(ATQFCLOSE, sizeof(ATQFCLOSE), "AT+QFCLOSE=%s", fileHandle);
  sendATCommand(ATQFCLOSE, "OK", 5000, true);
  delay(50);
  // Finish OTA
  if (Update.end(true)) {
    SerialUART1.println("OTA done!");
    free(dataBuffer);
    if (Update.isFinished()) {
      SerialUART1.println("Update successfully completed. Rebooting.");
      return OTA_SC_Done;
    } else {
      SerialUART1.println("Update not finished? Something went wrong!");
    }
  } else {
    SerialUART1.print("Error Occurred. Error #: ");
    SerialUART1.println(Update.getError());
  }
  free(dataBuffer);
  Update.abort();
  return OTA_SC_ESP_FailToFinishOTA;
}

static boolean parseConfigFile(const char *fileHandle, uint16_t FileSize) {
  const size_t jsonContentSize = 2025;                 // Define the size
  char *jsonContent = (char *)malloc(jsonContentSize); // Allocate memory
  if (jsonContent == nullptr) {
    SerialUART1.println("Memory allocation failed");
    return false;
  }
  memset(jsonContent, 0, jsonContentSize);
  // AT command to read the file content

  snprintf(jsonContent, jsonContentSize, "AT+QFREAD=%s,%d", fileHandle,
           FileSize);
  SerialUART1.println(jsonContent);
  m66Serial.write((const uint8_t *)jsonContent, strlen(jsonContent));
  m66Serial.print("\r\n");
  m66Serial.flush();
  memset(jsonContent, 0, jsonContentSize);

  // Wait for connect response and get data length
  uint16_t dataLength = waitForConnectResponseAndGetLength();
  if (dataLength == -1) {
    SerialUART1.println("Failed to get valid connect response");
    free(jsonContent);
    return false;
  } else if (dataLength > jsonContentSize) {
    SerialUART1.printf(
        "Read data length(%u) is greater than buffer length(%u)\r\n",
        dataLength, jsonContentSize);
    free(jsonContent);
    return false;
  }

  // Read the actual data chunk
  m66Serial.flush();
  delay(10);
  int bytesRead = readDataChunk((uint8_t *)jsonContent, dataLength);

  jsonContent[bytesRead] = '\0'; // Ensure the main buffer is null-terminated
  SerialUART1.printf("En Config.json of size %d, readed size %d\r\n",
                     dataLength, bytesRead);

  // Initialize key and IV
  const char *hexKey = "bfead403a4bde6bb293e74c4cae93a97";
  const char *hexIv = "ee65b8f6bbbf2c92fe38bd7f7241bf0d";
  uint8_t key[16];
  uint8_t iv[16];
  hexStringToByteArray(hexKey, key, 16);
  hexStringToByteArray(hexIv, iv, 16);

  // Decrypt the JSON content
  uint8_t *decryptedJsonContent = (uint8_t *)malloc(jsonContentSize);
  if (decryptedJsonContent == nullptr) {
    SerialUART1.println("Memory allocation failed for decryption");
    free(jsonContent);
    return false;
  }
  decrypt_data((uint8_t *)jsonContent, bytesRead, key, iv,
               decryptedJsonContent);
  decryptedJsonContent[bytesRead] = '\0'; // Null-terminate the decrypted buffer

  // We can free jsonContent now as we have the decrypted version
  free(jsonContent);
  jsonContent = nullptr;

  SerialUART1.println("Config.json ");
  SerialUART1.println((char *)decryptedJsonContent);

  // Find the start of the JSON object
  char *jsonStart = strchr((char *)decryptedJsonContent, '{');
  if (jsonStart == nullptr) {
    SerialUART1.println("JSON start character not found");
    free(decryptedJsonContent);
    return false;
  }

  StaticJsonDocument<1024> doc;
  DeserializationError error = deserializeJson(doc, jsonStart);
  if (error) {
    SerialUART1.println("deserializeJson() failed");
    for (uint16_t id = 0; id < bytesRead; id++) {
      SerialUART1.printf("%u=%u,", id, decryptedJsonContent[id]);
      if (((id % 10) == 0)) {
        SerialUART1.println();
      }
    }
    SerialUART1.println();
    free(decryptedJsonContent);
    return false;
  }

  bool parseSuccess = false;
  if (doc.containsKey("FrwCRC") && doc.containsKey("Devicetype") &&
      doc.containsKey("firmwareSize") && doc.containsKey("firmwareURL")) {
    FrwCRC = doc["FrwCRC"];
    devicetype = doc["Devicetype"];
    espfirmwareSizeFromJson = doc["firmwareSize"];
    strlcpy(espfirmwareURLFromJson, doc["firmwareURL"],
            sizeof(espfirmwareURLFromJson));

    SerialUART1.printf("Devicetype %d, ", devicetype);
    SerialUART1.println("Getted the config Values ");
    SerialUART1.println(espfirmwareSizeFromJson);
    SerialUART1.println(espfirmwareURLFromJson);

    if ((devicetype == TXModule) || (devicetype == RxModule)) {
      if (doc.containsKey("FrwSlotNum")) {
        FrwSlotNum = doc["FrwSlotNum"];
        SerialUART1.printf("FrwSlotNum %d, ", FrwSlotNum);
        if (FrwSlotNum < OTA_Value_FlashSloatNum) {
          parseSuccess = true;
        } else {
          SerialUART1.println("FrwSlotNum not valid");
        }
      }
    } else if ((devicetype == TU) || (devicetype == TC)) {
      if (doc.containsKey("DeviceID")) {
        DeviceID = doc["DeviceID"];
        SerialUART1.printf("DeviceID %d, ", DeviceID);
        parseSuccess = true;
      }
    } else {
      // Other device types
      parseSuccess = true;
    }
  }

  // Close the file
  char ATQFCLOSE[30] = {0};
  snprintf(ATQFCLOSE, sizeof(ATQFCLOSE), "AT+QFCLOSE=%s", fileHandle);
  sendATCommand(ATQFCLOSE, "OK", 5000, true);

  free(decryptedJsonContent);
  return parseSuccess;
}

static boolean openFileAndGetHandle(const char *filename,
                                    char *fileHandleBuffer,
                                    size_t bufferLength) {
  // Construct the AT command
  char command[100];
  snprintf(command, sizeof(command), "AT+QFOPEN=\"UFS:%s\"\r\n", filename);

  // Send the AT command directly to m66Serial
  m66Serial.write((const uint8_t *)command, strlen(command));

  // Prepare to read the response
  char responseBuffer[200] = {0};
  unsigned long startTime = millis();
  size_t bytesRead = 0;
  bool responseEndDetected = false;

  // Read response from the serial
  while (millis() - startTime < 5000 && !responseEndDetected) {
    if (m66Serial.available()) {
      bytesRead += m66Serial.readBytes(responseBuffer + bytesRead,
                                       sizeof(responseBuffer) - bytesRead - 1);
      if (strstr(responseBuffer, "\r\n") !=
          nullptr) { // Check if response end detected
        responseEndDetected = true;
      }
    }
  }

  // Check for "+QFOPEN: " in the response
  const char *fileHandleStart = strstr(responseBuffer, "+QFOPEN: ");
  if (fileHandleStart) {
    fileHandleStart += 9; // Move past "+QFOPEN: "
    const char *fileHandleEnd =
        strchr(fileHandleStart, '\r'); // Assuming '\r' is line ending
    if (fileHandleEnd &&
        (size_t)(fileHandleEnd - fileHandleStart) < bufferLength) {
      strncpy(fileHandleBuffer, fileHandleStart,
              fileHandleEnd - fileHandleStart);
      fileHandleBuffer[fileHandleEnd - fileHandleStart] =
          '\0'; // Null-terminate
      return true;
    }
  }

  return false; // Handle not found or buffer too small
}

static int waitForConnectResponseAndGetLength() {
  unsigned long startTime = millis();
  char responseBuffer[50] = {0}; // Buffer to store response
  int bufferIndex = 0;           // Index for the buffer

  while ((millis() - startTime) < 15000) { // 15-second timeout
    if (m66Serial.available()) {
      char ch = m66Serial.read();
      responseBuffer[bufferIndex++] = ch; // Store character in buffer

      if (ch == '\n' ||
          bufferIndex == (sizeof(responseBuffer) -
                          1)) {             // Check for newline or buffer full
        responseBuffer[bufferIndex] = '\0'; // Null-terminate the string
        bufferIndex = 0;                    // Reset buffer index for next use

        if (strncmp(responseBuffer, "CONNECT", 7) == 0) {
          // Extract length value
          char *lengthStart = strchr(responseBuffer, ' ');
          if (lengthStart != nullptr) {
            return atoi(lengthStart + 1);
          }
        }
      }
    }
  }
  return -1; // Return -1 if no valid response is received
}

static int readDataChunk(uint8_t *dataBuffer, int MaxsizeToRead) {
  int bytesRead = 0;
  unsigned long startTime = millis();
  unsigned long lastDataTime =
      startTime; // Time when the last data was received

  while ((millis() - startTime < 30000) && (bytesRead < MaxsizeToRead)) {
    if (m66Serial.available()) {
      bytesRead += m66Serial.readBytes(dataBuffer + bytesRead,
                                       MaxsizeToRead - bytesRead);
      lastDataTime = millis();
    } else if (millis() - lastDataTime >
               5000) { // 5 seconds timeout for data inactivity
      break;           // Break the loop if no data is received for 5 seconds
    }
    delay(1); // Short delay to allow buffer to fill
  }
  return bytesRead;
}

static boolean sendATCommand(const char *command, const char *VerfiedWith,
                             unsigned long timeout, boolean debug) {
  char response[2000] = {0};
  if (debug) {
    SerialUART1.println(command);
  }

  m66Serial.write(command, strlen(command));
  m66Serial.print("\r\n");
  m66Serial.flush();

  unsigned long startTime = millis();
  while (millis() - startTime < timeout) {
    if (m66Serial.available()) {
      size_t len = m66Serial.readBytes(response + strlen(response),
                                       sizeof(response) - strlen(response) - 1);
      response[len + strlen(response)] = '\0'; // Null-terminate the string
      // Check if the response contains the verification string
      if (strstr(response, VerfiedWith) != nullptr) {
        SerialUART1.println("\n\tLg: AT response Verified");
        return true;
      }
    }
    delay(10); // Small delay to allow data to accumulate in the buffer
  }

  // Debugging prints
  if (strstr(VerfiedWith, "+QFCRC") || strstr(VerfiedWith, "+QHTTPDL") ||
      strstr(VerfiedWith, "QFREAD")) {
    SerialUART1.print("Response: ");
    SerialUART1.println(response);
  } else if (strstr(response, VerfiedWith) == nullptr) {
    SerialUART1.print("Not Verified Response: ");
    SerialUART1.println(response);
  }

  return false; // If the verification string wasn't found
}

OTAUpdateStatus initM66(const char *ConfifJsonURL, uint16_t URLength,
                        uint16_t ConfifJsonSize, uint8_t *ConfigArray,
                        bool *EndOTA, uint8_t *DeviceTypeSend,
                        uint16_t *DeviceIDSend) {
  Serial.println("\n\t\t OTA process\n\n");
  char tempBuffHold[200] = {0};
  // Send basic AT commands to check module response
  sendATCommand("AT", "OK", 4000, true);
  sendATCommand("ATE0", "OK", 6000, true);               // Turn off echo
  sendATCommand("AT+CPIN?", "+CPIN: READY", 6000, true); // Check SIM status
  sendATCommand("AT+CFUN=1", "OK", 5000, true);

  // Set PDP context and attach to GPRS
  sendATCommand("AT+QICSGP=1,1,\"internet\",\"\",\"\",1", "OK", 6000,
                true);                                // Set PDP context
  if (!sendATCommand("AT+QIACT=1", "OK", 6000, true)) // Activate PDP context
  {
    return OTA_SC_GSM_FailNTW;
  }

  sendATCommand("AT+QHTTPCFG=\"contextid\",1", "OK", 15000, true);

  // Set URL for downloading the configuration file
  snprintf(tempBuffHold, sizeof(tempBuffHold), "AT+QHTTPURL=%d,30", URLength);
  if (!sendATCommand(tempBuffHold, "CONNECT", 5000, true)) {
    return OTA_SC_GSM_FailNTW;
  }
  if (!sendATCommand(ConfifJsonURL, "OK", 5000, true)) {
    return OTA_SC_GSM_FailNTW;
  }

  // Start HTTP GET request for configuration file
  sendATCommand("AT+QHTTPGET=60", "OK", 15000, true);

  // Download the configuration file
  memset(tempBuffHold, 0, sizeof(tempBuffHold));
  snprintf(tempBuffHold, sizeof(tempBuffHold),
           "AT+QHTTPREADFILE=\"UFS:config.json\",%d", ConfifJsonSize);
  if (!sendATCommand(tempBuffHold, "+QHTTPREADFILE", 120000,
                     true)) // Timeout adjusted as needed
  {
    return OTA_SC_GSM_FailToDwLConfig;
  }

  // Obtain the file handle for the config file

  memset(tempBuffHold, 0, sizeof(tempBuffHold));
  if (!openFileAndGetHandle("config.json", tempBuffHold,
                            sizeof(tempBuffHold))) {
    SerialUART1.println("Failed to open config file");

    return OTA_SC_GSM_FailToOpenConfig;
  }

  // Now parse the JSON content
  if (!parseConfigFile(tempBuffHold, ConfifJsonSize)) {
    return OTA_SC_GSM_FailTodebugtheConfig;
  }
  *DeviceTypeSend = devicetype;
  delay(1000);

  sendATCommand("AT+QHTTPCFG=\"contextid\",1", "OK", 15000, true);
  // Set URL for downloading the firmware
  memset(tempBuffHold, 0, sizeof(tempBuffHold));
  snprintf(tempBuffHold, sizeof(tempBuffHold), "AT+QHTTPURL=%d,30",
           strlen(espfirmwareURLFromJson));

  if (!sendATCommand(tempBuffHold, "CONNECT", 5000, true)) {
    return OTA_SC_GSM_FailNTW;
  }
  if (!sendATCommand(espfirmwareURLFromJson, "OK", 5000, true)) {
    return OTA_SC_GSM_FailNTW;
  }

  // // Start HTTP GET request
  sendATCommand("AT+QHTTPGET=60", "OK", 15000, true);

  // Download the firmware in chunks if the size exceeds 65535 bytes
  uint32_t remainingSize = espfirmwareSizeFromJson;
  uint32_t readOffset = 0;
  const uint32_t maxChunkSize = 65535;
  OTAUpdateStatus otaStatus = OTA_SC_Done;

  while (remainingSize > 0) {
    // Determine chunk size
    uint32_t chunkSize =
        (remainingSize > maxChunkSize) ? maxChunkSize : remainingSize;

    // Prepare command to read file chunk
    snprintf(tempBuffHold, sizeof(tempBuffHold),
             "AT+QHTTPREADFILE=\"UFS:1.BIN\",%d,%d", chunkSize, readOffset);
    if (!sendATCommand(tempBuffHold, "+QHTTPREADFILE", 120000, true)) {
      return OTA_SC_GSM_FailToDwLBin;
    }

    // Update remaining size and offset for next chunk
    remainingSize -= chunkSize;
    readOffset += chunkSize;
  }
  if (devicetype == ESPModule) {
    SerialUART1.println("Processing the ESP OTA");
    OTAUpdateStatus Rtn = OTA_SC_Vrinit;
    Rtn = performOTAUpdateOfESP("1.BIN", espfirmwareSizeFromJson);
    return Rtn;

  } else if ((devicetype == TXModule) || (devicetype == RxModule)) {
    SerialUART1.println("Processing the Gateway RAK");
    OTAUpdateStatus Rtn = OTA_SC_Vrinit;
    if (devicetype == TXModule) {
      SerialUART1.println("Strating Gateway RAK TXModule OTA Process");
      Rtn = performOTAUpdateInRAK("1.BIN", espfirmwareSizeFromJson, devicetype,
                                  FrwCRC, FrwSlotNum);
      return Rtn;
    } else {
      SerialUART1.println("Strating Gateway RAK RxModule OTA Process");
      Rtn = performOTAUpdateInRAK("1.BIN", espfirmwareSizeFromJson, devicetype,
                                  FrwCRC, FrwSlotNum);
      return Rtn;
    }
  } else if ((devicetype == TU) || (devicetype == TC)) {
    SerialUART1.println("Processing the EndDevice");
    OTAUpdateStatus EndFunCode = OTA_SC_Vrinit;
    if (devicetype == TU) {
      SerialUART1.println("Strating EndDevice TU OTA Process");
      EndFunCode = performOTAUpdateInEndDevice("1.BIN", espfirmwareSizeFromJson,
                                               devicetype, FrwCRC, ConfigArray);
      *DeviceIDSend = DeviceID;
    } else if (devicetype == TC) {
      SerialUART1.println("Strating EndDevice TC OTA Process");
      EndFunCode = performOTAUpdateInEndDevice("1.BIN", espfirmwareSizeFromJson,
                                               devicetype, FrwCRC, ConfigArray);
      *DeviceIDSend = DeviceID;
    }

    if (EndFunCode == OTA_SC_Done) {
      SerialUART1.println("OTA End Device Config created");
      *EndOTA = true;
      return EndFunCode;
    } else {
      SerialUART1.println("OTA End Devicefunction Failed");
      return EndFunCode;
    }
  }
  return OTA_SC_Done;
}

// RAK
uint32_t CalcCRC(const uint8_t *pData, uint32_t DataLength) {
  uint32_t Checksum = 0xFFFFFFFF;
  for (unsigned int i = 0; i < DataLength; i++) {
    uint8_t top = (uint8_t)(Checksum >> 24);
    top ^= pData[i];
    Checksum = (Checksum << 8) ^ crc_table[top];
  }
  return Checksum;
}

static uint32_t calc_crcBin(const uint8_t *data, size_t length,
                            uint32_t previous_crc = 0xFFFFFFFF) {
  uint32_t checksum = previous_crc;
  for (size_t i = 0; i < length; i++) {
    uint8_t top = (checksum >> 24) & 0xFF;
    top ^= data[i];
    checksum = (checksum << 8) ^ crc_table[top];
  }
  return checksum;
}

// Function to check for ACK response
bool is_ack_resp_received() {
  bool is_ack = false;
  OTA_Pra_RESP_ resp;
  int index = 0;
  uint32_t TimeIn = millis();
  // Wait for data to be available
  while (!SerialUART1.available()) {
    if ((millis() - TimeIn) > 10000) {
      break;
    }
  }

  // Read bytes until the start marker is found
  while (SerialUART1.available()) {
    uint8_t b = SerialUART1.read();

    // If starting byte, reset index
    if (b == OTA_Pra_SOF && index == 0) {
      ((uint8_t *)&resp)[index++] = b;
    } else if (index > 0 && index < sizeof(resp)) {
      // If already started reading, continue to fill the structure
      ((uint8_t *)&resp)[index++] = b;

      // If the full structure has been read
      if (index == sizeof(resp)) {
        // Verify the packet type and CRC
        if (resp.packet_type == OTA_Value_PACKET_TYPE_RESPONSE &&
            resp.crc == CalcCRC(&resp.status, 1)) {
          // Check if it's an ACK response
          if (resp.status == OTA_Pra_ACK) {
            is_ack = true;
          }
        }
        break; // Exit the loop after processing one packet
      }
    }
  }

  // switchUART1Pins(3);
  // delay(250);
  // SerialUART1.print("\nAKL Response =");
  // for (uint8_t i = 0; i < sizeof(resp); i++)
  // {
  //   SerialUART1.printf("%02X,", ((uint8_t *)&resp)[i]);
  // }
  // SerialUART1.println("End");
  // delay(250);
  // switchUART1Pins(1);
  // if (SerialUART1.available())
  // {
  //   SerialUART1.readString();
  // }

  return is_ack;
}

/* Build the OTA START command */
static int send_ota_start() {
  OTA_Pra_COMMAND_ otaStart;
  otaStart.sof = OTA_Pra_SOF;
  otaStart.packet_type = OTA_Value_PACKET_TYPE_CMD;
  otaStart.data_len = 1;
  otaStart.cmd = OTA_Value_CMD_START;
  otaStart.crc = CalcCRC(&otaStart.cmd, 1);
  otaStart.eof = OTA_Pra_EOF;
  // send OTA START
  SerialUART1.write((uint8_t *)&otaStart, sizeof(OTA_Pra_COMMAND_));
  SerialUART1.write("\n");
  // Wait for data to be transmitted
  SerialUART1.flush();
  return is_ack_resp_received() ? 0 : -1;
}
/* Build the OTA Intimated command */
static int send_ota_intimated() {
  OTA_Pra_COMMAND_ otaintimated;
  otaintimated.sof = OTA_Pra_SOF;
  otaintimated.packet_type = OTA_Value_PACKET_TYPE_CMD;
  otaintimated.data_len = 1;
  otaintimated.cmd = OTA_Value_CMD_Intimated;
  otaintimated.crc = CalcCRC(&otaintimated.cmd, 1);
  otaintimated.eof = OTA_Pra_EOF;
  // send OTA START
  SerialUART1.write((uint8_t *)&otaintimated, sizeof(OTA_Pra_COMMAND_));
  // Wait for data to be transmitted
  SerialUART1.flush();
  return is_ack_resp_received() ? 0 : -1;
}
/* Build and Send the OTA END command */
static int send_ota_end() {
  OTA_Pra_COMMAND_ otaStart;
  otaStart.sof = OTA_Pra_SOF;
  otaStart.packet_type = OTA_Value_PACKET_TYPE_CMD;
  otaStart.data_len = 1;
  otaStart.cmd = OTA_Value_CMD_END;
  otaStart.crc = CalcCRC(&otaStart.cmd, 1);
  otaStart.eof = OTA_Pra_EOF;
  // send OTA START
  SerialUART1.write((uint8_t *)&otaStart, sizeof(OTA_Pra_COMMAND_));
  // Wait for data to be transmitted
  SerialUART1.flush();

  return is_ack_resp_received() ? 0 : -1;
}

/* Build the OTA START command */
static int send_ota_Abort() {
  OTA_Pra_COMMAND_ otaStart;
  otaStart.sof = OTA_Pra_SOF;
  otaStart.packet_type = OTA_Value_PACKET_TYPE_CMD;
  otaStart.data_len = 1;
  otaStart.cmd = OTA_Value_CMD_ABORT;
  otaStart.crc = CalcCRC(&otaStart.cmd, 1);
  otaStart.eof = OTA_Pra_EOF;
  // send OTA START
  SerialUART1.write((uint8_t *)&otaStart, sizeof(OTA_Pra_COMMAND_));
  // Wait for data to be transmitted
  SerialUART1.flush();
  return is_ack_resp_received() ? 0 : -1;
}

/* Build and send the OTA Header */
static int send_ota_header(meta_info *ota_info) {
  OTA_Pra_HEADER_ otaHeader;

  // Setup the header
  otaHeader.sof = OTA_Pra_SOF;
  otaHeader.packet_type = OTA_Value_PACKET_TYPE_HEADER;
  otaHeader.data_len = sizeof(meta_info);
  memcpy(&otaHeader.meta_data, ota_info, sizeof(meta_info));
  otaHeader.crc = CalcCRC((uint8_t *)&otaHeader.meta_data, sizeof(meta_info));
  otaHeader.eof = OTA_Pra_EOF;

  // Send the OTA header
  SerialUART1.write((uint8_t *)&otaHeader, sizeof(OTA_Pra_HEADER_));

  // Wait for data to be transmitted
  SerialUART1.flush();

  // Check for ACK response
  return is_ack_resp_received() ? 0 : -1;
}

/* Build and send the OTA Data */
static int send_ota_data(uint8_t *data, uint16_t data_len) {
  OTA_Pra_DATA_ otaData;

  // Setup the data packet
  otaData.sof = OTA_Pra_SOF;
  otaData.packet_type = OTA_Value_PACKET_TYPE_DATA;
  otaData.data_len = data_len;

  // Calculate CRC for the data
  uint32_t crc = CalcCRC(data, data_len);

  // Send the data packet
  SerialUART1.write(otaData.sof);
  SerialUART1.write(otaData.packet_type);
  SerialUART1.write((uint8_t *)&otaData.data_len, sizeof(otaData.data_len));
  SerialUART1.write(data, data_len);               // Send the actual data
  SerialUART1.write((uint8_t *)&crc, sizeof(crc)); // Send CRC
  SerialUART1.write(OTA_Pra_EOF);

  // Wait for data to be transmitted
  SerialUART1.flush();

  // Check for ACK response
  return is_ack_resp_received() ? 0 : -1;
}

/*  */
static OTAUpdateStatus
performOTAUpdateInRAK(const char *filename, uint32_t RAKfirmwareSize,
                      OTAdevicetype WhichRAK, uint32_t RAKFrwCRC,
                      OTA_Pra_WhichFlashSloat FrwSlotNum) {
  OTAUpdateStatus Rtn = OTA_SC_Done;
  SerialUART1.println("In performOTAUpdate for RAK");

  char fileHandle[50] = {0};
  if (!openFileAndGetHandle(filename, fileHandle, sizeof(fileHandle))) {
    SerialUART1.println("Failed to open file");
    return OTA_SC_RAK_FailToOpenBin;
  }

  uint8_t *dataBuffer = (uint8_t *)malloc(espchunkSize);
  if (dataBuffer == NULL) {
    SerialUART1.println("Failed to allocate memory for data buffer");
    return OTA_SC_RAK_DataBuffFail;
  }
  memset(dataBuffer, 0, espchunkSize);

  // checking the CRC of the Bin
  uint32_t cumulative_crc = 0xFFFFFFFF;
  Checking_CRC(&cumulative_crc, RAKfirmwareSize, fileHandle, dataBuffer);

  // Close the file
  char ATQFCLOSE[30] = {0};
  snprintf(ATQFCLOSE, sizeof(ATQFCLOSE), "AT+QFCLOSE=%s", fileHandle);
  sendATCommand(ATQFCLOSE, "OK", 5000, true);
  SerialUART1.printf("Clac_crc = %lu Recv_crc = %lu\r\n", cumulative_crc,
                     FrwCRC);

  if (FrwCRC == cumulative_crc) {
    memset(fileHandle, 0, sizeof(fileHandle));
    if (!openFileAndGetHandle(filename, fileHandle, sizeof(fileHandle))) {
      SerialUART1.println("Failed to open file");
      Rtn = OTA_SC_RAK_FailToOpenBin;
    } else {
      // Loading the OTA To RAK
      uint8_t CMD;
      uint8_t data[OTA_Pra_PACKET_MAX_SIZE] = {0};
      int OTAFunStatus = 0;

      bool NeedToRunOTAUART = true;
      uint8_t MaxTryUARTOTA = 10, TryUARTOTACount = 0;
      while (NeedToRunOTAUART) {
        switch (WhichRAK) {
        case TXModule:
          SerialUART1.printf("UART-1 is switching to set TxModule, Try %hu\r\n",
                             TryUARTOTACount);
          delay(250);
          switchUART1Pins(1); // 1 for T module
          delay(250);
          if (SerialUART1.available()) {
            SerialUART1.readString();
          }
          digitalWrite(UART1_T_GPIO, HIGH);
          delay(50);
          digitalWrite(UART1_T_GPIO, LOW);
          break;
        case RxModule:
          SerialUART1.printf("UART-1 is switching to RxModuleTry %hu\r\n",
                             TryUARTOTACount);
          delay(250);
          switchUART1Pins(2); // 2 for R module
          delay(250);
          if (SerialUART1.available()) {
            SerialUART1.readString();
          }
          digitalWrite(UART1_R_GPIO, HIGH);
          delay(50);
          digitalWrite(UART1_R_GPIO, LOW);
          break;
        }

        delay(50);
        // is_ack_resp_received();
        // delay(250);
        send_ota_intimated();
        // SerialUART1.println();
        delay(700);
        if (send_ota_start() == 0) {

          delay(10);
          // Send the OTA_Value_STATE_HEADER
          meta_info OTAInfo;
          memset(&OTAInfo, 0, sizeof(OTAInfo));
          OTAInfo.FlashSlot = FrwSlotNum;
          OTAInfo.package_size = RAKfirmwareSize;
          OTAInfo.package_crc = RAKFrwCRC;

          if (send_ota_header(&OTAInfo) == 0) {
            delay(10);
            int totalBytesRead = 0;
            while (totalBytesRead < RAKfirmwareSize) {
              int remainingBytes = RAKfirmwareSize - totalBytesRead;
              int readLength = min(espchunkSize, remainingBytes);
              char readCommand[35] = {0};

              snprintf(readCommand, sizeof(readCommand), "AT+QFREAD=%s,%d",
                       fileHandle, readLength);
              m66Serial.print(readCommand); // Send the AT command
              m66Serial.print("\r\n");
              m66Serial.flush();

              int bytesExpected = waitForConnectResponseAndGetLength();
              if (bytesExpected <= 0) {
                switchUART1Pins(3);
                delay(250);
                SerialUART1.println("Failed to receive valid CONNECT response "
                                    "or no data to read");
                Rtn = OTA_SC_RAK_ChunkReadSizMismatching;
                break;
              } else if (bytesExpected > espchunkSize) {
                switchUART1Pins(3);
                delay(250); // TDO
                SerialUART1.printf(
                    "Failed to receive valid CONNECT response. Read length is "
                    "greater than the  espchunkSize BytesExpected %d\r\n",
                    bytesExpected);
                Rtn = OTA_SC_RAK_ChunkReadSizMismatching;
                break; // TDO
              }

              // Read file data
              m66Serial.flush();
              delay(10);
              int bytesReadThisChunk = readDataChunk(dataBuffer, bytesExpected);
              uint8_t NumberOfTry = 0;
              boolean SendOTADatFlag = true;
              do {
                if (send_ota_data(dataBuffer, bytesReadThisChunk) == 0) {
                  SendOTADatFlag = false;
                  totalBytesRead += bytesReadThisChunk;
                } else {
                  NumberOfTry++;
                  if (NumberOfTry > 10) {
                    SendOTADatFlag = false;
                    Rtn = OTA_SC_RAK_UARTDatarFail;
                  }
                }
              } while (SendOTADatFlag);
            }
            if (totalBytesRead == RAKfirmwareSize) {
              delay(10);
              // Send the OTA_Value_STATE_END
              if (send_ota_end() == 0) {
                switchUART1Pins(3);
                delay(250);
                SerialUART1.println("OTA done");
                NeedToRunOTAUART = false;
                Rtn = OTA_SC_Done;
              } else {
                switchUART1Pins(3);
                delay(250);
                SerialUART1.println("send_ota_end Failed");
                Rtn = OTA_SC_RAK_UARTEndFail;
              }
            } else {
              delay(10);
              if (send_ota_Abort() == 0) {
                switchUART1Pins(3);
                delay(250);
                SerialUART1.println("OTA Abort ");
              }
              SerialUART1.printf("totalBytesRead = %d,RAKfirmwareSize = %d\r\n",
                                 totalBytesRead, RAKfirmwareSize);
              if (Rtn == OTA_SC_Done) {
                Rtn = OTA_SC_RAK_UARTfrwSizeSendSizeMismatch;
              }
            }
          } else {
            switchUART1Pins(3);
            delay(250);
            SerialUART1.println("send_ota_header Failed");
            Rtn = OTA_SC_RAK_UARTHeaderFail;
          }
        } else {
          switchUART1Pins(3);
          delay(250);
          SerialUART1.println("send_ota_start Failed");
          Rtn = OTA_SC_RAK_UARTStartFail;
        }

        if (NeedToRunOTAUART) {
          TryUARTOTACount++;
          if (TryUARTOTACount > MaxTryUARTOTA) {
            NeedToRunOTAUART = false;
          }
        }
      }
    }
  } else {
    Rtn = OTA_SC_RAK_UARTCRCFail;
  }

  free(dataBuffer);

  // Close the file

  snprintf(ATQFCLOSE, sizeof(ATQFCLOSE), "AT+QFCLOSE=%s", fileHandle);
  sendATCommand(ATQFCLOSE, "OK", 5000, true);
  return Rtn;
}

static OTAUpdateStatus performOTAUpdateInEndDevice(const char *filename,
                                                   uint32_t RAKfirmwareSize,
                                                   OTAdevicetype WhichRAK,
                                                   uint32_t RAKFrwCRC,
                                                   uint8_t *ConfigArray) {
  char readCommand[35] = {0};
  OTAUpdateStatus Rtn = OTA_SC_Done;
  SerialUART1.println("In performOTAUpdate for EndDevice");

  char fileHandle[50] = {0};
  if (!openFileAndGetHandle(filename, fileHandle, sizeof(fileHandle))) {
    SerialUART1.println("Failed to open file");
    return OTA_SC_ED_FailToOpenBin;
  }

  //
  uint8_t *dataBuffer = (uint8_t *)malloc(espchunkSize);
  if (dataBuffer == NULL) {
    SerialUART1.println("Failed to allocate memory for data buffer");
    return OTA_SC_ED_DataBuffFail;
  }
  memset(dataBuffer, 0, espchunkSize);
  // Loading the OTA To RAK
  uint8_t CMD;
  // uint8_t data[OTA_Pra_PACKET_MAX_SIZE] = {0};
  int OTAFunStatus = 0;

  bool NeedToRunOTAUART = true;
  uint8_t MaxTryUARTOTA = 10, TryUARTOTACount = 0;

  // checking the CRC of the Bin
  uint32_t cumulative_crc = 0xFFFFFFFF;
  Checking_CRC(&cumulative_crc, RAKfirmwareSize, fileHandle, dataBuffer);

  // Close the file
  char ATQFCLOSE[30] = {0};
  snprintf(ATQFCLOSE, sizeof(ATQFCLOSE), "AT+QFCLOSE=%s", fileHandle);
  sendATCommand(ATQFCLOSE, "OK", 5000, true);
  SerialUART1.printf("Clac_crc = %lu Recv_crc = %lu\r\n", cumulative_crc,
                     FrwCRC);

  if (FrwCRC == cumulative_crc) {
    SerialUART1.println("CRC is Verfied Saving in the SD card");
    uint8_t SDFunReturn = 0;
    if (WhichRAK == TU) {
      SDFunReturn =
          checkAndCreateDirectoryAndWrite("/BinFile/TUBinFile", DeviceID);
    } else if (WhichRAK == TC) {
      SDFunReturn =
          checkAndCreateDirectoryAndWrite("/BinFile/TCBinFile", DeviceID);
    }

    if (SDFunReturn != 0) {
      SerialUART1.printf("SDFunReturn = %hu\r\n", SDFunReturn);
      if (SDFunReturn == 1) {
        Rtn = OTA_SC_ED_SDbeginFail;
      } else if (SDFunReturn == 2) {
        Rtn = OTA_SC_ED_SDbasepathNotexists;
      } else if (SDFunReturn == 3) {
        Rtn = OTA_SC_ED_SDfoldercreateFail;
      }
    } else {
      memset(fileHandle, 0, sizeof(fileHandle));
      if (!openFileAndGetHandle(filename, fileHandle, sizeof(fileHandle))) {
        SerialUART1.println("Failed to open file");
        Rtn = OTA_SC_ED_FailToOpenBin;
      } else {
        SerialUART1.printf("SDFunReturn = %hu\r\n", SDFunReturn);
        // Send the OTA_Value_STATE_HEADER
        meta_info OTAInfo;
        memset(&OTAInfo, 0, sizeof(OTAInfo));
        OTAInfo.FlashSlot = 0;
        OTAInfo.package_size = RAKfirmwareSize;
        OTAInfo.package_crc = FrwCRC;

        OTA_Pra_HEADER_ otaHeader;
        // Setup the header
        otaHeader.sof = OTA_Pra_SOF;
        otaHeader.packet_type = OTA_Value_PACKET_TYPE_HEADER;
        otaHeader.data_len = sizeof(meta_info);
        memcpy(&otaHeader.meta_data, &OTAInfo, sizeof(meta_info));
        otaHeader.crc =
            CalcCRC((uint8_t *)&otaHeader.meta_data, sizeof(meta_info));
        otaHeader.eof = OTA_Pra_EOF;
        if (!writeHeaderToSD(otaHeader, DeviceID, WhichRAK)) {
          SerialUART1.println("\t\tEr: Fail to Wrtie Header To SD");
          Rtn = OTA_SC_ED_FaildwriteDataToSD;
        } else {
          uint32_t totalBytesRead = 0;
          uint16_t chunkId = 1;
          while (totalBytesRead < RAKfirmwareSize) {
            int remainingBytes = RAKfirmwareSize - totalBytesRead;
            int readLength = min(espchunkSize, remainingBytes);
            memset(readCommand, 0, sizeof(readCommand));
            // Prepare and send AT+QFREAD command to get a chunk

            snprintf(readCommand, sizeof(readCommand), "AT+QFREAD=%s,%d",
                     fileHandle, readLength);
            SerialUART1.println(readCommand);
            m66Serial.print(readCommand); // Send the AT command
            m66Serial.print("\r\n");
            m66Serial.flush();

            int bytesExpected = waitForConnectResponseAndGetLength();

            if (bytesExpected <= 0) {
              SerialUART1.println("Failed to receive valid CONNECT response or "
                                  "no data to read");
              Rtn = OTA_SC_ED_SDChunkReadSizMismatching;
              break;
            } else if (bytesExpected > espchunkSize) {
              SerialUART1.printf(
                  "Failed to receive valid CONNECT response. Read length is "
                  "greater than the  espchunkSize BytesExpected %d\r\n",
                  bytesExpected);
              Rtn = OTA_SC_ED_SDChunkReadSizMismatching;
              break;
            }

            // Read the chunk from M66
            m66Serial.flush();
            delay(10);
            int bytesReadThisChunk = readDataChunk(dataBuffer, bytesExpected);

            // Calculate CRC for the data
            uint32_t crc = CalcCRC(dataBuffer, bytesReadThisChunk);

            if (writeDataChunkToSD(OTA_Pra_SOF, OTA_Value_PACKET_TYPE_DATA,
                                   OTA_Pra_EOF, dataBuffer, bytesReadThisChunk,
                                   crc, DeviceID, chunkId, WhichRAK)) {
              chunkId++;
              totalBytesRead += bytesReadThisChunk;
              SerialUART1.printf(
                  "Saving In the SD [%d/%d], %.1f%%\r\n",
                  (RAKfirmwareSize / espchunkSize),
                  (totalBytesRead / espchunkSize),
                  ((totalBytesRead / (double)RAKfirmwareSize) * 100));
            } else {
              Rtn = OTA_SC_ED_FaildwriteDataToSD;
              break;
            }
          }
          if (totalBytesRead == RAKfirmwareSize) {
            SerialUART1.println("Creating the OTA Config Array");
            ConfigDataOTA OTADATAConfig = {0};
            OTADATAConfig.DeviceID = DeviceID;
            OTADATAConfig.CrC = FrwCRC;
            OTADATAConfig.Size = RAKfirmwareSize;
            OTADATAConfig.RxMode = devicetype - 4;
            OTADATAConfig.FCrtl =
                OTADATAConfig.RxMode ? TCOTAConfig : TUOTAConfig;
            uint8_t *dataptr = (uint8_t *)&OTADATAConfig;
            for (uint8_t id = 0; id < 14; id++) {
              OTADATAConfig.datainit += dataptr[id];
            }

            memset(ConfigArray, 0, 16);
            memcpy(ConfigArray, &OTADATAConfig, 16);
            Rtn = OTA_SC_Done;
          }
        }
      }
    }
  } else {
    SerialUART1.println("\t\tER:CRC is not Verfied");
    Rtn = OTA_SC_ED_CRCFail;
  }

  //

  free(dataBuffer);

  // Close the file
  // char ATQFCLOSE[30] = {0};
  snprintf(ATQFCLOSE, sizeof(ATQFCLOSE), "AT+QFCLOSE=%s", fileHandle);
  sendATCommand(ATQFCLOSE, "OK", 5000, true);
  return Rtn;
}

static void Checking_CRC(uint32_t *cumulative_crc, uint32_t RAKfirmwareSize,
                         char *fileHandle, uint8_t *dataBuffer) {
  uint32_t totalBytesRead = 0;
  char readCommand[35] = {0};
  while (totalBytesRead < RAKfirmwareSize) {
    int remainingBytes = RAKfirmwareSize - totalBytesRead;
    int readLength = min(espchunkSize, remainingBytes);
    memset(readCommand, 0, sizeof(readCommand));
    // Prepare and send AT+QFREAD command to get a chunk

    snprintf(readCommand, sizeof(readCommand), "AT+QFREAD=%s,%d", fileHandle,
             readLength);
    SerialUART1.println(readCommand);
    m66Serial.print(readCommand); // Send the AT command
    m66Serial.print("\r\n");
    m66Serial.flush();

    int bytesExpected = waitForConnectResponseAndGetLength();
    if (bytesExpected <= 0) {

      SerialUART1.println(
          "Failed to receive valid CONNECT response or no data to read");
      break;
    } else if (bytesExpected > espchunkSize) {
      SerialUART1.printf(
          "Failed to receive valid CONNECT response. Read length is greater "
          "than the  espchunkSize BytesExpected %d\r\n",
          bytesExpected);
      break;
    }

    // Read the chunk from M66
    m66Serial.flush();
    delay(10);
    int bytesReadThisChunk = readDataChunk(dataBuffer, bytesExpected);

    // Update the cumulative CRC with the new data chunk
    *cumulative_crc =
        calc_crcBin(dataBuffer, bytesReadThisChunk, *cumulative_crc);

    // ... process the chunk (like sending OTA data) ...
    totalBytesRead += bytesReadThisChunk;
    SerialUART1.printf("Calculating CRC [%d/%d], %.1f%%\r\n",
                       (RAKfirmwareSize / espchunkSize),
                       (totalBytesRead / espchunkSize),
                       ((totalBytesRead / (double)RAKfirmwareSize) * 100));
  }
  return;
}

const char *getOTAStatusString(OTAUpdateStatus status) {
  switch (status) {
  case OTA_SC_Vrinit:
    return "OTA_SC_Vrinit";
  case OTA_SC_Done:
    return "OTA_SC_Done";
  case OTA_SC_ESP_LowFlash:
    return "OTA_SC_ESP_LowFlash";
  case OTA_SC_ESP_FailToOpenBin:
    return "OTA_SC_ESP_FailToOpenBin";
  case OTA_SC_ESP_DataBuffFail:
    return "OTA_SC_ESP_DataBuffFail";
  case OTA_SC_ESP_ChunkReadSizMismatching:
    return "OTA_SC_ESP_ChunkReadSizMismatching";
  case OTA_SC_ESP_FailToFlash:
    return "OTA_SC_ESP_FailToFlash";
  case OTA_SC_ESP_CRCFail:
    return "OTA_SC_ESP_CRCFail";
  case OTA_SC_ESP_FailToFinishOTA:
    return "OTA_SC_ESP_FailToFinishOTA";
  case OTA_SC_RAK_FailToOpenBin:
    return "OTA_SC_RAK_FailToOpenBin";
  case OTA_SC_RAK_DataBuffFail:
    return "OTA_SC_RAK_DataBuffFail";
  case OTA_SC_RAK_ChunkReadSizMismatching:
    return "OTA_SC_RAK_ChunkReadSizMismatching";
  case OTA_SC_RAK_UARTDatarFail:
    return "OTA_SC_RAK_UARTDatarFail";
  case OTA_SC_RAK_UARTfrwSizeSendSizeMismatch:
    return "OTA_SC_RAK_UARTfrwSizeSendSizeMismatch";
  case OTA_SC_RAK_UARTHeaderFail:
    return "OTA_SC_RAK_UARTHeaderFail";
  case OTA_SC_RAK_UARTStartFail:
    return "OTA_SC_RAK_UARTStartFail";
  case OTA_SC_RAK_UARTEndFail:
    return "OTA_SC_RAK_UARTEndFail";
  case OTA_SC_RAK_UARTCRCFail:
    return "OTA_SC_RAK_UARTCRCFail";
  case OTA_SC_ED_FailToOpenBin:
    return "OTA_SC_ED_FailToOpenBin";
  case OTA_SC_ED_DataBuffFail:
    return "OTA_SC_ED_DataBuffFail";
  case OTA_SC_ED_SDbeginFail:
    return "OTA_SC_ED_SDbeginFail";
  case OTA_SC_ED_SDbasepathNotexists:
    return "OTA_SC_ED_SDbasepathNotexists";
  case OTA_SC_ED_SDfoldercreateFail:
    return "OTA_SC_ED_SDfoldercreateFail";
  case OTA_SC_ED_FaildwriteDataToSD:
    return "OTA_SC_ED_FaildwriteDataToSD";
  case OTA_SC_ED_SDChunkReadSizMismatching:
    return "OTA_SC_ED_SDChunkReadSizMismatching";
  case OTA_SC_ED_CRCFail:
    return "OTA_SC_ED_CRCFail";
  case OTA_SC_GSM_FailNTW:
    return "OTA_SC_GSM_FailNTW";
  case OTA_SC_GSM_FailToDwLConfig:
    return "OTA_SC_GSM_FailToDwLConfig";
  case OTA_SC_GSM_FailToOpenConfig:
    return "OTA_SC_GSM_FailToOpenConfig";
  case OTA_SC_GSM_FailTodebugtheConfig:
    return "OTA_SC_GSM_FailTodebugtheConfig";
  case OTA_SC_GSM_FailToDwLBin:
    return "OTA_SC_GSM_FailToDwLBin";
  default:
    return "Unknown OTA Status";
  }
}
