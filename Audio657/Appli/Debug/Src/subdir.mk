################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Src/AudioWaves.c \
../Src/BoardID.c \
../Src/Building.c \
../Src/Button.c \
../Src/DoorLock.c \
../Src/Ethernet.c \
../Src/Ethernet_Test.c \
../Src/GPIO.c \
../Src/HeartBeat.c \
../Src/KeyPad_1x4.c \
../Src/KeyPad_3x4.c \
../Src/LCD.c \
../Src/LCD8.c \
../Src/LEDs.c \
../Src/Microphone.c \
../Src/Microphone_Test.c \
../Src/Speaker.c \
../Src/Speaker_Tests.c \
../Src/System.c \
../Src/Tenant.c \
../Src/Tests.c \
../Src/main.c \
../Src/syscalls.c \
../Src/sysmem.c 

OBJS += \
./Src/AudioWaves.o \
./Src/BoardID.o \
./Src/Building.o \
./Src/Button.o \
./Src/DoorLock.o \
./Src/Ethernet.o \
./Src/Ethernet_Test.o \
./Src/GPIO.o \
./Src/HeartBeat.o \
./Src/KeyPad_1x4.o \
./Src/KeyPad_3x4.o \
./Src/LCD.o \
./Src/LCD8.o \
./Src/LEDs.o \
./Src/Microphone.o \
./Src/Microphone_Test.o \
./Src/Speaker.o \
./Src/Speaker_Tests.o \
./Src/System.o \
./Src/Tenant.o \
./Src/Tests.o \
./Src/main.o \
./Src/syscalls.o \
./Src/sysmem.o 

C_DEPS += \
./Src/AudioWaves.d \
./Src/BoardID.d \
./Src/Building.d \
./Src/Button.d \
./Src/DoorLock.d \
./Src/Ethernet.d \
./Src/Ethernet_Test.d \
./Src/GPIO.d \
./Src/HeartBeat.d \
./Src/KeyPad_1x4.d \
./Src/KeyPad_3x4.d \
./Src/LCD.d \
./Src/LCD8.d \
./Src/LEDs.d \
./Src/Microphone.d \
./Src/Microphone_Test.d \
./Src/Speaker.d \
./Src/Speaker_Tests.d \
./Src/System.d \
./Src/Tenant.d \
./Src/Tests.d \
./Src/main.d \
./Src/syscalls.d \
./Src/sysmem.d 


# Each subdirectory must supply rules for building sources it contributes
Src/%.o Src/%.su Src/%.cyclo: ../Src/%.c Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m55 -std=gnu11 -g3 -DDEBUG -DSTM32N6 -DSTM32 -DSTM32N657X0HxQ -c -I../Inc -I"/home/mfuhrman/STM32CubeIDE/workspace_2.2.0/Audio657/Drivers/CMSIS/Include" -I"/home/mfuhrman/STM32CubeIDE/workspace_2.2.0/Audio657/Drivers/CMSIS/Device/ST/STM32N6xx/Include" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -mcmse -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv5-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Src

clean-Src:
	-$(RM) ./Src/AudioWaves.cyclo ./Src/AudioWaves.d ./Src/AudioWaves.o ./Src/AudioWaves.su ./Src/BoardID.cyclo ./Src/BoardID.d ./Src/BoardID.o ./Src/BoardID.su ./Src/Building.cyclo ./Src/Building.d ./Src/Building.o ./Src/Building.su ./Src/Button.cyclo ./Src/Button.d ./Src/Button.o ./Src/Button.su ./Src/DoorLock.cyclo ./Src/DoorLock.d ./Src/DoorLock.o ./Src/DoorLock.su ./Src/Ethernet.cyclo ./Src/Ethernet.d ./Src/Ethernet.o ./Src/Ethernet.su ./Src/Ethernet_Test.cyclo ./Src/Ethernet_Test.d ./Src/Ethernet_Test.o ./Src/Ethernet_Test.su ./Src/GPIO.cyclo ./Src/GPIO.d ./Src/GPIO.o ./Src/GPIO.su ./Src/HeartBeat.cyclo ./Src/HeartBeat.d ./Src/HeartBeat.o ./Src/HeartBeat.su ./Src/KeyPad_1x4.cyclo ./Src/KeyPad_1x4.d ./Src/KeyPad_1x4.o ./Src/KeyPad_1x4.su ./Src/KeyPad_3x4.cyclo ./Src/KeyPad_3x4.d ./Src/KeyPad_3x4.o ./Src/KeyPad_3x4.su ./Src/LCD.cyclo ./Src/LCD.d ./Src/LCD.o ./Src/LCD.su ./Src/LCD8.cyclo ./Src/LCD8.d ./Src/LCD8.o ./Src/LCD8.su ./Src/LEDs.cyclo ./Src/LEDs.d ./Src/LEDs.o ./Src/LEDs.su ./Src/Microphone.cyclo ./Src/Microphone.d ./Src/Microphone.o ./Src/Microphone.su ./Src/Microphone_Test.cyclo ./Src/Microphone_Test.d ./Src/Microphone_Test.o ./Src/Microphone_Test.su ./Src/Speaker.cyclo ./Src/Speaker.d ./Src/Speaker.o ./Src/Speaker.su ./Src/Speaker_Tests.cyclo ./Src/Speaker_Tests.d ./Src/Speaker_Tests.o ./Src/Speaker_Tests.su ./Src/System.cyclo ./Src/System.d ./Src/System.o ./Src/System.su ./Src/Tenant.cyclo ./Src/Tenant.d ./Src/Tenant.o ./Src/Tenant.su ./Src/Tests.cyclo ./Src/Tests.d ./Src/Tests.o ./Src/Tests.su ./Src/main.cyclo ./Src/main.d ./Src/main.o ./Src/main.su ./Src/syscalls.cyclo ./Src/syscalls.d ./Src/syscalls.o ./Src/syscalls.su ./Src/sysmem.cyclo ./Src/sysmem.d ./Src/sysmem.o ./Src/sysmem.su

.PHONY: clean-Src

