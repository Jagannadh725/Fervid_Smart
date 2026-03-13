/////*
//// * DateValid.c
//// *
//// *  Created on: Mar 29, 2024
//// *      Author: fervi
//// */
////
////#include "stm32wlxx.h"
////#include "PCF8523.h"
////#include "DataFormats.h"
////extern  I2C_HandleTypeDef hi2c2;
////// Forward declarations of utility functions
////
////
////
//void CheckingAckTime(I2C_HandleTypeDef *hi2c, RTC_HandleTypeDef *hrtc, FLoRa_AKL_Struct *ackData) {
//    // First, verify that the time in the acknowledgement data is valid
//    if (!IsValidAckTime(ackData)) {
//        printf("Invalid time in acknowledgement data.\n");
//        return;
//    }
//
//    // Assuming PCF8523_Time and functions for getting PCF RTC and internal RTC time are defined elsewhere
//    PCF8523_Time currentPCFTime;
//    PCF8523_GetTime(hi2c, &currentPCFTime); // You'll need to implement or adjust this call accordingly
//
//    // Compare PCF RTC time with acknowledgement time
//    if (GetTimeDifferenceInSeconds(&currentPCFTime, ackData) > 60) {
//        // The time difference is more than 60 seconds, update PCF RTC and internal RTC
//        PCF8523_Time newPCFTime;
//        newPCFTime.hours = ackData->Hours;
//        newPCFTime.minutes = ackData->Minutes;
//        newPCFTime.day = ackData->Date;
//        newPCFTime.month = ackData->Month;
//        newPCFTime.year = ackData->year;
//        PCF8523_SetTime(&hi2c2, &newPCFTime); // You'll need to implement this function
//
//
//        // Assuming you also want to update the internal RTC
//        RTC_TimeTypeDef newSTime;
//        RTC_DateTypeDef newSDate;
//        newSTime.Hours = ackData->Hours;
//        newSTime.Minutes = ackData->Minutes;
//        newSTime.Seconds = 0; // Assuming seconds are not provided in ackData
//        newSDate.Date = ackData->Date;
//        newSDate.Month = ackData->Month;
//        newSDate.Year = ackData->year;
//        SetInternalRTC_Time(hrtc, &newSTime, &newSDate); // You'll need to implement this function
//    }
//}
////
////int IsValidAckTime(FLoRa_AKL_Struct *ackTime) {
////    // Simple validity checks, add more as necessary
////    if (ackTime->Hours < 24 && ackTime->Minutes < 60 && ackTime->Date <= 31 && ackTime->Month <= 12 && ackTime->year >= 20) {
////        return 1; // Time is considered valid
////    }
////    return 0; // Time is invalid
////}
////
////int GetTimeDifferenceInSeconds(PCF8523_Time *pcfTime, FLoRa_AKL_Struct *ackTime) {
////    // Convert both times to seconds since some epoch or simply calculate the difference in seconds
////    // This is a simplified example. You'll need to account for days, months, and potentially years.
////    int pcfTimeInSeconds = pcfTime->hours * 3600 + pcfTime->minutes * 60;
////    int ackTimeInSeconds = ackTime->Hours * 3600 + ackTime->Minutes * 60;
////
////    return ackTimeInSeconds - pcfTimeInSeconds;
////}
