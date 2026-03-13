#include "PCF8523.h"

#include "stdio.h"
//#include "st"

uint8_t BinToBCD(uint8_t val);
uint8_t BCDToBin(uint8_t val);
// Helper function to write a single byte to a register
static HAL_StatusTypeDef PCF8523_WriteByte(I2C_HandleTypeDef *hi2c, uint8_t reg, uint8_t data) {
    uint8_t buffer[2];
    buffer[0] = reg;
    buffer[1] = data;
    return HAL_I2C_Master_Transmit(hi2c, PCF8523_ADDRESS << 1, buffer, 2, 1000);


}

//// Helper function to read a single byte from a register
//static HAL_StatusTypeDef PCF8523_ReadByte(I2C_HandleTypeDef *hi2c, uint8_t reg, uint8_t *data) {
//    HAL_StatusTypeDef status = HAL_I2C_Master_Transmit(hi2c, PCF8523_ADDRESS << 1, &reg, 1, 1000);
//    if (status != HAL_OK) {
//        return status;
//    }
//    return HAL_I2C_Master_Receive(hi2c, PCF8523_ADDRESS << 1, data, 1, 1000);
//}

void PCF8523_Init(I2C_HandleTypeDef *hi2c) {
    // Set the control registers for the PCF8523
    // Example: set CONTROL_1 register to default, CONTROL_3 to battery switch-over mode
    PCF8523_WriteByte(hi2c, 0x00, 0x00); // CONTROL_1
    PCF8523_WriteByte(hi2c, 0x02, 0x00); // CONTROL_3
}

void PCF8523_SetTime(I2C_HandleTypeDef *hi2c, PCF8523_Time *time) {
    uint8_t buffer[8]={0};

    buffer[0] = PCF8523_REG_SECONDS;
    buffer[1] = BinToBCD(time->seconds);
    buffer[2] = BinToBCD(time->minutes);
    buffer[3] = BinToBCD(time->hours);
    buffer[4] = BinToBCD(time->day);
    buffer[5] = BinToBCD(time->weekday);
    buffer[6] = BinToBCD(time->month);
    buffer[7] = BinToBCD(time->year);

    HAL_I2C_Master_Transmit(hi2c, PCF8523_ADDRESS << 1, buffer, sizeof(buffer), 1000);
}

void PCF8523_GetTime(I2C_HandleTypeDef *hi2c, PCF8523_Time *time) {
    uint8_t buffer[7]={0};
    uint8_t reg = PCF8523_REG_SECONDS;

	 HAL_I2C_Master_Transmit(hi2c, PCF8523_ADDRESS << 1, &reg, 1, 1000);
	 HAL_I2C_Master_Receive(hi2c, PCF8523_ADDRESS << 1, buffer, sizeof(buffer), 1000);

    time->seconds = BCDToBin(buffer[0]);
    if(time->seconds > 79)
    {
    	time->seconds -= 80;
    }
    time->minutes = BCDToBin(buffer[1]);
    time->hours   = BCDToBin(buffer[2]);
    time->day     = BCDToBin(buffer[3]);
    time->weekday = BCDToBin(buffer[4]);
    time->month   = BCDToBin(buffer[5]);
    time->year    = BCDToBin(buffer[6]);

}

void PCF8523_EnableAlarm(I2C_HandleTypeDef *hi2c) {
    uint8_t ctrl_reg;
    HAL_I2C_Mem_Read(hi2c, PCF8523_ADDRESS << 1, PCF8523_REG_CONTROL_2, I2C_MEMADD_SIZE_8BIT, &ctrl_reg, 1, 1000);
    ctrl_reg |= (1 << ALARM_FLAG_BIT);  // Set the alarm flag bit
    HAL_I2C_Mem_Write(hi2c, PCF8523_ADDRESS << 1, PCF8523_REG_CONTROL_2, I2C_MEMADD_SIZE_8BIT, &ctrl_reg, 1, 1000);
}

void PCF8523_DisableAlarm(I2C_HandleTypeDef *hi2c) {
    uint8_t ctrl_reg;
    HAL_I2C_Mem_Read(hi2c, PCF8523_ADDRESS << 1, PCF8523_REG_CONTROL_2, I2C_MEMADD_SIZE_8BIT, &ctrl_reg, 1, 1000);
    ctrl_reg &= ~(1 << ALARM_FLAG_BIT);  // Clear the alarm flag bit
    HAL_I2C_Mem_Write(hi2c, PCF8523_ADDRESS << 1, PCF8523_REG_CONTROL_2, I2C_MEMADD_SIZE_8BIT, &ctrl_reg, 1, 1000);
}
void PCF8523_SetAlarm(I2C_HandleTypeDef *hi2c, PCF8523_AlarmTime *alarmTime) {
    uint8_t buffer[5];

    buffer[0] = PCF8523_ALARM_MINUTES_REG;
    buffer[1] = BinToBCD(alarmTime->minutes);
    buffer[2] = BinToBCD(alarmTime->hours);
    buffer[3] = BinToBCD(alarmTime->day);
    buffer[4] = BinToBCD(alarmTime->weekday);

    HAL_I2C_Master_Transmit(hi2c, (PCF8523_ADDRESS << 1) | 0x01, buffer, 5, 1000);
}
void PCF8523_GetAlarm(I2C_HandleTypeDef *hi2c, PCF8523_AlarmTime *alarmTime) {
    uint8_t buffer[4];

    // Read the alarm time registers
    HAL_I2C_Mem_Read(hi2c, PCF8523_ADDRESS << 1, PCF8523_ALARM_MINUTES_REG, I2C_MEMADD_SIZE_8BIT, buffer, 4, 1000);

    // Convert from BCD to binary
    alarmTime->minutes = BCDToBin(buffer[0]);
    alarmTime->hours = BCDToBin(buffer[1]);
    alarmTime->day = BCDToBin(buffer[2]);
    alarmTime->weekday = BCDToBin(buffer[3]);
}
uint8_t BinToBCD(uint8_t val) {
    return ((val / 10) << 4) | (val % 10);
}
uint8_t BCDToBin(uint8_t val) {
    return ((val >> 4) * 10) + (val & 0x0F);
}
