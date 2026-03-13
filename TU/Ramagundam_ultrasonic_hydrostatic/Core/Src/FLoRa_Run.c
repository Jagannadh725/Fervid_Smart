/*
 * FLoRa_Run.c
 *
 *  Created on: Mar 27, 2024
 *      Author: fervi
 */
#include "FLoRa_Run.h"
#include "PCF8523.h"
#include "Senser_interface.h"
#include "app_fatfs.h"
#include "fatfs_sd.h"
extern I2C_HandleTypeDef hi2c2;
// extern RTC_DateTypeDef;

//>> Local Function
static void copyTheDeviceVariable(DeviceParameters *DeviceVariablePtr);
static HAL_StatusTypeDef OTA_Write_cfg_to_flash(uint8_t *data,
                                                uint16_t datalength, bool IsItConfig);
static bool Send_DataByLora(uint8_t *Data, uint8_t size, uint8_t CAD_Value);

static bool LoRareceiveData(uint16_t DeivceID, FLoRa_RxTxPa *RxTxPa, uint8_t FCrtl, uint8_t CheckTC, I2C_HandleTypeDef *hi2c, RTC_HandleTypeDef *hrtc);

// static void LoRareceiveData(FLoRa_RxTxPa *RxTxPa);

static void PerformConfig(uint8_t *ConfigData);

static void printDeviceParameters(const DeviceParameters *params);
static void split8bitValue(uint8_t combined, uint8_t *upperValue,
                           uint8_t *lowerValue);
// static uint8_t combine4bitValues(uint8_t upperValue, uint8_t lowerValue);

static uint16_t DataInitCal(uint8_t *Data, uint8_t length);

static uint8_t IsValidAckTime(GFS_4_0_TU_AKL_Struct *ackTime);
static void SetMacPayloadTime(I2C_HandleTypeDef *hi2c, RTC_HandleTypeDef *hrtc,
                              GFS_2_0_TU_Mac_Struct *Mac_paylaod);
static bool IsValidPCFTime(PCF8523_Time *time);
static void UpdateInternalRTCTime(RTC_HandleTypeDef *hrtc,
                                  GFS_4_0_TU_AKL_Struct *aklTime);
static void UpdatePCF8523Time(I2C_HandleTypeDef *hi2c,
                              GFS_4_0_TU_AKL_Struct *aklTime);
static void SyncTimeSources(I2C_HandleTypeDef *hi2c, RTC_HandleTypeDef *hrtc,
                            GFS_4_0_TU_AKL_Struct *aklTime);
DRESULT SD_AppendFile(FIL *fp, const char *fileName, char *data,
                      uint16_t length);
static void UpdateDataTransferTrack();
void get_time(void);

//>> structures
FLoRa_RxTxPa RxTxPa = {0};
DeviceParameters DeviceParametersVra = {0};
FLoRa_RTC_BKPR_Holder RTC_BKPR = {0};
PCF8523_Time PCFTime = {0};
uint32_t DeciveactiveTime = 0;

uint8_t payLoad[32] = {0};

uint32_t TX_Timein = 0;

//
typedef struct
{
    char TimeStamp[25];
    char DateStamp[25];

} TimeStampPar;

//
FATFS fs;        // fil system
FIL fil;         // fil
FRESULT fresult; // result
UINT bw;         // fil read/write count

FATFS *pfs;
DWORD fre_clust;
uint32_t total, free_space;

// WakeUpcause
WakeupSource WakeUpcause = 0;
//
/*
 *  @Brief check TU Wakeup Reason
 *  @param Non
 *  @return non
 */
void Check_Wakeup_Source(void)
{

    // Check for external reset or software reset
    if (__HAL_RCC_GET_FLAG(RCC_FLAG_PINRST) || __HAL_RCC_GET_FLAG(RCC_FLAG_SFTRST))
    {

        WakeUpcause = WAKEUP_RESET; // Reset
    }

    // Check if the system was in standby mode
    if (__HAL_PWR_GET_FLAG(PWR_FLAG_SB) != RESET)
    {

        WakeUpcause = WAKEUP_STANDBY;

        // Check if wakeup was from RTC
        if (__HAL_PWR_GET_FLAG(PWR_FLAG_WUFI) == SET)
        {
            WakeUpcause = WAKEUP_RTC; // RTC wakeup
        }

        // Check if wakeup was from GPIO1
        if (__HAL_PWR_GET_FLAG(PWR_FLAG_WUF1) == SET)
        {
            WakeUpcause = WAKEUP_GPIO1; // wake-up from GPIO1
        }

        // Check if wakeup was from GPIO2
        if (__HAL_PWR_GET_FLAG(PWR_FLAG_WUF2) == SET)
        {
            WakeUpcause = WAKEUP_GPIO2; // wake-up from GPIO2
        }

        // Check if wakeup was from GPIO3
        if (__HAL_PWR_GET_FLAG(PWR_FLAG_WUF3) == SET)
        {
            WakeUpcause = WAKEUP_GPIO3; // wake-up from GPIO3
        }

        // Clear Standby and Wakeup flags
        __HAL_PWR_CLEAR_FLAG(PWR_FLAG_SB);
        __HAL_PWR_CLEAR_FLAG(PWR_FLAG_WU);

        // Disable all wakeup pins
        HAL_PWR_DisableWakeUpPin(PWR_WAKEUP_PIN1);
        HAL_PWR_DisableWakeUpPin(PWR_WAKEUP_PIN2);
        HAL_PWR_DisableWakeUpPin(PWR_WAKEUP_PIN3);

        // Clear all wakeup flags
        __HAL_PWR_CLEAR_FLAG(PWR_FLAG_WUF1);
        __HAL_PWR_CLEAR_FLAG(PWR_FLAG_WUF2);
        __HAL_PWR_CLEAR_FLAG(PWR_FLAG_WUF3);
    }
}
//
/*
 *  @Brief FLoRa_Setup
 *  @param Non
 *  @return non
 */
void FLoRa_Setup()

