/*
 * FLoRa api.c
 *
 *  Created on: Jun 26, 2023
 *      Author: fervi
 */

#include "FLoRa api.h"
static FLoRa_Mode activeStatus;


/*-----------------------------------*/
PacketParams_t packetParams;  // TODO: this is lazy
ModulationParams_t modulationParams;

const RadioLoRaBandwidths_t Bandwidths[] = {LORA_BW_062, LORA_BW_125, LORA_BW_250, LORA_BW_500 };


/*--------------Local Functions---------------------*/
//static void WakeUpPinConfiguration(uint8_t config);


/*------------- For Printf --------------------*/
PUTCHAR_PROTOTYPE
{
  HAL_UART_Transmit(&huart2, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
  return ch;
}
/*-------------AES--------------------*/
/*
 *  @Brief get FLoRa_RTC_BKPR_Holder values form the RTC BKR values
 *  @param FLoRa_RTC_BKPR_Holder pointer
 *  @return non
 */
void FLoRa_GetRTC_BKPR(FLoRa_RTC_BKPR_Holder* BKPR_Holder){

    BKPR_Holder->TSD = HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR0);
    BKPR_Holder->TSF = HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR1);

    BKPR_Holder->GAV = HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR2);
    BKPR_Holder->GANV = HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR3);

    BKPR_Holder->TCAV = HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR4);
    BKPR_Holder->TCANV = HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR5);

    BKPR_Holder->CV = HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR6);
    BKPR_Holder->CNV = HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR7);
    BKPR_Holder->CAS = HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR8);

    BKPR_Holder->TT = HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR9);

}
/**
  * @brief  Stops any ongoing LoRa modem operation and sets the modem to standby mode
  * @param  None
  * @retval None
  */
void FLoRa_Standby(void) {
    // Check the current operating mode
    if (SUBGRF_GetOperatingMode() != MODE_STDBY_RC) {
        // If the modem is not already in standby, command it to standby mode
        SUBGRF_SetStandby(STDBY_RC);
//        printf("LoRa modem operations stopped. Modem is now in standby mode.\n");
    } else {
        printf("Modem already in standby mode.\n");
    }
}
/*
 *  @Brief Set RTC BKR values form the FLoRa_RTC_BKPR_Holder
 *  @param FLoRa_RTC_BKPR_Holder pointer
 *  @return non
 */
void FLoRa_SetRTC_BKPR(FLoRa_RTC_BKPR_Holder* BKPR_Holder){

    if(HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR0) != BKPR_Holder->TSD)
    {

        HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR0,BKPR_Holder->TSD );

    }

    if(HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR1) != BKPR_Holder->TSF)
    {

        HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR1,BKPR_Holder->TSF);

    }

    if(HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR2) != BKPR_Holder->GAV)
    {

        HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR2,BKPR_Holder->GAV );

    }

    if(HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR3) != BKPR_Holder->GANV)
    {

        HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR3,BKPR_Holder->GANV);

    }

    if(HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR4) != BKPR_Holder->TCAV)
    {

        HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR4,BKPR_Holder->TCAV );

    }

    if(HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR5) != BKPR_Holder->TCANV)
    {

        HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR5,BKPR_Holder->TCANV);

    }

    if(HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR6) != BKPR_Holder->CV)
    {

        HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR6,BKPR_Holder->CV );

    }

    if(HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR7) != BKPR_Holder->CNV)
    {

        HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR7,BKPR_Holder->CNV);

    }

    if(HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR8) != BKPR_Holder->CAS)
    {

        HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR8,BKPR_Holder->CAS );

    }

    if(HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR9) != BKPR_Holder->TT)
    {

        HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR9,BKPR_Holder->TT );

    }

}
/*
 *  @Brief Enter_Standby_Mode
 *  @param Sleep Time in sec
 *  @return non
 */
//void FLoRa_Enter_Standby_Mode(uint16_t SleepTime, uint8_t WakeupPinConfig) {
//
//
//	//>>Setting the  wake up pin
//	HAL_SUBGHZ_DeInit(&hsubghz);
//	MX_RTC_Init();
////	WakeUpPinConfiguration(WakeupPinConfig);
//    //>> Setting the RTC wakeUpTimer
//
//    if(HAL_RTCEx_SetWakeUpTimer(&hrtc, SleepTime, RTC_WAKEUPCLOCK_CK_SPRE_16BITS) == HAL_OK)
//    {
//        printf("Lg: Timer started_for RTCCLK:- %u\n", SleepTime);
//    }
//
//    HAL_PWR_EnterSTANDBYMode();
//}
void FLoRa_Enter_Standby_Mode(uint16_t SleepTime, uint8_t WakeupPinConfig)
{

    printf("Lg: Going to Standby Mode for %u \n", SleepTime);

    HAL_Delay(100); // Give time for UART to flush


    HAL_SUBGHZ_DeInit(&hsubghz);

    // Reinit RTC if needed
    MX_RTC_Init();

    // Configure RTC Wakeup
    if(HAL_RTCEx_SetWakeUpTimer(&hrtc, SleepTime, RTC_WAKEUPCLOCK_CK_SPRE_16BITS) == HAL_OK)
    {
        printf("Lg: RTC Wakeup timer set for %u\n", SleepTime);
    }
    HAL_UART_DeInit(&huart2);  // << Add this if you're using UART1
    HAL_PWR_EnterSTANDBYMode();  // MCU will reset on wakeup
}

