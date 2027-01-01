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
LIBS		:= -ltiny3d -lgcm_sys -lrsx -lsysutil -lio -lm

CFILES		:= $(foreach dir,$(SOURCES),$(wildcard $(dir)/*.c))
OFILES		:= $(patsubst $(SOURCES)/%.c,$(BUILD)/%.o,$(CFILES))

.PHONY: all clean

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

clean:
	@rm -rf $(BUILD) $(TARGET).elf $(TARGET).self $(TARGET).pkg