{
    printf("\n\t\t-- Ramagundam UltraPWM/Hydra ID %u --\n",DefaultDeviceID);
    Check_Wakeup_Source();
    // Print the log message based on the WhichOne value
    switch (WakeUpcause)
    {
    case WAKEUP_GPIO1:
        printf("\n\t--- Boot Cause is wake-up from GPIO1 ---\n\n");
        break;
    case WAKEUP_GPIO2:
        printf("\n\t--- Boot Cause is wake-up from GPIO2 ---\n\n");
        break;
    case WAKEUP_GPIO3:
        printf("\n\t--- Boot Cause is wake-up from GPIO3 ---\n\n");
        break;
    case WAKEUP_RTC:
        printf("\n\t--- Boot Cause is Standby RTC wake-up ---\n\n");
        break;
    case WAKEUP_RESET:
        printf("\n\t--- Boot Cause is Reset ---\n\n");
        break;
    case WAKEUP_STANDBY:
        printf("\n\t--- Boot Cause is Standby ---\n\n");
        break;
    default:
        printf("\n\t--- Boot Cause is Unknown or Nothing ---\n\n");
        break;
    }
    //    //>> Getting the Device Parameters
    PCF8523_Init(&hi2c2);
    FLoRa_GetRTC_BKPR(&RTC_BKPR);
    copyTheDeviceVariable(&DeviceParametersVra);

    RxTxPa.rxTimeout = DefaultRxTimeOut;

    FLoRa_Init();
    //>> Getting PayLoad From the Sensor Data
    printf("Lg:- FLoRa TU ID:%u->Getting Payload\n", DeviceParametersVra.DeviceId);
    Sensor_Read(payLoad,&DeviceParametersVra);

    //    memcpy(payLoad,DummyData,16);

    TX_Timein = HAL_GetTick();

    GFS_0_0_TU_Struct *APP_Ptr = (GFS_0_0_TU_Struct *)payLoad;
    APP_Ptr->DeviceID = DeviceParametersVra.DeviceId;
    APP_Ptr->Fcrtl = Fcrtl_TUPayloadAPI;
    APP_Ptr->Fport = 0;

    printf("Before encrypt APP:");
    for (uint8_t i = 0; i < 16; i++)
    {
        printf("%02X,", payLoad[i]);
    }
    printf("\n");

    //    printf("Lg:DeviceID:-%u,Fcrtl:-%u,Fport:-%u,Sensor1:-%u,Sensor2:-%u,Sensor3:-%u ,Sensor4:-%u,Sensor5:-%u,\n",APP_Ptr->DeviceID, APP_Ptr->Fcrtl, APP_Ptr->Fport, APP_Ptr->Sensor1,APP_Ptr->Sensor2, APP_Ptr->Sensor3, APP_Ptr->Sensor4,APP_Ptr->Sensor5);

    FLoRa_Encrypt16Bytes(DeviceParametersVra.APPKey[0], DeviceParametersVra.APPKey[1], DeviceParametersVra.APPKey[2], DeviceParametersVra.APPKey[3], payLoad);
    printf("After encrypt APP:");
    for (uint8_t i = 0; i < 16; i++)
    {
        printf("%02X,", payLoad[i]);
    }
    printf("\n");
    //>> MAC
    GFS_2_0_TU_Mac_Struct *MAC_Ptr = (GFS_2_0_TU_Mac_Struct *)&payLoad[16];
    MAC_Ptr->DeviceID = DeviceParametersVra.DeviceId;
    MAC_Ptr->Fcrt = Fcrtl_TUPayloadMAC;
    MAC_Ptr->Fport = 0;
    MAC_Ptr->APP_dataInT = DataInitCal(payLoad, 16);
    MAC_Ptr->Txcount = RTC_BKPR.TSD;
    MAC_Ptr->TxFcount = RTC_BKPR.GANV;

    MAC_Ptr->dataInit = DataInitCal(&payLoad[16], 14);
    printf("Before encrypt MAC:");
    for (uint8_t i = 16; i < 32; i++)
    {
        printf("%02X,", payLoad[i]);
    }
    printf("\n");

    FLoRa_Encrypt16Bytes(DeviceParametersVra.MACKey[0], DeviceParametersVra.MACKey[1], DeviceParametersVra.MACKey[2], DeviceParametersVra.MACKey[3], &payLoad[16]);

    printf("After encrypt MAC:");
    for (uint8_t i = 16; i < 32; i++)
    {
        printf("%02X,", payLoad[i]);
    }
    printf("\n");
    //>> Radio Init
    printf("Lg:- initializing Flora UP-Link\n");
    FLoRa_Init(); // Up-link

    FLoRa_ClearActiveStatus();
    //    Data_Write();
    //>>
    RTC_BKPR.TT++;
    //>>
    DeciveactiveTime = HAL_GetTick();
    //    DeviceParametersVra.TCGateway=1;
//    FLoRa_Enter_Standby_Mode(10, 0);
}

/*
 *  @Brief FLoRa_Run
 *  @param Non
 *  @return non
 */

void FLoRa_Run()
{

    uint8_t ReceivedData[32] = {0};
    uint8_t GW_AKL_Status = 0; // checking  gateway akl
    uint8_t TC_AKL_Status = 1; // checking  TC akl
                               //>> Checking the Timeout

    for (uint8_t NumTry = 0; NumTry < DeviceParametersVra.NumTry;NumTry++)
    {
        printf("Lg:- Send LoRa Data NumTry = %u\n", NumTry);

        if (Send_DataByLora(payLoad, 32, DeviceParametersVra.CAD_Value))
        {
            RTC_BKPR.TSD++;

            if (!GW_AKL_Status)
            {
                FLoRa_AKT_Init(); // Down-link
                printf("\t\t--- Waiting to receive GW AKL ---\n");
                //>> Receiving the LoRa AKL form the gateway
                if (LoRareceiveData(DeviceParametersVra.DeviceId, &RxTxPa, Fcrtl_TUPayloadAKL , 0, &hi2c2, &hrtc))
                {
                    RTC_BKPR.GAV++;
                    GW_AKL_Status = 1;
                    //>> check it is a Config data
                    if (RxTxPa.rxSize == 32)
                    {
                        memcpy(ReceivedData, RxTxPa.rxBuffer, 32);
                        if (DataInitCal(ReceivedData, 32))
                        { // checking if we got the OTA config
                            GFS_2_0_TU_Mac_Struct *MAC_Ptr = (GFS_2_0_TU_Mac_Struct *)&ReceivedData[16];
                            if ((MAC_Ptr->DeviceID == DeviceParametersVra.DeviceId) &&
                                (MAC_Ptr->Fcrt == Fcrtl_TUOTAConfigMACAKL))
                            {
                                printf("\t\t Received the OTA config from the GW\n");
                                PerformConfig(ReceivedData);
                            }
                        }
                    }
                    printf("\t\tLg:- GW AKL Verified\n");
                }
                else
                {
                    RTC_BKPR.GANV++;
                    printf(
                        "\t\t###WR: GW AKL failed ###\n");
                }
            }
            else
            {
                printf("Lg: GW AKL verified in last iteration\n");
            }
            //										>> Received the LoRa AKL form the TC

            if (DeviceParametersVra.TCGateway)
            {
                printf("Lg: TC Is enable\n");
                if (!TC_AKL_Status)
                {
                    printf("Lg:- Changing to Up-link Waiting For the AKL form the TC\n");
                    //>> Receiving the LoRa AKL form the TC
                    FLoRa_Init(); // Up-link
                    printf("\t\t--- Waiting to receive TC AKL ---\n");
                    if (LoRareceiveData(DeviceParametersVra.DeviceId, &RxTxPa,Fcrtl_TCAKL, 1, &hi2c2, &hrtc))
                    {
                        TC_AKL_Status = 1;
                        RTC_BKPR.TCAV++;
                        printf("\t\tLg:- TC AKL Verified\n");
                        if (GW_AKL_Status)
                        {
                            printf("Lg: GW/TC AKL verified Now In the sleeping process\n");
                            //>> Is there any config
                            PerformConfig(ReceivedData);
                            //>> Going To Sleep

                            FLoRa_SetRTC_BKPR(&RTC_BKPR);
                            UpdateDataTransferTrack();
                            FLoRa_Enter_Standby_Mode(DeviceParametersVra.SleepTime, 0);
                        }
                        else
                        {
                            printf("Lg TC AKL Verified but GW AKl is not\n");
                        }
                    }
                    else
                    {
                        RTC_BKPR.TCANV++;
                        printf(
                            "\t\t###WR: TC AKL Fail ###\n");
                    }
                }
                else
                {
                    printf("Lg: TC AKL verified in the last iteration\n");
                }
            }
            else if (GW_AKL_Status)
            {
                printf("Lg: GW AKL Verified Going TO Sleep\n");
                //>> Is there any config
                PerformConfig(ReceivedData);
                //>> Going To Sleep

                FLoRa_SetRTC_BKPR(&RTC_BKPR);
                UpdateDataTransferTrack();
                FLoRa_Enter_Standby_Mode(DeviceParametersVra.SleepTime, 0);
            }
        }
        else
        {
            RTC_BKPR.TSF++;
            printf("\t\t###WR: Fail To Send the LoRa ###\n");
        }
    }
    printf("\t\t###WR: Failed to Send Payload ###\n");
    FLoRa_SetRTC_BKPR(&RTC_BKPR);
//    UpdateDataTransferTrack();
    PerformConfig(ReceivedData);
    //>> Going To Sleep
    FLoRa_Enter_Standby_Mode(DeviceParametersVra.SleepTime, 0);
}