/*-------------AES--------------------*/

/*
 *  @Brief GetTimeOnAir is for get the Lora Time on air value
 *  @param AESKey array
 *  @return non
 */
void FLoRa_AES_Init(uint32_t AESkey[4])
{


	  hcryp.Instance = AES;
	  hcryp.Init.DataType = CRYP_DATATYPE_8B;
	  hcryp.Init.KeySize = CRYP_KEYSIZE_128B;
	  hcryp.Init.pKey = (uint32_t *)AESkey;
	  hcryp.Init.Algorithm = CRYP_AES_ECB;
	  hcryp.Init.DataWidthUnit = CRYP_DATAWIDTHUNIT_BYTE;
	  hcryp.Init.HeaderWidthUnit = CRYP_HEADERWIDTHUNIT_BYTE;
	  hcryp.Init.KeyIVConfigSkip = CRYP_KEYIVCONFIG_ALWAYS;
	  if (HAL_CRYP_Init(&hcryp) != HAL_OK)
	  {
	    Error_Handler();
	  }

}

/*
 *  @Brief To Decryption 16 Bytes of data array
 *  @param AESKey array and 16 Bytes of data array pointer
 *  @return Non
 */

void FLoRa_Decrypt16Bytes(uint32_t Key0, uint32_t Key1, uint32_t Key2,uint32_t Key3, uint8_t *DataPr) {

	//>> Decrypting the 16 byte payload
	uint32_t AESkey[4] ={0};
	AESkey[0] = Key0;  //Network key
	AESkey[1] = Key1;
	AESkey[2] = Key2;
	AESkey[3] = Key3;

	uint8_t EnData[16] = { 0 };

	FLoRa_AES_Init(AESkey);
	if (HAL_CRYP_Decrypt(&hcryp, (uint32_t*) DataPr, 16, (uint32_t*) EnData,TIMEOUT_VALUE) != HAL_OK) {
		printf("Wr: Decrypting is Failed\n");

	}
	else
	{
		memset(DataPr, 0, 16);

		memcpy(DataPr, EnData, 16);
	}

	HAL_CRYP_DeInit(&hcryp);

}

/*
 *  @Brief To Encrypt 16 Bytes of data array
 *  @param AESKey array and 16 Bytes of data array pointer
 *  @return Non
 */
void FLoRa_Encrypt16Bytes(uint32_t Key0, uint32_t Key1, uint32_t Key2,uint32_t Key3, uint8_t *DataPr) {

	//>> Decrypting the 16 byte payload

	uint32_t AESkey[4] ={0};
	AESkey[0] = Key0;  //Network key
	AESkey[1] = Key1;
	AESkey[2] = Key2;
	AESkey[3] = Key3;

	uint8_t EnData[16] = { 0 };
//	printf("Lg:- Decripted ");
//	for (int i=0;i<16;i++)
//	{
//	  printf("%2X ",DataPr[i]);
//	}
//	printf("\n");
	FLoRa_AES_Init(AESkey);
	if (HAL_CRYP_Encrypt(&hcryp, (uint32_t*) DataPr, 16, (uint32_t*) EnData,TIMEOUT_VALUE) != HAL_OK) {
		printf("Wr: Decrypting is Failed\n");

	}
	else
	{
		memset(DataPr, 0, 16);

		memcpy(DataPr, EnData, 16);
	}


	HAL_CRYP_DeInit(&hcryp);

}


/*-------------Radio--------------------*/
/*
 *  @Brief GPIO Init for Rf
 *  @param Non
 *  @return Non
 */
