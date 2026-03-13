#include "GSMSetting.h"
#include "OTAConfig.h"
#include "OTAESPRAK.h"

// Shashank

/**************** Watch dog time ****************/
// #if CONFIG_FREERTOS_UNICORE
// static const BaseType_t app_cpu = 0;
// #else
// static const BaseType_t app_cpu = 1;
// #endif

// #include <esp_task_wdt.h>
/**************** Json ****************/
#include <ArduinoJson.h>

/**************** FreeRTO ****************/

#include <freertos/FreeRTOS.h>

#include <freertos/task.h>
/**************** Serial for GSM ****************/
#include <HardwareSerial.h>

/**************** SPI ****************/

//**************** WiFi ****************/

/**************** NTp ****************/

// /**************** Internal RTC ****************/
// #include <ESP32Time.h>

#include "RTClib.h"
#include <Wire.h>

/**************** MQTT ****************/

#include <PubSubClient.h>

/****************  EEPROM ****************/

#include <EEPROM.h>

/****************************** SD CARD LIB ******************************/

RTC_PCF8523 rtc;

////-------------------------------------------------------------------------------
/// Micro

/**************** SPI TxLora ****************/

#define SPIHz 3000000

#define Slave_Req 3 // Pin

#define LoRaInterruptPin 41 // interrupt to LoRa Tx
#define busyPin 42          // pin

#define slaveSelectPin 14 // Define your SS/CS pin here

#define OTAENDdeviceAvailablePin 1

// TxLora Buffersize

#define TxLoraBuffersize 36

#define TxLoraBufferWithOutDatainit (TxLoraBuffersize - 2)

#define LoRo_Salve_Ak_Size 10

#define TxLorahold 300

//

#define EspFree LOW

#define EspBusy HIGH

// GSM Reset Time
#define GSM_RESET_INTERVAL_MIN 1440UL // 24 hours is 1440 minutes

// WiFi

#define EEPROM_ADD_SSID 1
#define EEPROM_ADD_Pass 120
#define WiFissidAp "OVCD"
#define WiFipasswordAp "123456789"

// Config
#define ConfigBufferLength 70
#define ConfigBufferSize 23
#define ConfigAKLSize 4

// Master control Phone Number
#define MasPhoneNo "8074638788"
// Mqtt

#define MqttPort 1883

#define MqttBuffSize 1500

// #define MqttBroker "148.113.9.237"

#define MqttBroker "mqtt.fervidlabs.in"
// #define MqttBroker "broker.emqx.io"

#define MqttuserName "fervid"

#define MqttPassword "Fervid@123"

#define MqttSubTopic "FLORAXYI21A6"

#define MqttclientIDNo "IBRA"

#define MqttPubTopic "sensor/input/FLORAXYI21A6"

#define MqttprojectId "FLORAXYI21A6"

#define MqttdeviceId "FSSIBMGW02"

#define MqttpayloadSize 2000 // this is limeted in the mqtt

#define JsonObejectSize 152

#define JsonArrySize 13

#define JsonObjNum 3

#define JsonprojectId "projectId"

#define JsonTimeStamp "TimeStamp"

#define JsonApi "Api"

#define JsonMac "Mac"

#define JsondeviceId "deviceId"

/************* EEPROM ****************/

#define EEPROM_SIZE 512

/************* SD ****************/

#define SD1stUnPbPath "/1.txt" // file path of frist unpublish

/************* General ****************/

// Enable

#define EnableNetLog 1

#define EnableJsonLog 1

// ReffersTime

#define MqttReffersTime 5000

#define ServerReffersTime 5000

// Time for Watch dog time
#define WDT_TIMEOUT 10

//
#define ResetAfter 86400000UL
#define GraceTimeLimit 10000UL
/**************** Typedef ****************/

//-------------------------------------------------------------------------------enum

/**************** FreeRTOSTaskPrevority ****************/

typedef enum {

  VeryLowPRT = 0,

  LowPRT,

  MediumPRT,

  highPRT,

  VeryHighPRT

} FreeRTOSTaskPrevority;

/**************** spi ****************/

typedef enum {
  SpiRequiestrise = 10,
  SpiRequiestComplited,
  SpiNoRequiest
} SpiStatus;

typedef enum { PowerOFF = 0, PowerON = 1 };

typedef enum { NotNeed = 0, SendSTatus } SendMessType;

typedef enum {
  InReset,
  GSMPowerOff,
  GSMUARTStabile,
  NotInReset
} GSMResetStatus;

//-------------------------------------------------------------------------------struct

/**************** general ****************/

typedef struct {
  uint8_t temp_u8;
  char Temp_string[1024];
} tempVariable;

/**************** Config ****************/
typedef struct {
  uint8_t UnAkled;       // Count of the Status value is 2
  uint8_t UnSendToLoRa;  // Count of the Status value is 1
  uint16_t SPISendCount; // Jsut use to display the number of SPI communication
  uint16_t
      SPISendFailedCount; // Jsut use to display the number of SPI communication
  ConfigBuffer ConfigData[ConfigBufferLength];
} __attribute__((packed)) configPra;
/**************** spi ****************/

typedef struct {
  uint16_t ContiunousSPIFailCount;
  uint8_t ResetMCU;
  uint16_t ToBeSave;

  uint16_t nextindex;

  SpiStatus Status;

  uint16_t DataInt;

  uint16_t spifailedCount;

  uint32_t okRxdata;

  uint32_t WrongRxdata;

  uint8_t tempbuff[LoRo_Salve_Ak_Size];

  uint8_t Akl[LoRo_Salve_Ak_Size];

  uint8_t TxLoRaData[TxLorahold][TxLoraBufferWithOutDatainit];

} Spi_slave;

/**************** WiFI ****************/

typedef struct {
  bool wifiFlag;
  boolean Apmode;
  bool wifiReFlag;
  uint16_t numberoftry;
  uint32_t APTimeOut;
  String ssid;
  String password;
  String ssidAp;
  String passwordAp;
} WiFiPara;
/**************** GSM ****************/
typedef struct {
  GSMResetStatus ResetStatus;
  uint8_t FaildCount;
  SendMessType MessStarus;
  int RSSI;
  uint32_t ResetTimeIn;
  char SendMessageText[95] = "";
} GSMPara;

/**************** Mqtt ****************/

typedef struct {

  bool UnpublishData;

  bool mqttConnected;

  const char *mqtt_server;

  uint16_t lastMsg; /// Check the use

  int value;

  const char *SubTopic;

  const char *clientIDNo;

  const char *PubTopic;

  const char *projectId;

  const char *deviceId;
  uint16_t DisCount = 0;
  uint16_t JsonObJnum;
  uint32_t NumOfPubCount;
  uint32_t ConnectTimeOut;
  char payloadString[MqttpayloadSize];

} MqttPara;

/**************** TimeStamp ****************/

typedef struct {

  uint8_t Hour;
  uint8_t Second;

  uint8_t Minute;

  uint8_t Year;

  uint8_t Month;

  uint8_t Date;
  uint8_t PreDate;

  // uint8_t Day;

  char DataStamp[13];

  char TimeStamp[26];

} TimeStampLog;

/**************** SD ****************/

typedef struct {
  uint16_t NumofUnPub;
  uint32_t TimeOut;
} SDPara;
/**************** OTA ****************/
typedef struct {
  char ConfigURLHold[250];
  uint16_t ConfigfileSize;
  boolean OTARequest;
} ESPOTAPra;
/**************** Global Struct ****************/
ESPOTAPra ESPOTAVra = {0};
configPra configVra = {0};
GSMPara GSMVari;        // GSM
WiFiPara WiFiVariables; // WiFi

TimeStampLog TimeFormat; // Time

Spi_slave LoRaTxSlave; // Spi

tempVariable GlobalTemp; // General temp

MqttPara MqttVariables; // Mqtt

SDPara SDVariables; // SD

uint32_t TimeInterval = 0;
uint32_t StartGraceTimeFor24RST = 0;
struct tm timeinfo;
/**************** Handles ****************/
TaskHandle_t RAKTSDaccess_Task_H = NULL;
TaskHandle_t LoraSlaveAction_Task_H = NULL;

TaskHandle_t MqttLoop_Task_H = NULL;
TaskHandle_t SendToServerGSM_Task_H = NULL;

volatile bool startOTAFlag = false;

static portMUX_TYPE my_spinlock = portMUX_INITIALIZER_UNLOCKED;
SemaphoreHandle_t MutexSPI = NULL;

/**************** Serial for GSM ****************/
HardwareSerial SerialUART1(0);
HardwareSerial m66Serial(1); // Use the appropriate serial port
HardwareSerial GSM_SERIAL(1);
SPIClass SPI_1;
/**************** OTA ****************/

////-------------------------------------------------------------------------------
/// IP configuration

////-------------------------------------------------------------------------------
/// Set web server port number to 80

// WiFiServer server(80);

/**************** NTP ****************/

// WiFiUDP ntpUDP;

// NTPClient timeClient(ntpUDP, "pool.ntp.org", 19800, 1000);

// /**************** Internal RTC ****************/
// ESP32Time rtc;

/**************** MQTT ****************/

// WiFiClient espClient;

// PubSubClient client(espClient);

// Variables
uint32_t loopWDTTimeout = 0;
/**************** spi ****************/

uint8_t spitx[] = "01234567890123456789012345678901212";

/**************** Function ****************/
void LoraSlaveAction(void *par);
void MqttLoop(void *par);
void OTATask(void *pvParameters);
void RAKTSDaccess(void *pvParameters);
// Config
uint8_t GetConfigSelecteID(uint16_t DeviceID);
void ConfigSPISend();
void SendToServerGSM(void *par);
void reconnect();
int isHexChar(char c);
/**************** GSM ****************/
uint8_t init_RTC(); // using pcf timer for Clock
void setRTCFromGSM(const char *gsmTime);
void GetRTCCurrentTime();
void set_time();
void GSMIniT();
// Define a callback function type to handle received data GSM
typedef void (*DataReceivedCallback)(const char *);
bool atSend(const char *AT, const char *respons, unsigned int responseTime,
            unsigned short tryFor);
void CreatJson();
void bytesToHexString(const uint8_t *bytes, size_t numBytes, char *hexString,
                      size_t hexStringSize);
/**************** MQTT ****************/
char *generateRandomID();

/**************** OTA ****************/
size_t decide_OTA_stack_size(size_t current_stack_size);

/*uart CMD send*/
int RAKUARTDATAGEN(OTA_Pra_PACKET_TYPE_ CMD);

