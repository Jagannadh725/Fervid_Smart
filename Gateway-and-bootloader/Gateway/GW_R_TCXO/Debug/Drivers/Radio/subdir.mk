################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (12.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Drivers/Radio/FLoRa\ api.c \
../Drivers/Radio/radio_board_if.c \
../Drivers/Radio/radio_driver.c 

OBJS += \
./Drivers/Radio/FLoRa\ api.o \
./Drivers/Radio/radio_board_if.o \
./Drivers/Radio/radio_driver.o 

C_DEPS += \
./Drivers/Radio/FLoRa\ api.d \
./Drivers/Radio/radio_board_if.d \
./Drivers/Radio/radio_driver.d 


# Each subdirectory must supply rules for building sources it contributes
Drivers/Radio/FLoRa\ api.o: ../Drivers/Radio/FLoRa\ api.c Drivers/Radio/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DCORE_CM4 -DUSE_HAL_DRIVER -DSTM32WLE5xx -c -I../Core/Inc -I../Drivers/STM32WLxx_HAL_Driver/Inc -I../Drivers/STM32WLxx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32WLxx/Include -I../Drivers/CMSIS/Include -I"E:/projects/GitLinkedCode/FloRA_GW_RAK/Gateway-and-bootloader/Gateway/GW_R_TCXO/Drivers/Radio" -I"E:/projects/GitLinkedCode/FloRA_GW_RAK/Gateway-and-bootloader/Gateway/GW_R_TCXO/Drivers/BSP/STM32WLxx_Nucleo" -I"E:/projects/GitLinkedCode/FloRA_GW_RAK/Gateway-and-bootloader/Gateway/GW_R_TCXO/Drivers/Radio/conf" -I"E:/projects/GitLinkedCode/FloRA_GW_RAK/Gateway-and-bootloader/Gateway/GW_R_TCXO/Drivers/Radio/misc" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"Drivers/Radio/FLoRa api.d" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"
Drivers/Radio/%.o Drivers/Radio/%.su Drivers/Radio/%.cyclo: ../Drivers/Radio/%.c Drivers/Radio/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DCORE_CM4 -DUSE_HAL_DRIVER -DSTM32WLE5xx -c -I../Core/Inc -I../Drivers/STM32WLxx_HAL_Driver/Inc -I../Drivers/STM32WLxx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32WLxx/Include -I../Drivers/CMSIS/Include -I"E:/projects/GitLinkedCode/FloRA_GW_RAK/Gateway-and-bootloader/Gateway/GW_R_TCXO/Drivers/Radio" -I"E:/projects/GitLinkedCode/FloRA_GW_RAK/Gateway-and-bootloader/Gateway/GW_R_TCXO/Drivers/BSP/STM32WLxx_Nucleo" -I"E:/projects/GitLinkedCode/FloRA_GW_RAK/Gateway-and-bootloader/Gateway/GW_R_TCXO/Drivers/Radio/conf" -I"E:/projects/GitLinkedCode/FloRA_GW_RAK/Gateway-and-bootloader/Gateway/GW_R_TCXO/Drivers/Radio/misc" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Drivers-2f-Radio

clean-Drivers-2f-Radio:
	-$(RM) ./Drivers/Radio/FLoRa\ api.cyclo ./Drivers/Radio/FLoRa\ api.d ./Drivers/Radio/FLoRa\ api.o ./Drivers/Radio/FLoRa\ api.su ./Drivers/Radio/radio_board_if.cyclo ./Drivers/Radio/radio_board_if.d ./Drivers/Radio/radio_board_if.o ./Drivers/Radio/radio_board_if.su ./Drivers/Radio/radio_driver.cyclo ./Drivers/Radio/radio_driver.d ./Drivers/Radio/radio_driver.o ./Drivers/Radio/radio_driver.su

.PHONY: clean-Drivers-2f-Radio

