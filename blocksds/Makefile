# Builds the menu with BlocksDS. Usage: make -C blocksds   (BLOCKSDS and WONDERFUL_TOOLCHAIN may be set)
BLOCKSDS		?= /opt/blocksds/core
WONDERFUL_TOOLCHAIN	?= /opt/wonderful
export BLOCKSDS
PREFIX	:= $(WONDERFUL_TOOLCHAIN)/toolchain/gcc-arm-none-eabi/bin/arm-none-eabi-
CC	:= $(PREFIX)gcc
CXX	:= $(PREFIX)g++
OBJCOPY	:= $(PREFIX)objcopy

STORAGE	?= ace3dsp
# code of the Ace3DS+ version is used for all cards, driver is different
CARD	:= $(strip $(filter dstt ezp dspico r4ds ak2 edge ncard,$(STORAGE)))
TOP	:= ..
B	?= build
IO	:= $(TOP)/libio$(STORAGE:r4ds=r4)
NDS	:= $(BLOCKSDS)/libs/libnds
DEFINES	:= -D__NDS__ -D__BLOCKSDS__ -D_STORAGE_r4 -D_STORAGE_ace3dsp $(if $(CARD),-D_STORAGE_$(CARD)) $(if $(KERNEL),-D_KERNEL_$(KERNEL)) $(if $(PLAIN),-DCARD_PLAIN) -DKERNEL_ID=$(or $(KERNEL),$(STORAGE)) $(if $(filter ncardtest ncarddual,$(KERNEL)),-DNCARD_READONLY) $(if $(filter ncarddual,$(KERNEL)),-DNCARD_DUALTEST) -Dstricmp=strcasecmp -Dvasiprintf=vasprintf
COMMON	:= -Iinclude -I$(NDS)/include -MMD -MP -ffunction-sections -fdata-sections -fomit-frame-pointer -Os -w $(DEFINES)