/*
 *  @Brief print the DeviceParameters
 *  @param const pointer DeviceParameters
 *  @return non
 */
static void printDeviceParameters(const DeviceParameters *params)
{
    printf("Lg:- FlashIdentifier: %lu\n", params->FlashIdentifier);

    printf("APPKey: ");
    for (int i = 0; i < 4; i++)
    {
        printf("%lu ", params->APPKey[i]);
    }
    printf("\n");

    printf("MACKey: ");
    for (int i = 0; i < 4; i++)
    {
        printf("%lu ", params->MACKey[i]);
    }
    printf("\n");

    printf("RxTimeOut: %u\n", params->RxTimeOut);
    printf("SleepTime: %u\n", params->SleepTime);
    printf("DeviceId: %u\n", params->DeviceId);
    printf("DeciveactiveTimeout: %u\n", params->DeciveactiveTimeout);
    printf("NumTry: %u\n", params->NumTry);
    printf("CAD_Value: %u\n", params->CAD_Value);
    printf("Radio_UplinkConfigID: %u\n", params->Radio_UplinkConfigID);
    printf("Radio_DownlinkConfigID: %u\n", params->Radio_DownlinkConfigID);
    printf("TCGateway: %u\n", params->TCGateway);
    printf("DeviceType: %u\n", params->DeviceType);
    printf("WakeupPinConfig: %u\n", params->WakeupPinConfig);
}
/*
 *  @Brief Received the LoRa Data
 *  @param 32 bytes config
 *  @return bool
 */
static void PerformConfig(uint8_t *ConfigData)
{
    if (DataInitCal(ConfigData, 32))
    {
        printf("\t--- In the PerformConfig ---\n");
        uint8_t ConfigBuffer[32] = {0};
        memcpy(ConfigBuffer, ConfigData, 16);

        GFS_2_0_TU_Mac_Struct *MAC_Ptr = (GFS_2_0_TU_Mac_Struct *)&ConfigData[16];
        if ((MAC_Ptr->DeviceID == DeviceParametersVra.DeviceId) &&
            (MAC_Ptr->Fcrt == Fcrtl_TUOTAConfigMACAKL))
        {
            printf("Lg: Processing the OTA config\n");
            FLoRa_Decrypt16Bytes(DeviceParametersVra.MACKey[0],
                                 DeviceParametersVra.MACKey[1], DeviceParametersVra.MACKey[2],
                                 DeviceParametersVra.MACKey[3], ConfigBuffer);
            GFS_9_0_TU_OTA_Config *TU_ConfigPtr = (GFS_9_0_TU_OTA_Config *)&ConfigBuffer;
            if ((TU_ConfigPtr->DeviceID == DeviceParametersVra.DeviceId) && (TU_ConfigPtr->datainit == DataInitCal(ConfigBuffer, 14)))
            {
                printf("Lg:- Received OTA Intimated Command\n");
                OTA_Pra_GNRL_CFG_ *cfg_holdPr = (OTA_Pra_GNRL_CFG_ *)(CONFIG_FLASH_ADDR);
                OTA_Pra_GNRL_CFG_ cfg;
                memcpy(&cfg, cfg_holdPr, sizeof(OTA_Pra_GNRL_CFG_));
                cfg.reboot_cause = OTA_REQUEST;
                if (OTA_Write_cfg_to_flash((uint8_t *)&cfg,
                                           sizeof(OTA_Pra_GNRL_CFG_), 1) != HAL_OK)
                {
                    printf("\t\t### Config_Write error ###\n");
                }
                else
                {
                    //>> Going to Boot-loader
                    printf("Lg:- OTA Request Verified Rebooting!!!\n");
                    HAL_NVIC_SystemReset();
                }
            }
            else
            {
                printf("\t\t### DeviceID(Rec %u,Exp %u)/Datainit(Rec %u,Cal %u) not matched  ###\n,",
                       TU_ConfigPtr->DeviceID, DeviceParametersVra.DeviceId, TU_ConfigPtr->datainit, DataInitCal(ConfigBuffer, 14));
            }
        }
        else
        {
            printf("Lg: Processing the config and Sending the Config 32 bytes ConfigAKL to GW\n");

            FLoRa_Decrypt16Bytes(DeviceParametersVra.APPKey[0],
                                 DeviceParametersVra.APPKey[1], DeviceParametersVra.APPKey[2],
                                 DeviceParametersVra.APPKey[3], ConfigBuffer);

            GFS_7_0_TU_Config *TU_ConfigPtr = (GFS_7_0_TU_Config *)&ConfigBuffer;
            //>> Cal Datainit of the Config
            uint16_t CalDataInit = DataInitCal(ConfigBuffer, 14);
            uint8_t PerformStatus  = ConfigPerformInit;
            if ((CalDataInit) && (CalDataInit == TU_ConfigPtr->DataInit))
            {
                if (TU_ConfigPtr->DeviceId == DeviceParametersVra.DeviceId)
                {
                    if (TU_ConfigPtr->Fcrtl == Fcrtl_TUConfig )
                    {
                        if (TU_ConfigPtr->Fport == 0)
                        {
                            RTC_BKPR.CV++;
                            printf("\t\t--- Received Config is verified ---\n");
                            DeviceParametersVra.data1 = TU_ConfigPtr->data1;
                            DeviceParametersVra.data2 = TU_ConfigPtr->data2;
                            //<-------------------------------------------------------------->
                            //						DeviceParametersVra.RxTimeOut = TU_ConfigPtr->RxTimeOut;
                            //						DeviceParametersVra.DeciveactiveTimeout =TU_ConfigPtr->DeciveactiveTimeout;
                            //<------------------------------------------------------------>
                            DeviceParametersVra.SleepTime = TU_ConfigPtr->SleepTime;

                            DeviceParametersVra.WakeupPinConfig =
                                TU_ConfigPtr->WakeupPinConfig;
                            DeviceParametersVra.TCGateway = TU_ConfigPtr->TCGateway;
                            DeviceParametersVra.DeviceType = DefaultDeviceType;

                            split8bitValue(TU_ConfigPtr->NumTry_CAD_Value,
                                           &DeviceParametersVra.NumTry,
                                           &DeviceParametersVra.CAD_Value);

                            split8bitValue(
                                TU_ConfigPtr->Radio_UplinkConfigID_Radio_DownlinkConfigID,
                                &DeviceParametersVra.Radio_UplinkConfigID,
                                &DeviceParametersVra.Radio_DownlinkConfigID);

                            printDeviceParameters(&DeviceParametersVra);

                            if (OTA_Write_cfg_to_flash(
                                    (uint8_t *)(&DeviceParametersVra),
                                    sizeof(DeviceParameters), 0) != HAL_OK)
                            {
                                printf("Lg: Device Parameters Flash write error\n");
                                PerformStatus  = ConfigPerformFlashwriteFail;
                            }
                            else
                            {
                                printf("Lg: Device Parameters Flash write Done\n");

                                RTC_BKPR.CAS++;
                                PerformStatus  = ConfigPerformDone;
                            }
                        }
                        else
                        {
                        	PerformStatus  = ConfigPerformFportFail;
                            RTC_BKPR.CNV++;
                            printf(
                                "\t\t###WR: Fport is not verified Fport = 0, Received Fport %u ###\n",
                                TU_ConfigPtr->Fport);
                        }
                    }
                    else
                    {
                    	PerformStatus  = ConfigPerformFcrtFail;
                        RTC_BKPR.CNV++;
                        printf(
                            "\t\t###WR: FCrtl is not verified FCrtl %u, Received FCrtl %u ###\n",
							Fcrtl_TUConfig, TU_ConfigPtr->Fcrtl);
                    }
                }
                else
                {
                	PerformStatus  = ConfigPerformIDFail;
                    RTC_BKPR.CNV++;
                    printf(
                        "\t\t###WR: Device ID is not verified Device ID %u, Received Device ID %u ###\n",
                        DeviceParametersVra.DeviceId, TU_ConfigPtr->DeviceId);
                }
            }
            else
            {
            	PerformStatus  = ConfigPerformDataInitFail;
                RTC_BKPR.CNV++;
                printf(
                    "\t\t###WR: Data Init is not verified Cal Data Init %u, Received Data Init %u ###\n",
                    CalDataInit, TU_ConfigPtr->DataInit);
            }

            // Sending the TU config AKL to the GW

            FLoRa_Encrypt16Bytes(DeviceParametersVra.APPKey[0],
                                                                DeviceParametersVra.APPKey[1],
                                                                DeviceParametersVra.APPKey[2],
                                                                DeviceParametersVra.APPKey[3], ConfigBuffer);

            GFS_19_0_TU_COnfigAKLMac_Struct *MAC_Ptr1 = (GFS_19_0_TU_COnfigAKLMac_Struct *)&ConfigBuffer[16];

            MAC_Ptr1->DeviceID = DeviceParametersVra.DeviceId;
            MAC_Ptr1->Fcrt = Fcrtl_TUconfigAklMAC;
            MAC_Ptr1->Fport = 0;
            MAC_Ptr1->APP_dataInT = DataInitCal(ConfigBuffer, 16);
            MAC_Ptr1->Txcount = RTC_BKPR.TSD;
            MAC_Ptr1->TxFcount = RTC_BKPR.GANV;

//            SetMacPayloadTime(&hi2c2, &hrtc, MAC_Ptr1);
            MAC_Ptr1->ConfigStatus = PerformStatus;
            MAC_Ptr1->dataInit = DataInitCal(&ConfigBuffer[16], 14);
            FLoRa_Encrypt16Bytes(DeviceParametersVra.MACKey[0],
                                 DeviceParametersVra.MACKey[1], DeviceParametersVra.MACKey[2],
                                 DeviceParametersVra.MACKey[3], &ConfigBuffer[16]);
            printf("Lg: Sending Config AKL to the GW\n");
            FLoRa_Init();
            if (Send_DataByLora(ConfigBuffer, 32, DeviceParametersVra.CAD_Value))
            {
                printf("\t\t>>Sent ConfigData&MAC_payLoad<<\n");
            }
            else
            {
                printf("\t\tWR:###not Sent ConfigData&MAC_payLoad###\n");
            }
        }
    }
}