void FLoRa_GPIO_Init_Rf()
{
	 /*** GPIO Configuration (for debugging) ***/
	  /* DEBUG_SUBGHZSPI_NSSOUT = PA4
	   * DEBUG_SUBGHZSPI_SCKOUT = PA5
	   * DEBUG_SUBGHZSPI_MISOOUT = PA6
	   * DEBUG_SUBGHZSPI_MOSIOUT = PA7
	   * DEBUG_RF_HSE32RDY = PA10
	   * DEBUG_RF_NRESET = PA11
	   * DEBUG_RF_SMPSRDY = PB2
	   * DEBUG_RF_DTB1 = PB3 <---- Conflicts with RF_IRQ0
	   * DEBUG_RF_LDORDY = PB4
	   * RF_BUSY = PA12
	   * RF_IRQ0 = PB3
	   * RF_IRQ1 = PB5
	   * RF_IRQ2 = PB8
	   */

	  GPIO_InitTypeDef GPIO_InitStruct = {0};

	  // Enable GPIO Clocks
	  __HAL_RCC_GPIOA_CLK_ENABLE();
	  __HAL_RCC_GPIOB_CLK_ENABLE();

	  // DEBUG_SUBGHZSPI_{NSSOUT, SCKOUT, MSIOOUT, MOSIOUT} pins
	  GPIO_InitStruct.Pin = GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7;
	  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
	  GPIO_InitStruct.Pull = GPIO_NOPULL;
	  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	  GPIO_InitStruct.Alternate = GPIO_AF13_DEBUG_SUBGHZSPI;
	  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	  // DEBUG_RF_{HSE32RDY, NRESET} pins
	  GPIO_InitStruct.Pin = GPIO_PIN_10 | GPIO_PIN_11;
	  GPIO_InitStruct.Alternate = GPIO_AF13_DEBUG_RF;
	  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	  // DEBUG_RF_{SMPSRDY, LDORDY} pins
	  GPIO_InitStruct.Pin = GPIO_PIN_2 | GPIO_PIN_4;
	  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

	  // RF_BUSY pin
	  GPIO_InitStruct.Pin = GPIO_PIN_12;
	  GPIO_InitStruct.Alternate = GPIO_AF6_RF_BUSY;
	  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	  // RF_{IRQ0, IRQ1, IRQ2} pins
	  GPIO_InitStruct.Pin = GPIO_PIN_3 | GPIO_PIN_5 | GPIO_PIN_8;
	  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

}

/*
 *  @Brief Init the LoRa radio for Up-link
 *  @param Non
 *  @return Non
 */
