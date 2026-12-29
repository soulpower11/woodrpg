# Builds game.dldi with BlocksDS (BLOCKSDS and WONDERFUL_TOOLCHAIN may be set)
BLOCKSDS		?= /opt/blocksds/core
WONDERFUL_TOOLCHAIN	?= /opt/wonderful
export BLOCKSDS
PREFIX	:= $(WONDERFUL_TOOLCHAIN)/toolchain/gcc-arm-none-eabi/bin/arm-none-eabi-
NDS	:= $(BLOCKSDS)/libs/libnds
NRIO	:= ../../libioncard
FLAGS	:= -mthumb -mcpu=arm7tdmi -DDLDI $(if $(filter ncardtest ncarddual,$(KERNEL)),-DNCARD_READONLY) -Isource -I$(NDS)/include -ffreestanding -ffunction-sections -fdata-sections -specs=$(BLOCKSDS)/sys/crts/dldi_arm7.specs
SRC	:= $(wildcard source/*.c source/*.s) $(NRIO)/source/iointerface.c $(wildcard $(NRIO)/nrio/*/*.c)

game.dldi: build/game.elf
	$(PREFIX)objcopy -O binary $< $@

# 16 KB is the most that programs have space for
build/game.elf: $(SRC) source/dldi_header.h $(wildcard $(NRIO)/nrio/*.h $(NRIO)/nrio/*/*.h)
	mkdir -p build
	$(PREFIX)gcc $(FLAGS) -std=gnu17 -Wall -Os -flto -x c $(filter %.c,$(SRC)) -x assembler-with-cpp $(filter %.s,$(SRC)) -x none -Wl,-Map,build/game.map -nostdlib -lgcc -o $@

clean:
	rm -rf build game.dldi
.PHONY: clean
