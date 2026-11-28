# Build the firmware with the toolchain installed by setup.sh.
TOOLCHAIN ?= .tools/arm-gnu-toolchain-14.3.rel1-$(shell uname -m)-arm-none-eabi
CC := $(TOOLCHAIN)/bin/arm-none-eabi-gcc
SIZE := $(TOOLCHAIN)/bin/arm-none-eabi-size
TARGET := build/ProjetoFinalFinal.elf
LINKER_SCRIPT := STM32F103C8TX_FLASH.ld
HAL := Drivers/STM32F1xx_HAL_Driver
CMSIS := Drivers/CMSIS
CPU := -mcpu=cortex-m3 -mthumb -mfloat-abi=soft
CPPFLAGS := -DDEBUG -DUSE_HAL_DRIVER -DSTM32F103xB -ICore/Inc -I$(HAL)/Inc -I$(HAL)/Inc/Legacy \
            -I$(CMSIS)/Device/ST/STM32F1xx/Include -I$(CMSIS)/Include
CFLAGS := -std=gnu11 -O0 -g3 -Wall -ffunction-sections -fdata-sections
SOURCES := $(wildcard Core/Src/*.c $(HAL)/Src/*.c)
OBJECTS := $(patsubst %.c,build/%.o,$(SOURCES)) build/Core/Startup/startup_stm32f103c8tx.o

.PHONY: all
all: $(TARGET)

$(TARGET): $(OBJECTS) $(LINKER_SCRIPT) Makefile
	"$(CC)" $(CPU) --specs=nano.specs --specs=nosys.specs -T$(LINKER_SCRIPT) \
	    -Wl,--gc-sections,-Map=build/ProjetoFinalFinal.map $(OBJECTS) -o $@
	"$(SIZE)" $@

build/%.o: %.c Makefile
	@mkdir -p "$(@D)"
	"$(CC)" $(CPU) $(CPPFLAGS) $(CFLAGS) --specs=nano.specs -MMD -MP -c "$<" -o "$@"

build/%.o: %.s Makefile
	@mkdir -p "$(@D)"
	"$(CC)" $(CPU) -g3 -x assembler-with-cpp -MMD -MP -c "$<" -o "$@"

-include $(OBJECTS:.o=.d)
