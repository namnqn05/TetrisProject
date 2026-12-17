################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Core/Src/buttons.c \
../Core/Src/buzzer.c \
../Core/Src/high_score.c \
../Core/Src/main.c \
../Core/Src/stm32f429i_discovery.c \
../Core/Src/stm32f429i_discovery_lcd.c \
../Core/Src/stm32f429i_discovery_sdram.c \
../Core/Src/stm32f429i_discovery_ts.c \
../Core/Src/stm32f4xx_hal_msp.c \
../Core/Src/stm32f4xx_it.c \
../Core/Src/stmpe811.c \
../Core/Src/syscalls.c \
../Core/Src/sysmem.c \
../Core/Src/system_stm32f4xx.c \
../Core/Src/tetris_app.c \
../Core/Src/tetris_display.c \
../Core/Src/tetris_game.c

OBJS += \
./Core/Src/buttons.o \
./Core/Src/buzzer.o \
./Core/Src/high_score.o \
./Core/Src/main.o \
./Core/Src/stm32f429i_discovery.o \
./Core/Src/stm32f429i_discovery_lcd.o \
./Core/Src/stm32f429i_discovery_sdram.o \
./Core/Src/stm32f429i_discovery_ts.o \
./Core/Src/stm32f4xx_hal_msp.o \
./Core/Src/stm32f4xx_it.o \
./Core/Src/stmpe811.o \
./Core/Src/syscalls.o \
./Core/Src/sysmem.o \
./Core/Src/system_stm32f4xx.o \
./Core/Src/tetris_app.o \
./Core/Src/tetris_display.o \
./Core/Src/tetris_game.o

C_DEPS += \
./Core/Src/buttons.d \
./Core/Src/buzzer.d \
./Core/Src/high_score.d \
./Core/Src/main.d \
./Core/Src/stm32f429i_discovery.d \
./Core/Src/stm32f429i_discovery_lcd.d \
./Core/Src/stm32f429i_discovery_sdram.d \
./Core/Src/stm32f429i_discovery_ts.d \
./Core/Src/stm32f4xx_hal_msp.d \
./Core/Src/stm32f4xx_it.d \
./Core/Src/stmpe811.d \
./Core/Src/syscalls.d \
./Core/Src/sysmem.d \
./Core/Src/system_stm32f4xx.d \
./Core/Src/tetris_app.d \
./Core/Src/tetris_display.d \
./Core/Src/tetris_game.d


# Each subdirectory must supply rules for building sources it contributes
Core/Src/%.o Core/Src/%.su Core/Src/%.cyclo: ../Core/Src/%.c Core/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F429xx -c -I../Core/Inc -I"C:/Users/Lenovo/STM32Cube/Repository/STM32Cube_FW_F4_V1.28.3/Drivers/BSP/STM32F429I-Discovery" -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Core-2f-Src

clean-Core-2f-Src:
	-$(RM) ./Core/Src/buttons.cyclo ./Core/Src/buttons.d ./Core/Src/buttons.o ./Core/Src/buttons.su ./Core/Src/buzzer.cyclo ./Core/Src/buzzer.d ./Core/Src/buzzer.o ./Core/Src/buzzer.su ./Core/Src/high_score.cyclo ./Core/Src/high_score.d ./Core/Src/high_score.o ./Core/Src/high_score.su ./Core/Src/main.cyclo ./Core/Src/main.d ./Core/Src/main.o ./Core/Src/main.su ./Core/Src/stm32f429i_discovery.cyclo ./Core/Src/stm32f429i_discovery.d ./Core/Src/stm32f429i_discovery.o ./Core/Src/stm32f429i_discovery.su ./Core/Src/stm32f429i_discovery_lcd.cyclo ./Core/Src/stm32f429i_discovery_lcd.d ./Core/Src/stm32f429i_discovery_lcd.o ./Core/Src/stm32f429i_discovery_lcd.su ./Core/Src/stm32f429i_discovery_sdram.cyclo ./Core/Src/stm32f429i_discovery_sdram.d ./Core/Src/stm32f429i_discovery_sdram.o ./Core/Src/stm32f429i_discovery_sdram.su ./Core/Src/stm32f429i_discovery_ts.cyclo ./Core/Src/stm32f429i_discovery_ts.d ./Core/Src/stm32f429i_discovery_ts.o ./Core/Src/stm32f429i_discovery_ts.su ./Core/Src/stm32f4xx_hal_msp.cyclo ./Core/Src/stm32f4xx_hal_msp.d ./Core/Src/stm32f4xx_hal_msp.o ./Core/Src/stm32f4xx_hal_msp.su ./Core/Src/stm32f4xx_it.cyclo ./Core/Src/stm32f4xx_it.d ./Core/Src/stm32f4xx_it.o ./Core/Src/stm32f4xx_it.su ./Core/Src/stmpe811.cyclo ./Core/Src/stmpe811.d ./Core/Src/stmpe811.o ./Core/Src/stmpe811.su ./Core/Src/syscalls.cyclo ./Core/Src/syscalls.d ./Core/Src/syscalls.o ./Core/Src/syscalls.su ./Core/Src/sysmem.cyclo ./Core/Src/sysmem.d ./Core/Src/sysmem.o ./Core/Src/sysmem.su ./Core/Src/system_stm32f4xx.cyclo ./Core/Src/system_stm32f4xx.d ./Core/Src/system_stm32f4xx.o ./Core/Src/system_stm32f4xx.su ./Core/Src/tetris_app.cyclo ./Core/Src/tetris_app.d ./Core/Src/tetris_app.o ./Core/Src/tetris_app.su ./Core/Src/tetris_display.cyclo ./Core/Src/tetris_display.d ./Core/Src/tetris_display.o ./Core/Src/tetris_display.su ./Core/Src/tetris_game.cyclo ./Core/Src/tetris_game.d ./Core/Src/tetris_game.o ./Core/Src/tetris_game.su

.PHONY: clean-Core-2f-Src

