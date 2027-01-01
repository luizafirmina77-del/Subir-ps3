.SUFFIXES:

ifeq ($(strip $(PSL1GHT)),)
$(error "Please set PSL1GHT in your environment")
endif

include $(PSL1GHT)/ppu_rules

TARGET		:= SoPraCima
BUILD		:= build
SOURCES		:= source

TITLE		:= So Pra Cima
APPID		:= SOPR00001
CONTENTID	:= UP0001-$(APPID)_00-0000000000000000

CFLAGS		+= -O2 -Wall -mcpu=cell -I$(PSL1GHT)/ppu/include -I$(PSL1GHT)/portlibs/ppu/include
CXXFLAGS	:= $(CFLAGS)
LDFLAGS		+= -L$(PSL1GHT)/portlibs/ppu/lib
LIBS		:= -ltiny3d -lrsx -lgcm_sys -lsysutil -lio -lm

CFILES		:= $(foreach dir,$(SOURCES),$(wildcard $(dir)/*.c))
OFILES		:= $(patsubst $(SOURCES)/%.c,$(BUILD)/%.o,$(CFILES))

.PHONY: all clean pkg

all: $(TARGET).self

$(BUILD):
	@mkdir -p $@

$(BUILD)/%.o: $(SOURCES)/%.c | $(BUILD)
	@echo Compiling $<
	@$(CC) $(CFLAGS) -c $< -o $@

$(TARGET).elf: $(OFILES)
	@echo Linking $@
	@$(CC) $(LDFLAGS) $(OFILES) $(LIBS) -o $@

$(TARGET).self: $(TARGET).elf
	@echo Making SELF $@
	@make_self $< $@

pkg $(TARGET).pkg: $(TARGET).elf
	@echo Creating PKG $(TARGET).pkg
	@mkdir -p $(BUILD)/pkg/USRDIR
	@make_self_npdrm $< $(BUILD)/pkg/USRDIR/EBOOT.BIN $(CONTENTID)
	@python3 $(PSL1GHT)/bin/sfo.py --title "$(TITLE)" --appid "$(APPID)" -f $(PSL1GHT)/bin/sfo.xml $(BUILD)/pkg/PARAM.SFO
	@pkg.py --contentid $(CONTENTID) $(BUILD)/pkg/ $(TARGET).pkg

clean:
	@rm -rf $(BUILD) $(TARGET).elf $(TARGET).self $(TARGET).pkg