/*
 *  @Brief Received the LoRa Data
 *  @param DeivceID, FloRa_RxTxPa pointer and FCrtl
 *  @return bool
 */
static bool LoRareceiveData(uint16_t DeivceID, FLoRa_RxTxPa *RxTxPa,
                            uint8_t FCrtl, uint8_t CheckTC, I2C_HandleTypeDef *hi2c,
                            RTC_HandleTypeDef *hrtc)
{


    uint8_t LoopCondition = 1, Rtn = 0;
    uint32_t TimeIn = HAL_GetTick();
    uint16_t AddTimeOut = CheckTC ? 10000 : 0;
    FLoRa_Rx(RxTxPa);
    printf("\t\t--- TU in Rx mode ---\n");
    while (LoopCondition)
    {
        //>> Loop Time Out
        if ((HAL_GetTick() - TimeIn) > (AddTimeOut + 5000))
        {
            printf("\t\t### LoRareceiveData Time Out ###\n");
            LoopCondition = false;
            Rtn = 0;
        }
        //>>
        switch (FLoRa_GetActiveStatus())
        {
        case Status_RxDone: //>> RX Done
            FLoRa_ClearActiveStatus();
            printf("\t>>RxDone<<\n");
            PacketStatus_t packetStatus = {0};
            FLoRa_GetRxPayload(RxTxPa, &packetStatus);
            printf("Lg:- Data Received  Rssi = %u SNR = %u\n\n",
                   packetStatus.Params.LoRa.RssiPkt,
                   packetStatus.Params.LoRa.SnrPkt);

            switch (CheckTC)
            {
            case 0: //>> Form the Gateway
                printf("Lg: Received AKl from the GW");
                if (RxTxPa->rxSize == 16)
                { // AKL
                    printf("Lg: Received 16 bytes\n");
                    FLoRa_Decrypt16Bytes(DeviceParametersVra.MACKey[0],
                                         DeviceParametersVra.MACKey[1],
                                         DeviceParametersVra.MACKey[2],
                                         DeviceParametersVra.MACKey[3], RxTxPa->rxBuffer);

                    GFS_4_0_TU_AKL_Struct *Akl_Struct_pr =
                        (GFS_4_0_TU_AKL_Struct *)&RxTxPa->rxBuffer;
                    uint16_t CalDataInit = DataInitCal(RxTxPa->rxBuffer, 14);

                    if (CalDataInit == Akl_Struct_pr->DataInit)
                    {
                        if (Akl_Struct_pr->DeviceID == DeivceID)
                        {
                            if (FCrtl == Akl_Struct_pr->Fcrt)
                            {
                                if (Akl_Struct_pr->dataInTBool)
                                {
                                    printf("Lg:- GW AKL isVerified\n");

                                    //>> verify AKl TIme

                                    //                                    SyncTimeSources(hi2c, hrtc, Akl_Struct_pr);

                                    Rtn = 1;
                                    LoopCondition = 0;
                                    break;
                                }
                                else
                                {
                                    printf(
                                        "\t\t###WR: GW AKL dataInTBool  is not verified ###\n");
                                }
                            }
                            else
                            {
                                printf(
                                    "\t\t###WR: GW AKL Received FCrtl %u,Expected FCrtl %u  is not verified ###\n",
                                    Akl_Struct_pr->Fcrt, FCrtl);
                            }
                        }
                        else
                        {
                            printf(
                                "\t\t###WR: GW AKL DeviceID %u is not match to %u ###\n",
                                Akl_Struct_pr->DeviceID, DeivceID);
                        }
                    }
                    else
                    {
                        printf(
                            "\t\t### GW AKL DataInit not match  Received %u Cal %u ###\n",
                            Akl_Struct_pr->DataInit, CalDataInit);
                    }
                }
                else if ((RxTxPa->rxSize == 32))
                { // Config+AKL
                    printf("Lg: Received 32 bytes from gateway\n");
                    //					printf("Lg: Received 32 bytes from TC\n");
                    FLoRa_Decrypt16Bytes(DeviceParametersVra.MACKey[0],
                                         DeviceParametersVra.MACKey[1],
                                         DeviceParametersVra.MACKey[2],
                                         DeviceParametersVra.MACKey[3],
                                         &RxTxPa->rxBuffer[16]);
                    GFS_4_0_TU_AKL_Struct *Akl_Struct_pr =
                        (GFS_4_0_TU_AKL_Struct *)&RxTxPa->rxBuffer[16];
                    uint16_t CalDataInit = DataInitCal(&RxTxPa->rxBuffer[16], 14);
                    if (CalDataInit == Akl_Struct_pr->DataInit)
                    {
                        if (Akl_Struct_pr->DeviceID == DeivceID)
                        {
                            if ((Fcrtl_TUOTAConfigMACAKL == Akl_Struct_pr->Fcrt) || (Fcrtl_TUConfigMACAKL == Akl_Struct_pr->Fcrt))
                            {
                                if (Akl_Struct_pr->dataInTBool)
                                {
                                    printf("Lg:- GW AKL is Verified\n");
                                }
                                else
                                {
                                    printf("Lg:- GW AKL is not Verified\n");
                                }

                                printf("Lg:- Received GW Config Loop is Breaking\n");
                                SyncTimeSources(hi2c, hrtc, Akl_Struct_pr);
                                Rtn = 1;
                                LoopCondition = 0;
                                break;
                            }
                            else
                            {
                                printf("\t\t###WR: GW AKL Received FCrtl %u,Expected FCrtl %u  is not verified ###\n", Akl_Struct_pr->Fcrt, Fcrtl_TUOTAConfigMACAKL);
                            }
                        }
                        else
                        {
                            printf("\t\t###WR: GW AKL DeviceID %u is not match to %u ###\n",Akl_Struct_pr->DeviceID, DeivceID);
                        }
                    }
                    else
                    {
                        printf("\t\t###WR: GW AKL DataInit not match  Received %u Cal %u ###\n",Akl_Struct_pr->DataInit, CalDataInit);
                    }
                }
                else
                {
                    printf("\t\t###WR: GW AKL Received Payload Is not 16/32 it is %u ###\n",RxTxPa->rxSize);
                }

                break;

            case 1: // TC
                printf("Lg: Received AKl from the TC");

                if ((RxTxPa->rxSize == 32))
                { // AKL+MAC
                    printf("Lg: Received 32 bytes\n");
                    uint16_t CalDataInit = 0;
                    FLoRa_Decrypt16Bytes(DeviceParametersVra.MACKey[0],
                                         DeviceParametersVra.MACKey[1],
                                         DeviceParametersVra.MACKey[2],
                                         DeviceParametersVra.MACKey[3],
                                         &RxTxPa->rxBuffer[16]);
                    GFS_2_0_TU_Mac_Struct *FLoRa_MAC_ptr =
                        (GFS_2_0_TU_Mac_Struct *)&RxTxPa->rxBuffer[16];
                    printf("Lg:- TC Device Id:%u\n", FLoRa_MAC_ptr->DeviceID);
                    CalDataInit = DataInitCal(&RxTxPa->rxBuffer[16], 14);
                    if (CalDataInit == FLoRa_MAC_ptr->dataInit)
                    {

                        FLoRa_Decrypt16Bytes(DeviceParametersVra.APPKey[0],
                                             DeviceParametersVra.APPKey[1],
                                             DeviceParametersVra.APPKey[2],
                                             DeviceParametersVra.APPKey[3],
                                             RxTxPa->rxBuffer);

                        GFS_4_0_TU_AKL_Struct *Akl_Struct_pr =
                            (GFS_4_0_TU_AKL_Struct *)&RxTxPa->rxBuffer;
                        CalDataInit = DataInitCal(RxTxPa->rxBuffer, 14);
                        if (CalDataInit == Akl_Struct_pr->DataInit)
                        {
                            if (Akl_Struct_pr->DeviceID == DeivceID)
                            {
                                //                                printf("LG: DeviceID %u is verified \n",
                                //                                       Akl_Struct_pr->DeviceID);
                                if (FCrtl == Akl_Struct_pr->Fcrt)
                                {
                                    if (Akl_Struct_pr->dataInTBool)
                                    {
                                        printf("\t\t--- TC AKL dataInTBool  is verified ---\n");
                                        Rtn = 1;
                                        LoopCondition = 0;

                                        break;
                                    }
                                    else
                                    {
                                        printf("\t\t###WR: TC AKL dataInTBool  is not verified ###\n");
                                    }
                                }
                                else
                                {
                                    printf("\t\t###WR: TC AKL Received FCrtl %u,Expected FCrtl %u  is not verified ###\n",Akl_Struct_pr->Fcrt, FCrtl);
                                }
                            }
                            else
                            {
                                printf("\t\t###WR: TC AKL DeviceID %u is not match to %u ###\n", Akl_Struct_pr->DeviceID, DeivceID);
                            }
                        }
                        else
                        {
                            printf("\t\t###WR: TC AKL DataInit not match  Received %u Cal %u ###\n",Akl_Struct_pr->DataInit, CalDataInit);
                        }
                    }
                    else
                    {
                        printf("\t\t###WR: TC AKL MAC_DataInit not match  Received %u Cal %u ###\n", FLoRa_MAC_ptr->dataInit, CalDataInit);
                    }
                }
                else
                {
                    printf("\t\t###WR: TC AKL Received Payload Is not 32 it is %u ###\n",RxTxPa->rxSize);
                }
                break;
            default:
                break;
            }

            FLoRa_Rx(RxTxPa);

            break;
        case Status_RxTimeOut: //>> Rx Timeout
            FLoRa_ClearActiveStatus();
            printf("\t>>RxTimeOut<<\n\n");
            FLoRa_Rx(RxTxPa);
            break;
        case Status_RxError: //>> Rx Error
            FLoRa_ClearActiveStatus();
            printf("\t>>RxError<<\n\n");
            FLoRa_Rx(RxTxPa);
            break;
        default:
            break;
        }
    }

    return Rtn;
}