void FLoRa_Init(void)
{
//	lcd_set_cursor(0, 1);
	FLoRa_Standby();
  // Initialize the hardware (SPI bus, TCXO control, RF switch)
  SUBGRF_Init(FLoRa_DioIrq);


  // Use DCDC converter if `DCDC_ENABLE` is defined in radio_conf.h
  // "By default, the SMPS clock detection is disabled and must be enabled before enabling the SMPS." (6.1 in RM0453)
  SUBGRF_WriteRegister(SUBGHZ_SMPSC0R, (SUBGRF_ReadRegister(SUBGHZ_SMPSC0R) | SMPS_CLK_DET_ENABLE));
  SUBGRF_SetRegulatorMode();

  // Use the whole 256-byte buffer for both TX and RX
  SUBGRF_SetBufferBaseAddress(0x00, 0x00);

  SUBGRF_SetRfFrequency(RF_Payload_FREQUENCY);

  SUBGRF_SetRfTxPower(TX_OUTPUT_POWER);


  SUBGRF_SetStopRxTimerOnPreambleDetect(false);

  SUBGRF_SetPacketType(PACKET_TYPE_LORA);

  SUBGRF_WriteRegister( REG_LR_SYNCWORD, ( LORA_MAC_PRIVATE_SYNCWORD >> 8 ) & 0xFF );
  SUBGRF_WriteRegister( REG_LR_SYNCWORD + 1, LORA_MAC_PRIVATE_SYNCWORD & 0xFF );




  switch(LORA_Radio_Setting)
    {
    case 0: printf("Radio Setting:0 BW=125, SF=8\n");
//    lcd_print("BW=125, SF=8");
    modulationParams.PacketType = PACKET_TYPE_LORA;
    modulationParams.Params.LoRa.Bandwidth = Bandwidths[1];
    modulationParams.Params.LoRa.CodingRate = (RadioLoRaCodingRates_t)1;
    modulationParams.Params.LoRa.LowDatarateOptimize = 0x00;
    modulationParams.Params.LoRa.SpreadingFactor = (RadioLoRaSpreadingFactors_t)8;
    SUBGRF_SetModulationParams(&modulationParams);

    break;
    case 1: printf("Radio Setting:1 BW=125, SF=9\n");
//    lcd_print("BW=125, SF=9");
    modulationParams.PacketType = PACKET_TYPE_LORA;
    modulationParams.Params.LoRa.Bandwidth = Bandwidths[1];
    modulationParams.Params.LoRa.CodingRate = (RadioLoRaCodingRates_t)1;
    modulationParams.Params.LoRa.LowDatarateOptimize = 0x00;
    modulationParams.Params.LoRa.SpreadingFactor = (RadioLoRaSpreadingFactors_t)9;
    SUBGRF_SetModulationParams(&modulationParams);

    break;
    case 2: printf("Radio Setting:2 BW=125, SF=10\n");
//    lcd_print("BW=125, SF=10");
    modulationParams.PacketType = PACKET_TYPE_LORA;
    modulationParams.Params.LoRa.Bandwidth = Bandwidths[1];
    modulationParams.Params.LoRa.CodingRate = (RadioLoRaCodingRates_t)1;
    modulationParams.Params.LoRa.LowDatarateOptimize = 0x00;
    modulationParams.Params.LoRa.SpreadingFactor = (RadioLoRaSpreadingFactors_t)10;
    SUBGRF_SetModulationParams(&modulationParams);

    break;
    case 3: printf("Radio Setting:3 BW=125, SF=11\n");
//    lcd_print("BW=125, SF=11");
    modulationParams.PacketType = PACKET_TYPE_LORA;
    modulationParams.Params.LoRa.Bandwidth = Bandwidths[1];
    modulationParams.Params.LoRa.CodingRate = (RadioLoRaCodingRates_t)1;
    modulationParams.Params.LoRa.LowDatarateOptimize = 0x01;
    modulationParams.Params.LoRa.SpreadingFactor = (RadioLoRaSpreadingFactors_t)11;
    SUBGRF_SetModulationParams(&modulationParams);

    break;
    case 4: printf("Radio Setting:4 BW=125, SF=12\n");
//    lcd_print("BW=125, SF=12");
    modulationParams.PacketType = PACKET_TYPE_LORA;
    modulationParams.Params.LoRa.Bandwidth = Bandwidths[1];
    modulationParams.Params.LoRa.CodingRate = (RadioLoRaCodingRates_t)1;
    modulationParams.Params.LoRa.LowDatarateOptimize = 0x01;
    modulationParams.Params.LoRa.SpreadingFactor = (RadioLoRaSpreadingFactors_t)12;
    SUBGRF_SetModulationParams(&modulationParams);

    break;
    case 5: printf("Radio Setting:5 BW=62.5, SF=9\n");
//    lcd_print("BW=62.5, SF=9");
    modulationParams.PacketType = PACKET_TYPE_LORA;
    modulationParams.Params.LoRa.Bandwidth = Bandwidths[0];
    modulationParams.Params.LoRa.CodingRate = (RadioLoRaCodingRates_t)1;
    modulationParams.Params.LoRa.LowDatarateOptimize = 0x00;
    modulationParams.Params.LoRa.SpreadingFactor = (RadioLoRaSpreadingFactors_t)9;
    SUBGRF_SetModulationParams(&modulationParams);

    break;
    case 6: printf("Radio Setting:6 BW=62.5, SF=10\n");
//    lcd_print("BW=62.5, SF=10");
    modulationParams.PacketType = PACKET_TYPE_LORA;
    modulationParams.Params.LoRa.Bandwidth = Bandwidths[0];
    modulationParams.Params.LoRa.CodingRate = (RadioLoRaCodingRates_t)1;
    modulationParams.Params.LoRa.LowDatarateOptimize = 0x01;
    modulationParams.Params.LoRa.SpreadingFactor = (RadioLoRaSpreadingFactors_t)10;
    SUBGRF_SetModulationParams(&modulationParams);

    break;
    case 7: printf("Radio Setting:7 BW=62.5, SF=11\n");
//    lcd_print("BW=62.5, SF=11");
    modulationParams.PacketType = PACKET_TYPE_LORA;
    modulationParams.Params.LoRa.Bandwidth = Bandwidths[0];
    modulationParams.Params.LoRa.CodingRate = (RadioLoRaCodingRates_t)1;
    modulationParams.Params.LoRa.LowDatarateOptimize = 0x01;
    modulationParams.Params.LoRa.SpreadingFactor = (RadioLoRaSpreadingFactors_t)11;
    SUBGRF_SetModulationParams(&modulationParams);

    break;
    case 8: printf("Radio Setting:8 BW=62.5, SF=12\n");
//    lcd_print("BW=62.5, SF=12");
    modulationParams.PacketType = PACKET_TYPE_LORA;
    modulationParams.Params.LoRa.Bandwidth = Bandwidths[0];
    modulationParams.Params.LoRa.CodingRate = (RadioLoRaCodingRates_t)1;
    modulationParams.Params.LoRa.LowDatarateOptimize = 0x01;
    modulationParams.Params.LoRa.SpreadingFactor = (RadioLoRaSpreadingFactors_t)12;
    SUBGRF_SetModulationParams(&modulationParams);

    break;
    case 9: printf("Radio Setting:9 BW=125, SF=11\n");
//    lcd_print("BW=125, SF=11");
    modulationParams.PacketType = PACKET_TYPE_LORA;
    modulationParams.Params.LoRa.Bandwidth = Bandwidths[1];
    modulationParams.Params.LoRa.CodingRate = (RadioLoRaCodingRates_t)1;
    modulationParams.Params.LoRa.LowDatarateOptimize = 0x01;
    modulationParams.Params.LoRa.SpreadingFactor = (RadioLoRaSpreadingFactors_t)11;
    SUBGRF_SetModulationParams(&modulationParams);
    break;
    default:
  	  break;
    }

  packetParams.PacketType = PACKET_TYPE_LORA;
  packetParams.Params.LoRa.CrcMode = LORA_CRC_ON;
  packetParams.Params.LoRa.HeaderType = LORA_PACKET_VARIABLE_LENGTH;
  packetParams.Params.LoRa.InvertIQ = LORA_IQ_NORMAL;
  packetParams.Params.LoRa.PayloadLength = 0xFF;
  packetParams.Params.LoRa.PreambleLength = LORA_PREAMBLE_LENGTH;
  SUBGRF_SetPacketParams(&packetParams);

  //SUBGRF_SetLoRaSymbNumTimeout(LORA_SYMBOL_TIMEOUT);

  // WORKAROUND - Optimizing the Inverted IQ Operation, see DS_SX1261-2_V1.2 datasheet chapter 15.4
  // RegIqPolaritySetup @address 0x0736
  SUBGRF_WriteRegister( 0x0736, SUBGRF_ReadRegister( 0x0736 ) | ( 1 << 2 ) );
//  printf("Lg:-FLoRa_Init End\n");
  // Perform radio calibration
  CalibrationParams_t calibParam;
  calibParam.Fields.RC64KEnable = 1;  // Enable RC 64kHz oscillator calibration
  calibParam.Fields.RC13MEnable = 1;  // Enable RC 13MHz oscillator calibration
  calibParam.Fields.PLLEnable = 1;    // Enable PLL calibration
  calibParam.Fields.ADCPulseEnable = 1; // Enable ADC Pulse calibration
  calibParam.Fields.ADCBulkNEnable = 1; // Enable ADC BulkN calibration
  calibParam.Fields.ADCBulkPEnable = 1; // Enable ADC BulkP calibration
  calibParam.Fields.ImgEnable = 1;     // Enable Image rejection calibration
  SUBGRF_Calibrate(calibParam);
}

