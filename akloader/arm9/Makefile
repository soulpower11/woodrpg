#---------------------------------------------------------------------------------
.SUFFIXES:
#---------------------------------------------------------------------------------
ifeq ($(strip $(DEVKITARM)),)
$(error "Please set DEVKITARM in your environment. export DEVKITARM=<path to>devkitARM")
endif

include $(DEVKITARM)/ds_rules

#---------------------------------------------------------------------------------
# BUILD is the directory where object files & intermediate files will be placed
# SOURCES is a list of directories containing source code
# INCLUDES is a list of directories containing extra header files
# DATA is a list of directories containing binary files
# all directories are relative to this makefile
#---------------------------------------------------------------------------------
STORAGE		?=	rpg
ifeq ($(STORAGE),ace3dsp)
STORAGE_DEFINES	:=	-D_STORAGE_r4 -D_STORAGE_ace3dsp -DWOOD162 -Wno-narrowing
else ifeq ($(STORAGE),dstt) # code of the Ace3DS+ version with other card driver
STORAGE_DEFINES	:=	-D_STORAGE_r4 -D_STORAGE_ace3dsp -D_STORAGE_dstt -DWOOD162 -Wno-narrowing
else ifeq ($(STORAGE),ezp) # the same
STORAGE_DEFINES	:=	-D_STORAGE_r4 -D_STORAGE_ace3dsp -D_STORAGE_ezp -DWOOD162 -Wno-narrowing
else ifeq ($(STORAGE),dspico) # the same
STORAGE_DEFINES	:=	-D_STORAGE_r4 -D_STORAGE_ace3dsp -D_STORAGE_dspico -DWOOD162 -Wno-narrowing
else ifeq ($(STORAGE),edge) # the same
STORAGE_DEFINES	:=	-D_STORAGE_r4 -D_STORAGE_ace3dsp -D_STORAGE_edge -DWOOD162 -Wno-narrowing
else ifeq ($(STORAGE),ak2) # the same
STORAGE_DEFINES	:=	-D_STORAGE_r4 -D_STORAGE_ace3dsp -D_STORAGE_ak2 -DWOOD162 -Wno-narrowing
else ifeq ($(STORAGE),ncard) # the same
STORAGE_DEFINES	:=	-D_STORAGE_r4 -D_STORAGE_ace3dsp -D_STORAGE_ncard -DWOOD162 -Wno-narrowing
else ifeq ($(STORAGE),r4ds) # original R4, the same
STORAGE_DEFINES	:=	-D_STORAGE_r4 -D_STORAGE_ace3dsp -D_STORAGE_r4ds -DWOOD162 -Wno-narrowing
else
STORAGE_DEFINES	:=	-D_STORAGE_$(STORAGE)
endif
ifneq ($(KERNEL),) # same card with other name of the boot file: ttmenu, scfw, gateway
STORAGE_DEFINES	+=	-D_KERNEL_$(KERNEL)
endif
ifneq ($(PLAIN),) # r4-dsl.net: commands are not encrypted
STORAGE_DEFINES	+=	-DCARD_PLAIN
endif
ifneq ($(PICO),) # loader for Pico Launcher, see woodloader/README.md
STORAGE_DEFINES	+=	-D_PICO -DPICO_VERSION=$(PICO_VERSION)
endif
ifneq ($(findstring _STORAGE_ace3dsp,$(STORAGE_DEFINES)),) # name of the card in the boot file, see share/kernelfile.h
STORAGE_DEFINES	+=	-DKERNEL_ID=$(or $(KERNEL),$(STORAGE))
endif
BUILD		:=	$(STORAGE)/build
SOURCES		:=	source
INCLUDES	:=	include $(BUILD)
DATA		:=	$(if $(filter cyclods,$(KERNEL)),data/cyclods) $(if $(PLAIN),data/r4-dsl) data/$(STORAGE) data # files of the cart replace common ones
ifeq ($(STORAGE),ncard) # games of this card need no code for the memory card, the files are only there to have the same loader
DATA		:=	data/ncard data/ace3dsp data
endif

#---------------------------------------------------------------------------------
# options for code generation
#---------------------------------------------------------------------------------
ARCH	:=	-mthumb -mthumb-interwork

# note: arm9tdmi isn't the correct CPU arch, but anything newer and LD
# *insists* it has a FPU or VFP, and it won't take no for an answer!
CFLAGS	:=	-g -Wall -Os\
 			-march=armv5te -mtune=arm946e-s -fomit-frame-pointer\
			-ffast-math \
			$(ARCH)

CFLAGS	+=	$(INCLUDE) -DARM9 -fno-dwarf2-cfi-asm $(STORAGE_DEFINES)
CXXFLAGS	:=	$(CFLAGS) -fno-rtti -fno-exceptions

ASFLAGS	:=	-g $(ARCH) -march=armv5te -mtune=arm946e-s
LDFLAGS	=	-specs=../../specs/ds_arm9.specs -g $(ARCH) -B$(DEVKITARM)/lib/ -Wl,-Map,$(notdir $*.map)