void IRAM_ATTR Slave_message_req() {

  BaseType_t xHigherPriorityTaskWoken = pdFALSE;
  // Notify the LoraSlaveAction task
  vTaskNotifyGiveFromISR(LoraSlaveAction_Task_H, &xHigherPriorityTaskWoken);
  portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

void IRAM_ATTR onOTAEndDeviceAvailable() {
  BaseType_t xHigherPriorityTaskWoken = pdFALSE;
  // Notify RAKTSDaccess task from ISR
  vTaskNotifyGiveFromISR(RAKTSDaccess_Task_H, &xHigherPriorityTaskWoken);
  if (xHigherPriorityTaskWoken) {
    portYIELD_FROM_ISR(); // Ensure immediate context switch if needed
  }
}

void callback(char *topic, byte *payload, unsigned int length) {

  Serial.print("Message arrived [");

  Serial.print(topic);

  Serial.print("] ");

  for (int i = 0; i < length; i++) {

    Serial.print((char)payload[i]);
  }

  Serial.println();
}

uint8_t init_RTC() {
  uint8_t itr = 0;
  while (1) {
    itr++;
    Wire.begin(9, 8); // SDA=9, SCL=8

    if (rtc.begin()) {
      if (rtc.initialized() && !rtc.lostPower()) {
        return 1;
      }
    }
    if (itr > 20) {
      return 0;
    }
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("\t\t--- FLoRa ESP V2.0 ---\n\n");

  /**************** Setting the Struct ****************/
  memset(&SDVariables, 0, sizeof(SDVariables));
  memset(&MqttVariables, 0, sizeof(MqttVariables));
  memset(&LoRaTxSlave, 0, sizeof(LoRaTxSlave));
  memset(&WiFiVariables, 0, sizeof(WiFiVariables));
  memset(&GSMVari, 0, sizeof(GSMVari));
  memset(&TimeFormat, 0, sizeof(TimeFormat));
  StartGraceTimeFor24RST = 0;

  LoRaTxSlave.ResetMCU = false;

  // SD
  SDVariables.NumofUnPub = 0;
  // WiFi

  WiFiVariables.numberoftry = 0;
  WiFiVariables.ssidAp = WiFissidAp;
  WiFiVariables.passwordAp = WiFipasswordAp;
  // SPI
  //  LoRaTxSlave.Status = SpiNoRequiest;
  // mqtt
  MqttVariables.mqtt_server = MqttBroker;

  MqttVariables.SubTopic = MqttSubTopic;

  MqttVariables.PubTopic = MqttPubTopic;

  MqttVariables.clientIDNo = MqttclientIDNo;

  // MqttVariables.payloadString.reserve(MqttpayloadSize);

  snprintf(TimeFormat.TimeStamp, sizeof(TimeFormat.TimeStamp),
           "%02d-%02d-%02d %02d:%02d:%02d", 0, 0, 0, 0, 0, 0);
  snprintf(TimeFormat.DataStamp, sizeof(TimeFormat.DataStamp), "%02d-%02d-%02d",
           0, 0, 0);

  init_RTC();

  /**************** Pin init ****************/

  pinMode(LoRaInterruptPin, OUTPUT);
  digitalWrite(LoRaInterruptPin, LOW);

  pinMode(GSMPowerpin, OUTPUT);
  digitalWrite(GSMPowerpin, LOW); // resetting the gsmGSMPowerpin
  delay(1000);
  digitalWrite(GSMPowerpin, HIGH);

  pinMode(GSMRestpin, OUTPUT);
  digitalWrite(GSMRestpin, LOW);
  delay(100);
  Serial.println("\n\t\tGSM Powering ON");
  digitalWrite(GSMRestpin, HIGH);
  delay(2200);
  digitalWrite(GSMRestpin, LOW);
  Serial.println("\n\t\tGSM Turn ON");

  pinMode(busyPin, OUTPUT);
  digitalWrite(busyPin, EspBusy);

  pinMode(Slave_Req, INPUT); // Active Low get from the Tx_LoRa

  pinMode(slaveSelectPin, OUTPUT);
  digitalWrite(slaveSelectPin, HIGH);

  pinMode(SDSSPin, OUTPUT);
  digitalWrite(SDSSPin, HIGH);

  pinMode(UART1_T_GPIO, OUTPUT);
  digitalWrite(UART1_T_GPIO, LOW);

  pinMode(UART1_R_GPIO, OUTPUT);
  digitalWrite(UART1_R_GPIO, LOW);

  pinMode(OTAENDdeviceAvailablePin, INPUT_PULLDOWN); // Assuming active LOW
  // Serial init

  // UART for GSM
  //  GSM_SERIAL.begin(115200, SERIAL_8N1, 18, 17);  // Initialize serial
  //  communication with M66
  GSM_SERIAL.setRxBufferSize(2048);
  GSM_SERIAL.begin(115200, SERIAL_8N1, UART_GSM_RX,
                   UART_GSM_TX); // Initialize serial communication with GSM

  SPI_1.begin(spiClk, spiMiso, spiMosi, SDSSPin);
  if (SD.begin(SDSSPin, SPI_1)) {
    Serial.println("Lg: SD begin Done");

    char path[12];
    memset(path, 0, sizeof(path));
    sprintf(path, "/SendMessageText.txt");

    if (!readFile(SD, path, GSMVari.SendMessageText,
                  sizeof(GSMVari.SendMessageText))) {
      Serial.println("\t\t### Failed To Read SendMessageText ###\n");
    } else {
      Serial.printf("\t\tSendMessageText = %s\n", GSMVari.SendMessageText);
      SPI_1.begin(spiClk, spiMiso, spiMosi, SDSSPin);
      SD.begin(SDSSPin, SPI_1);
    }

    for (uint8_t id = 0; id < 70; id++) {
      char path[50] = {0};
      sprintf(path, "/Config/%u.txt", id);
      Serial.printf("Lg: Reading from %s\n", path);
      loadConfigDataBinary(&configVra.ConfigData[id], path);

      if (configVra.ConfigData[id].Status != 0) {
        configVra.ConfigData[id].Status = 1;
      }

      Serial.printf("IsOTA = %u, ", configVra.ConfigData[id].IsOTA);
      Serial.printf("Status = %hu, ", configVra.ConfigData[id].Status);
      Serial.printf("RxMode = %hu, ", configVra.ConfigData[id].RxMode);
      Serial.printf("deviceId = %u, ", configVra.ConfigData[id].DeviceID);
      Serial.printf("ConfigDate = ");
      for (int i = 0; i < sizeof(configVra.ConfigData[id].ConfigDate); i++) {
        Serial.printf("%02X,", configVra.ConfigData[id].ConfigDate[i]);
      }
      Serial.printf("DataInit = %hu\n", configVra.ConfigData[id].DataInit);
    }

    configVra.UnSendToLoRa = 0;
    configVra.UnAkled = 0;
    for (uint16_t id = 0; id < ConfigBufferLength; id++) {

      if (configVra.ConfigData[id].Status == 1) {
        configVra.UnSendToLoRa++;
      } else if (configVra.ConfigData[id].Status == 2) {
        configVra.UnAkled++;
      }
    }
    Serial.printf("Lg: configVra.UnSendToLoRa = %u, configVra.UnAkled = %u\n",
                  configVra.UnSendToLoRa, configVra.UnAkled);

  } else {
    Serial.println("\t\tEr: SD begin Failed");
  }
  delay(5);
  SPI.begin(spiClk, spiMiso, spiMosi, slaveSelectPin);

  GSMVari.ResetStatus = NotInReset;
  /*******************  EEPROM ****************************/

  if (!EEPROM.begin(EEPROM_SIZE)) {

    Serial.println("Wr: failed to initialise EEPROM");

    delay(500);
  }

  //
  GSMVari.MessStarus = SendSTatus;

  /**************** Task ****************/
  // add current thread to WDT watch
  MutexSPI = xSemaphoreCreateMutex();

  GSMIniT();
  attachInterrupt(digitalPinToInterrupt(OTAENDdeviceAvailablePin),
                  onOTAEndDeviceAvailable, RISING);
  attachInterrupt(digitalPinToInterrupt(Slave_Req), Slave_message_req, RISING);
  // xTaskCreatePinnedToCore(MqttLoop, "WiFiStatusCheck", 5000, NULL, 1,
  // &MqttLoop_Task_H, ARDUINO_RUNNING_CORE);
  xTaskCreate(LoraSlaveAction, "LoRa_SPI_slave", 3000, NULL, 2,
              &LoraSlaveAction_Task_H);
  xTaskCreate(SendToServerGSM, "SendToServerGSM", 15000, NULL, 1,
              &SendToServerGSM_Task_H);
  xTaskCreate(RAKTSDaccess, "RAKTSDaccess", 2048, NULL, 1,
              &RAKTSDaccess_Task_H);

  vTaskDelete(NULL);
}

void loop() {}

/*
 * Brief: Finds an index in a configuration buffer based on device ID, status,
 * and receive modes.
 *
 * Scans the buffer for entries matching specific criteria, prioritizing device
 * ID match, then clear slots, and various transmission conditions. Returns the
 * first suitable index found.
 *
 * Return: Selected index from the buffer, or 0 if no match is found.
 */

uint8_t GetConfigSelecteID(uint16_t DeviceID) {
  // Saving in the Config Buffer
  uint8_t IdxClearBuff = ConfigBufferLength;
  uint8_t IdxSameID = ConfigBufferLength;
  uint8_t IdxTUSend = ConfigBufferLength;
  uint8_t IdxTCSend = ConfigBufferLength;
  uint8_t IdxTUNotSend = ConfigBufferLength;

  // Iterate over the data array
  for (uint8_t x = 0; x < ConfigBufferLength; x++) {
    // Check each condition

    if ((IdxSameID >= ConfigBufferLength) &&
        (configVra.ConfigData[x].DeviceID == DeviceID)) {
      IdxSameID = x;
      Serial.printf("Lg: IdxSameID %hu\n", IdxSameID);
      // break;
    }
    if ((IdxClearBuff >= ConfigBufferLength) &&
        (configVra.ConfigData[x].Status == 0)) {
      IdxClearBuff = x;
      Serial.printf("Lg: IdxClearBuff %hu\n", IdxClearBuff);
    }
    if ((IdxTUSend >= ConfigBufferLength) &&
        ((configVra.ConfigData[x].RxMode == 0) &&
         (configVra.ConfigData[x].RxMode == 2))) {
      IdxTUSend = x;
      Serial.printf("Lg: IdxTUSend %hu\n", IdxTUSend);
    }
    if ((IdxTCSend >= ConfigBufferLength) &&
        ((configVra.ConfigData[x].RxMode == 1) &&
         (configVra.ConfigData[x].RxMode == 2))) {
      IdxTCSend = x;
      Serial.printf("Lg: IdxTCSend %hu\n", IdxTCSend);
    }
    if ((IdxTUNotSend >= ConfigBufferLength) &&
        ((configVra.ConfigData[x].RxMode == 0) &&
         (configVra.ConfigData[x].RxMode == 1))) {
      IdxTUNotSend = x;
      Serial.printf("Lg: IdxTUNotSend %hu\n", IdxTUNotSend);
    }
  }

  uint8_t SelectedId = 0;
  if (IdxSameID != ConfigBufferLength) {
    SelectedId = IdxSameID;
  } else if (IdxClearBuff != ConfigBufferLength) {
    SelectedId = IdxClearBuff;
  } else if (IdxTUSend != ConfigBufferLength) {
    SelectedId = IdxTUSend;
  } else if (IdxTCSend != ConfigBufferLength) {
    SelectedId = IdxTCSend;
  } else if (IdxTUNotSend != ConfigBufferLength) {
    SelectedId = IdxTUNotSend;
  }
  return SelectedId;
}
// Function to check available heap memory and decide OTA stack size
size_t decide_OTA_stack_size(size_t current_stack_size) {
  size_t free_heap_memory =
      esp_get_free_heap_size(); // Get available heap memory
  const size_t minimum_safe_heap_memory =
      20000; // Minimum required heap memory for safe operation

  // Check if sufficient memory is available for the OTA task
  if (free_heap_memory - current_stack_size > minimum_safe_heap_memory) {
    return current_stack_size; // Use the same stack size as current task
  } else {
    // Try a reduced stack size
    size_t reduced_stack_size = current_stack_size / 2;
    if (free_heap_memory - reduced_stack_size > minimum_safe_heap_memory) {
      return reduced_stack_size; // Use the reduced stack size
    } else {
      // Not enough memory to create the OTA task
      return 0; // Indicates that creating the OTA task is not possible
    }
  }
}

void GSMIniT() {
  Serial.println("Lg: GSM Init");
  const uint16_t responseTime = 8000;
  const uint8_t tryFor = 1;
  /****************************** Setup GSM module
   * ******************************/
  atSend("AT\r\n", "OK", responseTime, tryFor);
  atSend("ATE0\r\n", "OK", responseTime, tryFor);
  atSend("AT+CPIN?\r\n", "+CPIN: READY", responseTime, tryFor);
  atSend("AT+CFUN=1\r\n", "OK", responseTime, tryFor);
  // atSend("AT+CMEE=2\r\n", "OK", responseTime, tryFor);

  /****************************** UART Flow Control
   * ******************************/

  vTaskDelay(responseTime);
  // delay(1000);
  /****************************** GPRS configuration
   * ******************************/
  atSend("AT+CREG?\r\n", "+CREG:", responseTime, tryFor);
  atSend("AT+CGATT?\r\n", "+CGATT:", responseTime, tryFor);
  atSend("AT+CGATT=0\r\n", "OK", responseTime, tryFor); // Detach GPRS
  atSend("AT+CGATT=1\r\n", "OK", responseTime, tryFor);
  atSend("AT+CGDCONT=1,\"IP\",\"internet\"\r\n", "OK", responseTime,
         tryFor); // contextID is 0or1

  atSend("AT+CGACT=1,1\r\n", "OK", responseTime, tryFor);
  vTaskDelay(responseTime);
  atSend("AT+QIACT\r\n", "OK", responseTime, tryFor);
  /****************************** SMS Configuration
   * ******************************/

  // atSend("AT+CSCS=\"GSM\"\r\n", "OK", responseTime, tryFor);
  // atSend("AT+CSDH=0\r\n", "OK", responseTime, tryFor);
  atSend("AT+CMGF=1\r\n", "OK", responseTime, tryFor);
  atSend("AT+CNMI=2,2,0,0,0\r\n", "OK", responseTime, tryFor);

  Serial.println("Lg: GSM Done");
}

// Function to generate a random number as a string
char *generateRandomID() {
  static char randomID[20]; // Adjust the size based on your needs

  // Seed the random number generator with the current time
  srand((unsigned int)time(NULL));

  // Generate a random number and convert it to a string
  uint16_t randomValue = rand();
  snprintf(randomID, sizeof(randomID), "%05d", randomValue);

  return randomID;
}

bool GSMConnectMqtt() {
  // Create a character array to store the AT command
  const uint16_t responseTime = 6000;
  const uint8_t tryFor = 1;
  char atCommand[228] = "";
  char WILLData[228] = "";
  Serial.println("Lg: Connecting Mqtt");
  atSend("AT+QMTCLOSE=1\r\n", "OK", 1000, tryFor);
  atSend("AT+QMTDISC=1\r\n", "OK", 1000, tryFor);
  // atSend("AT+QMTCFG=\"version\",1,1\r\n", "OK", 1000, tryFor);
  // Configure Last Will
  snprintf(WILLData, sizeof(WILLData),
           "{\"projectId\" : \"%s\",\"deviceId\" : \"%s\",\"St\" : "
           "\"Disconnected\",\"GWID\" : \"%s\"}",
           MqttprojectId, MqttdeviceId, MqttdeviceId);
  uint16_t LengthData = strlen(WILLData);
  snprintf(atCommand, sizeof(atCommand),
           "AT+QMTCFG=\"willex\",1,1,1,0,\"%s\",%d\r\n", MqttPubTopic,
           LengthData);
  if (atSend(atCommand, ">", responseTime, tryFor)) {
    // Send the actual will payload

    Serial.print("-->Sending....");
    for (uint16_t id = 0; id < LengthData; id++) {
      GSM_SERIAL.write(WILLData[id]);
    }
    Serial.println("Wait!");
    delay(2);
    if (atSend("", "OK", responseTime, 1)) {
      Serial.println("Lg: Will configured");
    } else {
      Serial.println("Er: Will payload failed");
    }
  }

  snprintf(atCommand, sizeof(atCommand), "AT+QMTOPEN=1,\"%s\",1883\r\n",
           MqttBroker);
  GetRTCCurrentTime();
  if (atSend(atCommand, "+QMTOPEN:", responseTime, tryFor)) {
    char *randomID = generateRandomID();
    snprintf(atCommand, sizeof(atCommand),
             "AT+QMTCONN=1,\"%s%s\",\"%s\",\"%s\"\r\n", MqttclientIDNo,
             randomID, MqttuserName, MqttPassword);
    if (atSend(atCommand, "+QMTCONN: 1,0,0\r\n", responseTime, tryFor)) {

      Serial.println("Lg: Connected Mqtt");
      // char atCommand[250];

      snprintf(atCommand, sizeof(atCommand), "AT+QMTPUB=1,1,1,0,\"%s\"\r\n",
               MqttPubTopic);
      if (atSend(atCommand, ">", responseTime, tryFor)) {
        snprintf(atCommand, sizeof(atCommand),
                 "{\"projectId\" : \"%s\",\"deviceId\" : \"%s\",\"Reset\" : "
                 "%d,\"St\" : \"Connected\",\"TimeStamp\" : \"%s\",\"GWID\" : "
                 "\"%s\"}",
                 MqttprojectId, MqttdeviceId, esp_reset_reason(),
                 TimeFormat.TimeStamp, MqttdeviceId);
        uint16_t LengthData = strlen(atCommand);
        Serial.print("-->Sending....");
        for (uint16_t id = 0; id < LengthData; id++) {
          GSM_SERIAL.write(atCommand[id]);
        }
        Serial.println("Wait!");
        delay(2);
        if (atSend("0x1A", "+QMTPUB: 1,1,0", responseTime, tryFor)) {
          GSMVari.FaildCount = 0;

          Serial.println("\t\tLg:Done Pub\n");
        } else {
          Serial.println("Er: Status Pub Failed_1");
        }
        GSMVari.MessStarus = SendSTatus;
      } else {
        Serial.println("Er: Status Pub Failed");
      }
      snprintf(atCommand, sizeof(atCommand),
               "AT+QMTSUB=1,1,\"sensor/output/%s/%s\",1\r\n", MqttprojectId,
               MqttdeviceId);
      if (atSend(atCommand, "+QMTSUB: 1,1,0,1", responseTime, tryFor)) {
        Serial.println("Lg: Sub Done");
      }
      GSMVari.MessStarus = SendSTatus;
      return 1;
    }
  }
  Serial.println("Wr:Mqtt Disconnected");
  return 0;
}

/*
 * Brife Set the RTC from the GSM
 * Param const char* "YY-MM-DD HH:MM:SS"
 */

void setRTCFromGSM(const char *gsmTime) {
  // Parse GSM time string: "DD-MM-YY HH:MM:SS"
  struct tm tm = {0};
  Serial.printf("Lg Before RTC Time is set %s to %s\n", gsmTime,
                TimeFormat.TimeStamp);
  if (strptime(gsmTime, "%d-%m-%y %H:%M:%S", &tm) == NULL) {
    Serial.println("Error parsing GSM time");
    return;
  }
  if (tm.tm_hour > 23 || tm.tm_min > 59 || tm.tm_sec > 59 || tm.tm_mon > 11 ||
      tm.tm_mday < 1 || tm.tm_mday > 31) {
    Serial.println("Invalid GSM time format");
    return;
  }
  DateTime dt(2000 + tm.tm_year % 100, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour,
              tm.tm_min, tm.tm_sec);
  if (!rtc.initialized() || rtc.lostPower()) {
    if (!init_RTC()) {
      TimeFormat.Date = tm.tm_mday;
      TimeFormat.Month = tm.tm_mon;
      TimeFormat.Year = tm.tm_year % 100;
      TimeFormat.Hour = tm.tm_hour;
      TimeFormat.Minute = tm.tm_min;
      TimeFormat.Second = tm.tm_sec;
      snprintf(TimeFormat.TimeStamp, sizeof(TimeFormat.TimeStamp),
               "%02d-%02d-%02d %02d:%02d:%02d", TimeFormat.Date,
               TimeFormat.Month, TimeFormat.Year, TimeFormat.Hour,
               TimeFormat.Minute, TimeFormat.Second);
      snprintf(TimeFormat.DataStamp, sizeof(TimeFormat.DataStamp),
               "%02d-%02d-%02d", TimeFormat.Date, TimeFormat.Month,
               TimeFormat.Year);
    }
  }
  DateTime now = rtc.now();
  if ((tm.tm_hour == now.hour()) && (tm.tm_min == now.minute()) &&
      (tm.tm_sec == now.second()) && (tm.tm_mon == now.month()) &&
      (tm.tm_mday == now.day())) {
    Serial.println("Wr: RTC and SetTime is Same");
    GetRTCCurrentTime();
    return;
  }
  rtc.adjust(dt); // Set time to RTC
  Serial.println("RTC Time updated from GSM.");
  GetRTCCurrentTime();
}
/*
 * Brife set time values Form the RTC
 */

void GetRTCCurrentTime() {
  DateTime now = rtc.now();

  TimeFormat.Date = now.day();
  TimeFormat.Month = now.month();
  TimeFormat.Year = now.year() % 100;
  TimeFormat.Hour = now.hour();
  TimeFormat.Minute = now.minute();
  TimeFormat.Second = now.second();

  snprintf(TimeFormat.TimeStamp, sizeof(TimeFormat.TimeStamp),
           "%02d-%02d-%02d %02d:%02d:%02d", TimeFormat.Date, TimeFormat.Month,
           TimeFormat.Year, TimeFormat.Hour, TimeFormat.Minute,
           TimeFormat.Second);
  snprintf(TimeFormat.DataStamp, sizeof(TimeFormat.DataStamp), "%02d-%02d-%02d",
           TimeFormat.Date, TimeFormat.Month, TimeFormat.Year);

  Serial.printf("RTC DateTime: %s\n", TimeFormat.TimeStamp);
}

/*
 * Brife To check if a character is a valid hexadecimal character
 * Param take char
 * return yes 1, No 0
 */

int isHexChar(char c) {
  // Check if a character is a valid hexadecimal character (0-9, A-F, or a-f)
  return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') ||
         (c >= 'a' && c <= 'f');
}

/*
 * Brife handle the Recive data form the
 * Param const char* data recive the data from the GSM
 */
void handleReceivedData(const char *data) {
  // Process the received data here
  // For example, you can pass it to another function, store it, or perform any
  // necessary operations tempText = data; // If you want to store the data in
  // tempText
  if (data == nullptr)
    return;

  const char *qltsStart = strstr(data, "+QLTS:");

  if (qltsStart != nullptr) {
    // Handle +QLTS: data

    // qltsStart += 8;  // Move the pointer past "+QLTS:"
    qltsStart += strlen("+QLTS: \""); // Safely move past "+QLTS:"
    char qltsString[30] = {0};
    strncpy(qltsString, qltsStart, sizeof(qltsString) - 1);
    const char *q = strstr(qltsString, ",0\"");
    if (q != nullptr) {
      // *q = '\0';  // Null-terminate the string at ',0"'
      Serial.printf("TimeStamp from the GS %s_End\n", qltsString);
      // Serial.println(qltsString);

      uint16_t values[6]; // Array to store extracted date and time values
      if (sscanf(qltsString, "%hu/%hu/%hu,%hu:%hu:%hu", &values[0], &values[1],
                 &values[2], &values[3], &values[4], &values[5]) == 6) {

        TimeFormat.Date = values[2];
        TimeFormat.Month = values[1];
        TimeFormat.Year = values[0];
        TimeFormat.Hour = values[3];
        TimeFormat.Minute = values[4];
        TimeFormat.Second = values[5];
        snprintf(TimeFormat.TimeStamp, sizeof(TimeFormat.TimeStamp),
                 "%02d-%02d-%02d %02d:%02d:%02d", values[2], values[1],
                 values[0], values[3], values[4], values[5]);
        snprintf(TimeFormat.DataStamp, sizeof(TimeFormat.DataStamp),
                 "%02d-%02d-%02d", values[2], values[1], values[0]);
        Serial.printf("Lg:Time %s Date %s \n", TimeFormat.TimeStamp,
                      TimeFormat.DataStamp);
        setRTCFromGSM(TimeFormat.TimeStamp);

      } else {
        Serial.println("\n\tEr TimeStamp Not in the Order");
      }
    }
  }
  const char *rssiStart = strstr(data, "+CSQ:");
  if (rssiStart != nullptr) {
    Serial.printf("RSSI from the GS %s_End\n", rssiStart);
    int rssiValue = 0;
    if (sscanf(rssiStart, "+CSQ: %d,", &rssiValue) == 1) {
      if (rssiValue == 0)
        GSMVari.RSSI = -113;
      if (rssiValue == 1)
        GSMVari.RSSI = -111;
      if (rssiValue >= 2 && GSMVari.RSSI <= 30)
        GSMVari.RSSI = -113 + 2 * rssiValue;
      if (rssiValue == 31)
        GSMVari.RSSI = -51;
      if (rssiValue == 99)
        GSMVari.RSSI = 99;
      // GSMVari.RSSI = rssiValue;
    }
  }

  // Check if the data contains the MQTT receive identifier
  if (strstr(data, "+QMTRECV:")) {
    Serial.println("Lg: Config JSON");

    // Find the start and end of the JSON object in the MQTT message
    const char *jsonStart = strchr(data, '{');
    const char *jsonEnd = strrchr(data, '}');

    // Check if both start and end of JSON are found
    if (jsonStart == NULL || jsonEnd == NULL || jsonEnd < jsonStart) {
      Serial.println("JSON start or end not found, or invalid format\n");
      return;
    } else {
      Serial.println("Lg: JSON start or end  found\n");
    }
    if (strlen(data) > 1024) {
      Serial.printf("Wr: Config Buffer is Out of range size is %lu\n",
                    strlen(data));
      return;
    }

    // Calculate the length of the JSON string and create a buffer to hold it
    size_t jsonLength = jsonEnd - jsonStart + 1;
    char jsonBuffer[jsonLength + 1];
    strncpy(jsonBuffer, jsonStart, jsonLength);
    jsonBuffer[jsonLength] = '\0';

    // Parse the JSON string
    DynamicJsonDocument doc(1024);
    DeserializationError error = deserializeJson(doc, jsonBuffer);
    if (error) {
      Serial.print(F("deserializeJson() failed: "));
      Serial.println(error.f_str());
      return;
    } else {
      Serial.println("Lg: deserializeJson() done");
    }
    const char *receivedProjectId = doc["projectId"];
    if (strcmp(receivedProjectId, MqttprojectId) == 0) {

      if (doc.containsKey("ConfigURL") && doc.containsKey("Configsize")) {
        Serial.println("Lg: In OTA Config\n");
        memset(ESPOTAVra.ConfigURLHold, 0, sizeof(ESPOTAVra.ConfigURLHold));
        const char *configURL = doc["ConfigURL"];
        strlcpy(ESPOTAVra.ConfigURLHold, configURL,
                sizeof(ESPOTAVra.ConfigURLHold));

        ESPOTAVra.ConfigfileSize = doc["Configsize"];
        ESPOTAVra.OTARequest = true;

        Serial.print("Verified Project ID: ");
        Serial.println(receivedProjectId);
        Serial.print("Config URL: ");
        Serial.println(ESPOTAVra.ConfigURLHold);
        Serial.print("Config URL Len: ");
        Serial.println(strlen(ESPOTAVra.ConfigURLHold));
        Serial.print("Config Size: ");
        Serial.println(ESPOTAVra.ConfigfileSize);
        Serial.println(jsonBuffer);
      } else if (doc.containsKey("RxMode") && doc.containsKey("Config")) {
        Serial.println("Lg: In End device Config\n");
        char JsonExtractData[50] = {0};
        bool IsItHex = 0;
        uint16_t deviceIDValue = 0;
        uint8_t TempHold[ConfigBufferSize] = {0};
        ConfigBuffer TempConfighold = {0};

        strncpy(JsonExtractData, doc["projectId"] | "",
                sizeof(JsonExtractData) - 1); // projectId
        JsonExtractData[sizeof(JsonExtractData) - 1] = '\0';
        IsItHex = 1;
        // for (uint8_t id = 0; id < strlen(JsonExtractData); id++) {
        //   if (!isHexChar(JsonExtractData[id])) {
        //     IsItHex = 0;
        //     Serial.printf("\t\tWR: projectId not having the valid HEX char:
        //     %c at index %u\n", JsonExtractData[id], id); break;
        //   }
        // }

        if (IsItHex && strcmp(JsonExtractData, MqttprojectId) == 0) {
          Serial.printf("Lg: projectId valid\n");
          strncpy(JsonExtractData, doc["deviceId"] | "",
                  sizeof(JsonExtractData) - 1); // deviceId
          JsonExtractData[sizeof(JsonExtractData) - 1] = '\0';
          IsItHex = 1;
          for (uint8_t id = 0; id < strlen(JsonExtractData); id++) {
            if (!isHexChar(JsonExtractData[id])) {
              IsItHex = 0;
              Serial.printf("\t\tWR: deviceId not having the valid HEX char\n");
              break;
            }
          }

          if (IsItHex) {
            Serial.printf("Lg: deviceId having the valid HEX char\n");
            sscanf(JsonExtractData, "%hu", &deviceIDValue);

            TempHold[0] = (deviceIDValue >> 8) & 0xFF;
            TempHold[1] = deviceIDValue & 0xFF;

            TempConfighold.IsOTA = 0;
            TempConfighold.DeviceID = deviceIDValue;

            strncpy(JsonExtractData, doc["RxMode"] | "",
                    sizeof(JsonExtractData) - 1); // RxMode
            JsonExtractData[sizeof(JsonExtractData) - 1] = '\0';
            IsItHex = 1;
            for (uint8_t id = 0; id < strlen(JsonExtractData); id++) {
              if (!isHexChar(JsonExtractData[id])) {
                IsItHex = 0;
                Serial.printf("\t\tWR: RxMode not having the valid HEX char\n");
                break;
              }
            }

            if (IsItHex) {
              Serial.printf("Lg RxMode having the valid HEX char\n");
              deviceIDValue = 0;
              sscanf(JsonExtractData, "%hhu", &deviceIDValue);
              TempHold[2] = deviceIDValue;
              TempConfighold.RxMode = deviceIDValue;

              strncpy(JsonExtractData, doc["Config"] | "",
                      sizeof(JsonExtractData) - 1); // Config
              JsonExtractData[sizeof(JsonExtractData) - 1] = '\0';

              IsItHex = 1;
              for (uint8_t id = 0; id < strlen(JsonExtractData); id++) {
                if (!isHexChar(JsonExtractData[id])) {
                  IsItHex = 0;
                  Serial.printf(
                      "\t\tWR: Config not having the valid HEX char\n");
                  break;
                }
              }

              if (IsItHex && (strlen(JsonExtractData) == 32)) {
                Serial.printf("Lg: Config having the valid HEX char\n");
                uint8_t nextID = 0;
                for (uint8_t i = 0; i < 16; i++) {
                  if (sscanf(&JsonExtractData[nextID], "%2hhx",
                             &TempConfighold.ConfigDate[i]) != 1) {
                    Serial.println("\t\tWR: Error parsing hexadecimal value.");
                    break;
                  }
                  nextID += 2;
                }
                deviceIDValue = 0;
                for (uint8_t i = 0; i < sizeof(TempConfighold.ConfigDate);
                     i++) {
                  deviceIDValue += TempConfighold.ConfigDate[i];
                }
                deviceIDValue += TempConfighold.IsOTA;
                deviceIDValue += TempConfighold.RxMode;
                deviceIDValue += TempConfighold.DeviceID;
                TempConfighold.DataInit = deviceIDValue;
                TempConfighold.Status =
                    1; // 1 Need to send, 2 Sended, 0 cleared AKL

                // Saving in the Config Buffer
                uint8_t IdxClearBuff = ConfigBufferLength;
                uint8_t IdxSameID = ConfigBufferLength;
                uint8_t IdxTUSend = ConfigBufferLength;
                uint8_t IdxTCSend = ConfigBufferLength;
                uint8_t IdxTUNotSend = ConfigBufferLength;

                // Iterate over the data array
                for (uint8_t x = 0; x < ConfigBufferLength; x++) {
                  // Check each condition

                  if ((IdxSameID >= ConfigBufferLength) &&
                      (configVra.ConfigData[x].DeviceID ==
                       TempConfighold.DeviceID)) {
                    IdxSameID = x;
                    Serial.printf("Lg: IdxSameID %hu\n", IdxSameID);
                    // break;
                  }
                  if ((IdxClearBuff >= ConfigBufferLength) &&
                      (configVra.ConfigData[x].Status == 0)) {
                    IdxClearBuff = x;
                    Serial.printf("Lg: IdxClearBuff %hu\n", IdxClearBuff);
                  }
                  if ((IdxTUSend >= ConfigBufferLength) &&
                      ((configVra.ConfigData[x].RxMode == 0) &&
                       (configVra.ConfigData[x].RxMode == 2))) {
                    IdxTUSend = x;
                    Serial.printf("Lg: IdxTUSend %hu\n", IdxTUSend);
                  }
                  if ((IdxTCSend >= ConfigBufferLength) &&
                      ((configVra.ConfigData[x].RxMode == 1) &&
                       (configVra.ConfigData[x].RxMode == 2))) {
                    IdxTCSend = x;
                    Serial.printf("Lg: IdxTCSend %hu\n", IdxTCSend);
                  }
                  if ((IdxTUNotSend >= ConfigBufferLength) &&
                      ((configVra.ConfigData[x].RxMode == 0) &&
                       (configVra.ConfigData[x].RxMode == 1))) {
                    IdxTUNotSend = x;
                    Serial.printf("Lg: IdxTUNotSend %hu\n", IdxTUNotSend);
                  }
                }

                uint8_t SelectedId = 0;
                if (IdxSameID != ConfigBufferLength) {
                  SelectedId = IdxSameID;
                } else if (IdxClearBuff != ConfigBufferLength) {
                  SelectedId = IdxClearBuff;
                } else if (IdxTUSend != ConfigBufferLength) {
                  SelectedId = IdxTUSend;
                } else if (IdxTCSend != ConfigBufferLength) {
                  SelectedId = IdxTCSend;
                } else if (IdxTUNotSend != ConfigBufferLength) {
                  SelectedId = IdxTUNotSend;
                }

                memcpy(&configVra.ConfigData[SelectedId], &TempConfighold,
                       sizeof(TempConfighold));

                configVra.ConfigData[SelectedId].IsOTA = 0;

                Serial.printf("Lg: SelectedId =%hu, ", SelectedId);
                Serial.printf("IsOTA = %u, ",
                              configVra.ConfigData[SelectedId].IsOTA);
                Serial.printf("deviceId = %u, ",
                              configVra.ConfigData[SelectedId].DeviceID);
                Serial.printf("RxMode = %hu, ",
                              configVra.ConfigData[SelectedId].RxMode);
                Serial.printf("ConfigDate = ");
                for (int i = 0;
                     i < sizeof(configVra.ConfigData[SelectedId].ConfigDate);
                     i++) {
                  Serial.printf("%02X,",
                                configVra.ConfigData[SelectedId].ConfigDate[i]);
                }
                Serial.printf("DataInit = %hu, ",
                              configVra.ConfigData[SelectedId].DataInit);
                Serial.printf("Status = %hu\n",
                              configVra.ConfigData[SelectedId].Status);

                char path[40];
                sprintf(path, "/Config/%u.txt", SelectedId);
                Serial.printf("Lg: Writing In %s\n", path);
                if (!saveConfigDataBinary(&configVra.ConfigData[SelectedId],
                                          path)) {
                  Serial.println("Wr: Failed appendFile Config/buffer");
                }

                configVra.UnSendToLoRa = 0;
                configVra.UnAkled = 0;
                for (uint16_t id = 0; id < ConfigBufferLength; id++) {

                  if (configVra.ConfigData[id].Status == 1) {
                    configVra.UnSendToLoRa++;
                  } else if (configVra.ConfigData[id].Status == 2) {
                    configVra.UnAkled++;
                  }
                }

                Serial.printf("Lg: configVra UnSendToLoRa %hu,UnAkled "
                              "%hu,SPISendCount %u,SPISendFailedCount %u\n",
                              configVra.UnSendToLoRa, configVra.UnAkled,
                              configVra.SPISendCount,
                              configVra.SPISendFailedCount);

              } else {
                Serial.println("Er: Config is syntax error");
              }
            } else {
              Serial.println("Er: RxMode is syntax error");
            }
          } else {
            Serial.println("Er: deviceId is syntax error");
          }
        } else {
          Serial.printf("Er: ProjectID is Not Verified Recv %s, Exp %s",
                        JsonExtractData, MqttprojectId);
        }
      }

    } else {
      Serial.printf("\t\tWr: projectId not verified receivedProjectId %s\r\n",
                    receivedProjectId);
    }
  }

  if (strstr(data, "+CMT:")) {

    if (strstr(data, MqttprojectId) && strstr(data, MqttdeviceId) &&
        strstr(data, "RESET") && strstr(data, MasPhoneNo)) {
      Serial.println("\t\t>>> recived Reset CMD <<<");
      initializeSerials(Serial, GSM_SERIAL);
      uint32_t inTime = millis();
      uint8_t TStatus = 0, RStatus = 0;

      SwitchingUART(TXModule);
      delay(100);
      inTime = millis();
      while (1) {
        digitalWrite(UART1_T_GPIO, HIGH);
        delay(50);
        digitalWrite(UART1_T_GPIO, LOW);
        delay(100);
        if (RAKUARTDATAGEN(CMD_HDReset)) {
          switchUART1Pins(3);
          Serial.println("T module Reseted");
          TStatus = 1;
          break;
        } else {
          if ((millis() - inTime) > 5000) {
            switchUART1Pins(3);
            Serial.println("Failed To Reset T module");
            TStatus = 0;
            break;
          }
        }
      }

      SwitchingUART(RxModule);
      delay(100);
      inTime = millis();

      while (1) {
        digitalWrite(UART1_R_GPIO, HIGH);
        delay(50);
        digitalWrite(UART1_R_GPIO, LOW);
        delay(100);
        if (RAKUARTDATAGEN(CMD_HDReset)) {
          switchUART1Pins(3);
          Serial.println("R module Reseted");
          RStatus = 1;
          break;
        } else {
          if ((millis() - inTime) > 5000) {
            switchUART1Pins(3);
            Serial.println("Failed To Reset R module");
            RStatus = 0;
            break;
          }
        }
      }

      if (TStatus && RStatus) {
        LoRaTxSlave.ResetMCU = 4; // 0,1,2,3,4
      } else if (!TStatus && RStatus) {
        LoRaTxSlave.ResetMCU = 2; // 0,1,2,3,4
      } else {
        LoRaTxSlave.ResetMCU = 3; // 0,1,2,3,4
      }
      Serial.printf("ResetMCU %u\n", LoRaTxSlave.ResetMCU);
    }
    if (GSMVari.MessStarus != SendSTatus) {
      if (strstr(data, MasPhoneNo) != nullptr) {
        if (strstr(data, "Status") != nullptr) {
          Serial.println("\t-->Sending the Status SMS");
          GSMVari.MessStarus = SendSTatus;
        }
      }
    }
  }
}

/*
 * Brief: Handles UART communication with the GSM module in Three-line
 connection mode.

 * Parameters:
 *   - AT: Command to send to the GSM module.
 *   - respons: Expected output response from the GSM module.
 *   - responseTime: Maximum time to wait for a response.
 *   - tryFor: Number of attempts to send the command.
 *   - dataReceivedCallback: Function called to handle data received from the
 GSM module.

 * Return Value: True if the expected response is received, false otherwise.
 */

bool atSend(const char *AT, const char *respons, unsigned int responseTime,
            unsigned short tryFor) {
  // AT+CMGS
  if ((GSMVari.ResetStatus != NotInReset) ||
      ((StartGraceTimeFor24RST != 0) && (strstr(AT, "AT+CMGS") == nullptr) &&
       (strstr(AT, "AT+QPOWD") == nullptr) && (strstr(AT, ">") == nullptr) &&
       (strstr(AT, "0x1A") == nullptr))) {
    Serial.printf("\n\tEr: Module In reseting count %d\n", GSMVari.FaildCount);
    return false;
  }
  unsigned long startTime = millis();
  char UartString[2300];
  memset(UartString, 0, sizeof(UartString));
  Serial.printf("Lg AT Send %s\n", AT);
  for (unsigned short id = 1; id <= tryFor; id++) {
    // Send the AT command to the module

    // if (AT == "0x1A") {
    //   GSM_SERIAL.write(0x1A);
    // } else {
    //   GSM_SERIAL.print(AT);
    // }
    if (strcmp(AT, "0x1A") == 0) {
      // Serial.println(">> Sending Ctrl+Z (0x1A)");
      GSM_SERIAL.write(0x1A); // Correct way to send Ctrl+Z
    } else {
      GSM_SERIAL.print(AT);
    }

    GSM_SERIAL.flush();
    Serial.printf("Try = %hu ", id);
    startTime = millis();

    while ((millis() - startTime) < responseTime) {
      if (GSM_SERIAL.available()) {
        int bytesRead = 0;
        while (GSM_SERIAL.available() && bytesRead < sizeof(UartString) - 1) {
          UartString[bytesRead] = GSM_SERIAL.read();
          bytesRead++;
        }
        // size_t bytesRead = GSM_SERIAL.readBytes(UartString,
        // sizeof(UartString) - 1);
        UartString[bytesRead] = '\0'; // Ensure null-termination
        Serial.printf("Receiving %hu: ", id);
        // Serial.println(UartString);
        if (strstr(UartString, "+CMT:") != nullptr) {
          // Handle +CMT: if needed
          Serial.println("\n\t\t>> In CMT <<");
          Serial.println(UartString);
          handleReceivedData(UartString);
        }
        if (strstr(UartString, "+CSQ:") != nullptr) {
          // Handle +QLTS: if needed
          if (strstr(respons, "+CSQ:") != nullptr) {
            handleReceivedData(UartString);
          }
        } else if (strstr(UartString, "+QLTS:") != nullptr) {
          // Handle +QLTS: if needed
          if (strstr(respons, "+QLTS:") != nullptr) {
            handleReceivedData(UartString);
          }
        } else if (strstr(UartString, "+QMTRECV:") != nullptr) {
          Serial.println("\n\tLg: in the QMTRECV");
          if (strstr(UartString, "}") == nullptr) {
            Serial.println("\n\tLg: not have }");
            while ((millis() - startTime) < responseTime) {
              while (GSM_SERIAL.available() &&
                     bytesRead < sizeof(UartString) - 1) {
                char prasentChar = GSM_SERIAL.read();
                UartString[bytesRead] = prasentChar;
                bytesRead++;
              }

              if (strstr(UartString, "}") != nullptr) {
                Serial.println("\n\tLg: found }");
                break;
              } else {
                Serial.println(UartString);
              }
            }
          }
          UartString[bytesRead] = '\0';
          Serial.println(UartString);
          handleReceivedData(UartString);
        }

        // if(AT == "0x1A")
        // {
        //   Serial.printf("\n%s\n",UartString);
        // }

        if (strstr(UartString, respons) != nullptr) {
          Serial.println("\n\tLg: AT respons Verfied");
          Serial.printf("\n\t%s.", UartString);
          return true;
        }
        // else
        // {
        //   Serial.printf("\n\tLg: AT Respons not Verfied:-%s.",UartString);
        // }

        if ((strstr(AT, "AT+QMT") != nullptr)) {
          Serial.println("\t\tLg: GSM Respons");
          Serial.println(UartString);
        }

        // if ((strstr(AT, "0x1A") != nullptr)) {
        //   Serial.println("\t\tLg: GSM Respons");
        //   Serial.println(UartString);
        // }
      }
      // Consider yielding to other tasks if FreeRTOS is used
      vTaskDelay(1); // Sleep for 1 millisecond
    }
  }
  GSMVari.FaildCount++;
  Serial.printf("\n\tEr: Failed to get respons count %d\n", GSMVari.FaildCount);

  return false;
}

void bytesToHexString(const uint8_t *bytes, size_t numBytes, char *hexString,
                      size_t hexStringSize) {
  char *ptr = hexString;
  for (size_t i = 0; i < numBytes; i++) {
    ptr += snprintf(ptr, hexStringSize - (ptr - hexString), "%02X", bytes[i]);
    if (ptr - hexString >= hexStringSize) {
      break; // Avoid buffer overflow
    }
  }
}

/*
 * Brife Creat the JSON array
 */

void CreatJson() {
  MqttVariables.JsonObJnum = 0;

  int16_t TempJsonObJnum = LoRaTxSlave.nextindex - LoRaTxSlave.ToBeSave;

  if (TempJsonObJnum > 0) {

    MqttVariables.JsonObJnum =
        (TempJsonObJnum <= JsonObjNum) ? TempJsonObJnum : JsonObjNum;

  } else if (TempJsonObJnum < 0) {

    TempJsonObJnum = TxLorahold - LoRaTxSlave.ToBeSave;

    MqttVariables.JsonObJnum =
        (TempJsonObJnum <= JsonObjNum) ? TempJsonObJnum : JsonObjNum;
  }

  Serial.printf("JsonObJnum = %u\n", MqttVariables.JsonObJnum);

  if (MqttVariables.JsonObJnum > 0) {

    if (MqttVariables.JsonObJnum == 1) {
      /**************** Pinting Data ****************/
      // for (int i = 0; i <
      // sizeof(LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave]); i++) {

      //   Serial.print(LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][i], HEX);
      //   // Print in hexadecimal format

      //   Serial.print(" ");  // Add a space between values
      // }

      Serial.printf("\nThis is id %u\n", LoRaTxSlave.ToBeSave);
      const int capacity = JSON_OBJECT_SIZE(25);
      StaticJsonDocument<capacity> obj;

      obj["projectId"] = MqttprojectId;
      obj["TimeStamp"] = TimeFormat.TimeStamp;

      char dataHolder[65];
      memset(dataHolder, 0, sizeof(dataHolder));
      // sprintf(dataHolder,
      // "%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X",
      // LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][0],
      // LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][1],
      // LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][2],
      // LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][3],
      //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][4],
      //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][5],
      //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][6],
      //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][7],
      //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][8],
      //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][9],
      //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][10],
      //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][11],
      //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][12],
      //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][13],
      //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][14],
      //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][15]);

      bytesToHexString(LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave], 16,
                       dataHolder, sizeof(dataHolder));
      obj["Api"] = dataHolder;
      memset(dataHolder, 0, sizeof(dataHolder));
      // sprintf(dataHolder,
      // "%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X",
      // LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][16],
      // LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][17],
      // LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][18],
      //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][19],
      //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][20],
      //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][21],
      //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][22],
      //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][23],
      //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][24],
      //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][25],
      //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][26],
      //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][27],
      //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][28],
      //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][29],
      //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][30],
      //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][31]);

      // for (uint8_t i = 16; i < 32; i++) {
      //   sprintf(&dataHolder[i],"%02X",LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][i]);
      //   i +=2;
      // }
      bytesToHexString(LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave] + 16, 16,
                       dataHolder, sizeof(dataHolder));
      obj["Mac"] = dataHolder;
      obj["Rssi"] = LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][32];
      obj["SNR"] = LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][33];

      uint16_t EndDeviceID =
          (uint16_t)((LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][17] << 8) |
                     LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][16]);
      sprintf(dataHolder, "%u", EndDeviceID);
      obj["deviceId"] = dataHolder;
      obj["GWId"] = MqttdeviceId;
      LoRaTxSlave.ToBeSave++;
      LoRaTxSlave.ToBeSave =
          (LoRaTxSlave.ToBeSave == TxLorahold) ? 0 : LoRaTxSlave.ToBeSave;
      memset(MqttVariables.payloadString, 0,
             sizeof(MqttVariables.payloadString));
      serializeJson(obj, MqttVariables.payloadString);
    } else {
      // Define the JSON document size based on your requirements
      StaticJsonDocument<1500> doc;
      // const size_t capacity = JSON_ARRAY_SIZE(7) +
      // MqttVariables.JsonObJnum*JSON_OBJECT_SIZE(6);

      // DynamicJsonDocument doc(1500);

      // Create the "data" array

      JsonArray data = doc.createNestedArray("data");

      // JsonObject dataObject[MqttVariables.JsonObJnum];

      for (GlobalTemp.temp_u8 = 0;
           GlobalTemp.temp_u8 < MqttVariables.JsonObJnum;
           GlobalTemp.temp_u8++) {

        // Create and add the  data object to the array
        /**************** Pinting Data ****************/
        // for (int i = 0; i <
        // sizeof(LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave]); i++) {

        //   Serial.print(LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][i], HEX);
        //   // Print in hexadecimal format

        //   Serial.print(" ");  // Add a space between values
        // }

        Serial.printf("\nThis is id %u\n", LoRaTxSlave.ToBeSave);

        // Serial.printf("ToBeSave = %u\n", LoRaTxSlave.ToBeSave);
        JsonObject obj = data.createNestedObject();

        obj["projectId"] = MqttprojectId;
        obj["TimeStamp"] = TimeFormat.TimeStamp;

        char dataHolder[65];
        memset(dataHolder, 0, sizeof(dataHolder));
        // sprintf(dataHolder,
        // "%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X",
        // LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][0],
        // LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][1],
        // LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][2],
        // LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][3],
        //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][4],
        //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][5],
        //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][6],
        //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][7],
        //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][8],
        //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][9],
        //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][10],
        //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][11],
        //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][12],
        //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][13],
        //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][14],
        //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][15]);
        // for (uint8_t i = 0; i < 16; i++) {
        //   sprintf(dataHolder,"%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X",LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][i]);
        //   i +=2;
        // }
        bytesToHexString(LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave], 16,
                         dataHolder, sizeof(dataHolder));
        obj["Api"] = dataHolder;
        memset(dataHolder, 0, sizeof(dataHolder));
        // sprintf(dataHolder,
        // "%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X",
        // LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][16],
        // LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][17],
        // LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][18],
        //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][19],
        //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][20],
        //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][21],
        //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][22],
        //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][23],
        //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][24],
        //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][25],
        //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][26],
        //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][27],
        //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][28],
        //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][29],
        //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][30],
        //         LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][31]);

        // for (uint8_t i = 16; i < 32; i++) {
        //   sprintf(&dataHolder[i],"%02X",LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][i]);
        //   i +=2;
        // }
        bytesToHexString(LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave] + 16, 16,
                         dataHolder, sizeof(dataHolder));
        obj["Mac"] = dataHolder;
        obj["Rssi"] = LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][32];
        obj["SNR"] = LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][33];

        uint16_t EndDeviceID =
            (uint16_t)((LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][17] << 8) |
                       LoRaTxSlave.TxLoRaData[LoRaTxSlave.ToBeSave][16]);
        sprintf(dataHolder, "%u", EndDeviceID);
        obj["deviceId"] = dataHolder;
        obj["GWId"] = MqttdeviceId;

        LoRaTxSlave.ToBeSave++;
        LoRaTxSlave.ToBeSave =
            (LoRaTxSlave.ToBeSave == TxLorahold) ? 0 : LoRaTxSlave.ToBeSave;
        if (LoRaTxSlave.ToBeSave == LoRaTxSlave.nextindex) {
          break;
        }
        if (GlobalTemp.temp_u8 > JsonObjNum) {

          break;
        }
      }
      memset(MqttVariables.payloadString, 0,
             sizeof(MqttVariables.payloadString));
      serializeJson(doc, MqttVariables.payloadString);
    }

    switch (EnableJsonLog) {

    case 1:

      Serial.print("Log: ");

      Serial.println(MqttVariables.payloadString);

      break;
    }
  }
}