/*
 *  @Brief calculate the Datainit
 *  @param Data array pointer length is 16 bytes
 *  @return Sum of first 14 bytes
 */
static uint16_t DataInitCal(uint8_t *Data, uint8_t length)
{
    uint16_t Rtn = 0;
    for (uint8_t id = 0; id < length; id++)
    {
        Rtn += Data[id];
    }
    return Rtn;
}
/*
 *  @Brief Send the LoRa Data
 *  @param Data pointer, its length and CAD_Value
 *  @return bool
 */
static bool Send_DataByLora(uint8_t *Data, uint8_t size, uint8_t CAD_Value)
{
    printf("\t\t--- Sending the Data through LoRa ---\n");
    uint8_t LoopCondition = 1, CAD_ClearCount = 0, Rtn = 0;
    uint32_t TimeIn = HAL_GetTick();
    FLoRa_Init();
    FLoRA_CAD();

    while (LoopCondition)
    {
        //>> Loop Time Out
        if ((HAL_GetTick() - TimeIn) > 30000)
        {
            LoopCondition = false;
            Rtn = 0;
        }
        //>> LoRa Event Operation switch case
        switch (FLoRa_GetActiveStatus())
        {
        case Status_CAD_Detected:
            FLoRa_ClearActiveStatus();
            //			printf(">>CAD_Detected<<\n");
            CAD_ClearCount = 0;
            uint32_t rnd = 0;

            rnd = SUBGRF_GetRandom();
            rnd = rnd >> 22; // [0, 1023] ms

            printf("Lg: Channel is Busy Rnd Halt = %lu\n", rnd);

            if (rnd <= 1023)
            {
                HAL_Delay(rnd);
            }

            FLoRA_CAD();

            break;
        case Status_CAD_Clear:
            FLoRa_ClearActiveStatus();
            CAD_ClearCount++;
            if (CAD_ClearCount >= CAD_Value)
            {
                printf("Lg: next TX CAD Count = %u\n", CAD_ClearCount);
                CAD_ClearCount = 0;
                FLoRa_Tx(Data, size);
            }
            else
            {
                printf("Lg: next CAD CAD Count = %u\n", CAD_ClearCount);
                FLoRA_CAD();
            }
            break;
        case Status_TxDone:
            FLoRa_ClearActiveStatus();

            printf("\t>>TxDone<<\n");

            LoopCondition = false;
            Rtn = 1;
            break;
        case Status_TxTimeOut:
            FLoRa_ClearActiveStatus();

            printf("\t>>TxTimeOut<<\n");

            FLoRA_CAD();
            break;
        default:
            break;
        }
    }
    printf("Lg: =>Done\n");
    return Rtn;
}
/*
 *  @Brief Copies device configuration from flash memory to a DeviceParameters structure and updates with defaults if necessary.
 *  @param DeviceVariablePtr Pointer to a DeviceParameters structure where the flash configuration will be copied.
 *  @return void
 */
