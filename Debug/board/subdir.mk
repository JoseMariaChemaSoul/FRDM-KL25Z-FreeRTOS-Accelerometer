################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../board/board.c \
../board/clock_config.c \
../board/pin_mux.c 

C_DEPS += \
./board/board.d \
./board/clock_config.d \
./board/pin_mux.d 

OBJS += \
./board/board.o \
./board/clock_config.o \
./board/pin_mux.o 


# Each subdirectory must supply rules for building sources it contributes
board/%.o: ../board/%.c board/subdir.mk
	@echo 'Building file: $<'
	@echo 'Invoking: MCU C Compiler'
	arm-none-eabi-gcc -std=gnu99 -D__REDLIB__ -DCPU_MKL25Z128VLK4_cm0plus -DCPU_MKL25Z128VLK4 -DDEBUG -DFSL_RTOS_FREE_RTOS -DFRDM_KL25Z -DFREEDOM -DSDK_DEBUGCONSOLE=1 -DCR_INTEGER_PRINTF -DPRINTF_FLOAT_ENABLE=0 -D__MCUXPRESSO -D__USE_CMSIS -I"C:\ChemaDev\Embedded\FRDM-KL25z\AcelerometerI2C_and_Queue\source" -I"C:\ChemaDev\Embedded\FRDM-KL25z\AcelerometerI2C_and_Queue" -I"C:\ChemaDev\Embedded\FRDM-KL25z\AcelerometerI2C_and_Queue\CMSIS" -I"C:\ChemaDev\Embedded\FRDM-KL25z\AcelerometerI2C_and_Queue\drivers" -I"C:\ChemaDev\Embedded\FRDM-KL25z\AcelerometerI2C_and_Queue\utilities" -I"C:\ChemaDev\Embedded\FRDM-KL25z\AcelerometerI2C_and_Queue\freertos" -I"C:\ChemaDev\Embedded\FRDM-KL25z\AcelerometerI2C_and_Queue\startup" -I"C:\ChemaDev\Embedded\FRDM-KL25z\AcelerometerI2C_and_Queue\board" -O0 -fno-common -g -gdwarf-4 -Wall -c -fmessage-length=0 -fno-builtin -ffunction-sections -fdata-sections -fmerge-constants -fmacro-prefix-map="$(<D)/"= -mcpu=cortex-m0plus -mthumb -D__REDLIB__ -fstack-usage -specs=redlib.specs -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@:%.o=%.o)" -MT"$(@:%.o=%.d)" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


clean: clean-board

clean-board:
	-$(RM) ./board/board.d ./board/board.o ./board/clock_config.d ./board/clock_config.o ./board/pin_mux.d ./board/pin_mux.o

.PHONY: clean-board

