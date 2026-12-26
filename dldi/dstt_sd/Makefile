# Builds game.dldi with BlocksDS (BLOCKSDS and WONDERFUL_TOOLCHAIN may be set)
BLOCKSDS		?= /opt/blocksds/core
WONDERFUL_TOOLCHAIN	?= /opt/wonderful
export BLOCKSDS
PREFIX	:= $(WONDERFUL_TOOLCHAIN)/toolchain/gcc-arm-none-eabi/bin/arm-none-eabi-
NDS	:= $(BLOCKSDS)/libs/libnds
SCDS	:= ../../libiodstt/scds
FLAGS	:= -mthumb -mcpu=arm7tdmi -DDLDI -DPLATFORM_ttio -Isource -I$(SCDS)/include -I$(NDS)/include -ffunction-sections -fdata-sections -specs=$(BLOCKSDS)/sys/crts/dldi_arm7.specs
SRC	:= $(wildcard source/*.c source/*.s $(SCDS)/*.c $(SCDS)/*.s)

game.dldi: build/game.elf
	$(PREFIX)objcopy -O binary $< $@

build/game.elf: $(SRC) 
	mkdir -p build
	$(PREFIX)gcc $(FLAGS) -std=gnu17 -Wall -Oz -flto -x c $(filter %.c,$(SRC)) -x assembler-with-cpp $(filter %.s,$(SRC)) -x none -Wl,-Map,build/game.map -L$(NDS)/lib -Wl,--start-group -lnds7 -lc -Wl,--end-group -o $@

clean:
	rm -rf build game.dldi
.PHONY: clean