static void copyTheDeviceVariable(DeviceParameters *DeviceVariablePtr)
{
    //  OTA_Pra_GNRL_CFG_ *cfg_flash   = (OTA_Pra_GNRL_CFG_*) (CONFIG_FLASH_ADDR);
    DeviceParameters *DataPar_flashptr = (DeviceParameters *)(DataParFLASH_BASE);
    //	printf("FLASH IDENTIFIERS = %lu \n", DataPar_flashptr->FlashIdentifier);
    //	printf("DivecePraFlashIdentifier = %lu\n",(uint32_t) DivecePraFlashIdentifier);

    if (DataPar_flashptr->FlashIdentifier != (uint32_t)DivecePraFlashIdentifier)
    {
        printf("Wr: DivecePraFlashIdentifier not Verified Setting the \n");
        memcpy(DeviceVariablePtr, DataPar_flashptr, sizeof(DeviceParameters));
        DeviceVariablePtr->FlashIdentifier =
            (uint32_t)DivecePraFlashIdentifier;

        DeviceVariablePtr->APPKey[0] = Appskey0;
        DeviceVariablePtr->APPKey[1] = Appskey1;
        DeviceVariablePtr->APPKey[2] = Appskey2;
        DeviceVariablePtr->APPKey[3] = Appskey3;

        DeviceVariablePtr->MACKey[0] = Ntwskey0;
        DeviceVariablePtr->MACKey[1] = Ntwskey1;
        DeviceVariablePtr->MACKey[2] = Ntwskey2;
        DeviceVariablePtr->MACKey[3] = Ntwskey3;

        DeviceVariablePtr->Radio_DownlinkConfigID =
            DefaultRadio_DownlinkConfigID;
        DeviceVariablePtr->Radio_UplinkConfigID = DefaultRadio_UplinkConfigID;
        DeviceVariablePtr->WakeupPinConfig = DefaultWakeupPinConfig;
        DeviceVariablePtr->TCGateway = DefaultTCGateway;
        DeviceVariablePtr->CAD_Value = DefaultCAD_Value;
        DeviceVariablePtr->NumTry = DefaultNumTry;
        DeviceVariablePtr->RxTimeOut = DefaultRxTimeOut;
        DeviceVariablePtr->SleepTime = DefaultSleepTime;
        DeviceVariablePtr->DeciveactiveTimeout = DefaultDeciveactiveTimeout;
        DeviceVariablePtr->DeviceType = DefaultDeviceType;
        DeviceVariablePtr->DeviceId = DefaultDeviceID;
        DeviceVariablePtr->data1 = DefaultData1;
        DeviceVariablePtr->data2 = DefaultData2;

        if (OTA_Write_cfg_to_flash((uint8_t *)DeviceVariablePtr,
                                   sizeof(DeviceParameters), 0) != HAL_OK)
        {
            printf("/t/t###Device Parameters error###\n");
        }
        else
        {
            printf("Device Parameters Done\n");
        }
    }
    else
    {
        printf("Lg:- Copying the Device Parameters\n");
        DeviceVariablePtr->FlashIdentifier = DataPar_flashptr->FlashIdentifier;
        // Assign APPKey values
        DeviceVariablePtr->APPKey[0] = DataPar_flashptr->APPKey[0];
        DeviceVariablePtr->APPKey[1] = DataPar_flashptr->APPKey[1];
        DeviceVariablePtr->APPKey[2] = DataPar_flashptr->APPKey[2];
        DeviceVariablePtr->APPKey[3] = DataPar_flashptr->APPKey[3];

        // Assign MACKey values
        DeviceVariablePtr->MACKey[0] = DataPar_flashptr->MACKey[0];
        DeviceVariablePtr->MACKey[1] = DataPar_flashptr->MACKey[1];
        DeviceVariablePtr->MACKey[2] = DataPar_flashptr->MACKey[2];
        DeviceVariablePtr->MACKey[3] = DataPar_flashptr->MACKey[3];

        // Assign other configuration values
        DeviceVariablePtr->Radio_DownlinkConfigID =
            DataPar_flashptr->Radio_DownlinkConfigID;
        DeviceVariablePtr->Radio_UplinkConfigID =
            DataPar_flashptr->Radio_UplinkConfigID;
        DeviceVariablePtr->WakeupPinConfig = DataPar_flashptr->WakeupPinConfig;
        DeviceVariablePtr->TCGateway = DataPar_flashptr->TCGateway;
        DeviceVariablePtr->CAD_Value = DataPar_flashptr->CAD_Value;
        DeviceVariablePtr->NumTry = DataPar_flashptr->NumTry;
        DeviceVariablePtr->RxTimeOut = DataPar_flashptr->RxTimeOut;
        DeviceVariablePtr->SleepTime = DataPar_flashptr->SleepTime;
        DeviceVariablePtr->DeciveactiveTimeout =
            DataPar_flashptr->DeciveactiveTimeout;
        DeviceVariablePtr->DeviceType = DataPar_flashptr->DeviceType;
        DeviceVariablePtr->DeviceId = DataPar_flashptr->DeviceId;
        DeviceVariablePtr->data1 = DataPar_flashptr->data1;
        DeviceVariablePtr->data2 = DataPar_flashptr->data1;
    }
}
/*
 *  @Brief Writes device configuration data to flash memory, either configuration data or device parameters.
 *  @param data Pointer to the data to be written to flash.
 *  @param datalength Length of the data to be written.
 *  @param IsItConfig Indicates whether the data to be written is configuration data (true) or device parameters (false).
 *  @return HAL_StatusTypeDef Status of the flash write operation.
 */
static HAL_StatusTypeDef OTA_Write_cfg_to_flash(uint8_t *data,
                                                uint16_t datalength, bool IsItConfig)
{
    HAL_StatusTypeDef ret;
    uint32_t address = 0; // Set the starting flash address for configuration data

    do
    {
        if (data == NULL)
        {
            ret = HAL_ERROR;

            break;
        }

        ret = HAL_FLASH_Unlock();
        if (ret != HAL_OK)
        {

            break;
        }

        // Erase the Flash
        FLASH_EraseInitTypeDef EraseInitStruct;
        uint32_t PageError;
        EraseInitStruct.TypeErase = FLASH_TYPEERASE_PAGES;
        if (IsItConfig)
        {

            EraseInitStruct.Page = ConfigStartPg;
            EraseInitStruct.NbPages = ConfigNbPg;
            address = CONFIG_FLASH_ADDR;
            printf("Configuration\n");
        }
        else
        {

            EraseInitStruct.Page = DataParStartPg;
            EraseInitStruct.NbPages = DataParNbPg;
            address = DataParFLASH_BASE;
            printf("Device Data parameters\n");
        }

        ret = HAL_FLASHEx_Erase(&EraseInitStruct, &PageError);
        if (ret != HAL_OK)
        {
            printf(" Flash Erase Error %lu\r\n", PageError);
            break;
        }

        printf("Config Flash Erase done Now Writing in it\n");
        // Write the configuration in double-word (8-byte) chunks
        //          uint8_t *data = ;
        for (uint32_t i = 0; i < datalength; i += 8)
        {

            uint64_t temp_data = 0xFFFFFFFFFFFFFFFF;
            memcpy(&temp_data, data + i,
                   (datalength - i >= 8) ? 8 : (datalength - i));
            printf("%lu :- %llu,", i, temp_data);
            ret = HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, address + i,
                                    temp_data);
            if (ret != HAL_OK)
            {
                printf("Config Flash Write Error\r\n");
                break;
            }
        }
        printf("\n");
        if (ret != HAL_OK)
        {

            break;
        }

        ret = HAL_FLASH_Lock();

        if (ret != HAL_OK)
        {

            break;
        }
    } while (false);

    return ret;
}

