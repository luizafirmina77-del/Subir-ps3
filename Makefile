TARGET		:= SoPraCima
BUILD		:= build
SOURCES		:= source

TITLE		:= So Pra Cima 3D
APPID		:= SOPR00001
CONTENTID	:= UP0001-$(APPID)_00-0000000000000000

CFLAGS		:= -O2 -Wall -mcpu=cell $(MACHDEP) $(INCLUDE)
LDFLAGS		:= $(MACHDEP) -L$(PSL1GHT)/portlibs/ppu/lib
LIBS		:= -ltiny3d -lrsx -lgcm_sys -lsysutil -lio -lm

include $(PSL1GHT)/ppu_rules
