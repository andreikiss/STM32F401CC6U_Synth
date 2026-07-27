################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Core/Src/DSP-Filter.c \
../Core/Src/MIDI_CCs.c \
../Core/Src/adsr.c \
../Core/Src/main.c \
../Core/Src/math_tools.c \
../Core/Src/oscillators.c \
../Core/Src/parameterFuncs.c \
../Core/Src/stm32f4xx_hal_msp.c \
../Core/Src/stm32f4xx_it.c \
../Core/Src/syscalls.c \
../Core/Src/sysmem.c \
../Core/Src/system_stm32f4xx.c \
../Core/Src/waveGen.c 

OBJS += \
./Core/Src/DSP-Filter.o \
./Core/Src/MIDI_CCs.o \
./Core/Src/adsr.o \
./Core/Src/main.o \
./Core/Src/math_tools.o \
./Core/Src/oscillators.o \
./Core/Src/parameterFuncs.o \
./Core/Src/stm32f4xx_hal_msp.o \
./Core/Src/stm32f4xx_it.o \
./Core/Src/syscalls.o \
./Core/Src/sysmem.o \
./Core/Src/system_stm32f4xx.o \
./Core/Src/waveGen.o 

C_DEPS += \
./Core/Src/DSP-Filter.d \
./Core/Src/MIDI_CCs.d \
./Core/Src/adsr.d \
./Core/Src/main.d \
./Core/Src/math_tools.d \
./Core/Src/oscillators.d \
./Core/Src/parameterFuncs.d \
./Core/Src/stm32f4xx_hal_msp.d \
./Core/Src/stm32f4xx_it.d \
./Core/Src/syscalls.d \
./Core/Src/sysmem.d \
./Core/Src/system_stm32f4xx.d \
./Core/Src/waveGen.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Src/%.o Core/Src/%.su Core/Src/%.cyclo: ../Core/Src/%.c Core/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F401xC -c -I../Core/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Core-2f-Src

clean-Core-2f-Src:
	-$(RM) ./Core/Src/DSP-Filter.cyclo ./Core/Src/DSP-Filter.d ./Core/Src/DSP-Filter.o ./Core/Src/DSP-Filter.su ./Core/Src/MIDI_CCs.cyclo ./Core/Src/MIDI_CCs.d ./Core/Src/MIDI_CCs.o ./Core/Src/MIDI_CCs.su ./Core/Src/adsr.cyclo ./Core/Src/adsr.d ./Core/Src/adsr.o ./Core/Src/adsr.su ./Core/Src/main.cyclo ./Core/Src/main.d ./Core/Src/main.o ./Core/Src/main.su ./Core/Src/math_tools.cyclo ./Core/Src/math_tools.d ./Core/Src/math_tools.o ./Core/Src/math_tools.su ./Core/Src/oscillators.cyclo ./Core/Src/oscillators.d ./Core/Src/oscillators.o ./Core/Src/oscillators.su ./Core/Src/parameterFuncs.cyclo ./Core/Src/parameterFuncs.d ./Core/Src/parameterFuncs.o ./Core/Src/parameterFuncs.su ./Core/Src/stm32f4xx_hal_msp.cyclo ./Core/Src/stm32f4xx_hal_msp.d ./Core/Src/stm32f4xx_hal_msp.o ./Core/Src/stm32f4xx_hal_msp.su ./Core/Src/stm32f4xx_it.cyclo ./Core/Src/stm32f4xx_it.d ./Core/Src/stm32f4xx_it.o ./Core/Src/stm32f4xx_it.su ./Core/Src/syscalls.cyclo ./Core/Src/syscalls.d ./Core/Src/syscalls.o ./Core/Src/syscalls.su ./Core/Src/sysmem.cyclo ./Core/Src/sysmem.d ./Core/Src/sysmem.o ./Core/Src/sysmem.su ./Core/Src/system_stm32f4xx.cyclo ./Core/Src/system_stm32f4xx.d ./Core/Src/system_stm32f4xx.o ./Core/Src/system_stm32f4xx.su ./Core/Src/waveGen.cyclo ./Core/Src/waveGen.d ./Core/Src/waveGen.o ./Core/Src/waveGen.su

.PHONY: clean-Core-2f-Src

