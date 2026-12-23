# saturn/Makefile - the Sega Saturn build of the first game (docs/SATURN.md). Owner: saturn.
#
#   make -C saturn -j4          game.elf + game.map, the disc (game.cue + game.bin) and cd/0.bin
#   make -C saturn sizes        the RAM ledger (tools/ram_ledger.py on game.map)
#   make -C saturn clean
#
# Jo Engine 2026.13 must be in $(JO_ROOT) (sh tools/setup_jo.sh). The core is compiled here into build/core
# (plain C99, -Os, like the PS1's core) and linked as objects (never an archive: the core's weak placeholders
# must be overridden). saturn/src is compiled by Jo Engine's makefile, which knows its defines.
JO_ROOT ?= /opt/joengine
ROOT := $(abspath ..)
SAT := $(abspath .)
BUILD := $(SAT)/build

include $(ROOT)/core/sources.mk

SH_CC := $(JO_ROOT)/Compiler/LINUX/bin/sh-elf-gcc
NEWLIB_INC := $(JO_ROOT)/Compiler/WINDOWS/sh-elf/include
SAT_DEFS := -DDOOMO_PLATFORM_SATURN=1 -DDOOMO_PLATFORM_PS1=1 -DDOOMO_ICONS_RLE=1 -DDOOMO_SFX_ON_DISC=1
CORE_CFLAGS := -m2 -std=c99 -Os -Wall -Wextra -ffunction-sections -fdata-sections -fno-builtin \
               -fno-strict-aliasing -isystem $(NEWLIB_INC) -I$(CORE_INC) $(SAT_DEFS)
# S3b: the story text packs come from the disc (cd/TEXT.BIN, src/txtload.c), as on the PS1: not linked
# (and, as on the PS1, the full language tables: src/lang_sat.c links each language's resident table)
# (and the art: textures, skies and sprites LZ-packed by the PS1's tools/packart.py; src/artcache.c decodes them)
SAT_CORE_SRCS := $(filter-out $(DOOMO_CORE)/gen/text_%.c $(DOOMO_CORE)/gen/map_%.c $(DOOMO_CORE)/gen/lang_tab_%.c \
                   $(DOOMO_CORE)/gen/art_data.c,\
                   $(CORE_SRCS))
CORE_OBJS := $(patsubst $(DOOMO_CORE)/%.c,$(BUILD)/core/%.o,$(SAT_CORE_SRCS))
# S3b: the maps' cell grids LZ-packed, the PS1's way (ps1/tools/packmaps.py; src/packmaps.c decodes a map when it loads)
MAP_SRCS := $(filter $(DOOMO_CORE)/gen/map_%.c,$(CORE_SRCS))
PACKED_MAPS := $(patsubst $(DOOMO_CORE)/gen/%.c,$(BUILD)/core/packed/%.c,$(MAP_SRCS))
CORE_OBJS += $(PACKED_MAPS:.c=.o)

# the core objects are rebuilt when the flags change (a switch such as DOOMO_SFX_ON_DISC changes what they hold)
CORE_FLAGS_STAMP := $(BUILD)/core/flags.txt
$(shell mkdir -p $(BUILD)/core; echo '$(CORE_CFLAGS)' | cmp -s - $(CORE_FLAGS_STAMP) || echo '$(CORE_CFLAGS)' > $(CORE_FLAGS_STAMP))
$(BUILD)/core/%.o: $(DOOMO_CORE)/%.c $(CORE_FLAGS_STAMP)
	@mkdir -p $(dir $@)
	$(SH_CC) $(CORE_CFLAGS) -c $< -o $@

$(PACKED_MAPS) &: $(MAP_SRCS) $(ROOT)/ps1/tools/packmaps.py $(ROOT)/ps1/tools/packart.py
	python3 -I $(ROOT)/ps1/tools/packmaps.py $(BUILD)/core/packed $(MAP_SRCS)
PACKED_ART := $(BUILD)/core/packart/art_data_ps1.c $(BUILD)/core/packart/packed_art.c
CORE_OBJS += $(PACKED_ART:.c=.o)
$(PACKED_ART) &: $(DOOMO_CORE)/gen/art_data.c $(ROOT)/ps1/tools/packart.py
	python3 -I $(ROOT)/ps1/tools/packart.py $< $(BUILD)/core/packart >/dev/null