/*
 *  @Brief Init the LoRa radio for down-link
 *  @param Non
 *  @return Non
 */
void FLoRa_AKT_Init(void)
{
  FLoRa_Standby();
//  lcd_set_cursor(0, 1);
  // Initialize the hardware (SPI bus, TCXO control, RF switch)
  SUBGRF_Init(FLoRa_DioIrq);


  // Use DCDC converter if `DCDC_ENABLE` is defined in radio_conf.h
  // "By default, the SMPS clock detection is disabled and must be enabled before enabling the SMPS." (6.1 in RM0453)
  SUBGRF_WriteRegister(SUBGHZ_SMPSC0R, (SUBGRF_ReadRegister(SUBGHZ_SMPSC0R) | SMPS_CLK_DET_ENABLE));
  SUBGRF_SetRegulatorMode();

  // Use the whole 256-byte buffer for both TX and RX
  SUBGRF_SetBufferBaseAddress(0x00, 0x00);

//  SUBGRF_SetRfFrequency(RF_Payload_FREQUENCY);

  SUBGRF_SetRfFrequency(RF_AKT_FREQUENCY);

  SUBGRF_SetRfTxPower(TX_OUTPUT_POWER);


  SUBGRF_SetStopRxTimerOnPreambleDetect(false);

  SUBGRF_SetPacketType(PACKET_TYPE_LORA);

  SUBGRF_WriteRegister( REG_LR_SYNCWORD, ( LORA_MAC_PRIVATE_SYNCWORD >> 8 ) & 0xFF );
  SUBGRF_WriteRegister( REG_LR_SYNCWORD + 1, LORA_MAC_PRIVATE_SYNCWORD & 0xFF );


  switch(LORA_Radio_Setting)
    {
    case 0: printf("Radio Setting:0 BW=125, SF=8\n");
//    lcd_print("BW=125, SF=8");
    modulationParams.PacketType = PACKET_TYPE_LORA;
    modulationParams.Params.LoRa.Bandwidth = Bandwidths[1];
    modulationParams.Params.LoRa.CodingRate = (RadioLoRaCodingRates_t)1;
    modulationParams.Params.LoRa.LowDatarateOptimize = 0x00;
    modulationParams.Params.LoRa.SpreadingFactor = (RadioLoRaSpreadingFactors_t)8;
    SUBGRF_SetModulationParams(&modulationParams);

    break;
    case 1: printf("Radio Setting:1 BW=125, SF=9\n");
//    lcd_print("BW=125, SF=9");
    modulationParams.PacketType = PACKET_TYPE_LORA;
    modulationParams.Params.LoRa.Bandwidth = Bandwidths[1];
    modulationParams.Params.LoRa.CodingRate = (RadioLoRaCodingRates_t)1;
    modulationParams.Params.LoRa.LowDatarateOptimize = 0x00;
    modulationParams.Params.LoRa.SpreadingFactor = (RadioLoRaSpreadingFactors_t)9;
    SUBGRF_SetModulationParams(&modulationParams);

    break;
    case 2: printf("Radio Setting:2 BW=125, SF=10\n");
//    lcd_print("BW=125, SF=10");
    modulationParams.PacketType = PACKET_TYPE_LORA;
    modulationParams.Params.LoRa.Bandwidth = Bandwidths[1];
    modulationParams.Params.LoRa.CodingRate = (RadioLoRaCodingRates_t)1;
    modulationParams.Params.LoRa.LowDatarateOptimize = 0x00;
    modulationParams.Params.LoRa.SpreadingFactor = (RadioLoRaSpreadingFactors_t)10;
    SUBGRF_SetModulationParams(&modulationParams);

    break;
    case 3: printf("Radio Setting:3 BW=125, SF=11\n");
//    lcd_print("BW=125, SF=11");
    modulationParams.PacketType = PACKET_TYPE_LORA;
    modulationParams.Params.LoRa.Bandwidth = Bandwidths[1];
    modulationParams.Params.LoRa.CodingRate = (RadioLoRaCodingRates_t)1;
    modulationParams.Params.LoRa.LowDatarateOptimize = 0x01;
    modulationParams.Params.LoRa.SpreadingFactor = (RadioLoRaSpreadingFactors_t)11;
    SUBGRF_SetModulationParams(&modulationParams);

    break;
    case 4: printf("Radio Setting:4 BW=125, SF=12\n");
//    lcd_print("BW=125, SF=12");
    modulationParams.PacketType = PACKET_TYPE_LORA;
    modulationParams.Params.LoRa.Bandwidth = Bandwidths[1];
    modulationParams.Params.LoRa.CodingRate = (RadioLoRaCodingRates_t)1;
    modulationParams.Params.LoRa.LowDatarateOptimize = 0x01;
    modulationParams.Params.LoRa.SpreadingFactor = (RadioLoRaSpreadingFactors_t)12;
    SUBGRF_SetModulationParams(&modulationParams);

    break;
    case 5: printf("Radio Setting:5 BW=62.5, SF=9\n");
//    lcd_print("BW=62.5, SF=9");
    modulationParams.PacketType = PACKET_TYPE_LORA;
    modulationParams.Params.LoRa.Bandwidth = Bandwidths[0];
    modulationParams.Params.LoRa.CodingRate = (RadioLoRaCodingRates_t)1;
    modulationParams.Params.LoRa.LowDatarateOptimize = 0x00;
    modulationParams.Params.LoRa.SpreadingFactor = (RadioLoRaSpreadingFactors_t)9;
    SUBGRF_SetModulationParams(&modulationParams);

    break;
    case 6: printf("Radio Setting:6 BW=62.5, SF=10\n");
//    lcd_print("BW=62.5, SF=10");
    modulationParams.PacketType = PACKET_TYPE_LORA;
    modulationParams.Params.LoRa.Bandwidth = Bandwidths[0];
    modulationParams.Params.LoRa.CodingRate = (RadioLoRaCodingRates_t)1;
    modulationParams.Params.LoRa.LowDatarateOptimize = 0x01;
    modulationParams.Params.LoRa.SpreadingFactor = (RadioLoRaSpreadingFactors_t)10;
    SUBGRF_SetModulationParams(&modulationParams);

    break;
    case 7: printf("Radio Setting:7 BW=62.5, SF=11\n");
//    lcd_print("BW=62.5, SF=11");
    modulationParams.PacketType = PACKET_TYPE_LORA;
    modulationParams.Params.LoRa.Bandwidth = Bandwidths[0];
    modulationParams.Params.LoRa.CodingRate = (RadioLoRaCodingRates_t)1;
    modulationParams.Params.LoRa.LowDatarateOptimize = 0x01;
    modulationParams.Params.LoRa.SpreadingFactor = (RadioLoRaSpreadingFactors_t)11;
    SUBGRF_SetModulationParams(&modulationParams);

    break;
    case 8: printf("Radio Setting:8 BW=62.5, SF=12\n");
//    lcd_print("BW=62.5, SF=12");
    modulationParams.PacketType = PACKET_TYPE_LORA;
    modulationParams.Params.LoRa.Bandwidth = Bandwidths[0];
    modulationParams.Params.LoRa.CodingRate = (RadioLoRaCodingRates_t)1;
    modulationParams.Params.LoRa.LowDatarateOptimize = 0x01;
    modulationParams.Params.LoRa.SpreadingFactor = (RadioLoRaSpreadingFactors_t)12;
    SUBGRF_SetModulationParams(&modulationParams);

    break;
    case 9: printf("Radio Setting:9 BW=125, SF=11\n");
//    lcd_print("BW=125, SF=11");
    modulationParams.PacketType = PACKET_TYPE_LORA;
    modulationParams.Params.LoRa.Bandwidth = Bandwidths[1];
    modulationParams.Params.LoRa.CodingRate = (RadioLoRaCodingRates_t)1;
    modulationParams.Params.LoRa.LowDatarateOptimize = 0x01;
    modulationParams.Params.LoRa.SpreadingFactor = (RadioLoRaSpreadingFactors_t)11;
    SUBGRF_SetModulationParams(&modulationParams);
    break;
    default:
  	  break;
    }



  packetParams.PacketType = PACKET_TYPE_LORA;
  packetParams.Params.LoRa.CrcMode = LORA_CRC_ON;
  packetParams.Params.LoRa.HeaderType = LORA_PACKET_VARIABLE_LENGTH;
  packetParams.Params.LoRa.InvertIQ = LORA_IQ_NORMAL;
  packetParams.Params.LoRa.PayloadLength = 0xFF;
  packetParams.Params.LoRa.PreambleLength = LORA_PREAMBLE_LENGTH;
  SUBGRF_SetPacketParams(&packetParams);

  //SUBGRF_SetLoRaSymbNumTimeout(LORA_SYMBOL_TIMEOUT);

  // WORKAROUND - Optimizing the Inverted IQ Operation, see DS_SX1261-2_V1.2 datasheet chapter 15.4
  // RegIqPolaritySetup @address 0x0736
  SUBGRF_WriteRegister( 0x0736, SUBGRF_ReadRegister( 0x0736 ) | ( 1 << 2 ) );

  // Perform radio calibration
  CalibrationParams_t calibParam;
  calibParam.Fields.RC64KEnable = 1;  // Enable RC 64kHz oscillator calibration
  calibParam.Fields.RC13MEnable = 1;  // Enable RC 13MHz oscillator calibration
  calibParam.Fields.PLLEnable = 1;    // Enable PLL calibration
  calibParam.Fields.ADCPulseEnable = 1; // Enable ADC Pulse calibration
  calibParam.Fields.ADCBulkNEnable = 1; // Enable ADC BulkN calibration
  calibParam.Fields.ADCBulkPEnable = 1; // Enable ADC BulkP calibration
  calibParam.Fields.ImgEnable = 1;     // Enable Image rejection calibration
  SUBGRF_Calibrate(calibParam);

}