void ConfigSPISend() {

  digitalWrite(busyPin, EspBusy);

  if (configVra.UnSendToLoRa) {

    uint8_t SelectedId = ConfigBufferLength;
    for (uint16_t id = 0; id < ConfigBufferLength; id++) {
      if (configVra.ConfigData[id].Status == 1) {
        SelectedId = id;
        break;
      }
    }

    Serial.printf("Lg: Confog UnSendToLoRa %u, SelectedId =%u\nSIsOTA = %u, ",
                  configVra.UnSendToLoRa, SelectedId,
                  configVra.ConfigData[SelectedId].IsOTA);
    Serial.printf("deviceId = %u, ", configVra.ConfigData[SelectedId].DeviceID);
    Serial.printf("RxMode = %hu, ", configVra.ConfigData[SelectedId].RxMode);
    Serial.printf("ConfigDate = ");
    for (int i = 0; i < sizeof(configVra.ConfigData[SelectedId].ConfigDate);
         i++) {
      Serial.printf("%02X,", configVra.ConfigData[SelectedId].ConfigDate[i]);
    }
    Serial.printf("DataInit = %hu, ",
                  configVra.ConfigData[SelectedId].DataInit);
    Serial.printf("Status = %hu\n", configVra.ConfigData[SelectedId].Status);

    digitalWrite(LoRaInterruptPin, HIGH);
    delayMicroseconds(50);
    digitalWrite(LoRaInterruptPin, LOW);

    if (SelectedId != ConfigBufferLength) {
      Serial.printf("Lg: Config Data Sending Id %hu\n", SelectedId);
      /**************** Sending data from the LoRa Tx ****************/
      SPI.endTransaction();
      SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
      digitalWrite(slaveSelectPin, LOW); // Start communication with the STM32
      uint8_t *dataPtr = (uint8_t *)&configVra.ConfigData[SelectedId];
      uint16_t Size = sizeof(configVra.ConfigData[SelectedId]);
      for (uint8_t id = 0; id < Size; id++) {
        // LoRaTxSlave.TxLoRaData[LoRaTxSlave.nextindex][id] =
        // SPI.transfer(spitx[id]);
        SPI.transfer(dataPtr[id]);
      }

      digitalWrite(slaveSelectPin, HIGH);
      delayMicroseconds(50);
      digitalWrite(slaveSelectPin, LOW); // Start communication with the STM32

      uint8_t ConfigAKL[2];

      for (uint8_t id = 0; id < sizeof(ConfigAKL); id++) {
        // LoRaTxSlave.TxLoRaData[LoRaTxSlave.nextindex][id] =
        // SPI.transfer(spitx[id]);
        ConfigAKL[id] = SPI.transfer(0x0);
      }

      digitalWrite(slaveSelectPin, HIGH); // Start communication with the STM32
      SPI.endTransaction();

      Serial.print("Lg: Config AKL:-");
      for (uint8_t id = 0; id < sizeof(ConfigAKL); id++) {
        Serial.printf("%02X,", ConfigAKL[id]);
      }
      Serial.println();
      uint16_t receivedDataID = 0;
      memcpy(&receivedDataID, ConfigAKL, sizeof(receivedDataID));
      Serial.printf("Lg: receivedDatainit = %u,DataInit = %u\n", receivedDataID,
                    configVra.ConfigData[SelectedId].DataInit);

      if (configVra.ConfigData[SelectedId].DataInit == receivedDataID) {
        Serial.println("Lg: ConfigAKL verified");
        configVra.ConfigData[SelectedId].Status = 2;

        configVra.UnSendToLoRa = 0;
        configVra.UnAkled = 0;
        for (uint16_t id = 0; id < ConfigBufferLength; id++) {

          if (configVra.ConfigData[id].Status == 1) {
            configVra.UnSendToLoRa++;
          } else if (configVra.ConfigData[id].Status == 2) {
            configVra.UnAkled++;
          }
        }
        Serial.printf(
            "Lg: configVra.UnSendToLoRa = %u, configVra.UnAkled = %u\n",
            configVra.UnSendToLoRa, configVra.UnAkled);

        if (configVra.UnSendToLoRa) {

          configVra.SPISendCount++;
          Serial.printf("Lg: configVra UnSendToLoRa %hu,UnAkled "
                        "%hu,SPISendCount %u,SPISendFailedCount %u\n",
                        configVra.UnSendToLoRa, configVra.UnAkled,
                        configVra.SPISendCount, configVra.SPISendFailedCount);
        }
      } else {
        configVra.SPISendFailedCount++;
        Serial.printf("\tEr: configVra Wrong UnSendToLoRa %hu,UnAkled "
                      "%hu,SPISendCount %u,SPISendFailedCount %u\n",
                      configVra.UnSendToLoRa, configVra.UnAkled,
                      configVra.SPISendCount, configVra.SPISendFailedCount);
        // Serial.println("\tEr: ConfigAKL Wrong");
      }
    }
  } else {
    Serial.println("Lg: configVra UnSendToLoRa is Zero Tx Send ");
  }

  digitalWrite(busyPin, EspFree);
}

