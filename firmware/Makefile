TARGET = firmware

TOOLCHAIN = arm-none-eabi-
CC      = $(TOOLCHAIN)gcc
OBJCOPY = $(TOOLCHAIN)objcopy
SIZE    = $(TOOLCHAIN)size
HOST_CC ?= cc

BUILD_DIR = build

MCU = -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard

DEFS = -DUSE_HAL_DRIVER -DSTM32F446xx

C_SRCS = \
	Core/Src/main.c \
	Core/Src/stm32f4xx_hal_msp.c \
	Core/Src/stm32f4xx_it.c \
	Core/Src/syscalls.c \
	Core/Src/sysmem.c \
	Core/Src/system_stm32f4xx.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_cortex.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_dma.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_dma_ex.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_exti.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_flash.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_flash_ex.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_flash_ramfunc.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_gpio.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_i2c.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_i2c_ex.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_pwr.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_pwr_ex.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_rcc.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_rcc_ex.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_spi.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_uart.c \
	Peripherals/i2c/mpu6050.c \
	Peripherals/i2c/ssd1306.c \
	Peripherals/spi/w25q128.c\

ASM_SRCS = Core/Startup/startup_stm32f446retx.s

C_INCLUDES = \
	-ICore/Inc \
	-IDrivers/CMSIS/Device/ST/STM32F4xx/Include \
	-IDrivers/CMSIS/Include \
	-IDrivers/STM32F4xx_HAL_Driver/Inc \
	-IDrivers/STM32F4xx_HAL_Driver/Inc/Legacy \
	-IPeripherals/i2c \
	-IPeripherals/spi\

CFLAGS  = $(MCU) $(DEFS) $(C_INCLUDES) -O2 -Wall -fdata-sections -ffunction-sections
ASFLAGS = $(MCU) -x assembler-with-cpp
LDFLAGS = $(MCU) -TSTM32F446RETX_FLASH.ld \
	-Wl,--gc-sections \
	-Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref \
	--specs=nano.specs \
	--specs=nosys.specs

OBJS  = $(addprefix $(BUILD_DIR)/, $(C_SRCS:.c=.o))
OBJS += $(addprefix $(BUILD_DIR)/, $(ASM_SRCS:.s=.o))
DEPS  = $(OBJS:.o=.d)

.PHONY: all clean flash  test

all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).bin
	$(SIZE) $<

$(BUILD_DIR)/$(TARGET).elf: $(OBJS)
	$(CC) $(OBJS) $(LDFLAGS) -o $@

$(BUILD_DIR)/$(TARGET).bin: $(BUILD_DIR)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) -c $(CFLAGS) -MMD -MP -MF $(@:.o=.d) $< -o $@

$(BUILD_DIR)/%.o: %.s
	@mkdir -p $(dir $@)
	$(CC) -c $(ASFLAGS) $< -o $@

clean:
	rm -rf $(BUILD_DIR)

CUBE_PROG ?= /opt/ST/STM32CubeCLT_1.22.0/STM32CubeProgrammer/bin/STM32_Programmer_CLI

# Uses OpenOCD if installed, otherwise STM32CubeProgrammer (connect under reset).
flash: $(BUILD_DIR)/$(TARGET).bin
	@if command -v openocd >/dev/null 2>&1; then \
		openocd -f interface/stlink.cfg -f target/stm32f4x.cfg \
			-c "program $< verify reset exit 0x08000000"; \
	else \
		$(CUBE_PROG) -c port=SWD mode=UR reset=HWrst -w $< 0x08000000 -v -rst; \
	fi


-include $(DEPS)
test:
	@mkdir -p $(BUILD_DIR)/tests
	$(HOST_CC) -std=c11 -Wall -Wextra -Werror -Itests/include -IPeripherals/spi tests/test_w25q128.c Peripherals/spi/w25q128.c -o $(BUILD_DIR)/tests/test_w25q128
	./$(BUILD_DIR)/tests/test_w25q128