/*
 *  @Brief To Update the  Active Status of the Radio operation
 *  @param RadioIrqMasks_t
 *  @return Non
 */
void FLoRa_DioIrq(RadioIrqMasks_t radioIrq)
{
  switch (radioIrq)
  {
    case IRQ_TX_DONE:
    	activeStatus = Status_TxDone;

      break;
    case IRQ_RX_DONE:
    	activeStatus = Status_RxDone;

      break;
    case IRQ_RX_TX_TIMEOUT:
      if (SUBGRF_GetOperatingMode() == MODE_TX)
      {
    	  activeStatus = Status_TxTimeOut;

      }
      else if (SUBGRF_GetOperatingMode() == MODE_RX)
      {
    	  activeStatus = Status_RxTimeOut;

      }
      break;
    case IRQ_CRC_ERROR:
    	activeStatus = Status_RxError;

      break;//
    case IRQ_CAD_CLEAR:
    	SUBGRF_SetStandby( STDBY_RC );
    	activeStatus = Status_CAD_Clear;

      break;
    case IRQ_CAD_DETECTED:
    	SUBGRF_SetStandby( STDBY_RC );
    	activeStatus = Status_CAD_Detected;


      break;
    default:

      break;
  }

}

/*
 *  @Brief Clear the Active Status of the Radio operation
 *  @param Non
 *  @return Non
 */