/*
 * Brife reconnect network
 */

void SendToServerGSM(void *par) {

  while (1) {
    const uint16_t responseTime = 5000;
    const uint8_t tryFor = 1;
    static unsigned long GSMResetStartTime = 0;
    if (GSMResetStartTime == 0) {
      GSMResetStartTime = millis(); // Initialize once
    }

    // Getting time
    Serial.println("!");
    // Log current heap size
    Serial.printf("\t\tRunning time %lu,Current free heap size: ",
                  millis() / 60000);
    Serial.println(esp_get_free_heap_size());
    Serial.print("\t\t in SendToServerGSM Free heap size:  bytes ");
    Serial.println(uxTaskGetStackHighWaterMark(NULL));
    atSend("AT+QLTS=2\r\n", "+QLTS:", responseTime, tryFor);
    GetRTCCurrentTime();
    Serial.printf("Lg:Time %s Date %s \n", TimeFormat.TimeStamp,
                  TimeFormat.DataStamp);

    if ((millis() > ResetAfter) ||
        ((TimeFormat.Date != 0) && ((TimeFormat.PreDate != 0)) &&
         (TimeFormat.Date != TimeFormat.PreDate))) {

      if (StartGraceTimeFor24RST == 0) {
        Serial.println("\n\t\tStartGraceTimeFor24RST is started\n");
        Serial.printf("Date %02d PreDate %02d\n", TimeFormat.Date,
                      TimeFormat.PreDate);
        // detachInterrupt(digitalPinToInterrupt(Slave_Req));
        // vTaskSuspend(LoraSlaveAction_Task_H);
        StartGraceTimeFor24RST = millis();
        Serial.println("\t\t>>> Sending to R module <<<");
        initializeSerials(Serial, GSM_SERIAL);
        uint32_t inTime = millis();
        uint8_t TStatus = 0, RStatus = 0;
        SwitchingUART(RxModule);
        delay(100);
        inTime = millis();
        while (1) {
          digitalWrite(UART1_R_GPIO, HIGH);
          delay(50);
          digitalWrite(UART1_R_GPIO, LOW);
          delay(100);
          if (RAKUARTDATAGEN(CMD_StartGraceTimeFor24RST)) {
            switchUART1Pins(3);
            Serial.println("T module Reseted");
            TStatus = 1;
            break;
          } else {
            if ((millis() - inTime) > 5000) {
              switchUART1Pins(3);
              Serial.println("Failed To Reset T module");
              TStatus = 0;
              break;
            }
          }
        }
      }
    }

    if (TimeFormat.PreDate == 0) {
      TimeFormat.PreDate = TimeFormat.Date;
    }

    if ((GSMVari.FaildCount > 20) ||
        (((millis() / 60000UL) - (GSMResetStartTime / 60000UL)) >=
         GSM_RESET_INTERVAL_MIN)) {
      GSMResetStartTime = millis();
      atSend("AT+QPOWD=0\r\n", "NORMAL POWER DOWN", responseTime, tryFor);

      GSMVari.FaildCount = 0;
      Serial.println("\n\t GSMReset_ PowerOFF");

      GSMVari.ResetStatus = GSMPowerOff;
      GSMVari.ResetTimeIn = millis();
      digitalWrite(GSMPowerpin, LOW);
      digitalWrite(GSMRestpin, LOW);
    }

    if (GSMVari.ResetStatus != NotInReset) {
      if ((GSMVari.ResetStatus == GSMPowerOff) &&
          ((millis() - GSMVari.ResetTimeIn) > 500)) {
        Serial.println("\n\t GSM Powering UP");

        digitalWrite(GSMPowerpin, HIGH);
        delay(300); // M66 Old Reset Time
        digitalWrite(GSMRestpin, HIGH);
        GSMVari.ResetStatus = InReset;
        GSMVari.ResetTimeIn = millis();
      }
      if ((GSMVari.ResetStatus == InReset) &&
          ((millis() - GSMVari.ResetTimeIn) > 2300)) {
        Serial.println("\n\t GSM Turn ON");
        digitalWrite(GSMRestpin, LOW);
        GSMVari.ResetTimeIn = millis();
        GSMVari.ResetStatus = GSMUARTStabile;
      }
      if ((GSMVari.ResetStatus == GSMUARTStabile) &&
          ((millis() - GSMVari.ResetTimeIn) > 500)) {
        GSMVari.ResetStatus = NotInReset;
        Serial.println("\n\t GSM Init");
        GSMVari.MessStarus = SendSTatus;
        GSMIniT();
      }
    }

    if ((millis() - MqttVariables.ConnectTimeOut) > 10000) {
      MqttVariables.ConnectTimeOut = millis();
      Serial.println("@");

      // Checking
      if (!atSend("AT+QMTCONN?\r\n", "+QMTCONN: 1,3", 1000, 1)) {
        if (GSMConnectMqtt()) {
          Serial.println("Lg: Mqtt Broker Conneted done");
          MqttVariables.mqttConnected = true;
        } else {
          MqttVariables.mqttConnected = false;
        }
      } else {
        MqttVariables.mqttConnected = true;
      }
    }

    //
    if (GSMVari.MessStarus == SendSTatus) {
      Serial.println("\t\tIN SMS");
      char SendMessText[500];
      memset(SendMessText, 0, sizeof(SendMessText));
      // memset(path, 0, sizeof(path));
      sprintf(SendMessText, "/NumOf/NumOfUnPub.txt");
      char SDStatus[10];
      memset(SDStatus, 0, sizeof(SDStatus));
      if (xSemaphoreTake(MutexSPI, portMAX_DELAY) == pdTRUE) {
        if (!readFile(SD, SendMessText, GlobalTemp.Temp_string,
                      sizeof(GlobalTemp.Temp_string))) {
          strcpy(SDStatus, "Issue");
          switch (EnableSDLog) {
          case 1:
            Serial.println("Wr: Failed appendFile UnPub");
            break;
          default:
            break;
          }
        } else {
          strcpy(SDStatus, "Done");
          SDVariables.NumofUnPub =
              (uint16_t)strtoul(GlobalTemp.Temp_string, NULL, 10);
        }
        xSemaphoreGive(MutexSPI);
      }

      if (atSend("AT+QMTCONN?\r\n", "+QMTCONN: 1,3", 1000, 1)) {
        MqttVariables.mqttConnected = true;
      } else {
        MqttVariables.mqttConnected = false;
      }
      atSend("AT+CSQ\r\n", "+CSQ:", responseTime, 1);

      memset(SendMessText, 0, sizeof(SendMessText));
      GetRTCCurrentTime();

      Serial.print("Lg: Sending Status Mess");
      sprintf(SendMessText, "AT+CMGS=\"%s\"\r\n", MasPhoneNo);
      if (atSend(SendMessText, ">", responseTime, 1)) {
        sprintf(
            SendMessText,
            "FLoRa V2.0\nGWID %s\nRunTime %lu min\nTime %s\nRSSI %d dBm,Last "
            "Reset %d\nNumber of Pub %lu\nData Verf %lu, Data Failed %lu\nMQTT "
            "Status:- %d, UnPublish:- %u, SD Status:- %s\n%s",
            MqttdeviceId, (millis() / 60000), TimeFormat.TimeStamp,
            GSMVari.RSSI, esp_reset_reason(), MqttVariables.NumOfPubCount,
            LoRaTxSlave.okRxdata, LoRaTxSlave.WrongRxdata,
            MqttVariables.mqttConnected, SDVariables.NumofUnPub, SDStatus,
            GSMVari.SendMessageText);
        Serial.println(SendMessText);
        GSM_SERIAL.print(SendMessText);
        delay(100);
        atSend("0x1A", "OK", responseTime, 1);
      }
      GSMVari.MessStarus = NotNeed;
      Serial.println("\tSMS Done");

      if (strstr(GSMVari.SendMessageText, "No OTA AKL") == nullptr) {
        if (xSemaphoreTake(MutexSPI, portMAX_DELAY) == pdTRUE) {
          sprintf(GSMVari.SendMessageText, "No OTA AKL\n");
          Serial.printf("Updated the OTA GW AK in SD card path %s",
                        "/SendMessageText.txt");
          if (WriteFile(SD, "/SendMessageText.txt", GSMVari.SendMessageText)) {
            Serial.printf("Updated the OTA GW AK in SD card path %s",
                          "/SendMessageText.txt");
          }
          xSemaphoreGive(MutexSPI);
        }
      }
    }
    // Is any data received
    Serial.print("~");

    /*
      Get time
      */

    if (xSemaphoreTake(MutexSPI, portMAX_DELAY) == pdTRUE) {

      if ((LoRaTxSlave.nextindex != LoRaTxSlave.ToBeSave)) {

        if (StartGraceTimeFor24RST != 0) {
          if ((millis() - StartGraceTimeFor24RST) > GraceTimeLimit) {
            Serial.println(
                "\n\n\t\tStartGraceTimeFor24RST over resting 24hr \n");
            char data[200] = "";
            sprintf(data, "+CMT: \"%s\"Project:%s Device:%s RESET\r\n",
                    MasPhoneNo, MqttprojectId, MqttdeviceId);
            handleReceivedData(data);
          }
        }

        digitalWrite(busyPin, EspBusy);
        bool IsDataPublished = true;
        char path[40];

        // digitalWrite(SDVcc, PowerON);
        uint32_t ToServerTimeOut = millis();
        bool ForceStop = false;
        while ((LoRaTxSlave.nextindex != LoRaTxSlave.ToBeSave) &&
               (!ForceStop)) {
          // esp_task_wdt_reset();  //Watch dog timer Reset
          Serial.printf("nextindex = %u,ToBeSave =%u\n", LoRaTxSlave.nextindex,
                        LoRaTxSlave.ToBeSave);
          CreatJson();
          memset(path, 0, sizeof(path));
          sprintf(path, "/%s.txt", TimeFormat.DataStamp);

          if (!appendFile(SD, path, MqttVariables.payloadString)) {
            switch (EnableSDLog) {
            case 1:
              Serial.println("Wr: Failed appendFile P");
            default:
              break;
            }
          }

          // Serial.printf("pay0=%s",MqttVariables.payloadString);

          IsDataPublished = true;

          if (!atSend("AT+QMTCONN?\r\n", "+QMTCONN: 1,3", 1000, 1)) {
            MqttVariables.mqttConnected = false;
          } else {
            MqttVariables.mqttConnected = true;
          }

          if (MqttVariables.mqttConnected) {
            IsDataPublished = true;
            char atCommand[250];

            snprintf(atCommand, sizeof(atCommand),
                     "AT+QMTPUB=1,1,1,0,\"%s\"\r\n", MqttPubTopic);

            if (atSend(atCommand, ">", responseTime, tryFor)) {
              uint16_t LengthData = strlen(MqttVariables.payloadString);
              Serial.print("-->Sending.....");
              for (uint16_t id = 0; id < LengthData; id++) {
                GSM_SERIAL.write(MqttVariables.payloadString[id]);
              }
              Serial.println("Wait!!");
              delay(2);
              atSend("0x1A", "+QMTPUB: 1,1,0", responseTime, tryFor);
              if (1) {
                IsDataPublished = true;
                MqttVariables.NumOfPubCount++;
                GSMVari.FaildCount = 0;
                Serial.println("\t\tLg: Done Pub");
              } else {
                // Serial.println("Failed ResetSet");
                IsDataPublished = false;
              }
            } else {
              Serial.println("Failed ResetSet1");
              IsDataPublished = false;
            }
          } else {
            IsDataPublished = false;
          }

          // Serial.printf("pay1=%s",MqttVariables.payloadString);

          memset(path, 0, sizeof(path));
          sprintf(path, "/NumOf/NumOfUnPub.txt");

          if (!readFile(SD, path, GlobalTemp.Temp_string,
                        sizeof(GlobalTemp.Temp_string))) {
            switch (EnableSDLog) {
            case 1:
              Serial.println("Wr: Failed appendFile UnPub");
              break;
            default:
              break;
            }
          } else {
            SDVariables.NumofUnPub =
                (uint16_t)strtoul(GlobalTemp.Temp_string, NULL, 10);
          }

          // Serial.printf("pay2=%s",MqttVariables.payloadString);
          if (!IsDataPublished) {
            memset(path, 0, sizeof(path));
            sprintf(path, "/unpublished data/%u.txt",
                    SDVariables.NumofUnPub + 1);
            // Serial.printf("Unpub=%s",MqttVariables.payloadString);
            if (WriteFile(SD, path, MqttVariables.payloadString)) {
              SDVariables.NumofUnPub++;
              memset(path, 0, sizeof(path));
              sprintf(path, "/NumOf/NumOfUnPub.txt");

              // Serial.printf("pay3=%s",MqttVariables.payloadString);
              memset(MqttVariables.payloadString, 0,
                     sizeof(MqttVariables.payloadString));
              snprintf(MqttVariables.payloadString,
                       sizeof(MqttVariables.payloadString), "%u",
                       SDVariables.NumofUnPub);
              WriteFile(SD, path, MqttVariables.payloadString);
            }
          }
          if ((millis() - ToServerTimeOut) > 10000) {
            // esp_task_wdt_reset();  //Watch dog timer Reset

            Serial.println("S2S timeOut");
            MqttVariables.mqttConnected = false;
            ForceStop = true;
          }
          // vTaskDelay(pdMS_TO_TICKS(ServerReffersTime));
        }
        Serial.println("Here");
        digitalWrite(busyPin, EspFree);
      } else {
        if (StartGraceTimeFor24RST != 0) {
          Serial.println("\n\t\t24Hr Reseting\n");
          char data[200] = "";
          sprintf(data, "+CMT: \"%s\"Project:%s Device:%s RESET\r\n",
                  MasPhoneNo, MqttprojectId, MqttdeviceId);
          handleReceivedData(data);
        }
      }

      if (LoRaTxSlave.ResetMCU == 1) {
        Serial.println("\n\t\t MCU Reseting due to ContiunousSPIFail");
        char SendMessText[200] = {0};

        sprintf(SendMessText, "AT+CMGS=\"%s\"\r\n", MasPhoneNo);
        if (atSend(SendMessText, ">", responseTime, 1)) {
          sprintf(SendMessText,
                  "The ESP of GW %s reseting due to ContiunousSPIFail\nRuntime "
                  "%lu min,Time %s",
                  MqttdeviceId, (millis() / 60000), TimeFormat.TimeStamp);
          Serial.println(SendMessText);
          GSM_SERIAL.print(SendMessText);
          delay(100);
          atSend("0x1A", "OK", responseTime, 1);
        }
        atSend("AT+QPOWD=0\r\n", "NORMAL POWER DOWN", responseTime, tryFor);
        Serial.println("\n\t\t Reseting MCU");
        esp_restart(); // TDO
      } else if (LoRaTxSlave.ResetMCU > 1) {
        Serial.println("\n\t\t MCU Reseting due toCMD");
        char SendMessText[200] = {0};
        char WhichOne[20] = {0};
        if (LoRaTxSlave.ResetMCU == 4) {
          sprintf(WhichOne, "All module");
        } else if (LoRaTxSlave.ResetMCU == 2) {
          sprintf(WhichOne, "Only Esp & R");
        } else {
          sprintf(WhichOne, "Only Esp & T");
        }
        sprintf(SendMessText, "AT+CMGS=\"%s\"\r\n", MasPhoneNo);
        if (atSend(SendMessText, ">", responseTime, 1)) {
          sprintf(SendMessText,
                  "The ESP of GW %s reseting due to Reset command\nRuntime %lu "
                  "min,Time %s\n%s",
                  MqttdeviceId, (millis() / 60000), TimeFormat.TimeStamp,
                  WhichOne);
          Serial.println(SendMessText);
          GSM_SERIAL.print(SendMessText);
          delay(100);
          atSend("0x1A", "OK", responseTime, 1);
        }
        atSend("AT+QPOWD=0\r\n", "NORMAL POWER DOWN", responseTime, tryFor);
        Serial.println("\n\t\t Reseting MCU");
        esp_restart(); // TDO
      }

      ConfigSPISend();

      // Check if any unpublish data is there
      if (MqttVariables.mqttConnected) {

        digitalWrite(busyPin, EspBusy);
        char path[40];
        bool IsDataPublished = true;
        memset(path, 0, sizeof(path));
        sprintf(path, "/NumOf/NumOfUnPub.txt");
        if (!readFile(SD, path, GlobalTemp.Temp_string,
                      sizeof(GlobalTemp.Temp_string))) {
          switch (EnableSDLog) {
          case 1:
            Serial.println("Wr: Failed appendFile UnPub");
            break;
          default:
            break;
          }
        } else {
          SDVariables.NumofUnPub =
              (uint16_t)strtoul(GlobalTemp.Temp_string, NULL, 10);
          /**/ Serial.printf("NumofUnPub = %u\n", SDVariables.NumofUnPub);
          // MqttVariables.DisCount++;
          // if(MqttVariables.DisCount > 5)
          // {
          //   client.disconnect();
          //   MqttVariables.DisCount = 0;
          // }
        }

        if (SDVariables.NumofUnPub > 0) {
          uint16_t NumofUnPubCount = 0;
          IsDataPublished = true;
          for (uint32_t id = SDVariables.NumofUnPub; IsDataPublished; id--) {
            // esp_task_wdt_reset();  //Watch dog timer Reset

            if (id == 0) {
              memset(path, 0, sizeof(path));
              sprintf(path, "/NumOf/NumOfUnPub.txt");
              memset(MqttVariables.payloadString, 0,
                     sizeof(MqttVariables.payloadString));
              SDVariables.NumofUnPub = 0;
              snprintf(MqttVariables.payloadString,
                       sizeof(MqttVariables.payloadString), "%u",
                       SDVariables.NumofUnPub);
              WriteFile(SD, path, MqttVariables.payloadString);
              /**/ Serial.println("Id is 0");
              memset(path, 0, sizeof(path));
              sprintf(path, "/unpublished data", id);
              // esp_task_wdt_reset();  //Watch dog timer Reset
              removeDir(SD, path);
              delay(3);
              createDir(SD, path);
              break;
            }
            memset(path, 0, sizeof(path));
            sprintf(path, "/unpublished data/%u.txt", id);
            /**/ Serial.print("#");
            if (readFile(SD, path, MqttVariables.payloadString,
                         sizeof(MqttVariables.payloadString))) {

              /**/ Serial.print(",");
              uint16_t LengthData = strlen(MqttVariables.payloadString);
              // esp_task_wdt_reset();  //Watch dog timer Reset
              IsDataPublished = true;

              if (!atSend("AT+QMTCONN?\r\n", "+QMTCONN: 1,3", 1000, 1)) {
                if (GSMConnectMqtt()) {
                  Serial.println("Lg: Mqtt Broker Conneted done");
                  MqttVariables.mqttConnected = true;
                } else {
                  MqttVariables.mqttConnected = false;
                  IsDataPublished = false;
                }
              } else {
                MqttVariables.mqttConnected = true;
              }

              if (MqttVariables.mqttConnected) {
                IsDataPublished = true;
                char atCommand[250];

                snprintf(atCommand, sizeof(atCommand),
                         "AT+QMTPUB=1,1,1,0,\"%s\"\r\n", MqttPubTopic);

                if (atSend(atCommand, ">", responseTime, tryFor)) {
                  uint16_t LengthData = strlen(MqttVariables.payloadString);
                  Serial.print("-->Sending...");
                  for (uint16_t id = 0; id < LengthData; id++) {
                    GSM_SERIAL.write(MqttVariables.payloadString[id]);
                  }
                  Serial.println("Wait!");
                  delay(2);
                  atSend("0x1A", "+QMTPUB: 1,1,0", responseTime, tryFor);
                  if (1) {
                    IsDataPublished = true;
                    MqttVariables.NumOfPubCount++;
                    GSMVari.FaildCount = 0;
                    Serial.println("\t\tLg: Done Pub");
                  } else {
                    // Serial.println("Failed ResetSet");
                    IsDataPublished = false;
                  }
                } else {
                  Serial.println("Failed ResetSet1");
                  IsDataPublished = false;
                }
              }
              if (!IsDataPublished) {
                IsDataPublished = false;
                // LoRaTxSlave.ToBeSave = (LoRaTxSlave.ToBeSave >
                // MqttVariables.JsonObJnum)? LoRaTxSlave.ToBeSave -
                // MqttVariables.JsonObJnum : LoRaTxSlave.ToBeSave;
                Serial.println("Wr: Failed To Pub");
                memset(path, 0, sizeof(path));
                sprintf(path, "/NumOf/NumOfUnPub.txt");
                memset(MqttVariables.payloadString, 0,
                       sizeof(MqttVariables.payloadString));
                snprintf(MqttVariables.payloadString,
                         sizeof(MqttVariables.payloadString), "%u",
                         SDVariables.NumofUnPub);
                WriteFile(SD, path, MqttVariables.payloadString);
                //
                // delay(2);
                // client.endPublish();
                // delay(10);
                // client.disconnect();
                // WiFi.disconnect();
                // switch (EnableNetLog) {
                //   case 1:

                //     break;
                //   default:
                //     break;
                // }
                // memset(MqttVariables.payloadString, 0,
                // sizeof(MqttVariables.payloadString)); break;
              } else {
                /**/ Serial.printf(" id = %u", id);
                SDVariables.NumofUnPub--;
                NumofUnPubCount++;
                if (NumofUnPubCount > 30) {

                  /**/ Serial.println("#### Done 30 ####");
                  memset(path, 0, sizeof(path));
                  sprintf(path, "/NumOf/NumOfUnPub.txt");
                  memset(MqttVariables.payloadString, 0,
                         sizeof(MqttVariables.payloadString));
                  snprintf(MqttVariables.payloadString,
                           sizeof(MqttVariables.payloadString), "%u",
                           SDVariables.NumofUnPub);
                  WriteFile(SD, path, MqttVariables.payloadString);
                  IsDataPublished = false;
                }
              }
            } else {
              SDVariables.NumofUnPub--;
              NumofUnPubCount++;
              // /**/ Serial.println("#### Done 30 ####");
              memset(path, 0, sizeof(path));
              sprintf(path, "/NumOf/NumOfUnPub.txt");
              memset(MqttVariables.payloadString, 0,
                     sizeof(MqttVariables.payloadString));
              snprintf(MqttVariables.payloadString,
                       sizeof(MqttVariables.payloadString), "%u",
                       SDVariables.NumofUnPub);
              WriteFile(SD, path, MqttVariables.payloadString);
              if (NumofUnPubCount > 30) {
                IsDataPublished = false;
              }
            }
          }
        }
        digitalWrite(busyPin, EspFree);
      }
      xSemaphoreGive(MutexSPI);
    }

    if (ESPOTAVra.OTARequest) {
      if (xSemaphoreTake(
              MutexSPI,
              portMAX_DELAY)) { // Wait for MutexSPI
                                // Delete LoraSlaveAction task or put it on hold
        digitalWrite(busyPin, EspBusy);
        size_t current_stack_size = 15000;
        size_t ota_stack_size = decide_OTA_stack_size(current_stack_size);

        if (ota_stack_size > 9000) {
          Serial.printf("\t\tLg:OTA Request is processing. Avilabe the "
                        "stack_size for OTA is %lu\r\n",
                        ota_stack_size);
          detachInterrupt(digitalPinToInterrupt(Slave_Req));
          Serial.println("1");
          xSemaphoreGive(MutexSPI);
          Serial.println("2");
          // Create OTA task
          xTaskCreate(OTATask, "OTATask", ota_stack_size, NULL, 1, NULL);
          Serial.println("3");
          // Optionally delete or suspend this task
          vTaskDelete(LoraSlaveAction_Task_H);
          Serial.println("4");
          vTaskDelete(NULL); // Self-delete this task

        } else {
          Serial.printf(
              "\t\tWr: only avilabe the stack_size for OTA is %lu\r\n",
              ota_stack_size);
          xSemaphoreGive(MutexSPI);
        }
      }
    }

    digitalWrite(busyPin, EspFree);
    Serial.print("\t\tHeap size at loop end: ");
    Serial.println(esp_get_free_heap_size());
    vTaskDelay(2000);
  }
}