$(BUILD)/core/packart/%.o: $(BUILD)/core/packart/%.c $(CORE_FLAGS_STAMP)
	$(SH_CC) $(CORE_CFLAGS) -I$(DOOMO_CORE)/gen -c $< -o $@
$(BUILD)/core/packed/%.o: $(BUILD)/core/packed/%.c $(CORE_FLAGS_STAMP)
	$(SH_CC) $(CORE_CFLAGS) -I$(DOOMO_CORE)/gen -c $< -o $@

# ---- Jo Engine's settings (Compiler/COMMON/jo_engine_makefile reads them) ----
JO_COMPILE_WITH_VIDEO_MODULE = 0
JO_COMPILE_WITH_3D_MODULE = 1
# S7a: the SCSP through Jo Engine (src/audio_sat.c): sounds only, no 68000 driver
JO_COMPILE_WITH_AUDIO_MODULE = 1
# S7b: the SCSP's DSP reverb (src/audio_sat.c plat_reverb(): the studio's room); its ring is the sound RAM's last 16 KB
JO_COMPILE_WITH_AUDIO_DSP_MODULE = 1
JO_COMPILE_USING_SGL = 0
# the slave CPU (src/views.c: the town's bottom rows, jo_core_split_rows())
JO_COMPILE_WITH_DUAL_CPU_MODULE = 1
# Jo Engine's 3D tables (high work RAM): src/view3d_jo.c draws its quads in meshes of 128 (512 points), half of them
# on the slave CPU; the slave's commands are its share of the view's (about 640 quads, more where they are cut near the
# camera)
JO_3D_MAX_VERTICES = 512
JO_3D_SLAVE_MAX_VERTICES = 512
JO_3D_SLAVE_MAX_COMMANDS = 480
JO_FRAMERATE = 2
JO_DEBUG = 1
JO_GLOBAL_MEMORY_SIZE_FOR_MALLOC = 16384
JO_GAME_TITLE = BOREAGOTCHI TIME
JO_GAME_VERSION = V0.010
SRCS = $(sort $(wildcard $(SAT)/src/*.c))
# (debug builds: Jo's watchdog shows where the program waits when no frame ends for 10 s; src/main.c makes it visible)
_CCFLAGS += -DJO_CORE_WATCHDOG -DJO_CORE_WATCHDOG_SECONDS=10
_CCFLAGS += -I$(CORE_INC) -I$(ROOT)/core/native -DNAT_MAX_W=320 -DNAT_MAX_H=240 $(SAT_DEFS)
# a test build that pushes one scene after the title (src/main.c boot_scene): make SAT_BOOT=COMBAT SAT_BOOT_ARG=3
ifneq ($(SAT_FPS),)
_CCFLAGS += -DSAT_SHOW_FPS
ifeq ($(SAT_FPS),2)
# the frame rate alone: the timers of the profile cost about 100 cycles a call, which a screen of small calls feels
_CCFLAGS += -DSAT_NO_PROF
endif
ifeq ($(SAT_SPLIT_CHECK),1)
# (with SAT_FPS) the town's two-CPU rows checked against the master's alone, 48 rows a frame (src/views.c)
_CCFLAGS += -DSAT_SPLIT_CHECK
endif
endif
# the music on the core's legacy bridge (the four tone channels, plat_tone) instead of the native tier (src/audio_sat.c)
ifeq ($(SAT_MUSIC_BRIDGE),1)
_CCFLAGS += -DSAT_MUSIC_BRIDGE
endif
# a test build that tries the backup RAM step by step on the text screen before the game (src/save.c)
ifneq ($(SAT_BKTEST),)
_CCFLAGS += -DSAT_BKTEST
endif
# a test build that plays a runner script's buttons and scene commands (tools/script2c.py, src/main.c play_script):
#   make SAT_SCRIPT=../core/tests/scripts/story_ch1.txt SAT_FPS=1   (the script's line shows by the frame rate)
ifneq ($(SAT_SCRIPT),)
SAT_SCRIPT_H := $(BUILD)/sat_script.h
# SAT_PIC=1 (S2): the native runner (core/build/runner, make -C core) plays the same script at 320x240 first, and each
# shot's frame hash becomes a picture check on the Saturn (the script then starts at the first frame, as the runner's)
ifeq ($(SAT_PIC),1)
SAT_PIC_HASH := $(BUILD)/sat_pic_hashes.txt
$(shell mkdir -p $(BUILD)/pc_shots; $(ROOT)/core/build/runner --script $(abspath $(SAT_SCRIPT)) --w 320 --h 240 \
    --shots $(BUILD)/pc_shots --frame-hash $(SAT_PIC_HASH) > $(BUILD)/pc_run.log 2>&1)
_CCFLAGS += -DSAT_PIC
endif
$(shell mkdir -p $(BUILD); python3 -I $(SAT)/tools/script2c.py $(abspath $(SAT_SCRIPT)) $(SAT_SCRIPT_H).new $(SAT_PIC_HASH) && \
    (cmp -s $(SAT_SCRIPT_H).new $(SAT_SCRIPT_H) || (mv $(SAT_SCRIPT_H).new $(SAT_SCRIPT_H) && touch $(SAT)/src/main.c)))
_CCFLAGS += -DSAT_SCRIPT_FILE=\"$(SAT_SCRIPT_H)\"
endif
ifneq ($(SAT_BOOT),)
_CCFLAGS += -DSAT_BOOT_SCENE=\"$(SAT_BOOT)\" -DSAT_BOOT_ARG=$(or $(SAT_BOOT_ARG),0)
endif
LIBS += $(CORE_OBJS)
JO_ENGINE_SRC_DIR = $(JO_ROOT)/jo_engine
COMPILER_DIR = $(JO_ROOT)/Compiler
# Jo's makefile names its own file "makefile"; this one is "Makefile" (set before the include: rules read it there)
override MAKEFILE = Makefile
# our linker script (saturn.ld: high work RAM, the overlay slot + LOW.BIN + DATA.BIN, SND.BIN), and the boot image
# without those regions
LDFILE ?= $(SAT)/saturn.ld
export SAT_OBJCOPY := $(JO_ROOT)/Compiler/LINUX/bin/sh-elf-objcopy
include $(COMPILER_DIR)/COMMON/jo_engine_makefile
override CONV = $(SAT)/tools/objcopy_boot.sh
# (the packed maps' rule above comes first in this file: Jo's "all" stays the default)
.DEFAULT_GOAL := all

# the two disc regions, before the disc image is made
cd/LOW.BIN: game.elf
	$(SAT_OBJCOPY) -O binary -j .sat_low game.elf $@
cd/DATA.BIN: game.elf
	$(SAT_OBJCOPY) -O binary -j .sat_data game.elf $@
cd/SND.BIN: game.elf
	$(SAT_OBJCOPY) -O binary -j .sat_snd game.elf $@
# the story text packs, big-endian (core/tools/textpack.py --bin-be; src/txtload.c reads them)
cd/TEXT.BIN: $(wildcard $(ROOT)/core/data/story/*/*.dsc) $(wildcard $(ROOT)/core/lang/story/*.tsv) \
             $(ROOT)/core/tools/textpack.py
	python3 -I $(ROOT)/core/tools/textpack.py --out-root $(BUILD)/textpack --bin-be $@ >/dev/null
# the sound effect PCM (ps1/tools/sfxbin.py: signed bytes, no byte order; src/sfxdisc.c reads it)
cd/SFX.BIN: $(ROOT)/core/gen/sfx_data.c $(ROOT)/ps1/tools/sfxbin.py
	python3 -I $(ROOT)/ps1/tools/sfxbin.py $< $@ >/dev/null
game.iso: cd/LOW.BIN cd/DATA.BIN cd/SND.BIN cd/TEXT.BIN cd/SFX.BIN

game.elf: $(CORE_OBJS)

# The overlay report (docs/SATURN.md S3b): the PS1's planner on an analysis copy of the core, built with the same
# flags plus -fdump-ipa-cgraph (saturn/tools/ovl_plan_sh.py: the call graph says which addresses are taken).
RELAX := $(BUILD)/relax
# (saturn/src too, compiled without -flto: what the platform calls in the core stays resident)
RELAX_OBJS := $(patsubst $(BUILD)/%,$(RELAX)/%,$(CORE_OBJS)) $(RELAX)/ovl_root.o \
              $(patsubst $(SAT)/src/%.c,$(RELAX)/plat/%.o,$(sort $(wildcard $(SAT)/src/*.c)))
$(RELAX)/plat/%.o: $(SAT)/src/%.c
	@mkdir -p $(dir $@)
	$(CC) $< $(filter-out -flto,$(DFLAGS) $(CCFLAGS) $(_CCFLAGS)) -O2 -ffunction-sections -fdata-sections \
	    -fdump-ipa-cgraph -o $@
$(RELAX)/core/%.o: $(DOOMO_CORE)/%.c $(CORE_FLAGS_STAMP)
	@mkdir -p $(dir $@)
	$(SH_CC) $(CORE_CFLAGS) -fdump-ipa-cgraph -c $< -o $@
$(RELAX)/core/packed/%.o: $(BUILD)/core/packed/%.c $(CORE_FLAGS_STAMP)
	@mkdir -p $(dir $@)
	$(SH_CC) $(CORE_CFLAGS) -fdump-ipa-cgraph -I$(DOOMO_CORE)/gen -c $< -o $@
$(RELAX)/core/packart/%.o: $(BUILD)/core/packart/%.c $(CORE_FLAGS_STAMP)
	@mkdir -p $(dir $@)
	$(SH_CC) $(CORE_CFLAGS) -fdump-ipa-cgraph -I$(DOOMO_CORE)/gen -c $< -o $@
$(RELAX)/ovl_root.o: $(SAT)/tools/ovl_root.c
	@mkdir -p $(dir $@)
	$(SH_CC) $(CORE_CFLAGS) -fdump-ipa-cgraph -c $< -o $@
.PHONY: ovl-report
ovl-report: $(PACKED_MAPS) $(PACKED_ART) $(RELAX_OBJS)
	python3 -I $(SAT)/tools/ovl_plan_sh.py --readelf readelf --report $(RELAX_OBJS)
# the plan itself: saturn.ld INCLUDEs build/ovl_slot.ld, overlay.c reads build/ovl_table.c's scene table
$(BUILD)/ovl_slot.ld $(BUILD)/ovl_table.c &: $(PACKED_MAPS) $(PACKED_ART) $(RELAX_OBJS) $(SAT)/tools/ovl_plan_sh.py \
                                            $(ROOT)/ps1/tools/ovl_plan.py
	python3 -I $(SAT)/tools/ovl_plan_sh.py --readelf readelf --sat-ld $(BUILD)/ovl_slot.ld \
	    --out-c $(BUILD)/ovl_table.c $(RELAX_OBJS) > $(BUILD)/ovl_plan.log
$(BUILD)/ovl_table.o: $(BUILD)/ovl_table.c
	$(SH_CC) $(CORE_CFLAGS) -c $< -o $@
game.elf: $(BUILD)/ovl_slot.ld $(BUILD)/ovl_table.o
LIBS += $(BUILD)/ovl_table.o
cd/OVL.BIN: game.elf $(SAT)/tools/ovl_pack_sat.py
	python3 -I $(SAT)/tools/ovl_pack_sat.py $(SAT_OBJCOPY) game.elf $@
game.iso: cd/OVL.BIN

# The RAM ledger. saturn.ld stops a link that does not fit (its ASSERTs); `make measure` links with a copy of it
# without those checks, only to read the map.
.PHONY: sizes measure
sizes: game.elf
	python3 -I $(SAT)/tools/ram_ledger.py game.map
measure: $(CORE_OBJS)
	@mkdir -p $(BUILD)
	sed '/^ASSERT(/d' $(SAT)/saturn.ld > $(BUILD)/measure.linker
	$(MAKE) game.elf LDFILE=$(BUILD)/measure.linker
	-python3 -I $(SAT)/tools/ram_ledger.py game.map
