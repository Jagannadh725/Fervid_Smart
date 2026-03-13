#ifndef PCF8523_H
#define PCF8523_H

#include "stm32wlxx_hal.h"

// I2C address for the PCF8523 RTC module
#define PCF8523_ADDRESS 0x68

// Registers of the PCF8523 RTC module
// Add additional register addresses as needed based on the PCF8523 datasheet
#define PCF8523_REG_CONTROL_1 0x00
#define PCF8523_REG_CONTROL_2 0x01
#define PCF8523_REG_CONTROL_3 0x02
#define PCF8523_REG_SECONDS   0x03
#define PCF8523_REG_MINUTES   0x04
#define PCF8523_REG_HOURS     0x05
#define PCF8523_REG_DAYS      0x06
#define PCF8523_REG_WEEKDAYS  0x07
#define PCF8523_REG_MONTHS    0x08
#define PCF8523_REG_YEARS     0x09

#define PCF8523_ALARM_MINUTES_REG 0x0A
#define PCF8523_ALARM_HOURS_REG   0x0B
#define PCF8523_ALARM_DAY_REG     0x0C
#define PCF8523_ALARM_WEEKDAY_REG 0x0D
#define ALARM_FLAG_BIT 2  // AF bit in the Control_2 register
// Structure to hold time data
typedef struct {
    uint8_t seconds;
    uint8_t minutes;
    uint8_t hours;
    uint8_t day;      // Day of the month
    uint8_t weekday;  // Day of the week
    uint8_t month;
    uint8_t year;
} PCF8523_Time;
typedef struct {

    uint8_t minutes;
    uint8_t hours;
    uint8_t day;      // Day of the month
    uint8_t weekday;  // Day of the week
} PCF8523_AlarmTime;
// Function declarations
void PCF8523_GetAlarm(I2C_HandleTypeDef *hi2c, PCF8523_AlarmTime *alarmTime);
void PCF8523_SetAlarm(I2C_HandleTypeDef *hi2c, PCF8523_AlarmTime *alarmTime);
void PCF8523_Init(I2C_HandleTypeDef *hi2c);
void PCF8523_SetTime(I2C_HandleTypeDef *hi2c, PCF8523_Time *time);
void PCF8523_GetTime(I2C_HandleTypeDef *hi2c, PCF8523_Time *time);

#endif // PCF8523_H