void LoraSlaveAction(void *par) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY); // Wait for notification
    if (xSemaphoreTake(MutexSPI, portMAX_DELAY) == pdTRUE) {
      detachInterrupt(digitalPinToInterrupt(Slave_Req));
      digitalWrite(busyPin, EspBusy); // Setting
                                      // digitalWrite(SDVcc, PowerOFF);
                                      // Start SPI transfer

      SPI.endTransaction();

      SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
      /**************** Clearing the Variable ****************/

      memset(LoRaTxSlave.TxLoRaData[LoRaTxSlave.nextindex], 0,
             sizeof(LoRaTxSlave.TxLoRaData[LoRaTxSlave.nextindex]));
      memset(LoRaTxSlave.Akl, 0, sizeof(LoRaTxSlave.Akl));

      /**************** Reciving data from the LoRa Tx ****************/
      digitalWrite(slaveSelectPin, LOW); // Start communication with the STM32
      // delay(1);
      // SPI.transferBytes(spitx, LoRaTxSlave.TxLoRaData[LoRaTxSlave.nextindex],
      // TxLoraBuffersize);
      for (uint8_t id = 0; id < 2; id++) {
        // LoRaTxSlave.TxLoRaData[LoRaTxSlave.nextindex][id] =
        // SPI.transfer(spitx[id]);
        SPI.transfer(id + 1);
      }
      digitalWrite(slaveSelectPin, HIGH); // Start communication with the STM32
      delayMicroseconds(50);
      digitalWrite(slaveSelectPin, LOW); // Start communication with the STM32
      uint8_t ReciveData[TxLoraBuffersize];
      memset(ReciveData, 0, sizeof(ReciveData));
      for (uint8_t id = 0; id < TxLoraBuffersize; id++) {
        // LoRaTxSlave.TxLoRaData[LoRaTxSlave.nextindex][id] =
        // SPI.transfer(spitx[id]);
        ReciveData[id] = SPI.transfer(0x00);
      }

      memcpy(LoRaTxSlave.TxLoRaData[LoRaTxSlave.nextindex], ReciveData,
             TxLoraBufferWithOutDatainit);
      /**************** Genrating the AKL ****************/

      // Cal Data integrity

      LoRaTxSlave.Akl[0] = ReciveData[16];

      LoRaTxSlave.Akl[1] = ReciveData[17];
      // Data integrity
      LoRaTxSlave.DataInt = 0;

      for (uint8_t id = 0; id < TxLoraBufferWithOutDatainit; id++) {

        LoRaTxSlave.DataInt +=
            LoRaTxSlave.TxLoRaData[LoRaTxSlave.nextindex][id];
      }

      LoRaTxSlave.Akl[2] = (LoRaTxSlave.DataInt >> 8) & 0xFF;

      LoRaTxSlave.Akl[3] = LoRaTxSlave.DataInt & 0xFF;

      /**************** Sending time ****************/
      LoRaTxSlave.Akl[4] = TimeFormat.Hour;
      LoRaTxSlave.Akl[5] = TimeFormat.Minute;
      LoRaTxSlave.Akl[6] = TimeFormat.Second;
      LoRaTxSlave.Akl[7] = TimeFormat.Date;
      LoRaTxSlave.Akl[8] = TimeFormat.Month;
      LoRaTxSlave.Akl[9] = TimeFormat.Year;
      /**************** Sending the AKL ****************/

      uint8_t tempbuff[sizeof(LoRaTxSlave.Akl)];

      digitalWrite(slaveSelectPin, HIGH); // Start communication with the STM32
      delayMicroseconds(50);
      digitalWrite(slaveSelectPin, LOW); // Start communication with the STM32
      for (uint8_t id = 0; id < 10; id++) {
        tempbuff[id] = SPI.transfer(LoRaTxSlave.Akl[id]);
      }

      digitalWrite(slaveSelectPin, HIGH); // End communication with the STM32
      SPI.endTransaction();

      /**************** Checking the Recived Data ****************/
      if ((LoRaTxSlave.Akl[2] == ReciveData[TxLoraBuffersize - 2]) &&
          (LoRaTxSlave.Akl[3] == ReciveData[TxLoraBuffersize - 1]) &&
          (LoRaTxSlave.Akl[2] != 0) && (LoRaTxSlave.Akl[3] != 0) &&
          (LoRaTxSlave.Akl[2] != 0xFF)) {

        if (configVra.UnAkled) {
          FLoRa_MAC_Struct *MACPointe = (FLoRa_MAC_Struct *)&ReciveData[16];
          for (uint8_t x = 0; x < ConfigBufferLength; x++) {
            if (configVra.ConfigData[x].Status == 2) {
              if (configVra.ConfigData[x].DeviceID == MACPointe->DeviceID) {
                Serial.printf("Lg: Config End Device %u data received\n",
                              MACPointe->DeviceID);
                if (memcmp(configVra.ConfigData[x].ConfigDate,
                           LoRaTxSlave.TxLoRaData[LoRaTxSlave.nextindex],
                           16) == 0) {
                  memset(&configVra.ConfigData[x], 0,
                         sizeof(configVra.ConfigData[x]));
                  configVra.ConfigData[x].Status == 0;
                  Serial.printf(
                      "\tLg: Config AKL is verified ID %u updating In the SD\n",
                      configVra.ConfigData[x].DeviceID);
                  char path[40];
                  sprintf(path, "/Config/%u.txt", x);
                  Serial.printf("Lg: Writing In %s\n", path);
                  if (!saveConfigDataBinary(&configVra.ConfigData[x], path)) {
                    Serial.println("Wr: Failed Write Config/buffer");
                  }

                  configVra.UnAkled = 0;
                  for (uint16_t id = 0; id < ConfigBufferLength; id++) {

                    if (configVra.ConfigData[x].Status == 2) {
                      configVra.UnAkled++;
                    }
                  }

                } else {
                  Serial.printf("\t\tWr: Config AKL is not verified ID %u\n",
                                configVra.ConfigData[x].DeviceID);
                }
                break;
              }
            }
          }
        }
        //>> Checking the is it OTAENDAKL
        uint8_t IsAOTAENDAKL = 1;
        for (uint8_t id = 16; id < 32; id++) {
          if (LoRaTxSlave.TxLoRaData[LoRaTxSlave.nextindex][id] != 1) {
            IsAOTAENDAKL = 0;
            break;
          }
        }

        if (IsAOTAENDAKL) {
          Serial.println("\n\t\t--> Getted the OTAENDAKL\n");
          memcpy(&LoRaTxSlave.TxLoRaData[LoRaTxSlave.nextindex][16],
                 LoRaTxSlave.TxLoRaData[LoRaTxSlave.nextindex], 16);

          FLoRa_APPOTAAKLToServer_Struct *OTAAKLPtr =
              (FLoRa_APPOTAAKLToServer_Struct *)
                  LoRaTxSlave.TxLoRaData[LoRaTxSlave.nextindex];
          sprintf(GSMVari.SendMessageText,
                  "\tOTAENDAKL %s\nDevice ID %lu\nDevice type %u\nAKL %lu",
                  TimeFormat.TimeStamp, OTAAKLPtr->DeviceID,
                  OTAAKLPtr->devicetype, OTAAKLPtr->AKL);
          GSMVari.MessStarus = SendSTatus;
          Serial.printf("%s\n", GSMVari.SendMessageText);
        }

        if ((LoRaTxSlave.nextindex - LoRaTxSlave.ToBeSave) == -1) {
          LoRaTxSlave.ToBeSave++;
          LoRaTxSlave.ToBeSave =
              (LoRaTxSlave.ToBeSave >= TxLorahold) ? 0 : LoRaTxSlave.ToBeSave;
        }
        LoRaTxSlave.ContiunousSPIFailCount = 0;
        LoRaTxSlave.okRxdata++;
        LoRaTxSlave.nextindex++;
        LoRaTxSlave.nextindex =
            (LoRaTxSlave.nextindex >= TxLorahold) ? 0 : LoRaTxSlave.nextindex;

        LoRaTxSlave.spifailedCount = 0;

      } else {
        /**************** Pinting Data ****************/
        for (int i = 0; i < sizeof(ReciveData); i++) {

          Serial.print(ReciveData[i], HEX); // Print in hexadecimal format

          Serial.print(" "); // Add a space between values
        }
        // for (int i = 0; i <
        // sizeof(LoRaTxSlave.TxLoRaData[LoRaTxSlave.nextindex]); i++) {

        //   Serial.print(LoRaTxSlave.TxLoRaData[LoRaTxSlave.nextindex][i],
        //   HEX);  // Print in hexadecimal format

        //   Serial.print(" ");  // Add a space between values
        // }

        Serial.println();

        for (int i = 0; i < sizeof(LoRaTxSlave.Akl); i++) {

          Serial.print(LoRaTxSlave.Akl[i], HEX); // Print in hexadecimal format

          Serial.print(" "); // Add a space between values
        }
        Serial.println("\n");
        LoRaTxSlave.WrongRxdata++;
        LoRaTxSlave.spifailedCount++;
        LoRaTxSlave.ContiunousSPIFailCount++;
        if (LoRaTxSlave.ContiunousSPIFailCount > 20) {
          Serial.println(
              "\t\tEr: ContiunousSPIFail trigger. In shortly MCU will Reset");
          LoRaTxSlave.ResetMCU = true;
          detachInterrupt(digitalPinToInterrupt(Slave_Req));
        }
      }

      Serial.printf("OK =%lu,Wrong =%lu,nextindex =%u,ToBeSave = %u \n",
                    LoRaTxSlave.okRxdata, LoRaTxSlave.WrongRxdata,
                    LoRaTxSlave.nextindex, LoRaTxSlave.ToBeSave);
      // end
      // esp_task_wdt_reset();  //Watch dog timer Reset
      attachInterrupt(digitalPinToInterrupt(Slave_Req), Slave_message_req,
                      RISING);
      digitalWrite(busyPin, EspFree);
      xSemaphoreGive(MutexSPI);
    }
  }
}

