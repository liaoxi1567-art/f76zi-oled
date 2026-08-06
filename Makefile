# NUCLEO-F767ZI —— HAL 点灯工程
TARGET  = blink
BUILD   = build

CUBE    = STM32CubeF7/Drivers
HAL     = $(CUBE)/STM32F7xx_HAL_Driver
DEVICE  = $(CUBE)/CMSIS/Device/ST/STM32F7xx

# Cortex-M7 带双精度 FPU
MCU     = -mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard

PREFIX  = arm-none-eabi-
CC      = $(PREFIX)gcc
AS      = $(PREFIX)gcc -x assembler-with-cpp
OBJCOPY = $(PREFIX)objcopy
SIZE    = $(PREFIX)size

# ---- 源码 ----
# Core/Src 下的都编；HAL 的 Src 全编，靠 --gc-sections 把没用到的丢掉
C_SOURCES = \
  $(wildcard Core/Src/*.c) \
  $(DEVICE)/Source/Templates/system_stm32f7xx.c \
  $(filter-out %_template.c,$(wildcard $(HAL)/Src/*.c))

ASM_SOURCES = $(DEVICE)/Source/Templates/gcc/startup_stm32f767xx.s

C_DEFS = -DUSE_HAL_DRIVER -DSTM32F767xx

C_INCLUDES = \
  -ICore/Inc \
  -I$(HAL)/Inc \
  -I$(HAL)/Inc/Legacy \
  -I$(DEVICE)/Include \
  -I$(CUBE)/CMSIS/Include

OBJECTS = $(addprefix $(BUILD)/,$(notdir $(C_SOURCES:.c=.o))) \
          $(addprefix $(BUILD)/,$(notdir $(ASM_SOURCES:.s=.o)))
DEPS    = $(OBJECTS:.o=.d)
vpath %.c $(sort $(dir $(C_SOURCES)))
vpath %.s $(sort $(dir $(ASM_SOURCES)))

OPT     = -Og -g3
# -MMD -MP 生成头文件依赖，改了 .h 也会自动重编
CFLAGS  = $(MCU) $(C_DEFS) $(C_INCLUDES) $(OPT) -Wall \
          -ffunction-sections -fdata-sections -MMD -MP
ASFLAGS = $(MCU) $(OPT) -Wall -ffunction-sections -fdata-sections

LDSCRIPT = STM32F767ZI_FLASH.ld
LDFLAGS  = $(MCU) -specs=nano.specs -T$(LDSCRIPT) \
           -Wl,-Map=$(BUILD)/$(TARGET).map,--cref -Wl,--gc-sections \
           -lc -lm -lnosys

# ---- 调试器 ----
JLINK_SN     = 000773714317
JLINK_DEVICE = STM32F767ZI
JLINK_SPEED  = 4000
OPENOCD      = openocd -f openocd.cfg

# J-Link OB 的虚拟串口，接到 F767 的 USART3 (PD8/PD9)
SERIAL  = /dev/serial/by-id/usb-SEGGER_J-Link_$(JLINK_SN)-if00
BAUD    = 115200

all: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).bin

$(BUILD)/%.o: %.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: %.s | $(BUILD)
	$(AS) $(ASFLAGS) -c $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJECTS)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@
	$(SIZE) $@

$(BUILD)/$(TARGET).bin: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

$(BUILD):
	mkdir -p $(BUILD)

# ---- 烧录：J-Link（默认） ----
flash: $(BUILD)/$(TARGET).elf
	@printf 'si SWD\nspeed $(JLINK_SPEED)\ndevice $(JLINK_DEVICE)\nconnect\nr\nh\nloadfile $<\nr\ng\nq\n' > $(BUILD)/flash.jlink
	JLinkExe -nogui 1 -SelectEmuBySN $(JLINK_SN) -commandfile $(BUILD)/flash.jlink

# ---- 烧录：OpenOCD（备用） ----
flash-ocd: $(BUILD)/$(TARGET).elf
	$(OPENOCD) -c "program $< verify reset exit"

erase:
	@printf 'si SWD\nspeed $(JLINK_SPEED)\ndevice $(JLINK_DEVICE)\nconnect\nerase\nq\n' > $(BUILD)/erase.jlink
	JLinkExe -nogui 1 -SelectEmuBySN $(JLINK_SN) -commandfile $(BUILD)/erase.jlink

# ---- GDB server（VS Code 会自己起，这两个是命令行手动调试用的） ----
gdb-jlink:
	JLinkGDBServerCLExe -select USB=$(JLINK_SN) -device $(JLINK_DEVICE) -if SWD -speed $(JLINK_SPEED) -nogui

gdb-ocd:
	$(OPENOCD)

rtt:
	JLinkRTTClient

monitor:
	@echo "串口: $(SERIAL) @ $(BAUD)  (Ctrl-A K 退出 screen)"
	screen $(SERIAL) $(BAUD)

clean:
	rm -rf $(BUILD)

-include $(DEPS)

.PHONY: all flash flash-ocd erase gdb-jlink gdb-ocd rtt monitor clean
