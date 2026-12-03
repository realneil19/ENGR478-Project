################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Src/BAK/eth1_baremetal.c 

OBJS += \
./Src/BAK/eth1_baremetal.o 

C_DEPS += \
./Src/BAK/eth1_baremetal.d 


# Each subdirectory must supply rules for building sources it contributes
Src/BAK/%.o Src/BAK/%.su Src/BAK/%.cyclo: ../Src/BAK/%.c Src/BAK/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m55 -std=gnu11 -g3 -DDEBUG -DSTM32N6 -DSTM32 -DSTM32N657X0HxQ -c -I../Inc -I"/home/mfuhrman/STM32CubeIDE/workspace_2.2.0/Audio657/Drivers/CMSIS/Include" -I"/home/mfuhrman/STM32CubeIDE/workspace_2.2.0/Audio657/Drivers/CMSIS/Device/ST/STM32N6xx/Include" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -ftls-model=local-exec -mcmse -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv5-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Src-2f-BAK

clean-Src-2f-BAK:
	-$(RM) ./Src/BAK/eth1_baremetal.cyclo ./Src/BAK/eth1_baremetal.d ./Src/BAK/eth1_baremetal.o ./Src/BAK/eth1_baremetal.su

.PHONY: clean-Src-2f-BAK