#---------------------------------------------------------------------------------
# any extra libraries we wish to link with the project
#---------------------------------------------------------------------------------
ifneq ($(filter ace3dsp dstt ezp dspico r4ds ak2 edge ncard,$(STORAGE)),)
COMPAT_OBJS	:= $(wildcard $(DEVKITARM)/lib/sysbase.o $(DEVKITARM)/lib/build_argv.o)
endif
export COMPAT_OBJS
LIBS	:= $(COMPAT_OBJS) -lelm -lio$(STORAGE:r4ds=r4) -lunds9

#---------------------------------------------------------------------------------
# list of directories containing libraries, this must be the top level containing
# include and lib
#---------------------------------------------------------------------------------
LIBDIRS	:=	$(LIBELM) $(LIBUNDS)
ifeq ($(STORAGE),rpg)
LIBDIRS	+=	$(LIBIORPG)
endif
ifeq ($(STORAGE),ace3dsp)
LIBDIRS	+=	$(LIBIOACE3DSP)
endif
ifeq ($(STORAGE),dstt)
LIBDIRS	+=	$(LIBIODSTT)
endif
ifeq ($(STORAGE),ezp)
LIBDIRS	+=	$(LIBIOEZP)
endif
ifeq ($(STORAGE),ncard)
LIBDIRS	+=	$(LIBIONCARD)
endif
ifeq ($(STORAGE),dspico)
LIBDIRS	+=	$(LIBIODSPICO)
endif
ifeq ($(STORAGE),edge)
LIBDIRS	+=	$(LIBIOEDGE)
endif
ifeq ($(STORAGE),ak2)
LIBDIRS	+=	$(LIBIOAK2)
endif
ifneq ($(filter r4 r4ds,$(STORAGE)),)
LIBDIRS	+=	$(LIBIOR4)
endif
ifeq ($(STORAGE),ak2i)
LIBDIRS	+=	$(LIBIOAK2I)
endif
ifeq ($(STORAGE),r4idsn)
LIBDIRS	+=	$(LIBIOR4IDSN)
endif

#---------------------------------------------------------------------------------
# no real need to edit anything past this point unless you need to add additional
# rules for different file extensions
#---------------------------------------------------------------------------------
ifneq ($(notdir $(BUILD)),$(notdir $(CURDIR)))
#---------------------------------------------------------------------------------

export ARM9BIN	:=	$(CURDIR)/$(STORAGE)/$(TARGET).arm9
export ARM9ELF	:=	$(CURDIR)/$(STORAGE)/$(TARGET).arm9.elf
export DEPSDIR	:=	$(CURDIR)/$(BUILD)

export VPATH	:=	$(foreach dir,$(SOURCES),$(CURDIR)/$(dir)) \
					$(foreach dir,$(DATA),$(CURDIR)/$(dir))

CFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES	:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
SFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.s)))
BINFILES	:=	$(sort $(foreach dir,$(DATA),$(notdir $(wildcard $(dir)/*.*))))

#---------------------------------------------------------------------------------
# use CXX for linking C++ projects, CC for standard C
#---------------------------------------------------------------------------------
ifeq ($(strip $(CPPFILES)),)
#---------------------------------------------------------------------------------
	export LD	:=	$(CC)
#---------------------------------------------------------------------------------
else
#---------------------------------------------------------------------------------
	export LD	:=	$(CXX)
#---------------------------------------------------------------------------------
endif
#---------------------------------------------------------------------------------

export OFILES	:=	$(addsuffix .o,$(BINFILES)) \
					$(CPPFILES:.cpp=.o) $(CFILES:.c=.o) $(SFILES:.s=.o)

export INCLUDE	:=	$(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) \
			$(foreach dir,$(LIBDIRS),-I$(dir)/include) \
			-I$(CURDIR)/$(BUILD)

export LIBPATHS	:=	$(foreach dir,$(LIBDIRS),-L$(dir)/lib)

.PHONY: $(BUILD) clean

#---------------------------------------------------------------------------------
$(BUILD):
	@[ -d $@ ] || mkdir -p $@
	@make --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

#---------------------------------------------------------------------------------
clean:
	@echo clean ...
	@rm -fr $(STORAGE) *.elf *.nds* *.bin


#---------------------------------------------------------------------------------
else

DEPENDS	:=	$(OFILES:.o=.d)

#---------------------------------------------------------------------------------
# main targets
#---------------------------------------------------------------------------------
$(ARM9BIN)	:	$(ARM9ELF)
	@$(OBJCOPY) -O binary $< $@
	@echo built ... $(notdir $@)

$(ARM9ELF)	:	$(OFILES)
	@echo linking $(notdir $@)
	@$(LD)  $(LDFLAGS) $(OFILES) $(LIBPATHS) $(LIBS) -o $@

#---------------------------------------------------------------------------------
# you need a rule like this for each extension you use as binary data
#---------------------------------------------------------------------------------
%.bin.o	:	%.bin
#---------------------------------------------------------------------------------
	@echo $(notdir $<)
	@$(bin2o)


-include $(DEPENDS)

#---------------------------------------------------------------------------------------
endif
#---------------------------------------------------------------------------------------