# ---- arm9
M9	:= $(TOP)/akmenu4/arm9
CPP9	:= $(filter-out %/crtsmall.cpp %/testcases.cpp $(if $(filter ncard,$(STORAGE)),,%/ncardlauncher.cpp %/ncarddual.cpp),$(wildcard $(M9)/source/*.cpp $(M9)/source/ui/*.cpp $(M9)/source/font/*.cpp $(TOP)/akmenu4/share/*.cpp))
C9	:= arm9/filesystem.c $(IO)/source/iointerface.c
S9	:= arm9/reset.s
ifneq ($(filter dstt ak2,$(CARD)),)
SCDS	:= $(if $(filter ak2,$(CARD)),$(TOP)/libioak2/rpg,$(TOP)/libiodstt/scds)
C9	+= $(wildcard $(SCDS)/*.c)
endif
ifeq ($(CARD),ncard)
C9	+= $(IO)/source/ncard.c $(wildcard $(IO)/nrio/*/*.c)
endif
# loader is built from ../akloader. LOADER_DIR=folder takes akloader_arm9.bin and akloader_arm7.bin from there
ifeq ($(LOADER_DIR),)
LDRBIN	:= $(B)/loader/akloader_arm9.bin $(B)/loader/akloader_arm7.bin
else
LDRBIN	:= $(LOADER_DIR)/akloader_arm9.bin $(LOADER_DIR)/akloader_arm7.bin
endif
# engine of save states
RTSBIN	:= $(wildcard $(TOP)/akloader/patches/rts/$(or $(filter cyclods,$(KERNEL)),$(if $(PLAIN),r4-dsl),$(STORAGE))/rts_engine.bin)
BIN9	:= $(wildcard $(M9)/data/*.bin) $(LDRBIN) $(RTSBIN) $(B)/loader/english.bin $(B)/loader/font.bin $(if $(filter ncarddual,$(KERNEL)),$(TOP)/akloader/arm9/data/ncard/ncard_dual.bin) $(if $(filter ncard,$(STORAGE)),$(B)/loader/loading.bin $(TOP)/akloader/patches/rts/ncard/rts_engine_low.bin)
OBJ9	:= $(addprefix $(B)/9/,$(notdir $(CPP9:=.o) $(C9:=.o) $(S9:=.o) $(BIN9:=.o)))
HDR9	:= $(addprefix $(B)/bin/,$(notdir $(BIN9:.bin=_bin.h)))
ARCH9	:= -mthumb -mcpu=arm946e-s+nofp
FLAGS9	:= $(ARCH9) -DARM9 $(COMMON) -I$(B)/bin -I$(M9)/source -I$(M9)/source/ui -I$(M9)/source/font -I$(TOP)/akmenu4/share -I$(IO)/include $(if $(SCDS),-I$(SCDS)/include)
WRAPS	:= $(foreach f,open stat opendir unlink mkdir rename utime dldiGetInternal,-Wl,--wrap=$(f))

# ---- arm7
CPP7	:= $(TOP)/akmenu4/arm7/source/main.cpp
OBJ7	:= $(addprefix $(B)/7/,$(notdir $(CPP7:=.o)) reset.s.o)
ARCH7	:= -mthumb -mcpu=arm7tdmi
FLAGS7	:= $(ARCH7) -DARM7 $(COMMON)

vpath %.cpp $(sort $(dir $(CPP9)))
vpath %.c $(sort $(dir $(C9)))
vpath %.bin $(sort $(dir $(BIN9)))

NDSTOOL	?= $(BLOCKSDS)/tools/ndstool/ndstool
R4DENC	?= python3 r4denc.py

ifeq ($(KERNEL),gateway)
all: $(B)/_DSMENU.DAT
else ifeq ($(KERNEL),ex4ds)
all: $(B)/r4.done
else ifeq ($(CARD),)
all: $(B)/_DS_MENU.DAT $(B)/_DSMENU.DAT
else ifeq ($(CARD),ezp)
all: $(B)/EZDS.dat
else ifeq ($(CARD),ncard)
all: $(B)/xmenu.dat
else ifeq ($(CARD),dspico)
all: $(B)/_picoboot.nds
else ifeq ($(CARD),edge)
all: $(B)/WOOD.NDS
else ifeq ($(CARD),ak2)
all: $(B)/ak2.done
else ifeq ($(KERNEL),r4sdhc)
all: $(B)/$(or $(patsubst build-%,%,$(filter build-r4dsl build-r4-dsl build-n5,$(B))),r4sdhc).done
else ifeq ($(CARD),r4ds)
all: $(B)/r4.done
else ifeq ($(KERNEL),ttmenu)
all: $(B)/TTMENU.DAT
else ifeq ($(KERNEL),scfw)
all: $(B)/SCFW.SC
else
all: $(B)/R4.DAT
endif

$(B)/_DS_MENU.DAT: CODE := ACEP
$(B)/_DSMENU.DAT: CODE := $(if $(filter gateway,$(KERNEL)),R4IT,R4XX)

# original R4 and EX4DS: other key, and the name of the program is not checked
$(B)/r4.done: $(B)/arm9.elf $(B)/arm7.elf pack.py
	@echo "  PACK    $@"
	@$(NDSTOOL) -c $(B)/_DS_MENU.nds -9 $(B)/arm9.elf -7 $(B)/arm7.elf -h 0x200 -b $(TOP)/akmenu4/akmenu4.bmp "wood;$(if $(KERNEL),$(KERNEL),r4);built with BlocksDS" > /dev/null
	@python3 pack.py $(B)/_DS_MENU.nds -
	@$(R4DENC) -k 0x484a $(B)/_DS_MENU.nds $(B)/_DS_MENU.dat > /dev/null
	@mv $(B)/_DS_MENU.dat $(B)/_DS_MENU.DAT; touch $@

# R4 SDHC of r4sdhc.com and ndslr4.com: not encrypted. The program for the controller of the card is in the file too, see r4sdhc/README.md
# The card needs the ini file
$(B)/r4sdhc.done: $(B)/arm9.elf $(B)/arm7.elf pack.py pack_r4sdhc.py r4sdhc/own_a.bin r4sdhc/own_b.bin r4sdhc/own_c.bin
	@echo "  PACK    $@"
	@$(NDSTOOL) -c $(B)/wood.nds -9 $(B)/arm9.elf -7 $(B)/arm7.elf -h 0x200 > /dev/null
	@python3 pack.py $(B)/wood.nds ak2 0x2000450
	@python3 pack_r4sdhc.py $(B)/wood.nds $(B)/_DS_MENU.DAT
	@printf '\000\000\000\001' > $(B)/_DS_MENU.INI; touch $@

# N5: the same files, and the program for the controller of the card is in _AX_MENU.DAT
$(B)/n5.done: $(B)/r4sdhc.done pack_n5.py r4sdhc/own_n5b.bin r4sdhc/own_n5c.bin r4sdhc/own_n5d.bin
	@python3 pack_n5.py n5 $(B)/_AX_MENU.DAT; touch $@

# r4-dsl.net: the same file as for R4 SDHC, the card does not need the ini file
$(B)/r4-dsl.done: $(B)/r4sdhc.done
	@touch $@

# r4dsl.net: the same kernel. The program for the controller of the card is in _R4__III.DAT, so the boot file is only Wood
$(B)/r4dsl.done: $(B)/arm9.elf $(B)/arm7.elf pack.py pack_n5.py r4sdhc/own_n5b.bin r4sdhc/own_n5c.bin
	@echo "  PACK    $@"
	@$(NDSTOOL) -c $(B)/wood.nds -9 $(B)/arm9.elf -7 $(B)/arm7.elf -h 0x200 > /dev/null
	@python3 pack.py $(B)/wood.nds ak2 0x2000450
	@mv $(B)/wood.nds $(B)/_DS_MENU.DAT
	@python3 pack_n5.py r4dsl $(B)/_R4__III.DAT; touch $@

$(B)/%.DAT: $(B)/arm9.elf $(B)/arm7.elf pack.py
	@echo "  PACK    $@"
	@$(NDSTOOL) -c $(B)/$*.nds -9 $(B)/arm9.elf -7 $(B)/arm7.elf -h 0x200 -b $(TOP)/akmenu4/akmenu4.bmp "wood;ace3ds+;built with BlocksDS" > /dev/null
	@python3 pack.py $(B)/$*.nds $(CODE)
	@$(R4DENC) -k 0x4002 $(B)/$*.nds $(B)/$*.dat > /dev/null
	@mv $(B)/$*.dat $@

$(B)/R4.DAT: $(B)/arm9.elf $(B)/arm7.elf pack_r4dat.py pack.py
	@echo "  PACK    $@"
	@$(NDSTOOL) -c $(B)/R4.nds -9 $(B)/arm9.elf -7 $(B)/arm7.elf -h 0x200 -b $(TOP)/akmenu4/akmenu4.bmp "wood;r4i-sdhc.com;built with BlocksDS" > /dev/null
	@python3 pack_r4dat.py $(B)/R4.nds $@

# original DSTT: not encrypted, the card starts a normal .nds file
$(B)/TTMENU.DAT: $(B)/arm9.elf $(B)/arm7.elf pack.py
	@echo "  PACK    $@"
	@$(NDSTOOL) -c $@ -9 $(B)/arm9.elf -7 $(B)/arm7.elf -h 0x200 -b $(TOP)/akmenu4/akmenu4.bmp "wood;dstt;built with BlocksDS" > /dev/null
	@python3 pack.py $@

# SuperCard DSONE SDHC and DSONEi: the same with game code ENG0
$(B)/SCFW.SC: $(B)/arm9.elf $(B)/arm7.elf pack.py
	@echo "  PACK    $@"
	@$(NDSTOOL) -c $@ -9 $(B)/arm9.elf -7 $(B)/arm7.elf -h 0x200 -g ENG0 -b $(TOP)/akmenu4/akmenu4.bmp "wood;dsone sdhc;built with BlocksDS" > /dev/null
	@python3 pack.py $@

# EZ-Flash Parallel: not encrypted either
$(B)/EZDS.dat: $(B)/arm9.elf $(B)/arm7.elf pack.py
	@echo "  PACK    $@"
	@$(NDSTOOL) -c $@ -9 $(B)/arm9.elf -7 $(B)/arm7.elf -h 0x200 -b $(TOP)/akmenu4/akmenu4.bmp "wood;ez-flash parallel;built with BlocksDS" > /dev/null
	@python3 pack.py $@ ezp

# N-Card and clones: uDisk in the card starts a normal .nds file with this name
$(B)/xmenu.dat: $(B)/arm9.elf $(B)/arm7.elf pack.py
	@echo "  PACK    $@"
	@$(NDSTOOL) -c $@ -9 $(B)/arm9.elf -7 $(B)/arm7.elf -h 0x200 -b $(TOP)/akmenu4/akmenu4.bmp "wood;n-card;built with BlocksDS" > /dev/null
	@python3 pack.py $@ ncard

# DSpico: the bootloader of the card starts it like other homebrew
$(B)/_picoboot.nds: $(B)/arm9.elf $(B)/arm7.elf pack.py
	@echo "  PACK    $@"
	@$(NDSTOOL) -c $@ -9 $(B)/arm9.elf -7 $(B)/arm7.elf -h 0x200 -b $(TOP)/akmenu4/akmenu4.bmp "wood;dspico;built with BlocksDS" > /dev/null
	@python3 pack.py $@ -

# EDGE and CycloDS Evolution: started from the menu of the card. With a header of 0x4000 both menus take Wood for a game: the EDGE makes a .sav for it,
# but with 0x200 games stay white there. CycloDS needs 0x200, with the other one it stops with "save memory related error" as autoload.nds
$(B)/WOOD.NDS: $(B)/arm9.elf $(B)/arm7.elf pack.py
	@echo "  PACK    $@"
	@$(NDSTOOL) -c $@ -9 $(B)/arm9.elf -7 $(B)/arm7.elf -h $(if $(filter cyclods,$(KERNEL)),0x200,0x4000) -b $(TOP)/akmenu4/akmenu4.bmp "Wood R.P.G.;$(if $(filter cyclods,$(KERNEL)),CycloDS Evolution,EDGE);built with BlocksDS" > /dev/null
	@python3 pack.py $@ edge

# Acekard 2 and clones: not encrypted, two files with different start addresses, build_blocksds.sh takes the ones for the card. _DS_MENU.DAT is for the cards of today:
# most of them take any address, r4ids.cn only 0x2000800, r4dspro.com 0x2000450 and Amaze3DS 0x2000000. AKMENU4.NDS is for Acekard 2,
# at 0x2000450. The program is linked to start at 0x2001000: the card with the label r4ids.com starts there and nowhere else.
# EDGEi starts DSEDGEI.DAT. The header has to be as in other kernels for them (code ak2 of pack.py, no icon)
START := $(if $(filter r4dspro,$(KERNEL)),0x2000450,$(if $(filter amaze3ds,$(KERNEL)),0x2000000,0x2000800))
$(B)/ak2.done: $(B)/arm9.elf $(B)/arm7.elf pack.py
	@echo "  PACK    $@"
	@$(NDSTOOL) -c $(B)/AKMENU4.NDS -9 $(B)/arm9.elf -7 $(B)/arm7.elf -h 0x200 -b $(TOP)/akmenu4/akmenu4.bmp "wood;ak2;built with BlocksDS" > /dev/null
	@$(NDSTOOL) -c $(B)/_DS_MENU.DAT -9 $(B)/arm9.elf -7 $(B)/arm7.elf -h 0x200 > /dev/null
	@python3 pack.py $(B)/_DS_MENU.DAT ak2 $(START)
	@python3 pack.py $(B)/AKMENU4.NDS ak2 0x2000450
	@cp $(B)/_DS_MENU.DAT $(B)/DSEDGEI.DAT
	@touch $@

comma := ,
# for a driver which is added to Wood. None on EZ-Flash Parallel (see libioezp/README.md) and N-Card
PLACE := $(if $(filter ezp ncard,$(CARD)),512,32768)
$(B)/arm9.elf: $(OBJ9)
	@echo "  LD      $@"
	@$(CXX) $(ARCH9) -specs=specs/wood_arm9.specs $(if $(filter ak2,$(CARD)),-Wl$(comma)--defsym$(comma)wood_start=0x2000800) -o $@ $(OBJ9) $(WRAPS) -Wl,--defsym,__dldi_size=$(PLACE) -Wl,-Map,$(B)/arm9.map -L$(NDS)/lib -Wl,--start-group -lnds9 -lstdc++ -lc -Wl,--end-group

$(B)/arm7.elf: $(OBJ7)
	@echo "  LD      $@"
	@$(CC) $(ARCH7) -specs=$(BLOCKSDS)/sys/crts/ds_arm7.specs -o $@ $(OBJ7) -Wl,--defsym,__shared_wram_size=0 -Wl,-Map,$(B)/arm7.map -L$(NDS)/lib -Wl,--start-group -lnds7 -lc -Wl,--end-group

# "make -C akloader/arm9" and "make -C akloader/arm7" come first, see BUILDING.md
$(B)/loader/akloader_arm9.bin: $(TOP)/akloader/arm9/$(STORAGE)/akloader.arm9
	@mkdir -p $(@D); cp $< $@
$(B)/loader/akloader_arm7.bin: $(TOP)/akloader/arm7/$(STORAGE)/akloader.arm7
	@mkdir -p $(@D); cp $< $@
# picture "Loading" of the loader, MSGID_LOADING in msgdisplay.h
$(B)/loader/loading.bin: $(TOP)/akloader/arm9/data/ncard/msgs.bin
	@mkdir -p $(@D); tail -c +769 $< | head -c 768 > $@
$(B)/bin/akloader_%_bin.h: $(dir $(firstword $(LDRBIN)))akloader_%.bin bin2h.sh lz.py
	@mkdir -p $(@D); python3 lz.py $< $(B)/bin/akloader_$*.lz && sh bin2h.sh $(B)/bin/akloader_$*.lz $(B)/bin/akloader_$*_bin
$(B)/bin/rts_engine_low_bin.h: $(TOP)/akloader/patches/rts/ncard/rts_engine_low.bin bin2h.sh lz.py
	@mkdir -p $(@D); python3 lz.py $< $(B)/bin/rts_engine_low.lz && sh bin2h.sh $(B)/bin/rts_engine_low.lz $(B)/bin/rts_engine_low_bin
$(B)/loader/english.bin: $(TOP)/language/English/language.txt
	@mkdir -p $(@D); cp $< $@
$(B)/bin/english_bin.h: $(B)/loader/english.bin bin2h.sh lz.py
	@mkdir -p $(@D); python3 lz.py $< $(B)/bin/english.lz && sh bin2h.sh $(B)/bin/english.lz $(B)/bin/english_bin
$(B)/loader/font.bin: $(TOP)/fonts/liberation.bdf font.py
	@mkdir -p $(@D); python3 font.py $< $@
$(B)/bin/font_bin.h: $(B)/loader/font.bin bin2h.sh lz.py
	@mkdir -p $(@D); python3 lz.py $< $(B)/bin/font.lz && sh bin2h.sh $(B)/bin/font.lz $(B)/bin/font_bin
$(B)/bin/rts_engine_bin.h: $(RTSBIN) bin2h.sh lz.py
	@mkdir -p $(@D); python3 lz.py $< $(B)/bin/rts_engine.lz && sh bin2h.sh $(B)/bin/rts_engine.lz $(B)/bin/rts_engine_bin

$(OBJ9): | $(HDR9)

$(B)/9/%.cpp.o: %.cpp
	@mkdir -p $(@D); echo "  CXX     $(<F)"
	@$(CXX) $(FLAGS9) -std=gnu++17 -fpermissive -fno-exceptions -fno-rtti -fno-threadsafe-statics -include time.h -c $< -o $@
$(B)/9/%.c.o: %.c
	@mkdir -p $(@D); echo "  CC      $(<F)"
	@$(CC) $(FLAGS9) -std=gnu17 -c $< -o $@
$(B)/9/reset.s.o: arm9/reset.s
	@mkdir -p $(@D); $(CC) -mcpu=arm946e-s+nofp -x assembler-with-cpp -c $< -o $@
$(B)/7/%.cpp.o: $(TOP)/akmenu4/arm7/source/%.cpp
	@mkdir -p $(@D); echo "  CXX.7   $(<F)"
	@$(CXX) $(FLAGS7) -std=gnu++17 -fpermissive -fno-exceptions -fno-rtti -c $< -o $@
$(B)/7/reset.s.o: arm7/reset.s
	@mkdir -p $(@D); $(CC) -mcpu=arm7tdmi -x assembler-with-cpp -c $< -o $@

# pictures of the file types, see builtinBanner in dsrom.cpp
$(B)/bin/%_banner_bin.h: %_banner.bin bin2h.sh lz.py Makefile
	@mkdir -p $(@D); python3 lz.py $< $(B)/bin/$*_banner.lz && sh bin2h.sh $(B)/bin/$*_banner.lz $(B)/bin/$*_banner_bin
$(B)/bin/%_bin.h: %.bin bin2h.sh
	@mkdir -p $(@D); sh bin2h.sh $< $(B)/bin/$*_bin
$(B)/9/%.bin.o: $(B)/bin/%_bin.h
	@mkdir -p $(@D); $(CC) -mcpu=arm946e-s+nofp -x assembler-with-cpp -c $(B)/bin/$*_bin.s -o $@

clean:
	rm -rf $(B)

-include $(wildcard $(B)/*/*.d)