/**
 * Sets LoRa MAC payload time using an external PCF8523 RTC or an internal RTC.
 * @param hi2c I2C module connected to PCF8523.
 * @param hrtc Internal RTC.
 * @param Mac_payload Structure to set time into.
 * @return Non
 */

static void SetMacPayloadTime(I2C_HandleTypeDef *hi2c, RTC_HandleTypeDef *hrtc,
                              GFS_2_0_TU_Mac_Struct *Mac_paylaod)
{
    PCF8523_Time PCFTime;
    PCF8523_GetTime(hi2c, &PCFTime);
    if (IsValidPCFTime(&PCFTime))
    {
        // If PCF RTC time is valid, set the Mac_payload values
        Mac_paylaod->Hours = PCFTime.hours;
        Mac_paylaod->Minutes = PCFTime.minutes;
        Mac_paylaod->Date = PCFTime.day;
        Mac_paylaod->Month = PCFTime.month;
        // Assuming you handle the year appropriately elsewhere
    }
    else
    {
        // Fall back to the internal RTC
        RTC_TimeTypeDef sTime;
        RTC_DateTypeDef sDate;
        if (HAL_RTC_GetTime(hrtc, &sTime, RTC_FORMAT_BIN) == HAL_OK && HAL_RTC_GetDate(hrtc, &sDate, RTC_FORMAT_BIN) == HAL_OK)
        {
            // Convert from BCD if necessary and set the Mac_payload values
            Mac_paylaod->Hours = sTime.Hours;
            Mac_paylaod->Minutes = sTime.Minutes;
            Mac_paylaod->Date = sDate.Date;
            Mac_paylaod->Month = sDate.Month;
            // Assuming you handle the year appropriately elsewhere
        }
        else
        {
            // Handle error
            printf("Error: Unable to obtain a valid time from either RTC\n");
        }
    }
}

/*
 *  @Brief Combines two 4-bit values into a single 8-bit value.
 *  @param upperValue The value for the upper 4 bits.
 *  @param lowerValue The value for the lower 4 bits.
 *  @return uint8_t The combined 8-bit value with upperValue in the upper 4 bits and lowerValue in the lower 4 bits.
 */
// static uint8_t combine4bitValues(uint8_t upperValue, uint8_t lowerValue) {
//     upperValue &= 0x0F; // Ensure only the lower 4 bits are used
//     lowerValue &= 0x0F; // Ensure only the lower 4 bits are used
//     return (upperValue << 4) | lowerValue; // Combine and return
// }
/*
 *  @Brief Splits an 8-bit value into two separate 4-bit values.
 *  @param combined The 8-bit value to be split.
 *  @param upperValue Pointer to store the extracted upper 4-bit value.
 *  @param lowerValue Pointer to store the extracted lower 4-bit value.
 *  @return void
 */
static void split8bitValue(uint8_t combined, uint8_t *upperValue,
                           uint8_t *lowerValue)
{
    *upperValue = (combined >> 4) & 0x0F; // Extract upper 4 bits
    *lowerValue = combined & 0x0F;        // Extract lower 4 bits
}

//>>>>>

static uint8_t IsValidAckTime(GFS_4_0_TU_AKL_Struct *ackTime)
{
    // Simple validity checks, add more as necessary
    if (ackTime->Hours < 24 && ackTime->Minutes < 60 && (ackTime->Date > 0 && ackTime->Date <= 31) && ackTime->Month <= 12 && ackTime->year >= 20)
    {
        return 1; // Time is considered valid
    }
    return 0; // Time is invalid
}
static bool IsValidPCFTime(PCF8523_Time *time)
{

    return time->year <= 99 && time->month >= 1 && time->month <= 12 && time->day >= 1 && time->day <= 31 && time->hours < 24 && time->minutes < 60 && time->seconds < 60;
}

static void UpdateInternalRTCTime(RTC_HandleTypeDef *hrtc,
                                  GFS_4_0_TU_AKL_Struct *aklTime)
{
    RTC_TimeTypeDef sTime = {0};
    RTC_DateTypeDef sDate = {0};

    sTime.Hours = aklTime->Hours;     // set hours
    sTime.Minutes = aklTime->Minutes; // set minutes
    sTime.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
    sTime.StoreOperation = RTC_STOREOPERATION_RESET;

    HAL_RTC_SetTime(hrtc, &sTime, RTC_FORMAT_BCD);
    sDate.Month = aklTime->Month; //  month

    sDate.Date = aklTime->Date; // date
    sDate.Year = aklTime->year; // year
    HAL_RTC_SetDate(hrtc, &sDate, RTC_FORMAT_BCD);
    printf("UpdatingRTCdate:-");
}

static void UpdatePCF8523Time(I2C_HandleTypeDef *hi2c,
                              GFS_4_0_TU_AKL_Struct *aklTime)
{
    PCF8523_Time timeToUpdate;

    // Convert AKL time to PCF8523 time format, assuming AKL time is in binary format
    // This includes converting the year if necessary, based on your time representation
    timeToUpdate.seconds = 0; // Assuming AKL structure doesn't have seconds
    timeToUpdate.minutes = aklTime->Minutes;
    timeToUpdate.hours = aklTime->Hours;
    timeToUpdate.day = aklTime->Date;
    timeToUpdate.weekday = 0; // If you don't have weekday in AKL, set a default or calculate
    timeToUpdate.month = aklTime->Month;
    timeToUpdate.year = aklTime->year; // Adjust if your year representation differs

    // Call the function to set the PCF8523 time
    PCF8523_SetTime(hi2c, &timeToUpdate);
}