void OTATask(void *pvParameters) {

  for (;;) {
    // Release MutexSPI
    xSemaphoreGive(MutexSPI);

    Serial.println("Lg Performing the OTA");
    initializeSerials(Serial, GSM_SERIAL);
    digitalWrite(GSMPowerpin, LOW); // resetting the gsm
    delay(1500);
    // delay(1500);//for old m66 module

    // Self-delete this task
    uint8_t DeviceType = 0;
    uint16_t DeviceID = 0; //>> Send SMS

    // OTAFuntionCode failcode;
    OTAUpdateStatus failcode;
    for (uint8_t ATm = 0; ATm < 15; ATm++) {
      Serial.println("GSM Turn OFF");
      atSend("AT+QPOWD=0\r\n", "NORMAL POWER DOWN", 1500, 1);
      delay(200);
      digitalWrite(GSMPowerpin, LOW); // resetting the gsm
      delay(1000);
      Serial.println("GSM Power ON");
      digitalWrite(GSMPowerpin, HIGH); // resetting the gsm
      delay(300);
      Serial.println("GSM Turning ON");
      digitalWrite(GSMRestpin, HIGH); // resetting the gsm
      delay(2300);
      digitalWrite(GSMRestpin, LOW);
      Serial.println("GSM Turn ON");
      delay(300);
      uint8_t OTAConfigArray[16] = {0};
      bool EndOTA = false;
      {
        char Messa[120] = "";
        Serial.println("Lg: Sending OTA Start Status Mess");
        GetRTCCurrentTime();
        sprintf(Messa, "AT+CMGS=\"%s\"\r\n", MasPhoneNo);
        if (atSend(Messa, ">", 1000, 1)) {
          sprintf(Messa,
                  " OTA Attempt %d START\nGWID %s\nTime %s\nRSSI %d dBm\n", ATm,
                  MqttdeviceId, TimeFormat.TimeStamp, GSMVari.RSSI);
          Serial.println(Messa);
          GSM_SERIAL.print(Messa);
          delay(100);
          atSend("0x1A", "OK", 1000, 1);
        }
      }

      failcode =
          initM66(ESPOTAVra.ConfigURLHold, strlen(ESPOTAVra.ConfigURLHold),
                  ESPOTAVra.ConfigfileSize, OTAConfigArray, &EndOTA,
                  &DeviceType, &DeviceID);

      {
        char Messa[200] = "";
        GetRTCCurrentTime();
        Serial.println("Lg: Sending OTA Start Status Mess");
        sprintf(Messa, "AT+CMGS=\"%s\"\r\n", MasPhoneNo);
        if (atSend(Messa, ">", 1000, 1)) {
          sprintf(Messa,
                  " OTA Attempt %d END\nAKL:%s\nGWID %s\nRunTime %lu min\nTime "
                  "%s\nRSSI %d dBm\n",
                  ATm, getOTAStatusString(failcode), MqttdeviceId,
                  (millis() / 60000), TimeFormat.TimeStamp, GSMVari.RSSI);
          Serial.println(Messa);
          GSM_SERIAL.print(Messa);
          delay(100);
          atSend("0x1A", "OK", 1000, 1);
        }
      }
      if (failcode == OTA_SC_Done) {
        if (EndOTA) {
          Serial.println("Lg: End OTA recived");
          uint8_t SelectedId = 0;
          ConfigDataOTA *pConfigDataOTA = (ConfigDataOTA *)OTAConfigArray;
          SelectedId = GetConfigSelecteID(pConfigDataOTA->DeviceID);

          Serial.printf("Lg: Config OTA Data\n DeviceID %u,FCrtl %u,RxMode "
                        "%u,CrC %lu,Size %lu\n",
                        pConfigDataOTA->DeviceID, pConfigDataOTA->FCrtl,
                        pConfigDataOTA->RxMode, pConfigDataOTA->CrC,
                        pConfigDataOTA->Size);
          configVra.ConfigData[SelectedId].IsOTA = 1;
          configVra.ConfigData[SelectedId].Status = 1;
          configVra.ConfigData[SelectedId].RxMode = pConfigDataOTA->RxMode;
          configVra.ConfigData[SelectedId].DeviceID = pConfigDataOTA->DeviceID;
          memcpy(configVra.ConfigData[SelectedId].ConfigDate, OTAConfigArray,
                 sizeof(OTAConfigArray));

          configVra.ConfigData[SelectedId].DataInit = 0;
          for (uint8_t i = 0; i < 16; i++) {
            configVra.ConfigData[SelectedId].DataInit +=
                configVra.ConfigData[SelectedId].ConfigDate[i];
          }
          configVra.ConfigData[SelectedId].DataInit +=
              configVra.ConfigData[SelectedId].IsOTA;
          configVra.ConfigData[SelectedId].DataInit +=
              configVra.ConfigData[SelectedId].RxMode;
          configVra.ConfigData[SelectedId].DataInit +=
              configVra.ConfigData[SelectedId].DeviceID;

          char path[50] = {0};
          sprintf(path, "/Config/%u.txt", SelectedId);
          Serial.printf("Lg: Writing In %s\n", path);
          if (!saveConfigDataBinary(&configVra.ConfigData[SelectedId], path)) {
            Serial.println("Wr: Failed Write Config/buffer");
          }

          configVra.UnSendToLoRa = 0;
          configVra.UnAkled = 0;
          for (uint16_t id = 0; id < ConfigBufferLength; id++) {

            if (configVra.ConfigData[id].Status == 1) {
              configVra.UnSendToLoRa++;
            } else if (configVra.ConfigData[id].Status == 2) {
              configVra.UnAkled++;
            }
          }

          Serial.printf(
              "Lg: configVra.UnSendToLoRa = %u, configVra.UnAkled = %u\n",
              configVra.UnSendToLoRa, configVra.UnAkled);

        } else {
          Serial.println("EndOTA is Setted");
        }
        SerialUART1.printf("try %d OTA done code %d\r\n", ATm, failcode);
        break;
      } else {
        SerialUART1.printf("try %d OTA fail code %d\r\n", ATm, failcode);
      }
    }

    if (DeviceType < 4) {
      DeviceID = (uint16_t)atoi(MqttdeviceId);
    }

    GetRTCCurrentTime();
    snprintf(GSMVari.SendMessageText, sizeof(GSMVari.SendMessageText),
             "\nOTAGWAKL %s\nDevice ID %u\nDevice type %u\nAKL %s,",
             TimeFormat.TimeStamp, DeviceID, DeviceType,
             getOTAStatusString(failcode));
    GSMVari.MessStarus = SendSTatus;
    Serial.printf("OTA GW AKL:- %s\n", GSMVari.SendMessageText);

    if (WriteFile(SD, "/SendMessageText.txt", GSMVari.SendMessageText)) {
      Serial.printf("Updated the OTA GW AK in SD card path %s",
                    "/SendMessageText.txt");
    }
    ESP.restart();

    // SerialUART1.printf("OTA fail code %d\r\n", failcode);

    digitalWrite(busyPin, EspFree); // Setting
    vTaskDelete(NULL);
  }
}

