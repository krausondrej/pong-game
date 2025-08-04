################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Sources/drv_gpio.c \
../Sources/drv_uart.c \
../Sources/glcd.c \
../Sources/main.c 

OBJS += \
./Sources/drv_gpio.o \
./Sources/drv_uart.o \
./Sources/glcd.o \
./Sources/main.o 

C_DEPS += \
./Sources/drv_gpio.d \
./Sources/drv_uart.d \
./Sources/glcd.d \
./Sources/main.d 


# Each subdirectory must supply rules for building sources it contributes
Sources/%.o: ../Sources/%.c
	@echo 'Building file: $<'
	@echo 'Invoking: Cross ARM GNU C Compiler'
	arm-none-eabi-gcc -mcpu=cortex-m0plus -mthumb -O0 -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections  -g3 -DCLOCK_SETUP=1 -I"../Sources" -I"../Includes" -I"C:\Users\student\Documents\o_kraus\utb_frdm_vyuka\FreeRTOS\include" -I"C:\Users\student\Documents\o_kraus\utb_frdm_vyuka\FreeRTOS\port" -I"C:\Users\student\Documents\o_kraus\utb_frdm_vyuka\FreeRTOS\src" -std=c99 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" -c -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


