TITLE_ID   := DEADSTATE00
CONTENT_ID := UP0001-$(TITLE_ID)_00-DEADSTATEGA00001
PKG_DIR    := pkg_build
USRDIR     := $(PKG_DIR)/USRDIR
USB_DIR    := usb_out
TARGET     := dead_state_ga
OBJS       := main.o

PS3DEV     ?= /usr/local/ps3dev
PPUGCC     := $(PS3DEV)/ppu/bin/ppu-gcc
SPRXLINKER := $(PS3DEV)/bin/sprxlinker
MAKE_SELF  := $(PS3DEV)/bin/make_self
SFO_TOOL   := $(PS3DEV)/bin/sfo.py
PKG_TOOL   := $(PS3DEV)/bin/ps3pyPKG

HEADERS := \
	weapons.h \
	weapons_generated_meta.h \
	ds_weapons.h \
	ds_sprites.h \
	ds_gta_roam.h \
	ds_font8x8.h \
	ds_visual_polish.h \
	ds_combat_roam.h \
	ds_save.h \
	ds_audio_synth.h \
	ds_world_events.h \
	ds_endgame_3x.h \
	ds_world_3x.h \
	ds_release_3x.h

CFLAGS  := -O2 -Wall -I$(PS3DEV)/ppu/include -I$(PS3DEV)/portlibs/ppu/include \
           -DDS_WEAPON_DIR=\"/dev_hdd0/game/$(TITLE_ID)/USRDIR/weapons\" \
           -DDS_SAVE_DIR=\"/dev_hdd0/game/$(TITLE_ID)/USRDIR\"
LDFLAGS := -L$(PS3DEV)/ppu/lib -L$(PS3DEV)/portlibs/ppu/lib \
           -lSDL_image -lpng -lz -lSDL -lio -lsysmodule -lm

.PHONY: all pkg usb check clean

all: $(TARGET).self

$(TARGET).elf: $(OBJS)
	$(PPUGCC) $(OBJS) $(LDFLAGS) -o $@

$(TARGET).self: $(TARGET).elf
	$(SPRXLINKER) $<
	$(MAKE_SELF) $< $@

main.o: main.c $(HEADERS)
	$(PPUGCC) $(CFLAGS) -c $< -o $@

pkg: all
	rm -rf $(PKG_DIR)
	mkdir -p $(USRDIR)/weapons
	cp $(TARGET).self $(USRDIR)/EBOOT.BIN
	cp -f weapons_png/*.png $(USRDIR)/weapons/ 2>/dev/null || true
	cp pkg_assets/ICON0.PNG $(PKG_DIR)/ICON0.PNG
	[ -f pkg_assets/PIC1.PNG ] && cp pkg_assets/PIC1.PNG $(PKG_DIR)/PIC1.PNG || true
	python3 $(SFO_TOOL) --title "Dead State: Georgia" --appid $(TITLE_ID) $(PKG_DIR)/PARAM.SFO
	python3 $(PKG_TOOL) --contentid $(CONTENT_ID) $(PKG_DIR) $(TITLE_ID).pkg

usb:
	bash tools/stage_ps3_usb.sh

check:
	bash tools/check_usb_budget.sh $(USB_DIR) 180

clean:
	rm -rf $(OBJS) $(TARGET).elf $(TARGET).self $(PKG_DIR) $(USB_DIR) $(TITLE_ID).pkg
  
