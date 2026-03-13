/*
 * OTAEndDevice.c
 *
 *  Created on: Feb 7, 2024
 *      Author: fervi
 */
#include "OTAEndDevice.h"
#include "app_fatfs.h"
#include "fatfs_sd.h"

const uint16_t OTAbufferSize = 2000;
//Local
static bool AKLFromTheEnddevice(uint16_t DeivceID, FLoRa_RxTxPa* RxTxPa,uint8_t DeviceType,uint16_t* ChunkId);
static bool readingFromthefile(char* fileName, uint8_t* buffer, uint16_t buffersize,uint16_t* totalBytesRead);
static void ReorderTheData(uint8_t *Data_prt, uint16_t DataLength, uint8_t ToTalSpliteNumber, uint8_t SpliteMaxSize, ReorderCombination WhichCombination);
static SendChunkStatus SendChunk(uint8_t *ChunkBuffer, uint16_t ChunkBufferlength,const OTAChunkPra *OTAChunkPtr, const ConfigBuffer* Config_Ptr,FLoRa_RxTxPa*  RxTxPa);
static bool Send_DataByLora(uint8_t* OTAConfigData,uint8_t size,bool EnPrintf);
//OTAEndDeviceStatus OTAEndDevice();
static uint16_t DataInitCal(uint8_t *Data, uint8_t length);
static void Send_CMD_To_END(uint16_t DeviceID, uint8_t RxMode,uint8_t CMD,uint8_t NumofSend);

