################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (12.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Drivers/Radio/misc/stm32_mem.c 

OBJS += \
./Drivers/Radio/misc/stm32_mem.o 

C_DEPS += \
./Drivers/Radio/misc/stm32_mem.d 


# Each subdirectory must supply rules for building sources it contributes
Drivers/Radio/misc/%.o Drivers/Radio/misc/%.su Drivers/Radio/misc/%.cyclo: ../Drivers/Radio/misc/%.c Drivers/Radio/misc/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DCORE_CM4 -DUSE_HAL_DRIVER -DSTM32WLE5xx -c -I../Core/Inc -I../Drivers/STM32WLxx_HAL_Driver/Inc -I../Drivers/STM32WLxx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32WLxx/Include -I../Drivers/CMSIS/Include -I"E:/projects/GitLinkedCode/FloRA_GW_RAK/Gateway-and-bootloader/Gateway/GW_R_TCXO/Drivers/Radio" -I"E:/projects/GitLinkedCode/FloRA_GW_RAK/Gateway-and-bootloader/Gateway/GW_R_TCXO/Drivers/BSP/STM32WLxx_Nucleo" -I"E:/projects/GitLinkedCode/FloRA_GW_RAK/Gateway-and-bootloader/Gateway/GW_R_TCXO/Drivers/Radio/conf" -I"E:/projects/GitLinkedCode/FloRA_GW_RAK/Gateway-and-bootloader/Gateway/GW_R_TCXO/Drivers/Radio/misc" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Drivers-2f-Radio-2f-misc

clean-Drivers-2f-Radio-2f-misc:
	-$(RM) ./Drivers/Radio/misc/stm32_mem.cyclo ./Drivers/Radio/misc/stm32_mem.d ./Drivers/Radio/misc/stm32_mem.o ./Drivers/Radio/misc/stm32_mem.su

.PHONY: clean-Drivers-2f-Radio-2f-misc