static void SyncTimeSources(I2C_HandleTypeDef *hi2c, RTC_HandleTypeDef *hrtc,
                            GFS_4_0_TU_AKL_Struct *aklTime)
{
    PCF8523_Time pcfTime;
    PCF8523_GetTime(hi2c, &pcfTime);

    // Check against GFS_4_0_TU_AKL_Struct time (assuming you have a global or accessible instance of it)
    printf("Lg:- PCFTIME:%u:%u:%u::%u:%u\n", pcfTime.day, pcfTime.month,
           pcfTime.year, pcfTime.hours, pcfTime.minutes);
    printf("Lg:- AKLTIME:%u:%u:%u::%u:%u\n", aklTime->Date, aklTime->Month,
           aklTime->year, aklTime->Hours, aklTime->Minutes);

    // Populate aklTime appropriately
    if (IsValidAckTime(aklTime))
    {
        // Assuming you have methods to compare AKL time with RTC and PCF times

        // Compare and update PCF8523 if different
        PCF8523_Time pcfTime;
        PCF8523_GetTime(hi2c, &pcfTime);
        if (pcfTime.year != aklTime->year || pcfTime.month != aklTime->Month || pcfTime.day != aklTime->Date || pcfTime.hours != aklTime->Hours || pcfTime.minutes != aklTime->Minutes)
        {
            printf("Lg:- Updating PCF8523 to match GFS_4_0_TU_AKL_Struct time\n");
            UpdatePCF8523Time(hi2c, aklTime);
        }

        // Compare and update RTC if different

        RTC_TimeTypeDef currentRTCtime = {0};
        RTC_DateTypeDef currentRTCdate = {0};
        //<-----------------------------------------Adding-------------------------------->

        printf("Lg:- currentRTCdate->");
        HAL_RTC_GetTime(hrtc, &currentRTCtime, RTC_FORMAT_BCD);

        printf(" %02d:%02d:%02d::", currentRTCtime.Hours,
               currentRTCtime.Minutes, currentRTCtime.Seconds);
        HAL_RTC_GetDate(hrtc, &currentRTCdate, RTC_FORMAT_BCD);

        printf(" %02d-%02d-%02d\n", currentRTCdate.Date, currentRTCdate.Month,
               currentRTCdate.Year);

        //<-----------------------------------------Adding-------------------------------->
        if ((currentRTCdate.Year + 2000) != (aklTime->year + 2000) || // Adjust based on your RTC
            currentRTCdate.Month != aklTime->Month || currentRTCdate.Date != aklTime->Date || currentRTCtime.Hours != aklTime->Hours || currentRTCtime.Minutes != aklTime->Minutes)
        {
            printf("Updating internal RTC to match GFS_4_0_TU_AKL_Struct time\n");

            // Convert AKL time to RTC format and update
            UpdateInternalRTCTime(hrtc, aklTime); // Adapt this function to use AKL time directly
            printf("UpdatingRTCdate:-");
            HAL_RTC_GetTime(hrtc, &currentRTCtime, RTC_FORMAT_BCD);
            printf("Lg: %02d:%02d:%02d::", currentRTCtime.Hours,
                   currentRTCtime.Minutes, currentRTCtime.Seconds);

            HAL_RTC_GetDate(hrtc, &currentRTCdate, RTC_FORMAT_BCD);

            printf("Lg: %02d-%02d-%02d\n", currentRTCdate.Date,
                   currentRTCdate.Month, currentRTCdate.Year);
        }
    }
}

DRESULT SD_AppendFile(FIL *fp, const char *fileName, char *data,
                      uint16_t length)
{
    // Open an existing fil with read and write access
    fresult = f_open(fp, fileName, FA_OPEN_APPEND | FA_WRITE);
    printf("SD_AppendFile fresult %u\n", fresult);

    if (fresult == FR_OK)
    {

        // Move the fil pointer to the end of the fil
        f_lseek(fp, f_size(&fil));

        // Write more data to the fil
        if (f_write(fp, data, length, &bw) == FR_OK)
        {
            printf("Append %s \n", fileName);
        }

        // Close the fil
        f_close(&fil);
    }
    return RES_OK;
}

void Data_Write()
{

    char text[150] = {0};
    char file_name[100] = {0};
    TimeStampPar Timestamp;

    uint16_t Tcount = HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR18);
    PCF8523_Time getTime = {0};
    PCF8523_GetTime(&hi2c2, &getTime);

    PCF8523_Time *GetTime = &getTime;
    Tcount++;
    HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR18, Tcount);

    //	printf("time--> %u:%u:%u::%u:%u:%u\n", SetTime.day,SetTime.month,SetTime.year,SetTime.hours,SetTime.minutes,SetTime.seconds);

    fresult = f_mount(&fs, "/", 1);
    if (fresult != FR_OK)
        printf("ERROR!!! in mounting SD CARD...\n\n");
    else
        printf("SD CARD mounted successfully...\n\n");
    /* Check free space */
    f_getfree("", &fre_clust, &pfs);

    total = (uint32_t)((pfs->n_fatent - 2) * pfs->csize * 0.5);

    free_space = (uint32_t)(fre_clust * pfs->csize * 0.5);

    printf("total %lu,free_space %lu, fresult %u\n", total, free_space,
           fresult);

    if (GetTime->seconds >= 80)
    {
        GetTime->seconds = (GetTime->seconds - 80);
    }

    sprintf(Timestamp.TimeStamp, "%u:%u:%u %u", GetTime->hours,
            GetTime->minutes, GetTime->seconds, DefaultSleepTime);
    sprintf(Timestamp.DateStamp, "%u_%u_%u", GetTime->day, GetTime->month,
            GetTime->year);

    sprintf(file_name, "%s.txt", Timestamp.DateStamp);
    char EncriptedData[70] = "";
    for (uint8_t i = 0; i < sizeof(payLoad); i++)
    {
        sprintf(&EncriptedData[i * 2], "%02X", payLoad[i]);
    }
    EncriptedData[65] = '\0';

    sprintf(text, "%s %s:-%s\n", Timestamp.DateStamp, Timestamp.TimeStamp,
            EncriptedData);
    printf("\t\t>>SD Append<<\n");
    printf("%s\n", file_name);
    printf("%s\n", text);

    SD_AppendFile(&fil, file_name, text, strlen(text));
}

/********** Track the Data Transfer *************/

static void UpdateDataTransferTrack()
{

    TimeStampPar Timestamp = {0};

    char text[200] = {0};
    char FileName[40] = {0};
    PCF8523_Time SetTime = {0};
    PCF8523_GetTime(&hi2c2, &SetTime);

    //      printf("time-. %u:%u:%u::%u:%u:%u\n", SetTime.day,SetTime.month,SetTime.year,SetTime.hours,SetTime.minutes,SetTime.seconds);
    printf("=> SD writing...\n");
    fresult = f_mount(&fs, "/", 1);
    if (fresult != FR_OK)
        printf("ERROR!!! in mounting SD CARD...\n\n");
    else
        printf("SD CARD mounted successfully...\n\n");
    /* Check free space */
    f_getfree("", &fre_clust, &pfs);

    total = (uint32_t)((pfs->n_fatent - 2) * pfs->csize * 0.5);

    free_space = (uint32_t)(fre_clust * pfs->csize * 0.5);

    printf("total %lu,free_space %lu, fresult %u\n", total, free_space,
           fresult);

    if (SetTime.seconds >= 80)
    {
        SetTime.seconds = (SetTime.seconds - 80);
    }

    sprintf(Timestamp.TimeStamp, "%u:%u:%u ", SetTime.hours, SetTime.minutes,
            SetTime.seconds);
    sprintf(Timestamp.DateStamp, "%u_%u_%u", SetTime.day, SetTime.month,
            SetTime.year);

    sprintf(FileName, "DataTrack_%s.txt", Timestamp.DateStamp);
    sprintf(text,
            "%s %s=> TT = %lu TSD = %lu, TSF = %lu, GAV = %lu, GANV = %lu, TCAV = %lu, TCANV = %lu, CV = %lu, CNV = %lu,\n",
            Timestamp.DateStamp, Timestamp.TimeStamp, RTC_BKPR.TT, RTC_BKPR.TSD,
            RTC_BKPR.TSF, RTC_BKPR.GAV, RTC_BKPR.GANV, RTC_BKPR.TCAV,
            RTC_BKPR.TCANV, RTC_BKPR.CV, RTC_BKPR.CNV);
    printf("\t\t>>SD Append<<\n");
    printf("%s\n", FileName);
    printf("%s\n", text);

    SD_AppendFile(&fil, FileName, text, strlen(text));
}