OTAEndDeviceStatus OTAEndDeviceperform(const ConfigBuffer Config_Data, uint8_t *OTAConfigData)
{
	printf("\n\t\t<< In the OTA End Device perform >>\n");
    OTAEndDeviceStatus OTAStatus = OTAEnd_Int;

    if (Config_Data.IsOTA == 1)
    {
        uint32_t TotalBytesSended = 0;
        HAL_GPIO_WritePin(SD_access_GPIO_Port, SD_access_Pin, GPIO_PIN_SET);
        printf("Lg: OTA is detected \n");
        //>> SPI1 Init for SD card
        SPI1_configForSD();
        HAL_Delay(250);
        MX_FATFS_Init();


        char fileName[50] = "";
        char Floder[10] = "";
        uint8_t OTAbuffer[OTAbufferSize];
        FLoRa_RxTxPa RxTxPa = {0}; // LoRa Radio parameters

        FLoRa_AKT_Init();

        memset(OTAbuffer, 0, OTAbufferSize);
        uint16_t totalBytesRead = 0;
        OTAChunkPra OTAChunkVra = {0};
        RxTxPa.rxTimeout = 9000; // RX timeout is 9sec
        uint16_t DataChunkId = 0;
        //>>

        printf("Lg: Config OTA ");
        printf("IsOTA = %u, ", Config_Data.IsOTA);
        printf("DeviceID = %u, ", Config_Data.DeviceID);
        printf("RxMode = %hu, ", Config_Data.RxMode);
        printf("DataInit = %u, ", Config_Data.DataInit);

        printf("\nConfigDate = ");
        for (uint8_t i = 0; i < 16; ++i)
        {
            printf("%02X,", Config_Data.ConfigDate[i]);
        }

        ConfigDataOTA *OTA_Config_DATAPTR = (ConfigDataOTA *)Config_Data.ConfigDate;

        printf("\nDeviceID = %u, ", OTA_Config_DATAPTR->DeviceID);
        printf("RxMode = %hu, ", OTA_Config_DATAPTR->RxMode);
        printf("FCrtl = %u, ", OTA_Config_DATAPTR->FCrtl);
        printf("Crc = %lu, ", OTA_Config_DATAPTR->CrC);
        printf("Size = %lu, ", OTA_Config_DATAPTR->Size);

        printf("\n");

        //>>

        if ((Config_Data.RxMode) == TUDeviceType)
        {
            sprintf(Floder, "TUBinFile");
            printf("Lg: Its a TU\n");
        }
        else
        {
            sprintf(Floder, "TCBinFile");
            printf("Lg: Its a TC\n");
        }

        HAL_Delay(50);

        //>> Initializing the SD card
        FATFS fs;        // fil system
                         //		FIL fil; // fil
                         //		FILINFO fno;
        FRESULT fresult; // result
                         //		UINT br, bw;  // fil read/write count
        FATFS *pfs;
        DWORD fre_clust;
        uint32_t total, free_space;

        fresult = f_mount(&fs, "/", 1);
        if (fresult != FR_OK)
        { //>> SD card  Initialization failed
            printf("\t\tERROR!!! in mounting SD CARD...\n\n");
            OTAStatus = OTAEnd_SDInitFailed;

            HAL_Delay(1000);
            Send_CMD_To_END(Config_Data.DeviceID, Config_Data.RxMode,3,2);//>> Abort
        }
        else
        {
            //>> SD card Initialized
            printf("SD CARD mounted successfully...\n\n");
            /* Check free space */
            f_getfree("", &fre_clust, &pfs);

            total = (uint32_t)((pfs->n_fatent - 2) * pfs->csize * 0.5);

            free_space = (uint32_t)(fre_clust * pfs->csize * 0.5);
            printf("total %lu,free_space %lu, fresult %u\n", total, free_space, fresult);

            //>> Waiting For Start AKL from the EndDevice
            printf("\t\t>> Waiting For Start AKL from the EndDevice\n");
            if (AKLFromTheEnddevice(Config_Data.DeviceID, &RxTxPa, Config_Data.RxMode, &DataChunkId))
            {
                FLoRa_Init();
                HAL_Delay(250);
                FLoRa_AKT_Init();
                HAL_Delay(250);

                printf("\t\t>> Sending the Header To the End Device\n");
                //>> Sending the Header To the End Device

                uint32_t TimeIn = HAL_GetTick();
                while (1)
                {
                    if ((HAL_GetTick() - TimeIn) > 125000)
                    {
                        printf("\t\t### TimeOut OTA header transfer ###\n");
                        Send_CMD_To_END(Config_Data.DeviceID, Config_Data.RxMode, 3, 2);
                        OTAStatus = OTAEnd_HeaderAKLTimeOut;
                        break;
                    }

                    Send_DataByLora(OTAConfigData, 32, 0);

                    printf("\t\t>> Done Sending OTA header Waiting For Header AKL from the EndDevice\n");
                    //>> Waiting For AKL From the End Device
                    if (AKLFromTheEnddevice(Config_Data.DeviceID, &RxTxPa, Config_Data.RxMode, &DataChunkId))
                    {

                        ConfigDataOTA *ConfigDataOTAPTR = (ConfigDataOTA *)&Config_Data.ConfigDate;
                        uint8_t numberOfChunksToSend = (ConfigDataOTAPTR->Size) / 1024;
                        if (((ConfigDataOTAPTR->Size) % 1024) != 0)
                        {
                            numberOfChunksToSend++;
                        }

                        printf("\n\t\t>> Sending the Data chunks\n\n");
                        printf("Lg: N.of chucks %u Firmware Size %lu\n", numberOfChunksToSend, (ConfigDataOTAPTR->Size));
                        uint16_t Current_Chunkid = 1;

                        for ( Current_Chunkid = 1; Current_Chunkid <= (numberOfChunksToSend + 1); Current_Chunkid++)
                        {
                            if ((HAL_GetTick() - TimeIn) > 1200000)
                            {
                                printf("\t\t### TimeOut OTA data transfer ###\n");
                                Send_CMD_To_END(Config_Data.DeviceID, Config_Data.RxMode, 3, 2);
                                OTAStatus = OTAEnd_ChunkAKLTimeOut;
                                break;
                            }

                            if (Current_Chunkid == (numberOfChunksToSend + 1)) // for receiving the n'th chunk AKL
                            {
                                //>> Waiting For Data chunk Header AKL from the EndDevice
                                printf("\t\t>> Waiting to get End Data chunk %u  AKL from the EndDevice\n", Current_Chunkid);
                                if (!AKLFromTheEnddevice(Config_Data.DeviceID, &RxTxPa, Config_Data.RxMode, &DataChunkId))
                                {
                                    if ((Current_Chunkid - 1) != DataChunkId)
                                    {
                                        printf("\t\t### Received DataChunkId is %u but it should be %u on going Current_Chunkid is %u ###\n", DataChunkId, (Current_Chunkid - 1), Current_Chunkid);
                                        Current_Chunkid = DataChunkId;
                                        Send_CMD_To_END(Config_Data.DeviceID, Config_Data.RxMode,4,1);
                                        HAL_Delay(200);
                                        continue;
                                    }
                                }
                                else
                                {
                                	printf("End Chunk AKL Verified \n");
                                    break;
                                }
                            }
                            memset(fileName, 0, sizeof(fileName));
                            snprintf(fileName, sizeof(fileName), "/BinFile/%s/%u/Data_%u.txt", Floder, Config_Data.DeviceID, Current_Chunkid);


                            printf("\n\t\t-- Reading From the %s --\n", fileName);
                            totalBytesRead = 0;
                            memset(OTAbuffer, 0, OTAbufferSize);

                            if (readingFromthefile(fileName, OTAbuffer, OTAbufferSize, &totalBytesRead)) // Reading the HEADER
                            {
                                memset(&OTAChunkVra, 0, sizeof(OTAChunkVra));
                                //>> Creating Header OTA payload
                                OTAChunkVra.DeviceID = Config_Data.DeviceID;                                                  // Creating the OTA chunk
                                OTAChunkVra.Fcrt = (uint8_t)(Config_Data.RxMode == TUDeviceType ? TUOTAHeader : TCOTAHeader); // 1 AKL, 2 OTA request, 3 OTA Chunk
                                OTAChunkVra.packet_type = 1;                                                                  // 1 Data,2 end, 3 Abort, 4 start
                                OTAChunkVra.ChunkLength = totalBytesRead;

                                //								TempHOld = SUBGRF_GetRandom();						// Getting Random number for shuffleId
                                OTAChunkVra.shuffleId = SUBGRF_GetRandom() % 6; // Keep only the least significant 8 bits

                                OTAChunkVra.SubChunksMaxSize = FLoRa_PayloadMaxSize();
                                OTAChunkVra.NumberOfSubChunks = totalBytesRead / OTAChunkVra.SubChunksMaxSize;

                                OTAChunkVra.DataInit = 0;
                                OTAChunkVra.DataInit = OTAChunkVra.DeviceID + OTAChunkVra.Fcrt + OTAChunkVra.packet_type + OTAChunkVra.ChunkLength + OTAChunkVra.shuffleId + OTAChunkVra.SubChunksMaxSize + OTAChunkVra.NumberOfSubChunks;

                                printf("OTA data chunk Header:- DeviceID = %u", OTAChunkVra.DeviceID);
                                printf(" Fcrt = %u", OTAChunkVra.Fcrt);
                                printf(" packet_type = %u", OTAChunkVra.packet_type);
                                printf(" ChunkLength = %u", OTAChunkVra.ChunkLength);
                                printf(" shuffleId = %u", OTAChunkVra.shuffleId);
                                printf(" SubChunksMaxSize = %u", OTAChunkVra.SubChunksMaxSize);
                                printf(" NumberOfSubChunks = %u", OTAChunkVra.NumberOfSubChunks);
                                printf(" DataInit = %u\n", OTAChunkVra.DataInit);

                                FLoRa_Encrypt16Bytes(Ntwskey0, Ntwskey1, Ntwskey2, Ntwskey3, (uint8_t *)&OTAChunkVra); // Encrypting
                                                                                                                       //								HAL_
                                printf("\t\t>> Sending the Data chunk %u Header To the End Device\n", Current_Chunkid);
                                HAL_Delay(100);
                                //>> Send payload to The end device
                                if(Send_DataByLora((uint8_t *)&OTAChunkVra, 16, 0))
                                {
                                	printf("\t\t>>TxDone<<\n");
                                }

                                //>> Waiting For Data chunk Header AKL from the EndDevice
                                printf("\t\t>> Waiting For Data chunk %u Header AKL from the EndDevice\n", Current_Chunkid);
                                FLoRa_Rx(&RxTxPa);
                                if (AKLFromTheEnddevice(Config_Data.DeviceID, &RxTxPa, Config_Data.RxMode, &DataChunkId))
                                {
                                    if ((DataChunkId == 0) && (Current_Chunkid != 1)) // Received Current_Chunkid is Zero
                                    {
                                        printf("\t\t### Received DataChunkId is Zero ###\n");
                                        Current_Chunkid = 0;
                                        TotalBytesSended = 0;
//                                        Send_CMD_To_END(Config_Data.DeviceID, Config_Data.RxMode,4,1);
                                        continue;
                                    }
                                    else if ((Current_Chunkid - 1) != DataChunkId)
									{
										printf("\t\t### Received DataChunkId is %u but it should be %u on going Current_Chunkid is %u ###\n", DataChunkId, (Current_Chunkid - 1), Current_Chunkid);
										Current_Chunkid = DataChunkId;
										if(Current_Chunkid != numberOfChunksToSend)
										{
											TotalBytesSended = Current_Chunkid*1024;
										}
//										Send_CMD_To_END(Config_Data.DeviceID, Config_Data.RxMode,4,1);
										continue;
									}


                                    FLoRa_Decrypt16Bytes(Ntwskey0, Ntwskey1, Ntwskey2, Ntwskey3, (uint8_t *)&OTAChunkVra); // Encrypting
                                    printf("\t\t>> Sending the chunk %u to the End Device\n", Current_Chunkid);

                                    ReorderTheData(OTAbuffer, (OTAChunkVra.NumberOfSubChunks * OTAChunkVra.SubChunksMaxSize), OTAChunkVra.NumberOfSubChunks,
                                                   OTAChunkVra.SubChunksMaxSize, OTAChunkVra.shuffleId);

                                    if (SendChunk(OTAbuffer, totalBytesRead, &OTAChunkVra, &Config_Data, &RxTxPa) == ChunkSuccessfullySend)
                                    {
                                        TotalBytesSended += totalBytesRead;
                                        printf("\t\t>> Data chunk %u  To the End Device send successfully [%.2f %%]-%lu\n", Current_Chunkid, ((float)TotalBytesSended / ((numberOfChunksToSend * 9) + ConfigDataOTAPTR->Size)) * 100,TotalBytesSended);
                                    }
                                    else
                                    {
                                        printf("\t\t>> Data chunk %u  To the End Device fail to send\n", Current_Chunkid);

                                        Current_Chunkid--;
                                    }
                                }
                                else
                                {
                                    printf("\t\t### Wr: Data chunk %u Header AKL from the EndDevice not verified Its Sent Data chunk Current_Chunkid is %u\n", Current_Chunkid, DataChunkId);
                                    Send_CMD_To_END(Config_Data.DeviceID, Config_Data.RxMode,4,1);
                                    Current_Chunkid--;
//                                    HAL_Delay(200);
//                                    if ((DataChunkId == 0) && (Current_Chunkid != 1)) // Received Current_Chunkid is Zero
//                                    {
//                                        printf("\t\t### Received DataChunkId is Zero ###\n");
//                                        Current_Chunkid = 0;
//                                        TotalBytesSended = 0;
////                                        Send_CMD_To_END(Config_Data.DeviceID, Config_Data.RxMode,4,1);
//                                        continue;
//                                    }
//                                    else if ((Current_Chunkid - 1) != DataChunkId)
//									{
//										printf("\t\t### Received DataChunkId is %u but it should be %u on going Current_Chunkid is %u ###\n", DataChunkId, (Current_Chunkid - 1), Current_Chunkid);
//										Current_Chunkid = DataChunkId;
//										if(Current_Chunkid != numberOfChunksToSend)
//										{
//											TotalBytesSended = Current_Chunkid*1024;
//										}
////										Send_CMD_To_END(Config_Data.DeviceID, Config_Data.RxMode,4,1);
//										continue;
//									}

                                }
                            }
                            else
                            {
                                printf("\t\t### Wr: Fail to read the file %s form the SD card\n", fileName);
                                Send_CMD_To_END(Config_Data.DeviceID, Config_Data.RxMode,4,1);
                                Current_Chunkid--;
                                HAL_Delay(300);
                            }
                        }

                        if ((Current_Chunkid-1) == numberOfChunksToSend )
                        {

                        	for(uint8_t id = 0; id<2;id++)
                        	{
                                // End
                                //>> Creating Header OTA payload
                                OTAChunkVra.DeviceID = Config_Data.DeviceID;                                                  // Creating the OTA chunk
                                OTAChunkVra.Fcrt = (uint8_t)(Config_Data.RxMode == TUDeviceType ? TUOTAHeader : TCOTAHeader); // 1 AKL, 2 OTA request, 3 OTA Chunk
                                OTAChunkVra.packet_type = 2;                                                                  // 0 Header,1 Data,2 end, 3 Abort
                                OTAChunkVra.ChunkLength = 0;

                                //										  		TempHOld = SUBGRF_GetRandom();// Getting Random number for shuffleId
                                OTAChunkVra.shuffleId = 0; // Keep only the least significant 8 bits

                                OTAChunkVra.SubChunksMaxSize = 0;
                                OTAChunkVra.NumberOfSubChunks = 0;

                                OTAChunkVra.DataInit = 0;
                                OTAChunkVra.DataInit = OTAChunkVra.DeviceID + OTAChunkVra.Fcrt + OTAChunkVra.packet_type + OTAChunkVra.ChunkLength + OTAChunkVra.shuffleId + OTAChunkVra.SubChunksMaxSize + OTAChunkVra.NumberOfSubChunks;
                                printf("OTA data chunk Header:- DeviceID = %u", OTAChunkVra.DeviceID);
                                printf(" Fcrt = %u", OTAChunkVra.Fcrt);
                                printf(" packet_type = %u", OTAChunkVra.packet_type);
                                printf(" ChunkLength = %u", OTAChunkVra.ChunkLength);
                                printf(" shuffleId = %u", OTAChunkVra.shuffleId);
                                printf(" SubChunksMaxSize = %u", OTAChunkVra.SubChunksMaxSize);
                                printf(" NumberOfSubChunks = %u", OTAChunkVra.NumberOfSubChunks);
                                printf(" DataInit = %u\n", OTAChunkVra.DataInit);
                                FLoRa_Encrypt16Bytes(Ntwskey0, Ntwskey1, Ntwskey2, Ntwskey3, (uint8_t *)&OTAChunkVra); // Encrypting

                                //>> Send payload to The end device
                                printf("\t\t>> Complete Firmware is send %lu. Sending the End Command to the end device\n",TotalBytesSended);
                                Send_DataByLora((uint8_t *)&OTAChunkVra, 16, 1);

                                printf("\t\t>>Done.waiting for the End Command AKL Form the tEnd Device\n");
                                if (AKLFromTheEnddevice(Config_Data.DeviceID, &RxTxPa, Config_Data.RxMode, &DataChunkId))
                                {
                                    printf("\t\t\t<< End Device %u OTA is done>>\n", ConfigDataOTAPTR->DeviceID);
                                    // OTA Done
                                    OTAStatus = OTAEnd_Done;
                                    // deleting bin chunk file from sd card
                                    for (uint8_t id = 1; id <= (numberOfChunksToSend); id++)
                                    {
                                        sprintf(fileName, "/BinFile/%s/%u/Data_%u.txt", Floder, Config_Data.DeviceID, id);

                                        fresult = f_unlink(fileName);
                                        if (fresult == FR_OK)
                                        {
                                            printf("FILE %s DELETED SUCCESSFULLY\n",fileName);
                                        }
                                        else
                                        {
                                            printf("ERROR DELETING FILE: %d\n", fresult);
                                        }
                                    }
                                    // deleting config file from sd card
                                    for (uint8_t id = 0; id < 70; id++)
                                    {
                                        char path[50] = {0};
                                        sprintf(path, "/Config/%u.txt", id);
//                                        printf("Checking %s\n",path);
                                        totalBytesRead = 0;
                                        if (readingFromthefile(path, OTAbuffer, OTAbufferSize, &totalBytesRead))
                                        {
                                            ConfigBuffer *configBuffer = (ConfigBuffer *)OTAbuffer;

                                            if (configBuffer->DeviceID == Config_Data.DeviceID)
                                            {
                                                FIL SDFile;
                                                // Open file for writing
                                                fresult = f_open(&SDFile, path, FA_WRITE | FA_CREATE_ALWAYS);
                                                if (fresult != FR_OK)
                                                {
                                                    // Error opening file for writing
                                                    break; // Failure
                                                }

                                                // Clear data by writing zeros
                                                uint8_t zeroBuffer[22];
                                                memset(zeroBuffer, 0, 22);

                                                UINT bytesWritten;
                                                fresult = f_write(&SDFile, zeroBuffer, 22, &bytesWritten);
                                                if (fresult != FR_OK || bytesWritten != 22)
                                                {
                                                    // Error writing to file
                                                    f_close(&SDFile);
                                                    break; // Failure
                                                }

                                                // Close file after writing
                                                f_close(&SDFile);

                                            }
                                        }
                                    }

                                    break;
                                }
                        	}
                        	printf("\t\tLg: Loop is exit\n");
                        	break;
                        }
                        else
                        {
                            Send_CMD_To_END(Config_Data.DeviceID, Config_Data.RxMode, 3, 2);
                            OTAStatus = OTAEnd_ChunkAKLTimeOut;
                            printf("\t\t>> Complete Firmware is not send [%u/%u]\n", Current_Chunkid, numberOfChunksToSend);
                        }
                    }
                    else
                    {
                        printf("\t\t### Failed to get OTA Config header AKL From the ED ###\n");
                    }
                }
            }
            else
            {
                printf("\t\t### Failed to get Start AKL From the ED and sending the ###\n");

                uint8_t data32[32] = {0};
                OTAChunkPra *OTAChunkPtr = (OTAChunkPra *)data32;
                FLoRa_AKL_Struct *AKLPtr = (FLoRa_AKL_Struct *)&data32[16];

                OTAChunkPtr->DeviceID = Config_Data.DeviceID;                                                  // Creating the OTA chunk
                OTAChunkPtr->Fcrt = (uint8_t)(Config_Data.RxMode == TUDeviceType ? TUOTAHeader : TCOTAHeader); // 1 AKL, 2 OTA request, 3 OTA Chunk
                OTAChunkPtr->packet_type = 3;                                                                  // 1 Data,2 end, 3 Abort
                OTAChunkPtr->ChunkLength = 0;
                OTAChunkPtr->shuffleId = 0; // Keep only the least significant 8 bits
                OTAChunkPtr->SubChunksMaxSize = 0;
                OTAChunkPtr->NumberOfSubChunks = 0;
                OTAChunkPtr->DataInit = 0;
                OTAChunkPtr->DataInit = DataInitCal(data32, 14);

                AKLPtr->DeviceID = Config_Data.DeviceID;
                AKLPtr->Fcrt = (uint8_t)(Config_Data.RxMode == TUDeviceType ? TUOTAConfigMACAKL : TCOTAConfigMACAKL);
                AKLPtr->Fport = 0;
                AKLPtr->dataInTBool = 1;
                AKLPtr->DataInit = DataInitCal(&data32[16], 14);

                FLoRa_Encrypt16Bytes(Ntwskey0, Ntwskey1, Ntwskey2, Ntwskey3, data32);
                FLoRa_Encrypt16Bytes(Ntwskey0, Ntwskey1, Ntwskey2, Ntwskey3, &data32[16]);

                Send_DataByLora(data32, 32, 0);

                OTAStatus = OTAEnd_StartCMDAKLFailed;

            }
        }
        //AKL
        // Prepare the message to write
        char SendMessageText[256] = "";
        char TimeFormat_TimeStamp[50] = "";  // Example timestamp
        RTC_TimeTypeDef sTime = {0};
        RTC_DateTypeDef sDate = {0};
    	if(HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BCD)!= HAL_OK)
    	{
    		printf("Er: RTC get time failed\n");
    	}

    	if(HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BCD)!= HAL_OK)
    	{
    		printf("Er: RTC get date failed\n");
    	}
    	printf("Lg: RTC = %02d:%02d:%02d %02d-%02d-%02d\n",sTime.Hours,sTime.Minutes,sTime.Seconds,sDate.Date,sDate.Month,sDate.Year);

    	sprintf(TimeFormat_TimeStamp,"%02d:%02d:%02d %02d-%02d-%02d\n",sDate.Date,sDate.Month,sDate.Year,sTime.Hours,sTime.Minutes,sTime.Seconds);
    	printf("TimeFormat_TimeStamp:%s\n",TimeFormat_TimeStamp);

        sprintf(SendMessageText, "\nOTAEDAKL %s\nDevice ID %u\nDevice type %u\nAKL %u,",TimeFormat_TimeStamp, Config_Data.DeviceID, Config_Data.RxMode+4, OTAStatus);

        FIL SDFile;