void FLoRa_ClearActiveStatus(void)
{
	activeStatus = Status_Null;
}

/*
 *  @Brief Get the Active Status of the Radio operation
 *  @param Non
 *  @return FLoRa_Mode
 */
FLoRa_Mode FLoRa_GetActiveStatus(void)
{

	return activeStatus;
}

/*
 *  @Brief To Activate the CAD operation
 *  @param Non
 *  @return Non
 */
void FLoRA_CAD()
{

	/* RF switch configuration */
	    SUBGRF_SetSwitch( RFO_HP, RFSWITCH_RX );
	    SUBGRF_SetDioIrqParams( IRQ_CAD_CLEAR | IRQ_CAD_DETECTED,
	                            IRQ_CAD_CLEAR | IRQ_CAD_DETECTED,
	                            IRQ_RADIO_NONE,
	                            IRQ_RADIO_NONE );
	    SUBGRF_SetCad();
}

/**
  * @brief  To Send the Data through LoRa
  * @param  Data pointer and Size
  * @retval None
  */
void FLoRa_Tx(uint8_t*Data, uint8_t size)
{
    SUBGRF_SetDioIrqParams( IRQ_TX_DONE | IRQ_RX_TX_TIMEOUT,
                            IRQ_TX_DONE | IRQ_RX_TX_TIMEOUT,
                            IRQ_RADIO_NONE,
                            IRQ_RADIO_NONE );
    SUBGRF_SetSwitch(RFO_HP, RFSWITCH_TX);
    // Workaround 5.1 in DS.SX1261-2.W.APP (before each packet transmission)
    SUBGRF_WriteRegister(0x0889, (SUBGRF_ReadRegister(0x0889) | 0x04));

    packetParams.Params.LoRa.PayloadLength = size ;
    SUBGRF_SetPacketParams(&packetParams);
    SUBGRF_SendPayload(Data,size, 960000);
}

/**
  * @brief  Entry actions for the RX sub-state of the Master state
  * @param  RxTxPa pointer to FSM context
  * @retval None
  */
