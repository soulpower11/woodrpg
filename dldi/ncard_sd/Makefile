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

# 16 KB is the most that programs have space for. pic-veneer: jumps between ARM and Thumb have to work at any address.
# no-ipa-ra: these jumps change r12, the compiler does not know that
build/game.elf: $(SRC) source/dldi_header.h $(wildcard $(NRIO)/nrio/*.h $(NRIO)/nrio/*/*.h)
	mkdir -p build
	$(PREFIX)gcc $(FLAGS) -std=gnu17 -Wall -Os -fno-ipa-ra -flto -x c $(filter %.c,$(SRC)) -x assembler-with-cpp $(filter %.s,$(SRC)) -x none -Wl,--pic-veneer,-Map,build/game.map -nostdlib -lgcc -o $@
	@$(PREFIX)size $@ | awk 'NR==2&&$$4>15872{print "error: the driver is too big, new homebrew needs 512 bytes after it: " $$4;exit 1}' || { rm $@; exit 1; }

clean:
	rm -rf build game.dldi
.PHONY: clean