//        FRESULT fresult;
        // Open file for writing
        fresult = f_open(&SDFile, "/SendMessageText.txt", FA_WRITE | FA_CREATE_ALWAYS);
        if (fresult != FR_OK)
        {
            printf("Error opening file for writing\n");

        }

        UINT bytesWritten;
        fresult = f_write(&SDFile, SendMessageText, strlen(SendMessageText), &bytesWritten);
        if (fresult != FR_OK)
        {
            // Error writing to file
            f_close(&SDFile);

        }
        else
        {
        	printf("Done writing AKL to SD\n");
        }
        // Close file after writing
        f_close(&SDFile);

    }
    else
    {
        printf("\t\t### Not A OTA Config ###\n");
    }

    printf("\n\t\t<< OTA End Device perform Ended >>\n");

    HAL_GPIO_WritePin(SD_access_GPIO_Port, SD_access_Pin, GPIO_PIN_RESET);

    MX_FATFS_DeInit();
    HAL_Delay(100);
    SPI1_Deinit();
    HAL_Delay(500);

    MX_SPI1_Init();
    return OTAStatus;
}



static bool AKLFromTheEnddevice(uint16_t DeivceID, FLoRa_RxTxPa* RxTxPa,uint8_t DeviceType,uint16_t* ChunkID)
{
	uint8_t FCrtl = (uint8_t)((DeviceType) == TUDeviceType ? TUOTAHeaderAKL : TCOTAHeaderAKL);
	bool Rtn = 1;
	bool loopCondition = true;
	uint32_t TimeIn = HAL_GetTick();
	FLoRa_AKT_Init();
	FLoRa_Rx(RxTxPa);
	while (loopCondition) {
		if ((HAL_GetTick() - TimeIn) > 30000) {
			Rtn = 0;
			loopCondition = false;
			printf("\t\t### Timeout AKLFromTheEnddevice ###\n");
			break;
		}
		  switch (FLoRa_GetActiveStatus())
		  {

		  case Status_RxDone: //>> RX Done
		    FLoRa_ClearActiveStatus();

		    PacketStatus_t packetStatus;
		    FLoRa_GetRxPayload(RxTxPa, &packetStatus);
		    FLoRa_Decrypt16Bytes(Ntwskey0, Ntwskey1, Ntwskey2, Ntwskey3, RxTxPa->rxBuffer);
		    if(RxTxPa->rxSize == 16)
		    {
			    OTAChunkAKLPra* Akl_Struct_pr = (OTAChunkAKLPra*)&RxTxPa->rxBuffer;

//			    printf("\t>>Data Received from the End Device Id %u Rssi = %d SNR = %d <<\n\n", Akl_Struct_pr->DeviceID,packetStatus.Params.LoRa.RssiPkt, packetStatus.Params.LoRa.SnrPkt);
			    if(Akl_Struct_pr->DeviceID == DeivceID)
			    {
//			    	printf("LG: DeviceID %u is verified \n",Akl_Struct_pr->DeviceID);
			    	if(Akl_Struct_pr->DataInit == DataInitCal(RxTxPa->rxBuffer, 14))
			    	{
				    	if(FCrtl == Akl_Struct_pr->Fcrt)
				    	{
				    		loopCondition = false;
				    		Rtn = 0;
				    		if(Akl_Struct_pr->ThisHeaderStatus)
				    		{
					    		if(Akl_Struct_pr->previousHeaderChunkStatus)
					    		{
					    			*ChunkID = Akl_Struct_pr->DataChunkNumber;
							    	Rtn = 1;
							    	loopCondition = false;
							    	printf("LG: AKL From the ED is verified ED Verified ChunkID %u\n",*ChunkID);
							    	break;
					    		}
					    		else
					    		{
					    			*ChunkID = Akl_Struct_pr->DataChunkNumber;
					    			printf("\t## WR: Received previousHeaderChunkStatus not verified, ED Verified ChunkID %u\n",*ChunkID);
					    		}
				    		}
				    		else
				    		{
				    			*ChunkID = Akl_Struct_pr->DataChunkNumber;
				    			printf("\t## WR: Received ThisHeaderStatus not verified,ED Verified ChunkID %u\n",*ChunkID);
				    		}
				    	}
				    	else
				    	{

				    		printf("\t## WR: Received FCrtl %u,Expected FCrtl %u  is not verified \n",Akl_Struct_pr->Fcrt,FCrtl);

				    	}
			    	}
			    	else
					{
						printf("\t## WR: Datainit not verified Cal %u,Rec %u\n",DataInitCal(RxTxPa->rxBuffer, 14),Akl_Struct_pr->DataInit);

					}
			    }
			    else
			    {
			    	printf("\t\tDeviceID %u is not match to %u\n",Akl_Struct_pr->DeviceID,DeivceID);

			    }
		    }
		    else
		    {
		    	printf("\t## WR: Received Data is not 16 bytes it is %u\n",RxTxPa->rxSize);
		    }

		    if(loopCondition)
		    {
			    FLoRa_Rx(RxTxPa);
		    }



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

bool readingFromthefile(char* fileName, uint8_t* buffer, uint16_t buffersize,uint16_t* totalBytesRead)
{



    bool Rtn = false;
    FIL file;
    UINT bytesRead;

    *totalBytesRead = 0;

    printf("Attempting to read from file: %s\n", fileName);

    for (uint8_t id = 0; id < 3; id++)
    {
        if (f_open(&file, fileName, FA_READ) == FR_OK)
        {
            printf("File opened successfully on attempt %d\n", id + 1);

            while (true)
            {
                if (f_read(&file, &buffer[*totalBytesRead], 1, &bytesRead) == FR_OK)
                {
                    if (bytesRead == 0)
                    {
                        // End of file reached
                        printf("End of file reached. Total bytes read: %u\n", *totalBytesRead);
                        break;
                    }
                    (*totalBytesRead)++;
                    if (*totalBytesRead >= buffersize)
                    {
                        printf("## Wr: SD file size is greater than the buffer size\n");
                        f_close(&file);
                        return false;
                    }
                }
                else
                {
                    printf("Er: Fail to read the bytes from the SD\n");
                    f_close(&file);
                    return false;
                }
            }
            f_close(&file);
            Rtn = true;
            break;
        }
        else
        {
            printf("Er: Fail to open the file in the SD on attempt %d\n", id + 1);
        }
    }
    printf("Bytes read from %s is %u\n",fileName,*totalBytesRead);
    return Rtn;

}

static void ReorderTheData(uint8_t *Data_prt, uint16_t DataLength, uint8_t ToTalSpliteNumber, uint8_t SpliteMaxSize, ReorderCombination WhichCombination)
{
//	printf("Lg: Reordering the Data\n");
    uint8_t Reoderdataarray[DataLength]; /*its length be same has Data_prt and it has values save in the below Sequncy note that */
    memset(&Reoderdataarray, 0, DataLength);
    uint8_t half = (ToTalSpliteNumber + 1) / 2;

    uint16_t nextindex = 0;

    for (uint8_t i = 0; i < ToTalSpliteNumber; i++)
    {

        uint8_t srcIndex = 0;
        switch (WhichCombination)
        {
        case even: // First all even then odd
            srcIndex = (i < half) ? 2 * i : 2 * (i - half) + 1;
            srcIndex = (srcIndex > (ToTalSpliteNumber - 1)) ? ToTalSpliteNumber - 1 : srcIndex;
            break;
        case odd: // First all odd then even
            // srcIndex = (i >= half) ? 2 * (i - half) : 2 * i + 1;
            // srcIndex = (srcIndex > (ToTalSpliteNumber - 1)) ? ToTalSpliteNumber - 1 : srcIndex;
            // If 'i' is in the first half, it should be mapped to an odd index in the original order
            if (i < half) {
                srcIndex = 2 * i + 1;
            } else {
                // If 'i' is in the second half, it should be mapped to an even index, starting from 0
                srcIndex = 2 * (i - half);
            }
            // Ensure srcIndex does not exceed the total number of chunks
            srcIndex = (srcIndex < ToTalSpliteNumber) ? srcIndex : ToTalSpliteNumber - 1;
            break;
        case eveneven: // First two even then next two odd contiune
            if (i % 4 == 0)
            {
                srcIndex = i;
            }
            else if (i % 4 == 1)
            {
                srcIndex = (i + 1 > (ToTalSpliteNumber - 1)) ? (ToTalSpliteNumber - 1) : i + 1;
            }
            else if (i % 4 == 2)
            {
                srcIndex = i - 1;
            }
            else if (i % 4 == 3)
            {
                srcIndex = i;
            }
            break;
        case oddodd: // First  two odd then next two even contiune
            if (i % 2 == 0)
            {
                if ((i / 2) % 2 == 0)
                {                     // Check position in the cycle for even numbers
                    srcIndex = i + 1; // Add 1 for the first in the cycle
                }
                else
                {
                    srcIndex = i - 2; // Subtract 2 for the second in the cycle
                }
            }
            else
            {
                // Apply the odd mapping rule
                if (((i - 1) / 2) % 2 == 0)
                {                     // Check position in the cycle for odd numbers
                    srcIndex = i + 2; // Add 2 for the first in the cycle
                                      // if ((i - 1) % 4 == 0 && i != 0) {
                                      //     srcIndex = (srcIndex > ToTalSpliteNumber)?ToTalSpliteNumber-1:srcIndex;
                                      // }
                }
                else
                {
                    srcIndex = i - 1; // Subtract 1 for the second in the cycle
                }
            }
            if (((i - 1) % 4 == 0 && i != 0))
            {
                if (srcIndex == ToTalSpliteNumber)
                {
                    srcIndex = ToTalSpliteNumber - 1;
                }
                else if (srcIndex == (ToTalSpliteNumber + 1))
                {
                    srcIndex = ToTalSpliteNumber - 2;
                }
            }
            else
            {
                if (srcIndex > (ToTalSpliteNumber - 1))
                {
                    srcIndex = (ToTalSpliteNumber - 1);
                }
            }
            break;
        case alternate:
            srcIndex = (i % 2 == 0) ? i / 2 : (ToTalSpliteNumber - 1) - (i / 2);
            break;

        case reverse:
            srcIndex = (ToTalSpliteNumber - 1) - i;
            break;
        }

//         printf("%u =%u\n",i,srcIndex);

        uint16_t startIdx = srcIndex * SpliteMaxSize;

        uint16_t endIdx = startIdx + SpliteMaxSize;

        if (endIdx > DataLength)
        {
            endIdx = DataLength;
        }
        uint16_t length = endIdx - startIdx;
//         printf("Subchunkid = %u-> srcIndex %u; Reoderdataarray %u Data_prt %u length %u\n", i, srcIndex, nextindex, startIdx,length);

        for (uint16_t Index = 0; Index < length; Index++)
        {
            Reoderdataarray[nextindex + Index] = Data_prt[startIdx + Index];
//             printf("%u = %u ",nextindex + Index,startIdx + Index);
        }

        nextindex += length;
    }
    memcpy(Data_prt,Reoderdataarray,DataLength);
}


static SendChunkStatus SendChunk(uint8_t *ChunkBuffer, uint16_t ChunkBufferlength,const OTAChunkPra *OTAChunkPtr, const ConfigBuffer*   Config_Ptr,FLoRa_RxTxPa*  RxTxPa)
{
	printf("\t\t<<Sending the data sub Chunk>>\n");
//	printf("OTA data chunk Header\n DeviceID = %u",OTAChunkPtr->DeviceID);
//	printf(" Fcrt = %u",OTAChunkPtr->Fcrt);
//	printf(" packet_type = %u",OTAChunkPtr->packet_type);
//	printf(" ChunkLength = %u",OTAChunkPtr->ChunkLength);
//	printf(" shuffleId = %u",OTAChunkPtr->shuffleId);
//	printf(" SubChunksMaxSize = %u",OTAChunkPtr->SubChunksMaxSize);
//	printf(" NumberOfSubChunks = %u",OTAChunkPtr->NumberOfSubChunks);
//	printf(" DataInit = %u\n",OTAChunkPtr->DataInit);


//    printf("Lg: Data chunk to send\n");
//    for(uint16_t id =0 ;id<(OTAChunkPtr->ChunkLength);id++)
//    {
//    	printf("%02X,",ChunkBuffer[id]);
//    }
//
//    printf("\n");
    bool loopCondition = true;
    uint8_t SubChunkId = 0;
    uint16_t nextid = 0;
//    uint32_t timein = HAL_GetTick();
    while (loopCondition)
    {
        uint16_t startIdx = SubChunkId * OTAChunkPtr->SubChunksMaxSize;
        uint16_t endIdx = startIdx + OTAChunkPtr->SubChunksMaxSize;
        if (endIdx > OTAChunkPtr->ChunkLength)
        {
            endIdx = OTAChunkPtr->ChunkLength;
        }

        uint16_t length = endIdx - startIdx;
//        printf("Lg: SubChunkId %u, startIdx %u, endIdx %u,length %u\n",SubChunkId,startIdx,endIdx,length);
        if(Send_DataByLora(&ChunkBuffer[startIdx], length,0))
        {
        	nextid += length;
        	printf("%0.2f %%-%u\n",(((float)nextid/ChunkBufferlength)*100),length);

//        	for(uint16_t i=(nextid-length);i<nextid;i++)
//        	{
//        		printf("%02X,",ChunkBuffer[i]);
//        	}
//        	printf("]\n");
        }


        if(nextid >= ChunkBufferlength )
        {
        	printf("\t\t-- Done --\n");
        	loopCondition = 0;
        	break;
        }
        HAL_Delay(100);
        SubChunkId++;
    }
//	//>> Waiting For Data chunk AKL from the EndDevice
//	printf("\t\t>> Waiting For Data chunk AKL from the EndDevice\n");
//	if (AKLFromTheEnddevice(OTAChunkPtr->DeviceID, RxTxPa,Config_Ptr->RxMode))
//	{
//		Rtn = 1;
//	}

    return  ChunkSuccessfullySend;
}

static bool Send_DataByLora(uint8_t* OTAConfigData,uint8_t size,bool EnPrintf)
{
	uint8_t LoopCondition = 1,CAD_ClearCount =0,Rtn =0;
	uint32_t TimeIn = HAL_GetTick();
	FLoRa_AKT_Init();
	FLoRA_CAD();
	while (LoopCondition)
	{
		if ((HAL_GetTick() - TimeIn) > 30000)
		{

			LoopCondition = false;
			Rtn = 0;
		}
		switch (FLoRa_GetActiveStatus())
		{
		case Status_CAD_Detected:
			FLoRa_ClearActiveStatus();
			if(EnPrintf)
			{
				printf("\t\t>>CAD_Detected<<\n");
			}

			CAD_ClearCount = 0;
			uint32_t rnd = 0;

			rnd = SUBGRF_GetRandom();
			rnd = rnd % 151; // [0, 150] ms
			if (rnd <= 1023)
			{
				printf("\t\t>>CAD_Detected Halt of %lu<<\n",rnd);
				HAL_Delay(rnd);
			}

			FLoRA_CAD();

			break;
		case Status_CAD_Clear:
			FLoRa_ClearActiveStatus();
			if(EnPrintf)
			{
				printf("\t\t>>CAD_Clear<<\n");
			}
			CAD_ClearCount++;
			if (CAD_ClearCount >= 2)
			{
				if(EnPrintf)
				{
					printf("\t\t>>Sending..<<\n");
				}

				CAD_ClearCount = 0;

				FLoRa_Tx(OTAConfigData, size);

			}
			else
			{

				FLoRA_CAD();
			}

			break;
		case Status_TxDone:
			FLoRa_ClearActiveStatus();
			if(EnPrintf)
			{
				printf("\t\t>>TxDone<<\n");
			}
//			printf("\t\t>>TxDone<<\n");


			LoopCondition = false;
			Rtn = 1;
			break;
		case Status_TxTimeOut:
			FLoRa_ClearActiveStatus();
			printf(">>TxTimeOut<<\n");

			FLoRA_CAD();
			break;
		default:
			break;
		}
	}
	return Rtn;
}


/**
 * @brief Give the sum of the array
 * @param array pointer and length
 * @retval Sum
 */
static uint16_t DataInitCal(uint8_t *Data, uint8_t length)
{
	uint16_t Rtn =0;
	for(uint8_t id = 0; id < length;id++)
	{
		Rtn += Data[id];
	}
	return Rtn;
}


static void Send_CMD_To_END(uint16_t DeviceID, uint8_t RxMode,uint8_t CMD,uint8_t NumofSend)
{
	printf("\t\tLg: Sending the CMD of %u, NumofSend %u\n",CMD,NumofSend);
	uint8_t data[16] = {0};

	OTAChunkPra* OTAChunkPtr = (OTAChunkPra*)data;

	OTAChunkPtr->DeviceID = DeviceID; // Creating the OTA chunk
	OTAChunkPtr->Fcrt = (uint8_t)(RxMode == TUDeviceType  ? TUOTAHeader : TCOTAHeader); // 1 AKL, 2 OTA request, 3 OTA Chunk
	OTAChunkPtr->packet_type = CMD;				 // 1 Data,2 end,3 Abort,4 stop
	OTAChunkPtr->ChunkLength = 0;
	OTAChunkPtr->shuffleId = 0; // Keep only the least significant 8 bits
	OTAChunkPtr->SubChunksMaxSize = 0;
	OTAChunkPtr->NumberOfSubChunks = 0;
	OTAChunkPtr->DataInit = 0;
	OTAChunkPtr->DataInit = DataInitCal(data, 14);

	FLoRa_Encrypt16Bytes(Ntwskey0,Ntwskey1,Ntwskey2,Ntwskey3, data);

	for(uint8_t id = 0; id< NumofSend; id++)
	{
		if(Send_DataByLora(data,16,0))
		{
			printf("\t\t>>TxDone<<\n");
		}
		if(NumofSend > 1)
		{
			HAL_Delay(250);
		}

	}

}
