# nanard's Echelon test intro (2001), finished in 2026.
# Bare-metal Dreamcast binary: no KOS, no libc. See README.md.
#
#   make                          -> nanard.elf / nanard.bin (runs under dcload)
#   make disc GINEXIT=path/to/GINEXIT.BIN
#                                 -> nanard_disc.bin: nanard.bin with an exit program
#                                    appended (START then runs it instead of
#                                    returning to dcload); the intro in it is built
#                                    with -DKEEP_CALLER_VIDEO_MODE (keeps the video
#                                    mode of the menu that starts it)
#   make bumpmaps                 -> regenerates the ../assets/bump_*.raw height maps from ../gfx
#   make logo                     -> regenerates ../assets/logo_ech.raw (credits logo) from ../gfx
#
# Run make from this directory (src/). Default toolchain: DreamSDK / KOS sh-elf.
# Load address 0x8c010000 (1ST_READ.BIN).

# Output name: $(TARGET).elf, $(TARGET).bin and $(TARGET)_disc.bin
TARGET   = nanard

# Project directories, relative to this Makefile
ROOT    := ..
TOOLS   := $(ROOT)/tools
ASSETS  := $(ROOT)/assets
GFX     := $(ROOT)/gfx

CROSS   ?= sh-elf-
CC       = $(CROSS)gcc
AS       = $(CROSS)as
OBJCOPY  = $(CROSS)objcopy
PYTHON  ?= python3

CFLAGS  ?= -ml -m4-single-only -O2 -ffreestanding -fno-builtin -fomit-frame-pointer -Wall
ASFLAGS ?= -little
# The .s files .incbin their data (music, height maps, logo) from assets/
ASFLAGS += -I $(ASSETS)
LDFLAGS ?= -ml -m4-single-only -nostdlib -nostartfiles -Wl,-T,dc.ld -Wl,--no-warn-rwx-segments
LIBS    ?= -lgcc

# nanard's helpers: startup, video / misc routines, float math, Amiga font
COMMON = crt0.o dc.o fmath.o amiga.fnt.o

# Parts added in 2026: plasma colours, S3M music on the AICA, bump height maps,
# controller (START, A), exit, snow, credits logo
FINAL = plasma_final.o spu.o music.o bumpmaps.o maple.o pad.o exit.o TR_reloc.o neige_final.o credits_logo.o

BUMPMAPS = $(addprefix $(ASSETS)/,bump_dcrulz.raw bump_ps2.raw bump_ass.raw bump_echelon.raw)

all: $(TARGET).bin

%.o: %.s
	$(AS) $(ASFLAGS) -o $@ $<

intro.o: intro.c dc.h fmath.h plasmaDC.h
	$(CC) $(CFLAGS) -c -o $@ $<

spu.o: spu.c s3mplay.h
	$(CC) $(CFLAGS) -c -o $@ $<

pad.o: pad.c maple.h dc.h
	$(CC) $(CFLAGS) -c -o $@ $<

exit.o: exit.c dc.h
	$(CC) $(CFLAGS) -c -o $@ $<

# Snow part: nanard's neige.s (unfinished, never assembled) rewritten in C
neige_final.o: neige_final.c dc.h
	$(CC) $(CFLAGS) -c -o $@ $<

music.o: music.s $(ASSETS)/menu14.s3m
	$(AS) $(ASFLAGS) -o $@ $<

bumpmaps.o: bumpmaps.s $(BUMPMAPS)
	$(AS) $(ASFLAGS) -o $@ $<

credits_logo.o: credits_logo.s $(ASSETS)/logo_ech.raw
	$(AS) $(ASFLAGS) -o $@ $<

$(TARGET).elf: $(COMMON) $(FINAL) intro.o dc.ld
	$(CC) $(LDFLAGS) -o $@ $(COMMON) $(FINAL) intro.o $(LIBS)

$(TARGET).bin: $(TARGET).elf
	$(OBJCOPY) -O binary $< $@

disc: $(TARGET)_disc.bin

# Started from a menu: keep its video mode instead of forcing NTSC 60 Hz
DISC_CFLAGS = $(CFLAGS) -DKEEP_CALLER_VIDEO_MODE

intro_disc.o: intro.c dc.h fmath.h plasmaDC.h
	$(CC) $(DISC_CFLAGS) -c -o $@ $<

exit_disc.o: exit.c dc.h
	$(CC) $(DISC_CFLAGS) -c -o $@ $<

DISC_FINAL = $(filter-out exit.o,$(FINAL)) exit_disc.o

$(TARGET)_discintro.elf: $(COMMON) $(DISC_FINAL) intro_disc.o dc.ld
	$(CC) $(LDFLAGS) -o $@ $(COMMON) $(DISC_FINAL) intro_disc.o $(LIBS)

$(TARGET)_discintro.bin: $(TARGET)_discintro.elf
	$(OBJCOPY) -O binary $< $@

$(TARGET)_disc.bin: $(TARGET)_discintro.bin $(GINEXIT)
	@test -n "$(GINEXIT)" || { echo "GINEXIT=path/to/GINEXIT.BIN is required"; exit 1; }
	$(PYTHON) $(TOOLS)/append_exit.py $(TARGET)_discintro.bin $(GINEXIT) $@

# Height maps for the bump part, made from JiBe's pictures (the .raw files are
# committed, so this is only needed after changing a picture or a setting)
bumpmaps:
	$(PYTHON) $(TOOLS)/gfx2bump.py $(GFX)/jb_text.sci $(ASSETS)/bump_dcrulz.raw --blur 1
	$(PYTHON) $(TOOLS)/gfx2bump.py $(GFX)/jibe-ps2.sci $(ASSETS)/bump_ps2.raw --blur 1
	$(PYTHON) $(TOOLS)/gfx2bump.py $(GFX)/ass.sci $(ASSETS)/bump_ass.raw --blur 2 --invert
	$(PYTHON) $(TOOLS)/gfx2bump.py $(GFX)/jibe-echelon2.png $(ASSETS)/bump_echelon.raw --rows 45:195 --blur 2

# Echelon logo of the credits: JiBe's logo_ech.sci (320x64) with its own palette
logo:
	$(PYTHON) $(TOOLS)/sci2rgb565.py $(GFX)/logo_ech.sci $(ASSETS)/logo_ech.raw

clean:
	rm -f *.o *.elf $(TARGET).bin $(TARGET)_discintro.bin $(TARGET)_disc.bin

.PHONY: all disc bumpmaps logo clean
