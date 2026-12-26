# Builds game.dldi, only a compiler for ARM is needed
PREFIX	?= arm-none-eabi-
FLAGS	:= -mthumb -mcpu=arm7tdmi -mthumb-interwork -fPIC -DARM7 -DDLDI -DPLATFORM_acep -Isource -Iinclude -ffunction-sections -fdata-sections -ffreestanding
SRC	:= $(wildcard source/*.c source/*.s)

game.dldi: build/game.elf
	$(PREFIX)objcopy -O binary $< $@

build/game.elf: $(SRC) dldi.ld $(wildcard source/*.h include/*/*.h include/*/*/*.h)
	mkdir -p build
	$(PREFIX)gcc $(FLAGS) -std=gnu17 -Wall -Oz -flto -nostdlib -x c $(filter %.c,$(SRC)) -x assembler-with-cpp $(filter %.s,$(SRC)) -x none -T dldi.ld -Wl,--gc-sections,--no-warn-rwx-segments,-Map,build/game.map -lgcc -o $@

clean:
	rm -rf build game.dldi
.PHONY: clean
