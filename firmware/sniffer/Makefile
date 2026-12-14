TARGET   = sniffer
BUILD    = build

CMSIS_DEVICE ?= ../lib/cmsis_device_g4/Include
CMSIS_CORE   ?= ../lib/cmsis_core/CMSIS/Core/Include

CC      = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
SIZE    = arm-none-eabi-size

CFLAGS  = -mcpu=cortex-m4 -mthumb -mfloat-abi=soft
CFLAGS += -Os -g3 -Wall -Wextra -std=c11 -ffunction-sections -fdata-sections -ffreestanding -fno-tree-loop-distribute-patterns
CFLAGS += -DSTM32G431xx -I$(CMSIS_DEVICE) -I$(CMSIS_CORE)

LDFLAGS = -T STM32G431KB.ld -nostartfiles -nostdlib -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(TARGET).map

SRCS = src/main.c src/startup.c
OBJS = $(SRCS:src/%.c=$(BUILD)/%.o)

all: $(BUILD)/$(TARGET).bin
	$(SIZE) $(BUILD)/$(TARGET).elf

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ -lgcc

$(BUILD)/$(TARGET).bin: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

$(BUILD):
	mkdir -p $(BUILD)

# Grava com o STM32CubeProgrammer (CLI) pelo ST-Link da Nucleo
flash: $(BUILD)/$(TARGET).bin
	STM32_Programmer_CLI -c port=SWD -w $< 0x08000000 -v -rst

clean:
	rm -rf $(BUILD)

.PHONY: all flash clean
