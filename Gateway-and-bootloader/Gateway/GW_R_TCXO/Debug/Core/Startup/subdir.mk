################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (12.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
S_SRCS += \
../Core/Startup/startup_stm32wle5ccux.s 

OBJS += \
./Core/Startup/startup_stm32wle5ccux.o 

S_DEPS += \
./Core/Startup/startup_stm32wle5ccux.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Startup/%.o: ../Core/Startup/%.s Core/Startup/subdir.mk
	arm-none-eabi-gcc -mcpu=cortex-m4 -g3 -DDEBUG -c -I"E:/projects/GitLinkedCode/FloRA_GW_RAK/Gateway-and-bootloader/Gateway/GW_R_TCXO/Drivers/Radio" -I"E:/projects/GitLinkedCode/FloRA_GW_RAK/Gateway-and-bootloader/Gateway/GW_R_TCXO/Drivers/BSP/STM32WLxx_Nucleo" -I"E:/projects/GitLinkedCode/FloRA_GW_RAK/Gateway-and-bootloader/Gateway/GW_R_TCXO/Drivers/Radio/conf" -I"E:/projects/GitLinkedCode/FloRA_GW_RAK/Gateway-and-bootloader/Gateway/GW_R_TCXO/Drivers/Radio/misc" -x assembler-with-cpp -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@" "$<"

clean: clean-Core-2f-Startup

clean-Core-2f-Startup:
	-$(RM) ./Core/Startup/startup_stm32wle5ccux.d ./Core/Startup/startup_stm32wle5ccux.o

.PHONY: clean-Core-2f-Startup