int RAKUARTDATAGEN(OTA_Pra_PACKET_TYPE_ CMD) {
  OTA_Pra_COMMAND_ otaStart;
  otaStart.sof = OTA_Pra_SOF;
  otaStart.packet_type = CMD;
  otaStart.data_len = 1;
  otaStart.cmd = OTA_Value_CMD_START;
  otaStart.crc = CalcCRC(&otaStart.cmd, 1);
  otaStart.eof = OTA_Pra_EOF;
  // send OTA START
  SerialUART1.write((uint8_t *)&otaStart, sizeof(OTA_Pra_COMMAND_));
  SerialUART1.write("\n");
  // Wait for data to be transmitted
  SerialUART1.flush();

  uint32_t TimeIn = millis();

  char Recv[10] = "";
  uint8_t i = 0;
  // Wait for data to be available
  while (!SerialUART1.available()) {
    if ((millis() - TimeIn) > 1000) {
      break;
    }
  }

  // Read bytes until the start marker is found

  while (SerialUART1.available()) {
    uint8_t b = SerialUART1.read();
    Recv[i] = (char)b;
    i++;
    if ((millis() - TimeIn) > 1200) {
      break;
    }
  }
  return strstr(Recv, "OK") ? 1 : 0;
}

void RAKTSDaccess(void *pvParameters) {

  for (;;) {
    // Wait for notification from ISR
    // Serial.println("\t\t<< In the RAKTSDaccess >>");
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY); // Wait for notification
    Serial.println("\t\t<< In the RAKTSDaccess >>");
    // Serial.println("W");
    // if (startOTAFlag) {
    // Serial.println("Q");
    detachInterrupt(digitalPinToInterrupt(OTAENDdeviceAvailablePin));
    detachInterrupt(digitalPinToInterrupt(Slave_Req));
    // Suspend other tasks
    vTaskSuspend(LoraSlaveAction_Task_H);
    vTaskSuspend(SendToServerGSM_Task_H);
    // ... Suspend other tasks as needed ...

    // Release Mutex
    // xSemaphoreGive(MutexSPI); // If you have a mutex to release

    // Perform OTA update
    Serial.print("\t\t OTA END device Available SD CS pin is set to low\n");
    digitalWrite(SDSSPin, LOW);

    //>> Init the  UART for R module
    initializeSerials(Serial, GSM_SERIAL);

    SwitchingUART(RxModule);
    RAKUARTDATAGEN(CMD_SPISTOP); //>> Sending the SPI stop
    uint8_t RxStopSPI = 0;
    uint32_t TimeIn = millis();

    while (digitalRead(OTAENDdeviceAvailablePin) ==
           HIGH) //>> Wait untill the T module using the SD card
    {

      if ((!RxStopSPI) &&
          ((millis() - TimeIn) > 1000)) //>> Sending the SPI stop for every 1sec
                                        // untill R module send the AKL
      {
        TimeIn = millis();
        digitalWrite(UART1_R_GPIO, HIGH);
        delay(50);
        digitalWrite(UART1_R_GPIO, LOW);
        delay(150);
        RAKUARTDATAGEN(CMD_SPISTOP);
      }
      if ((!RxStopSPI) && (SerialUART1.available())) //>> UART available
      {
        String data = SerialUART1.readString(); //>> Checking the Resp

        if (strstr(data.c_str(), "RxIsStoppedSPI") !=
            nullptr) { //>> verified then switching the debug UART pin
          RxStopSPI = 1;
          switchUART1Pins(3);
          delay(10);
        }
      }
      if (RxStopSPI) //>> printing the + to indicate the T module accessing the
                     // SD card
      {
        Serial.print("+");
        delay(1000);
      }
    }
    //>> SD card accessing done
    Serial.print("\n\t\t SD CS pin is set to High\n");
    digitalWrite(SDSSPin, HIGH);

    initializeSerials(Serial, GSM_SERIAL); //>> R module switching

    SwitchingUART(RxModule);

    TimeIn = millis();
    uint32_t TimeIn2 = millis();
    while (1) //>> waiting to on the R SPI
    {
      if ((millis() - TimeIn) > 10000) { //>> Time Out
        switchUART1Pins(3);
        delay(250);
        Serial.println("\t\tWr: RXSPI Start Failed UART send Time OUT\n");
        break;
      }
      if ((millis() - TimeIn2) > 1000) //>> Sending for every 1 sec
      {
        digitalWrite(UART1_R_GPIO, HIGH);
        delay(50);
        digitalWrite(UART1_R_GPIO, LOW);
        delay(150);
        RAKUARTDATAGEN(CMD_SPISTART);
      }
      if (SerialUART1.available()) { //>> Checking the Resp
        String data = SerialUART1.readString();
        if (strstr(data.c_str(), " ") != nullptr) {
          //>> Switching back to debug UART pin
          switchUART1Pins(3);
          delay(250);
          Serial.println("\t\tRxStartedSPI");
        }
      }
    }
    ESP.restart();

    // End the communication with the SD card
    SD.end();

    // End SPI communication
    SPI_1.end();

    SPI_1.begin(spiClk, spiMiso, spiMosi, SDSSPin);
    if (SD.begin(SDSSPin, SPI_1)) {
      Serial.println("Lg: SD begin Done");

    } else {
      Serial.println("\t\tEr: SD begin Failed");
    }
    delay(5);
    SPI.begin(spiClk, spiMiso, spiMosi, slaveSelectPin);

    // ... OTA update code ...

    attachInterrupt(digitalPinToInterrupt(OTAENDdeviceAvailablePin),
                    onOTAEndDeviceAvailable, RISING);
    attachInterrupt(digitalPinToInterrupt(Slave_Req), Slave_message_req,
                    RISING);
    // Recreate or resume tasks
    vTaskResume(LoraSlaveAction_Task_H);
    vTaskResume(SendToServerGSM_Task_H);

    // ... Resume other tasks as needed ...

    // Reset the flag
    //     startOTAFlag = false;
    // }
  }
}