void FLoRa_Rx(FLoRa_RxTxPa *const RxTxPa)
{
  //HAL_UART_Transmit(&huart2, (uint8_t *)"Master Rx start\r\n", 17, HAL_MAX_DELAY);

  SUBGRF_SetDioIrqParams( IRQ_RX_DONE | IRQ_RX_TX_TIMEOUT | IRQ_CRC_ERROR | IRQ_HEADER_ERROR,
                          IRQ_RX_DONE | IRQ_RX_TX_TIMEOUT | IRQ_CRC_ERROR | IRQ_HEADER_ERROR,
                          IRQ_RADIO_NONE,
                          IRQ_RADIO_NONE );
  SUBGRF_SetSwitch(RFO_HP, RFSWITCH_RX);

  packetParams.Params.LoRa.PayloadLength = 0xFF;
  SUBGRF_SetPacketParams(&packetParams);
  SUBGRF_SetRx((RxTxPa->rxTimeout) << 6);

}

/**
  * @brief  Process the RX Done event
  * @param  RxTxPa pointer to FSM context
  * @retval None
  */
void FLoRa_GetRxPayload( FLoRa_RxTxPa * RxTxPa,PacketStatus_t* packetStatus)
{
    // Workaround 15.3 in DS.SX1261-2.W.APP (because following RX w/ timeout sequence)
    SUBGRF_WriteRegister(0x0920, 0x00);
    SUBGRF_WriteRegister(0x0944, (SUBGRF_ReadRegister(0x0944) | 0x02));

    memset(RxTxPa->rxBuffer,0,sizeof(RxTxPa->rxBuffer));

    SUBGRF_GetPayload(RxTxPa->rxBuffer, &RxTxPa->rxSize, 0xFF);
    SUBGRF_GetPacketStatus(packetStatus);
    printf("\nReceived Data of %u bytes= ",RxTxPa->rxSize);
	for(uint8_t id = 0; id < RxTxPa->rxSize;id++)
	{
		printf("%02X,",RxTxPa->rxBuffer[id]);
	}
	printf("\n");
}

//static void WakeUpPinConfiguration(uint8_t config) {
//    // Check configuration for Pin 1
//    if ((config & 0x03) != 0) { // If the first two bits are not 0, pin 1 is configured
//    	if(config & 0x01)
//    	{
//
//    		if(HAL_GPIO_ReadPin(UpLevelPin_GPIO_Port, UpLevelPin_Pin))
//    		{
//    			printf("Lg: PA0 in HIGH Setting Wakeup PA0 to LOW\n");
//    			HAL_PWR_EnableWakeUpPin(PWR_WAKEUP_PIN1_LOW);
//    		}
//    		else
//    		{
//    			printf("Lg: PA0 in LOW Setting Wakeup PA0 to HIGH\n");
//    			HAL_PWR_EnableWakeUpPin(PWR_WAKEUP_PIN1_HIGH);
//    		}
//
//
////    		if((config & 0x02) >> 1)
////    		{
////    			printf("Lg: Enable Wake up Pin1 level High\n");
////    			HAL_PWR_EnableWakeUpPin(PWR_WAKEUP_PIN1_HIGH);
////    		}
////    		else
////    		{
////    			printf("Lg: Enable Wake up Pin1 level Low\n");
////    			HAL_PWR_EnableWakeUpPin(PWR_WAKEUP_PIN1_LOW);
////    		}
//    	}
//
//
//    }
//
//    // Check configuration for Pin 2
//    if ((config & 0x0C) != 0) { // If the first two bits are not 0, pin 1 is configured
//    	if((config & 0x04) >> 2)
//    	{
//    		if(HAL_GPIO_ReadPin(DownLevelPin_GPIO_Port, DownLevelPin_Pin))
//    		{
//    			printf("Lg: PA0 in HIGH Setting Wakeup PA1 to LOW\n");
//    			HAL_PWR_EnableWakeUpPin(PWR_WAKEUP_PIN2_LOW);
//    		}
//    		else
//    		{
//    			printf("Lg: PA0 in LOW Setting Wakeup PA1 to HIGH\n");
//    			HAL_PWR_EnableWakeUpPin(PWR_WAKEUP_PIN2_HIGH);
//    		}
////    		if((config & 0x08) >> 3)
////    		{
////    			printf("Lg: Enable Wake up Pin2 level High\n");
////    			HAL_PWR_EnableWakeUpPin(PWR_WAKEUP_PIN2_HIGH);
////    		}
////    		else
////    		{
////    			printf("Lg: Enable Wake up Pin2 level Low\n");
////    			HAL_PWR_EnableWakeUpPin(PWR_WAKEUP_PIN2_LOW);
////    		}
//    	}
//    }
//
//
//    // Check configuration for Pin 3
//
//    if ((config & 0x30) != 0) { // If the first two bits are not 0, pin 1 is configured
//    	if((config & 0x10) >> 4)
//    	{
////    		if((config & 0x20) >> 5)
////    		{
////    			printf("Lg: Enable Wake up Pin3 level High\n");
////    			HAL_PWR_EnableWakeUpPin(PWR_WAKEUP_PIN3_HIGH);
////    		}
////    		else
////    		{
////    			printf("Lg: Enable Wake up Pin3 level Low\n");
////    			HAL_PWR_EnableWakeUpPin(PWR_WAKEUP_PIN3_LOW);
////    		}
//    	}
//
//
//    }
//}
//


