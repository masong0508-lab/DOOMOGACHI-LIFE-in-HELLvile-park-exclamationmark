# gba/Makefile - BOREagotchi TIME! Game Boy Advance ROM (owner: gba).
#
#   make -C gba               build/doomogachi.gba        (the game)
#   make -C gba engine-test   build/doomogachi_et.gba     (ENGINE_TEST=1:
#                             boots straight into the 3D showcase map)
#   make -C gba harness       build/harness  (libmgba headless runner)
#   make -C gba test          both ROMs + harness + smoke scripts
#   make -C gba test-speed    the speed tour: fps gates + table of every
#                             target scene (SPEED_BASE=LOG: + frame parity)
#   make -C gba test-life     the life tour (M0): the free-play screens' fps,
#                             work ms and press-to-picture latency
#   make -C gba test-speed2   speed tour 2 (SA2): every scene the speed and
#                             life tours do not visit, one table per group
#                             (SPEED2="fair library ..."; profile-speed2 adds
#                             a PC profile after every window)
#   make -C gba profile-exorcism  the exorcism phase by phase (SP7): fps,
#                             work ms, hottest functions, frame hashes
#   make -C gba MATURE_PACK=pack.dmpk
#                             build/doomogachi_mature.gba (E8: the mature ROM
#                             variant: the game + a DMPK pack for port gba
#                             linked into the ROM, gba/src/packrom.c)
#   make -C gba clean
#
# Toolchain: arm-none-eabi-gcc + newlib from apt (no devkitPro). Our own
# crt0.s, gba.ld and tools/gbafix.py. Every core source listed by
# core/sources.mk is compiled and the objects are linked directly (never
# through an archive) so the core's weak stubs are overridden.
#
# Code generation:
#   *.c          THUMB, ROM (-mthumb -O2)
#   *.iwram.c    ARM, copied to IWRAM at boot (renderer inner loops, IRQ,
#                mixer, flash routines); r3d.iwram.c is the IWRAM code
#                overlay's 3D group instead (gba.ld, src/iwram_ovl.c)
#   IWRAM_CODE   single ARM functions inside THUMB files (gba_hw.h)

GBA  := $(abspath $(patsubst %/,%,$(dir $(lastword $(MAKEFILE_LIST)))))
ROOT := $(abspath $(GBA)/..)
DOOMO_CORE := $(ROOT)/core
include $(ROOT)/core/sources.mk

PREFIX  ?= arm-none-eabi-
CC      := $(PREFIX)gcc
OBJCOPY := $(PREFIX)objcopy
SIZE    := $(PREFIX)size
PYTHON  ?= python3
HOSTCC  ?= gcc

ENGINE_TEST ?= 0
# E8: MATURE_PACK=/path/pack.dmpk bakes a content pack into the ROM (the mature variant). The pack
# is validated first (mpack.py: port gba, 4 MB default cap, stills raw 240x160). Not for the
# engine-test ROM.
MATURE_PACK ?=
MPACK       := $(ROOT)/tools/mpack/mpack.py
# NOCORE=1 (engine test only): link just the stable core basics (palette,
# font, fixmath) plus enginetest/standalone/ stand-ins for art and maps,
# so the renderer can be developed while the core is still landing.
NOCORE ?= 0
HOOF_SLICE ?= 0
ROM_TITLE := BOREAGOTCHI
ROM_CODE  := BDME
ifeq ($(ENGINE_TEST),1)
ifeq ($(NOCORE),1)
VARIANT := et-nocore
ROM     := $(GBA)/build/doomogachi_et_nocore.gba
else
VARIANT := et
ROM     := $(GBA)/build/doomogachi_et.gba
endif
else
ifneq ($(MATURE_PACK),)
VARIANT := mature
ROM     := $(GBA)/build/doomogachi_mature.gba
PACK_ABS := $(abspath $(MATURE_PACK))
else ifeq ($(HOOF_SLICE),1)
VARIANT := hoof
ROM     := $(GBA)/build/hoof.gba
ROM_TITLE := HOOF
ROM_CODE  := BHFE
else ifeq ($(PSLICE_DET),1)
VARIANT := game-det
ROM     := $(GBA)/build/doomogachi_det.gba
else
VARIANT := game
ROM     := $(GBA)/build/doomogachi.gba
endif
endif

BUILD := $(GBA)/build
OBJ   := $(BUILD)/obj-$(VARIANT)
ELF   := $(ROM:.gba=.elf)
MAP   := $(ROM:.gba=.map)

ARCH    := -mcpu=arm7tdmi -mtune=arm7tdmi -mthumb-interwork
COMMON  := -std=c99 -O2 -g -Wall -Wextra -ffunction-sections -fdata-sections \
           -fno-strict-aliasing -fomit-frame-pointer -MMD -MP \
           -I$(CORE_INC) -I$(GBA)/src -I$(GBA)/enginetest
DEFS    := -DDOOMO_PLATFORM_GBA=1
ifeq ($(VARIANT),hoof)
DEFS += -DDOOMO_HOOF_SLICE=1
ASFLAGS_HOOF := -DDOOMO_HOOF_SLICE=1
COMMON += -I$(ROOT)/sequel/slice
endif
ifeq ($(ENGINE_TEST),1)
DEFS    += -DENGINE_TEST=1
ifeq ($(NOCORE),1)
DEFS    += -DGBA_NOCORE=1
endif
endif
ifneq ($(MATURE_PACK),)
ifeq ($(ENGINE_TEST),1)
$(error MATURE_PACK is for the game ROM, not the engine test)
endif
DEFS    += -DDOOMO_PACK_ROM=1 '-DDOOMO_PACK_INCBIN="$(PACK_ABS)"'
endif
# G2-EX: `make PSLICE_DET=1 rom` builds build/doomogachi_det.gba, whose portrait slices never wait for time and
# never run in idle time (gba/src/pslice.c): its frames depend on the ticks only, so two such ROMs compare frame
# for frame (`vhash-seq`, gba/tools/speedtable.py --compare; docs/EXORCISM_SPEED.md "G2-EX", the exact check)
PSLICE_DET ?= 0
ifeq ($(PSLICE_DET),1)
DEFS    += -DGBA_PSLICE_DET=1
endif
# debug cutscene viewer (hold SELECT at power-on); `make CUTVIEW=0` compiles it out
CUTVIEW ?= 1
ifeq ($(CUTVIEW),1)
DEFS    += -DDOOMO_CUTSCENE_VIEWER=1
endif
# G5: `make TILES=0` builds the overworld in Mode 4 only (no tile mode):
# the reference for frame parity checks of the tile mode
TILES ?= 1
ifeq ($(TILES),0)
DEFS    += -DGBA_TILES=0
endif
# Talk (docs/TALK.md): the game ROM carries the word network and the live Talk screen.
# `make TALK=0` builds without it (the engine-test ROM never has it).
TALK ?= 1
ifneq ($(ENGINE_TEST),1)
ifeq ($(TALK),1)
DEFS    += -DDOOMO_HAS_TALK=1
endif
endif
GBA_CFLAGS  := $(ARCH) $(COMMON) $(DEFS) -Werror
# Core code must also be warning-free (ARCHITECTURE.md), but a warning in
# a module that is still landing must not stop the ROM from building.
CORE_CFLAGS := $(ARCH) $(COMMON) $(DEFS)
ASFLAGS     := $(ARCH) -g -x assembler-with-cpp $(ASFLAGS_HOOF)

# GCC 14.2 at -O2 exceeds the flash copy budget by four bytes and the
# original game's IWRAM limit by 468 bytes. Optimise the two contributors
# for size without reducing the stack, overlay scratch or 3D loop budget.
ifeq ($(shell $(CC) -dumpversion 2>/dev/null | cut -d. -f1),14)
$(OBJ)/gba/src/flash_ram.o: GBA_CFLAGS += -Os
$(OBJ)/gba/src/flash_ram.o: $(GBA)/Makefile
ifneq ($(filter game game-det mature,$(VARIANT)),)
$(OBJ)/core/src/portrait_gfx.o: CORE_CFLAGS += -Os
$(OBJ)/core/src/portrait_gfx.o: $(GBA)/Makefile
endif
endif

LDFLAGS := $(ARCH) -mthumb -nostartfiles -T $(GBA)/gba.ld -Wl,--gc-sections \
           -Wl,-Map,$(MAP) -Wl,--no-warn-rwx-segments
LIBS    := -lc -lgcc

# ---- sources -----------------------------------------------------------------
GBA_SRCS  := $(sort $(wildcard $(GBA)/src/*.c))
GBA_ASMS  := $(sort $(wildcard $(GBA)/src/*.s))
ifeq ($(filter game game-det mature hoof,$(VARIANT)),)
GBA_ASMS := $(filter-out $(GBA)/src/sprite_shades_blob.s,$(GBA_ASMS))
endif
ifeq ($(VARIANT),hoof)
# The survey uses the terrain and resident art directly. Building it alongside
# the original cartridge must not race that build's generated scene backdrops.
GBA_ASMS := $(filter-out $(addprefix $(GBA)/src/,backdrop_blob.s cookpose_blob.s puff_blob.s),$(GBA_ASMS))
endif
ifeq ($(filter -DDOOMO_HAS_TALK=1,$(DEFS)),)
GBA_ASMS  := $(filter-out $(GBA)/src/talk_blob.s,$(GBA_ASMS))
endif
ifeq ($(filter game game-det mature,$(VARIANT)),)
# Hoof keeps the premade citizens' exact poses: its town crowd decodes them
# (sequel/slice/crowd.inc) instead of painting them while walking.
GBA_ASMS := $(filter-out $(addprefix $(GBA)/src/,weapon_pose_blob.s body_pose_shades_blob.s \
             $(if $(filter hoof,$(VARIANT)),,body_poses_blob.s)),$(GBA_ASMS))
else
$(addprefix $(OBJ)/core/src/,weld_gfx.o weld_slice.o combat_hud.o): CORE_CFLAGS += -DGBA_COMBAT_WEAPON_POSES
$(OBJ)/core/src/portrait.o: CORE_CFLAGS += -DGBA_BODY_POSES=1
$(OBJ)/gba/src/body_poses.o $(OBJ)/gba/src/overworld.o: GBA_CFLAGS += -DGBA_BODY_POSES=1
$(OBJ)/core/src/portrait.o $(OBJ)/gba/src/body_poses.o $(OBJ)/gba/src/overworld.o: $(GBA)/Makefile
endif
ET_SRCS   :=
ifeq ($(ENGINE_TEST),1)
ET_SRCS   := $(sort $(wildcard $(GBA)/enginetest/*.c))
ifeq ($(NOCORE),1)
ET_SRCS   += $(sort $(wildcard $(GBA)/enginetest/standalone/*.c))
CORE_SRCS := $(wildcard $(addprefix $(DOOMO_CORE)/src/,palette.c font.c fixmath.c fixmath_table.c))
endif
endif
# generated per variant (no races between the ROM builds)
GEN_TABLES := $(OBJ)/gen/gba_tables.c

# object naming: gba/src/x.c -> OBJ/gba/x.o, core/src/y.c -> OBJ/core/src/y.o
gba_obj  = $(patsubst $(GBA)/%.c,$(OBJ)/gba/%.o,$(1))
core_obj = $(patsubst $(DOOMO_CORE)/%.c,$(OBJ)/core/%.o,$(1))

GBA_OBJS  := $(call gba_obj,$(GBA_SRCS) $(ET_SRCS)) \
             $(patsubst $(GBA)/%.s,$(OBJ)/gba/%.o,$(GBA_ASMS)) \
             $(OBJ)/gen/gba_tables.o
CORE_OBJS := $(call core_obj,$(CORE_SRCS))
# the overworld's pixel loops the house draws with too: a second copy of
# the two objects, renamed, in the house's IWRAM group (gba.ld .ovl_room)
ROOM_PIX  := $(OBJ)/gba/src/ow_pix_room.o $(OBJ)/gba/src/ow_sprite_room.o

# gba objects first: the engine test's weak fallbacks (enginetest/) must win
# over the core's weak stubs, and the core's strong definitions win over both.
ALL_OBJS  := $(GBA_OBJS) $(ROOM_PIX) $(CORE_OBJS)
ifneq ($(filter game game-det mature,$(VARIANT)),)
ALL_OBJS += $(OBJ)/gen/sky_strips.o $(OBJ)/gen/sprite_spans.o
$(OBJ)/gba/src/r3d_loops.o: ASFLAGS += -DR3D_STRIP_SKY
$(OBJ)/gba/src/r3d.o $(OBJ)/gba/src/r3d.iwram.o: GBA_CFLAGS += -DR3D_STRIP_SKY -DR3D_SPRITE_SPANS
endif
ifeq ($(VARIANT),hoof)
HOOF_SRCS := $(addprefix slice/,game.c park_view.c peg_watch.c score.c studio.c slice.c slice_save.c gba_save.c) \
             $(addprefix prototype/,aging.c campaign.c control.c household.c life_ledger.c rehearsal.c \
                       research.c resident.c successors.c traits.c vice.c world.c world_actions.c)
ALL_OBJS += $(addprefix $(OBJ)/sequel/,$(HOOF_SRCS:.c=.o))
endif

.PHONY: test-library-cook-speed all rom engine-test engine-test-nocore harness test test-et test-game test-save test-coresave test-oldsave test-cutsave test-cardgone test-home test-ow test-lang test-optvol test-exorcism test-park-speed test-speed test-life profile-title profile-pause profile-invaded profile-all test-talk profile-sung profile-play profile-creator test-creator test-creator-sliders test-speed2 test-breach2 test-3d-census profile-speed2 profile-concert profile-exorcism clean sizes
.DEFAULT_GOAL := all

# Cartridge size (user decision 2026-11-01): the game ROM is a full 256 Mbit
# (32 MB, the GBA maximum) cartridge. gbafix pads to exactly this size and fails the build if
# the ROM outgrows it. The engine-test ROM keeps power-of-two padding.
CART_BYTES ?= 33554432
ifeq ($(ENGINE_TEST),1)
ROM_PAD := --pad
else
ROM_PAD := --pad-to $(CART_BYTES)
endif

.PHONY: hoof test-hoof
hoof:
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile HOOF_SLICE=1 ENGINE_TEST=0 MATURE_PACK= TALK=0 rom

test-hoof: hoof harness
	$(PYTHON) $(ROOT)/sequel/slice/test_gba.py

all: rom
rom: $(ROM)

engine-test:
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile ENGINE_TEST=1 rom

engine-test-nocore:
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile ENGINE_TEST=1 NOCORE=1 rom

$(ROM): $(ELF) $(GBA)/tools/gbafix.py
	$(OBJCOPY) -O binary $< $@
	$(PYTHON) $(GBA)/tools/gbafix.py $@ --title $(ROM_TITLE) --code $(ROM_CODE) --maker DM $(ROM_PAD) || { rm -f $@; exit 1; }
	@$(PYTHON) $(GBA)/tools/memreport.py $(MAP) $(ELF)

$(ELF): $(ALL_OBJS) $(GBA)/gba.ld
	$(CC) $(LDFLAGS) -o $@ $(ALL_OBJS) $(LIBS)

# ---- compile rules -----------------------------------------------------------------
$(OBJ)/gba/%.iwram.o: $(GBA)/%.iwram.c
	@mkdir -p $(dir $@)
	$(CC) $(GBA_CFLAGS) -marm -c $< -o $@

ROOM_PIX_COPY = $(OBJCOPY) --rename-section .iwram_ow=.iwram_room --redefine-sym ow_out=ow_out_room \
                --redefine-sym ow_flip_row=ow_flip_row_room --redefine-sym ow_spr_rows=ow_spr_rows_room \
                --redefine-sym ow_sprite=ow_sprite_room $< $@
$(OBJ)/gba/src/ow_pix_room.o: $(OBJ)/gba/src/ow_pix.o
	$(ROOM_PIX_COPY)
$(OBJ)/gba/src/ow_sprite_room.o: $(OBJ)/gba/src/ow_sprite.iwram.o
	$(ROOM_PIX_COPY)

$(OBJ)/gba/%.o: $(GBA)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(GBA_CFLAGS) -mthumb -c $< -o $@

# E8: the baked pack is checked before it is linked, and a changed pack rebuilds packrom.o
ifneq ($(MATURE_PACK),)
$(OBJ)/pack.ok: $(PACK_ABS) $(MPACK)
	@mkdir -p $(dir $@)
	@$(PYTHON) $(MPACK) validate $(PACK_ABS) --port gba --gba-default-cap || { echo "gba: $(PACK_ABS) is not a valid GBA pack"; exit 1; }
	@touch $@
$(OBJ)/gba/src/packrom.o: $(OBJ)/pack.ok $(PACK_ABS)
endif

$(OBJ)/gba/%.o: $(GBA)/%.s
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) -c $< -o $@

$(OBJ)/sequel/%.o: $(ROOT)/sequel/%.c
	@mkdir -p $(dir $@)
	$(CC) $(GBA_CFLAGS) -mthumb -c $< -o $@

$(OBJ)/core/%.o: $(DOOMO_CORE)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CORE_CFLAGS) -mthumb -c $< -o $@

# Exact static-sprite colour variants. Each cartridge variant owns its
# generated blob/tool so original, Hoof and diagnostic builds can run in
# parallel without rewriting one another's inputs. Engine-only ROMs retain
# the generic renderer and do not carry this cartridge-space optimization.
ifneq ($(filter game game-det mature hoof,$(VARIANT)),)
SPRITE_SHADES_TOOL := $(OBJ)/tools/sprite_shades
SPRITE_SHADES_BIN  := $(OBJ)/gen/sprite_shades.bin
$(SPRITE_SHADES_TOOL): $(GBA)/tools/sprite_shades.c $(GBA)/src/sprite_shades_format.h \
                       $(DOOMO_CORE)/gen/art_data.c $(CORE_INC)/doomo/sprites.h \
                       $(CORE_INC)/doomo/palette.h $(CORE_INC)/doomo/types.h
	@mkdir -p $(dir $@)
	$(HOSTCC) -O2 -std=c99 -Wall -Wextra -Werror -I$(CORE_INC) -I$(GBA)/src \
		$(GBA)/tools/sprite_shades.c $(DOOMO_CORE)/gen/art_data.c -o $@
$(SPRITE_SHADES_BIN): $(SPRITE_SHADES_TOOL)
	@mkdir -p $(dir $@)
	$< $@.$$PPID.tmp
	mv $@.$$PPID.tmp $@
$(OBJ)/gba/src/sprite_shades.o: GBA_CFLAGS += -DGBA_SPRITE_SHADES=1
$(OBJ)/gba/src/sprite_shades.o: $(GBA)/Makefile
$(OBJ)/gba/src/sprite_shades_blob.o: ASFLAGS += '-DGBA_SPRITE_SHADES_BIN="$(SPRITE_SHADES_BIN)"'
$(OBJ)/gba/src/sprite_shades_blob.o: $(SPRITE_SHADES_BIN)
endif

# (Every bake writes $@.$$PPID.tmp: several make processes, e.g. test targets run side by side, bake at once.)
# ---- SP7: the baked backdrops (docs/EXORCISM_SPEED.md, src/stage.c) ----------------------
# The native runner (built from the core in build/native, host gcc) draws every key of every
# backdrop family with the core's own code at 240x160 into build/gen/backdrops.bin, which
# src/backdrop_blob.s links into the ROM. The file is rewritten only when its bytes change.
NATIVE_BUILD := $(BUILD)/native
BACKDROPS    := $(BUILD)/gen/backdrops.bin
.PHONY: backdrops-runner
backdrops-runner:
	@$(MAKE) --no-print-directory -C $(DOOMO_CORE) runner BUILD=$(NATIVE_BUILD) CC=$(HOSTCC)
$(BACKDROPS): backdrops-runner
	@mkdir -p $(dir $@)
	@$(NATIVE_BUILD)/runner --quiet --w 240 --h 160 --bake-backdrops $@.$$PPID.tmp
	@if cmp -s $@.$$PPID.tmp $@; then rm -f $@.$$PPID.tmp; else mv $@.$$PPID.tmp $@; echo "backdrops: $@"; fi
# Talk: the compiled word network + grammar (core/tools/talkc.py, the file the native runner
# reads) linked into the ROM by src/talk_blob.s; plat_talk_gba.c reads it in place.
TALKBIN := $(BUILD)/gen/TALK_en.BIN
TALK_DEPS := $(DOOMO_CORE)/tools/talkc.py $(DOOMO_CORE)/tools/talkc_parse.py $(DOOMO_CORE)/tools/talkc_safe.py \
             $(DOOMO_CORE)/tools/talkc_gen.py $(DOOMO_CORE)/include/doomo/talk.h $(DOOMO_CORE)/gen/txt_dict.c \
             $(DOOMO_CORE)/data/story/register.tsv $(shell find $(DOOMO_CORE)/data/talk -type f 2>/dev/null)
$(TALKBIN): $(TALK_DEPS)
	@mkdir -p $(dir $@)
	$(PYTHON) $(DOOMO_CORE)/tools/talkc.py --bin --lang en --out $@
$(OBJ)/gba/src/talk_blob.o: $(GBA)/src/talk_blob.s $(TALKBIN)
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) '-DGBA_TALK_BIN="$(TALKBIN)"' -c $< -o $@

$(OBJ)/gba/src/backdrop_blob.o: $(GBA)/src/backdrop_blob.s $(BACKDROPS)
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) '-DGBA_BACKDROPS_BIN="$(BACKDROPS)"' -c $< -o $@

# (S2-4c) Granny's baked poses (core/src/fishcook_int.h plat_cook_pose, src/cookpose.c): the native
# runner draws every pose the kept kitchen asks for at 240x160 into build/gen/poses.bin
POSES := $(BUILD)/gen/poses.bin
$(POSES): backdrops-runner
	@mkdir -p $(dir $@)
	@$(NATIVE_BUILD)/runner --quiet --w 240 --h 160 --bake-poses $@.$$PPID.tmp
	@if cmp -s $@.$$PPID.tmp $@; then rm -f $@.$$PPID.tmp; else mv $@.$$PPID.tmp $@; echo "poses: $@"; fi
$(OBJ)/gba/src/cookpose_blob.o: $(GBA)/src/cookpose_blob.s $(POSES)
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) '-DGBA_POSES_BIN="$(POSES)"' -c $< -o $@

WEAPON_POSES := $(OBJ)/gen/weapon_poses.bin
$(WEAPON_POSES): backdrops-runner
	@mkdir -p $(dir $@)
	@$(NATIVE_BUILD)/runner --quiet --bake-weapon-poses $@.$$PPID.tmp
	@if cmp -s $@.$$PPID.tmp $@; then rm -f $@.$$PPID.tmp; else mv $@.$$PPID.tmp $@; fi
$(OBJ)/gba/src/weapon_pose_blob.o: $(GBA)/src/weapon_pose_blob.s $(WEAPON_POSES)
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) '-DGBA_WEAPON_POSES_BIN="$(WEAPON_POSES)"' -c $< -o $@

# Exact premade citizen poses, painted by the core's native body renderer.
# The payload belongs to this cartridge variant; a failed bake never
# replaces a previous complete file. Engine ROMs use their normal body
# paths and neither define the lookup hook nor link this blob. Hoof links
# the blob only: its town crowd decodes the poses itself (no lookup hook,
# sequel/slice/crowd.inc).
ifneq ($(filter game game-det mature hoof,$(VARIANT)),)
BODY_POSES := $(OBJ)/gen/body_poses.bin
$(BODY_POSES): backdrops-runner $(GBA)/src/body_poses_format.h
	@mkdir -p $(dir $@)
	@$(NATIVE_BUILD)/runner --quiet --bake-body-poses $@.$$PPID.tmp
	@if cmp -s $@.$$PPID.tmp $@; then rm -f $@.$$PPID.tmp; else mv $@.$$PPID.tmp $@; fi
$(OBJ)/gba/src/body_poses_blob.o: ASFLAGS += '-DGBA_BODY_POSES_BIN="$(BODY_POSES)"'
$(OBJ)/gba/src/body_poses_blob.o: $(BODY_POSES)
endif
ifneq ($(filter game game-det mature,$(VARIANT)),)
# Exact uniform-light raw copies of the two standing poses. They reuse the
# complete BDY1 bank as input, so the procedural painter remains the single
# source of the body artwork. No new RAM or compressed-data decoder is used.
BODY_POSE_SHADES_TOOL := $(OBJ)/tools/body_pose_shades
BODY_POSE_SHADES := $(OBJ)/gen/body_pose_shades.bin
$(BODY_POSE_SHADES_TOOL): $(GBA)/tools/body_pose_shades.c $(GBA)/src/body_pose_shades_format.h \
                          $(GBA)/src/body_poses_format.h $(DOOMO_CORE)/gen/art_data.c \
                          $(CORE_INC)/doomo/roster.h $(CORE_INC)/doomo/sprites.h \
                          $(CORE_INC)/doomo/palette.h $(CORE_INC)/doomo/types.h
	@mkdir -p $(dir $@)
	$(HOSTCC) -O2 -std=c99 -Wall -Wextra -Werror -I$(CORE_INC) -I$(GBA)/src \
		$(GBA)/tools/body_pose_shades.c $(DOOMO_CORE)/gen/art_data.c -o $@
$(BODY_POSE_SHADES): $(BODY_POSE_SHADES_TOOL) $(BODY_POSES)
	@mkdir -p $(dir $@)
	$(BODY_POSE_SHADES_TOOL) $(BODY_POSES) $@.$$PPID.tmp
	@if cmp -s $@.$$PPID.tmp $@; then rm -f $@.$$PPID.tmp; else mv $@.$$PPID.tmp $@; fi
$(OBJ)/gba/src/body_pose_shades_blob.o: ASFLAGS += '-DGBA_BODY_POSE_SHADES_BIN="$(BODY_POSE_SHADES)"'
$(OBJ)/gba/src/body_pose_shades_blob.o: $(BODY_POSE_SHADES)
endif

PUFFS := $(BUILD)/gen/puffs.bin
$(PUFFS): backdrops-runner
	@mkdir -p $(dir $@)
	@$(NATIVE_BUILD)/runner --quiet --w 240 --h 160 --bake-puffs $@.$$PPID.tmp
	@if cmp -s $@.$$PPID.tmp $@; then rm -f $@.$$PPID.tmp; else mv $@.$$PPID.tmp $@; echo "puffs: $@"; fi
$(OBJ)/gba/src/puff_blob.o: $(GBA)/src/puff_blob.s $(PUFFS)
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) '-DGBA_PUFFS_BIN="$(PUFFS)"' -c $< -o $@

$(OBJ)/gen/combat_font.inc: $(GBA)/tools/mkcombatfont.py $(DOOMO_CORE)/src/font.c
	@mkdir -p $(dir $@)
	$(PYTHON) $^ $@

$(OBJ)/gba/src/combat_font.o: $(GBA)/src/combat_font.s $(OBJ)/gen/combat_font.inc
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) -I$(OBJ)/gen -c $< -o $@

$(GEN_TABLES): $(GBA)/tools/mktables.py
	@mkdir -p $(dir $@)
	$(PYTHON) $< $@

$(OBJ)/gen/gba_tables.o: $(GEN_TABLES)
	@mkdir -p $(dir $@)
	$(CC) $(GBA_CFLAGS) -mthumb -c $< -o $@

# Use the compiled art sections so the strip table follows the palette,
# animation frames and Bone art actually linked into this cartridge.
$(OBJ)/gen/sky_strips.s: $(GBA)/tools/project_skies.py $(OBJ)/core/gen/art_data.o $(OBJ)/gba/src/r3d.o
	@mkdir -p $(dir $@)
	$(PYTHON) $< $(OBJCOPY) $(word 2,$^) $(word 3,$^) $@.$$PPID.tmp
	@mv $@.$$PPID.tmp $@

$(OBJ)/gen/sky_strips.o: $(OBJ)/gen/sky_strips.s
	$(CC) $(ASFLAGS) -c $< -o $@

# The same for the edges of the world sprites (r3d.c r3d_spans).
$(OBJ)/gen/sprite_spans.s: $(GBA)/tools/sprite_spans.py $(OBJ)/core/gen/art_data.o
	@mkdir -p $(dir $@)
	$(PYTHON) $< $(OBJCOPY) $(word 2,$^) $@.$$PPID.tmp
	@mv $@.$$PPID.tmp $@

$(OBJ)/gen/sprite_spans.o: $(OBJ)/gen/sprite_spans.s
	$(CC) $(ASFLAGS) -c $< -o $@

# ---- headless harness (host, libmgba) ------------------------------------------
HARNESS := $(BUILD)/harness
harness: $(HARNESS)
$(HARNESS): $(GBA)/harness/harness.c $(GBA)/harness/png.c $(GBA)/harness/png.h
	@mkdir -p $(dir $@)
	$(HOSTCC) -std=gnu99 -O2 -g -Wall -Wextra -o $@ $(GBA)/harness/harness.c \
	    $(GBA)/harness/png.c -lmgba

# ---- tests ---------------------------------------------------------------------
SHOTS ?= $(BUILD)/shots
# one after the other: test-et and test-save rebuild the same engine-test
# objects, so they must not run in parallel (each still builds with -j)
test:
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile test-et
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile test-save
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile test-game
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile test-nap
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile test-talk
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile test-coresave
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile test-cutsave
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile test-cardgone
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile test-oldsave
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile test-story
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile test-home
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile test-ow
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile test-lang
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile test-tips
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile test-3d
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile test-optvol
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile test-exorcism
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile test-park-speed
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile test-concert-speed
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile test-fish-memory-speed
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile test-library-cook-speed
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile test-flicker

# The crowded towns replayed with every refresh recorded (--record-rgb): standing in the crowd
# must show no sprite that vanishes for one or two frames and returns, and no part of the picture
# that alternates every frame (tools/flicker_check.py); walking reports. Needs numpy.
# docs/design/held/status/SPRITES.md "Flicker and overflow guards".
test-flicker: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@if $(PYTHON) -c 'import numpy' 2>/dev/null; then \
	    $(PYTHON) -I $(ROOT)/tools/flicker_suite.py gba --harness $(HARNESS) --rom $(BUILD)/doomogachi.gba \
	        --out $(BUILD)/flicker; \
	else echo "test-flicker: numpy missing, skipped"; fi

# The same check on Hoof's cartridge (the avenue; standing is gated, walking reports).
test-flicker-hoof: hoof harness
	@if $(PYTHON) -c 'import numpy' 2>/dev/null; then \
	    $(PYTHON) -I $(ROOT)/tools/flicker_suite.py gba-hoof --harness $(HARNESS) \
	        --hoof-rom $(GBA)/build/hoof.gba --out $(BUILD)/flicker-hoof; \
	else echo "test-flicker-hoof: numpy missing, skipped"; fi

test-et: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile engine-test
	@mkdir -p $(SHOTS)/et
	$(HARNESS) $(BUILD)/doomogachi_et.gba --script $(GBA)/harness/scripts/enginetest.txt \
	    --shots $(SHOTS)/et

test-save: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile engine-test
	@mkdir -p $(SHOTS)/save && rm -f $(BUILD)/savetest.sav
	$(HARNESS) $(BUILD)/doomogachi_et.gba --script $(GBA)/harness/scripts/save1.txt \
	    --shots $(SHOTS)/save --save $(BUILD)/savetest.sav
	$(HARNESS) $(BUILD)/doomogachi_et.gba --script $(GBA)/harness/scripts/save2.txt \
	    --shots $(SHOTS)/save --save $(BUILD)/savetest.sav

test-game: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/game
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/smoke.txt \
	    --shots $(SHOTS)/game

# The pet's pocket nap (src/nap.c): Stop, L alone does not wake it, L and R do, then the sound and 30 fps are back
.PHONY: test-nap
test-nap: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/nap
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/pet_nap.txt --shots $(SHOTS)/nap > $(BUILD)/nap.log; \
	    status=$$?; cat $(BUILD)/nap.log; exit $$status
	@awk '/only L was held/ { held = 1 } /GBA: awake/ { if (!held) early = 1; n++ } \
	    END { if (early || n != 2) { print "test-nap: woke " n " times" (early ? ", once too early" : ""); exit 1 } }' $(BUILD)/nap.log

# Talk on the GBA: the house host, the conversation, the TALK save chunk, the stack high-water
test-talk: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/talk && rm -f $(BUILD)/talktest.sav
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/talk.txt \
	    --shots $(SHOTS)/talk --save $(BUILD)/talktest.sav
	@mkdir -p $(SHOTS)/talk_visit && rm -f $(BUILD)/talkvisittest.sav
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/talk_visit_perf.txt \
	    --shots $(SHOTS)/talk_visit --save $(BUILD)/talkvisittest.sav

# Profile the three real house-Talk phases independently. Use the existing
# gameplay regression script as the setup, never insert profiling into a
# test's timed sequence. The profiles report only; test-talk still gates.
.PHONY: profile-talk
TALK_PROFILE_LOG ?= $(BUILD)/talk_profile.log
TALK_PROFILE_N ?= 8000000
profile-talk: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/talk_profile
	$(NM_SYMS)
	@awk '{print} /^shot visit_menu_steady$$/ {exit}' $(GBA)/harness/scripts/talk_visit_perf.txt > $(BUILD)/talk_profile_menu.txt
	@cp $(BUILD)/talk_profile_menu.txt $(BUILD)/talk_profile_reply.txt
	@printf '\nfps profile menu start\nprofile %s\nfps profile menu sampled\n' $(TALK_PROFILE_N) >> $(BUILD)/talk_profile_menu.txt
	@printf '\nfps profile reply start\npress A\nprofile %s\nfps profile reply sampled\n' $(TALK_PROFILE_N) >> $(BUILD)/talk_profile_reply.txt
	@cp $(GBA)/harness/scripts/talk_visit_perf.txt $(BUILD)/talk_profile_dialogue.txt
	@printf '\nfps profile dialogue start\nprofile %s\nfps profile dialogue sampled\n' $(TALK_PROFILE_N) >> $(BUILD)/talk_profile_dialogue.txt
	@rc=0; : > $(TALK_PROFILE_LOG); \
	for phase in menu reply dialogue; do \
	    echo "## Talk $$phase" >> $(TALK_PROFILE_LOG); \
	    rm -f $(BUILD)/talk_profile_$$phase.sav; \
	    $(HARNESS) $(BUILD)/doomogachi.gba --script $(BUILD)/talk_profile_$$phase.txt \
	        --shots $(SHOTS)/talk_profile --save $(BUILD)/talk_profile_$$phase.sav \
	        --nm $(BUILD)/doomogachi.nm --no-fps-gates --worklog --quiet >> $(TALK_PROFILE_LOG) 2>&1 || rc=1; \
	done; \
	echo "profile-talk: log $(TALK_PROFILE_LOG)"; \
	cat $(TALK_PROFILE_LOG); exit $$rc

# the core's streamed save_game / load_game on flash, across two runs
test-coresave: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@rm -f $(BUILD)/coresave.sav
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/coresave1.txt \
	    --save $(BUILD)/coresave.sav --quiet
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/coresave2.txt \
	    --save $(BUILD)/coresave.sav --quiet

# S2-10: a save cut off at several points (a power cut or a reset mid-write) leaves a complete save or an empty slot
# (gba/harness/cutsave.sh); CUTS="100 450" picks the cut points (video frames into the save)
test-cutsave: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@$(GBA)/harness/cutsave.sh $(BUILD)/doomogachi.gba $(HARNESS) $(BUILD)/cutsave

# S2-10: the busy card is gone after an autosave on the held island hub (gba/harness/cardgone.sh, cardgone.py)
test-cardgone: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@$(GBA)/harness/cardgone.sh $(BUILD)/doomogachi.gba $(HARNESS) $(BUILD)/cardgone
	@$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/map_reveal.txt --quiet

# --- GBA-500: a flash file the GBA wrote with 1000 residents (harness/fixtures/gba500_old.flash,
# made by scripts/oldsave_make.txt on the ROM before GBA-500) loads: 250 a side stay ---
test-oldsave: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@cp $(GBA)/harness/fixtures/gba500_old.flash $(BUILD)/oldsave.sav
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/oldsave.txt \
	    --save $(BUILD)/oldsave.sav --quiet
# --- end GBA-500 ---

# --- S2 (for H2, SPEC sec.12): the story's scripts, every
# harness/scripts/story_*.txt (Ch1: P0, Ep 1.1, Ep 1.6, cutscene fps) ---
test-story: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/story
	@for s in $(GBA)/harness/scripts/story_*.txt; do \
	    echo "test-story: $$s"; \
	    $(HARNESS) $(BUILD)/doomogachi.gba --script $$s --shots $(SHOTS)/story --quiet || exit 1; \
	done
# --- end S2 ---

# --- SP1 (T1): the symbol files of the harness profile. doomogachi.nm (nm -n) names the PCs; doomogachi.ovl lists
# the IWRAM overlay groups' symbols (address, .ovl_* section, name), which all share one slot: the harness reads
# them next to the .nm file and names a PC in the slot by the group that is loaded (iwram_ovl.c's ovl_cur), so a
# combat profile says r3d_flat_loop, not the 2D group's lay_of at the same address ---
NM_SYMS = $(PREFIX)nm -n $(BUILD)/doomogachi.elf > $(BUILD)/doomogachi.nm && \
	$(PREFIX)objdump -t $(BUILD)/doomogachi.elf | \
	awk '{ for (i = 2; i <= NF; i++) if ($$i ~ /^\.ovl_/) { print $$1, $$i, $$NF; break } }' > $(BUILD)/doomogachi.ovl
# --- end SP1 ---

# Story-locked household creation, optional review and the saved unlock.
# Use the ordinary shipping ROM and the real controller/name-entry scenes.
.PHONY: test-creator-review test-creator-chords
test-creator-review: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0 HOOF_SLICE=0 \
	    MATURE_PACK= PSLICE_DET=0 ROM=$(BUILD)/doomogachi.gba
	$(NM_SYMS)
	@mkdir -p $(SHOTS)/creator_review
	@rm -f $(BUILD)/creator_review.sav
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(ROOT)/core/tests/scripts/creator_review.txt \
	    --shots $(SHOTS)/creator_review --save $(BUILD)/creator_review.sav \
	    --sync-keys --nm $(BUILD)/doomogachi.nm --quiet

# Physical SELECT+A/B must stay in the editor regardless of release order.
test-creator-chords: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0 HOOF_SLICE=0 \
	    MATURE_PACK= PSLICE_DET=0 ROM=$(BUILD)/doomogachi.gba
	$(NM_SYMS)
	@mkdir -p $(SHOTS)/creator_chords
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(ROOT)/core/tests/scripts/creator_gba_chords.txt \
	    --shots $(SHOTS)/creator_chords --sync-keys --nm $(BUILD)/doomogachi.nm --quiet

# --- H2 (SPEC sec.7 H2, C2): the dream house renderer, gba/src/room.c:
# parity with the room_ref golden on every path, then SCENE_HOME fps; (S2-11) then the view turn (home_turn.txt) ---
test-home: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/home
	$(NM_SYMS)
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/home.txt \
	    --shots $(SHOTS)/home --golden $(ROOT)/core/tests/golden/room_ref.txt \
	    --nm $(BUILD)/doomogachi.nm --quiet
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/home_turn.txt \
	    --shots $(SHOTS)/home --nm $(BUILD)/doomogachi.nm --quiet
# --- end H2 ---

# --- G2: the overworld sprite blit against the G1 baseline's per-pixel
# blit, 2,400 random cases in the game ROM (gba/src/owtest.c) ---
test-ow: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/owsprite.txt --quiet
# --- end G2 ---

# Check real ARM repeated-tile and shadow pixels, bounds and ABI. An older
# baseline additionally checks historical complete-terrain parity; its nm
# file must belong to its ROM (the comparator resolves names, not hashes).
# This target always builds the default original game, even if the caller
# selected an engine-test, Hoof, mature-pack or deterministic-slice variant.
# make -C gba test-ow-ground OW_GROUND_BASE=/path/before.gba
OW_GROUND_BASE ?= $(BUILD)/doomogachi.gba
OW_GROUND_BASE_NM ?= $(basename $(OW_GROUND_BASE)).nm
OW_GROUND_TEST := $(BUILD)/test_ow_ground
.PHONY: test-ow-ground
$(OW_GROUND_TEST): $(GBA)/harness/test_ow_ground.c
	@mkdir -p $(dir $@)
	$(HOSTCC) -std=gnu99 -O2 -Wall -Wextra -Werror -o $@ $< -lmgba

test-ow-ground: $(OW_GROUND_TEST)
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0 HOOF_SLICE=0 \
	    MATURE_PACK= PSLICE_DET=0 ROM=$(BUILD)/doomogachi.gba
	$(NM_SYMS)
	@test -r "$(OW_GROUND_BASE)" && test -r "$(OW_GROUND_BASE_NM)" || \
	    { echo "test-ow-ground: missing baseline ROM or its symbol file"; exit 1; }
	$(OW_GROUND_TEST) "$(OW_GROUND_BASE)" "$(OW_GROUND_BASE_NM)" $(BUILD)/doomogachi.gba $(BUILD)/doomogachi.nm

# Complete overworld sprites under sustained/alternating workload and gaps.
# Exercise the actual cartridge renderer, including depth order and clipping.
OW_VISIBILITY_TEST := $(BUILD)/test_ow_visibility
.PHONY: test-ow-visibility
$(OW_VISIBILITY_TEST): $(GBA)/harness/test_ow_visibility.c
	@mkdir -p $(dir $@)
	$(HOSTCC) -std=gnu99 -O2 -Wall -Wextra -Werror -o $@ $< -lmgba

test-ow-visibility: $(OW_VISIBILITY_TEST)
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0 HOOF_SLICE=0 \
	    MATURE_PACK= PSLICE_DET=0 ROM=$(BUILD)/doomogachi.gba
	$(NM_SYMS)
	$(OW_VISIBILITY_TEST) $(BUILD)/doomogachi.gba $(BUILD)/doomogachi.nm

# Early procedural-body rejection must agree with the actual renderer,
# including camera shake, height/shadows and independently visible markers.
OW_BODY_BOUNDS_TEST := $(BUILD)/test_ow_body_bounds
.PHONY: test-ow-body-bounds
$(OW_BODY_BOUNDS_TEST): $(GBA)/harness/test_ow_body_bounds.c
	@mkdir -p $(dir $@)
	$(HOSTCC) -std=gnu99 -O2 -Wall -Wextra -Werror -o $@ $< -lmgba

test-ow-body-bounds: $(OW_BODY_BOUNDS_TEST)
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0 HOOF_SLICE=0 \
	    MATURE_PACK= PSLICE_DET=0 ROM=$(BUILD)/doomogachi.gba
	$(NM_SYMS)
	$(CC) $(ARCH) -mthumb -std=c11 -DDOOMO_PLATFORM_GBA=1 \
	    -DOW_BODY_ABI_ONLY=1 -I$(CORE_INC) \
	    -c $(GBA)/harness/test_ow_body_bounds.c -o $(BUILD)/ow_body_abi.o
	$(OW_BODY_BOUNDS_TEST) $(BUILD)/doomogachi.gba $(BUILD)/doomogachi.nm

# Exact canonical poses versus the cartridge's procedural painter. The
# same-ROM oracle explicitly forces the procedural path for its reference;
# an optional older cartridge provides historical parity as well.
BODY_POSES_BASE ?= $(BUILD)/doomogachi.gba
BODY_POSES_BASE_NM ?= $(basename $(BODY_POSES_BASE)).nm
BODY_POSES_TEST := $(BUILD)/test_body_poses
.PHONY: test-body-poses
$(BODY_POSES_TEST): $(GBA)/harness/test_body_poses.c $(GBA)/src/body_poses_format.h \
                    $(GBA)/src/body_pose_shades_format.h
	@mkdir -p $(dir $@)
	$(HOSTCC) -std=gnu99 -O2 -Wall -Wextra -Werror -o $@ $< -lmgba

test-body-poses: $(BODY_POSES_TEST)
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0 HOOF_SLICE=0 \
	    MATURE_PACK= PSLICE_DET=0 ROM=$(BUILD)/doomogachi.gba
	$(NM_SYMS)
	$(CC) $(ARCH) -mthumb -std=c11 -DDOOMO_PLATFORM_GBA=1 \
	    -DBODY_POSES_ABI_ONLY=1 -I$(CORE_INC) \
	    -c $(GBA)/harness/test_body_poses.c -o $(BUILD)/body_poses_abi.o
	$(BODY_POSES_TEST) "$(BODY_POSES_BASE)" "$(BODY_POSES_BASE_NM)" \
	    $(BUILD)/doomogachi.gba $(BUILD)/doomogachi.nm

# The hero's pictures that a fight's start card draws ahead: all there, and
# the same pixels as those the fight draws itself. Then a level's first steps.
HERO_AHEAD_TEST := $(BUILD)/test_hero_ahead
.PHONY: test-hero-ahead
$(HERO_AHEAD_TEST): $(GBA)/harness/test_hero_ahead.c
	@mkdir -p $(dir $@)
	$(HOSTCC) -std=gnu99 -O2 -Wall -Wextra -Werror -o $@ $< -lmgba

test-hero-ahead: harness $(HERO_AHEAD_TEST)
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0 HOOF_SLICE=0 \
	    MATURE_PACK= PSLICE_DET=0 ROM=$(BUILD)/doomogachi.gba
	$(NM_SYMS)
	$(HERO_AHEAD_TEST) $(BUILD)/doomogachi.gba $(BUILD)/doomogachi.nm
	@$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/hero_ahead.txt \
	    --nm $(BUILD)/doomogachi.nm --require-3d-floor --quiet > $(BUILD)/hero_ahead.log 2>&1 || \
	    { tail -n 20 $(BUILD)/hero_ahead.log; exit 1; }
	@grep '^harness: fps .* steps' $(BUILD)/hero_ahead.log

# Actual ARM row helpers versus the general resident renderer and an
# independent scalar mapper. An optional old ROM adds historical parity.
OW_SPRITE_BASE ?= $(BUILD)/doomogachi.gba
OW_SPRITE_BASE_NM ?= $(basename $(OW_SPRITE_BASE)).nm
OW_SPRITE_PIXELS_TEST := $(BUILD)/test_ow_sprite_pixels
.PHONY: test-ow-sprite-pixels
$(OW_SPRITE_PIXELS_TEST): $(GBA)/harness/test_ow_sprite_pixels.c
	@mkdir -p $(dir $@)
	$(HOSTCC) -std=gnu99 -O2 -Wall -Wextra -Werror -o $@ $< -lmgba

test-ow-sprite-pixels: $(OW_SPRITE_PIXELS_TEST)
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0 HOOF_SLICE=0 \
	    MATURE_PACK= PSLICE_DET=0 ROM=$(BUILD)/doomogachi.gba
	$(NM_SYMS)
	$(CC) $(ARCH) -mthumb -std=c11 -DDOOMO_PLATFORM_GBA=1 \
	    -DPORTRAIT_FINISH_ABI_ONLY=1 -I$(CORE_INC) \
	    -c $(GBA)/harness/test_ow_sprite_pixels.c -o $(BUILD)/portrait_finish_abi.o
	$(OW_SPRITE_PIXELS_TEST) "$(OW_SPRITE_BASE)" "$(OW_SPRITE_BASE_NM)" \
	    $(BUILD)/doomogachi.gba $(BUILD)/doomogachi.nm

# Actual ARM terrain-cache misses, including all dither thresholds, custom
# maps, byte alignments, and safe scalar fallbacks in other overlay modes.
OW_TILE_LIGHT_BASE ?= $(BUILD)/doomogachi.gba
OW_TILE_LIGHT_BASE_NM ?= $(basename $(OW_TILE_LIGHT_BASE)).nm
OW_TILE_LIGHT_TEST := $(BUILD)/test_ow_tile_lighting
.PHONY: test-ow-tile-lighting
$(OW_TILE_LIGHT_TEST): $(GBA)/harness/test_ow_tile_lighting.c
	@mkdir -p $(dir $@)
	$(HOSTCC) -std=gnu99 -O2 -Wall -Wextra -Werror -o $@ $< -lmgba

test-ow-tile-lighting: $(OW_TILE_LIGHT_TEST)
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0 HOOF_SLICE=0 \
	    MATURE_PACK= PSLICE_DET=0 ROM=$(BUILD)/doomogachi.gba
	$(NM_SYMS)
	$(OW_TILE_LIGHT_TEST) "$(OW_TILE_LIGHT_BASE)" "$(OW_TILE_LIGHT_BASE_NM)" \
	    $(BUILD)/doomogachi.gba $(BUILD)/doomogachi.nm

# Actual ARM floors and ceilings of both pixel kernels, whole frames of runs,
# and how far a sample may lie from the exact perspective. A same-ROM run
# checks pixels/ABI; a baseline ROM adds cycles, never a substitute for play FPS.
R3D_FLAT_BASE ?= $(BUILD)/doomogachi.gba
R3D_FLAT_BASE_NM ?= $(basename $(R3D_FLAT_BASE)).nm
R3D_FLAT_TEST_FLAGS ?=
R3D_FLAT_TEST := $(BUILD)/test_r3d_flat
.PHONY: test-r3d-flat
$(R3D_FLAT_TEST): $(GBA)/harness/test_r3d_flat.c $(GBA)/harness/test_r3d.h
	@mkdir -p $(dir $@)
	$(HOSTCC) -std=gnu99 -O2 -Wall -Wextra -Werror -o $@ $< -lmgba -lm

test-r3d-flat: $(R3D_FLAT_TEST)
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0 HOOF_SLICE=0 \
	    MATURE_PACK= PSLICE_DET=0 ROM=$(BUILD)/doomogachi.gba
	$(NM_SYMS)
	$(R3D_FLAT_TEST) "$(R3D_FLAT_BASE)" "$(R3D_FLAT_BASE_NM)" \
	    $(BUILD)/doomogachi.gba $(BUILD)/doomogachi.nm $(R3D_FLAT_TEST_FLAGS)

# Actual ARM wall spans, rays and sprite pairs of both pixel kernels, on both
# framebuffer pages, including magnification boundaries and ABI guards.
R3D_FACES_BASE ?= $(BUILD)/doomogachi.gba
R3D_FACES_BASE_NM ?= $(basename $(R3D_FACES_BASE)).nm
R3D_FACES_TEST_FLAGS ?=
R3D_FACES_TEST := $(BUILD)/test_r3d_faces
.PHONY: test-r3d-faces
$(R3D_FACES_TEST): $(GBA)/harness/test_r3d_faces.c $(GBA)/harness/test_r3d.h
	@mkdir -p $(dir $@)
	$(HOSTCC) -std=gnu99 -O2 -Wall -Wextra -Werror -o $@ $< -lmgba

test-r3d-faces: $(R3D_FACES_TEST)
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0 HOOF_SLICE=0 \
	    MATURE_PACK= PSLICE_DET=0 ROM=$(BUILD)/doomogachi.gba
	$(NM_SYMS)
	$(R3D_FACES_TEST) "$(R3D_FACES_BASE)" "$(R3D_FACES_BASE_NM)" \
	    $(BUILD)/doomogachi.gba $(BUILD)/doomogachi.nm $(R3D_FACES_TEST_FLAGS)

# The shipping Mode4 rectangle routine: scalar pixels over all VRAM,
# both pages, neighbour preservation and the ARM register/stack contract.
VID_RECT_BASE ?= $(BUILD)/doomogachi.gba
VID_RECT_BASE_NM ?= $(basename $(VID_RECT_BASE)).nm
VID_RECT_TEST := $(BUILD)/test_vid_rect
.PHONY: test-vid-rect
$(VID_RECT_TEST): $(GBA)/harness/test_vid_rect.c
	@mkdir -p $(dir $@)
	$(HOSTCC) -std=gnu99 -O2 -Wall -Wextra -Werror -o $@ $< -lmgba

test-vid-rect: $(VID_RECT_TEST)
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0 HOOF_SLICE=0 \
	    MATURE_PACK= PSLICE_DET=0 ROM=$(BUILD)/doomogachi.gba
	$(NM_SYMS)
	$(VID_RECT_TEST) "$(VID_RECT_BASE)" "$(VID_RECT_BASE_NM)" \
	    $(BUILD)/doomogachi.gba $(BUILD)/doomogachi.nm

# --- L2a: one text path: the Spanish Options help marquee and the Unlocks
# header are translated on the GBA too (harness expect-text) ---
test-lang: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/lang
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/lang_es.txt \
	    --shots $(SHOTS)/lang --quiet
# --- end L2a ---

# --- CL4: the first-time tip cards (on for this run: "tips on") over the island hub's kept frames,
# the Town Hall card, and the Field Guide (docs/GAME_DESIGN.md 4.2) ---
test-tips: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/tips
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/tips.txt \
	    --shots $(SHOTS)/tips --quiet
# --- end CL4 ---

# --- SP8: Options "Combat detail" in the Vape Cellar (the row, the 30 Hz
# game speed in every mode, Smooth's undoubled view, fps
# floors), docs/GBA.md "Combat detail" ---
test-3d: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/view3d
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/view3d.txt \
	    --shots $(SHOTS)/view3d --quiet
# --- end SP8 ---
# --- Refresh: the Options' volume changed 10 times: no frame over 50 ms (the GBA keeps no config
# record, so nothing is written; the PS1 froze for seconds on every step) ---
test-optvol: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/options_volume.txt --quiet
# --- end Refresh ---
# --- G2-EX: the exorcism's phases with fps floors (harness/scripts/exorcism_fps.txt, docs/EXORCISM_SPEED.md "G2-EX"):
# the practice ritual's seven windows and a cast out's result screen ---
test-exorcism: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/exorcism_fps
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/exorcism_fps.txt \
	    --shots $(SHOTS)/exorcism_fps --quiet
# --- end G2-EX ---

# --- the first game's town on foot (docs/GBA.md "Park speed"): the slowest places hold 30 ---
test-park-speed: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/park_speed
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/park_speed.txt \
	    --shots $(SHOTS)/park_speed --quiet

# Whole concerts, from Start to the encore, with their floors (docs/GBA.md "The concerts at 30"). About half a minute.
test-concert-speed: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/concert_speed
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/concert_speed.txt \
	    --shots $(SHOTS)/concert_speed --quiet

# The Fishdex, the tackle box, a catch card and whole Memory rounds, with their floors (docs/GBA.md "Fishing and
# Memory Match at 30"). About ten seconds.
test-fish-memory-speed: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/fish_memory_speed
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/fish_memory_speed.txt \
	    --shots $(SHOTS)/fish_memory_speed --quiet

# The library's lobby and the cooking result, with their floors (docs/GBA.md "Library, cooking result and exorcism at
# 30"). A few seconds.
test-library-cook-speed: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/library_cook_speed
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/library_lobby_speed.txt \
	    --shots $(SHOTS)/library_cook_speed --quiet
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/cook_result_speed.txt \
	    --shots $(SHOTS)/library_cook_speed --quiet

# --- G1: the speed tour (docs/GBA.md "Speed pass 4"): every target scene's
# fps (expect-fps floors), screenshots and output-frame hashes, printed as a
# table by tools/speedtable.py. SPEED_BASE=LOG (another ROM's
# build/speed_tour.log, e.g. the merge base's, made with the same script)
# adds its numbers beside and fails unless every scene hashed the same
# ticks with identical frames. SPEED_SCRIPT=FILE plays another tour script
# (a package's, on its merge base), SPEED_GATES=0 only reports the floors.
# Not part of `test`. ---
SPEED_LOG ?= $(BUILD)/speed_tour.log
SPEED_BASE ?=
SPEED_SCRIPT ?= $(GBA)/harness/scripts/speed_tour.txt
SPEED_GATES ?= 1
test-speed: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/speed
	@rc=0; \
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(SPEED_SCRIPT) \
	    $(if $(filter 0,$(SPEED_GATES)),--no-fps-gates) \
	    --shots $(SHOTS)/speed --quiet > $(SPEED_LOG) 2>&1 || rc=1; \
	$(PYTHON) $(GBA)/tools/speedtable.py $(SPEED_LOG) \
	    $(if $(SPEED_BASE),--base $(SPEED_BASE) --parity) || rc=1; \
	echo "test-speed: log $(SPEED_LOG), shots $(SHOTS)/speed"; \
	exit $$rc
# --- end G1 ---

# --- profile-title: where the title screen's time goes (harness/scripts/title_profile.txt):
# drawn fps + CPU work per tick and the hottest functions (harness `profile`, needs the ELF's
# symbols), idle and with the menu open. --worklog also lists the ticks over HARNESS_SLOW_MS (33.3 by
# default) and the functions that cost extra in them (build/title_spikes.log). Reports, never gates.
# Output: build/title_profile.log ---
TITLE_PROFILE_LOG ?= $(BUILD)/title_profile.log
TITLE_SPIKES_LOG ?= $(BUILD)/title_spikes.log
profile-title: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/title
	$(NM_SYMS)
	@rc=0; \
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/title_profile.txt \
	    --shots $(SHOTS)/title --nm $(BUILD)/doomogachi.nm --no-fps-gates --worklog --quiet > $(TITLE_PROFILE_LOG) 2>&1 || rc=1; \
	grep -E 'harness: (slow frame|slow frames|slow\+)' $(TITLE_PROFILE_LOG) > $(TITLE_SPIKES_LOG) || true; \
	cat $(TITLE_PROFILE_LOG); \
	echo "profile-title: log $(TITLE_PROFILE_LOG)"; \
	exit $$rc
# --- end profile-title ---

# --- CR0: the creator's speed (harness/scripts/creator_profile.txt): idle, a value held, the rows
# scrolled, the picker scrolled; fps + work per tick and the hottest functions. Reports, never
# gates (CR9 adds the creator gates). Output: build/creator_profile.log ---
CREATOR_PROFILE_LOG ?= $(BUILD)/creator_profile.log
profile-creator: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/creator
	$(PREFIX)nm -n $(BUILD)/doomogachi.elf > $(BUILD)/doomogachi.nm
	@rc=0; \
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/creator_profile.txt \
	    --shots $(SHOTS)/creator --nm $(BUILD)/doomogachi.nm --no-fps-gates --quiet > $(CREATOR_PROFILE_LOG) 2>&1 || rc=1; \
	grep -E "^harness: (fps|profile)|^  " $(CREATOR_PROFILE_LOG) | head -80; \
	echo "profile-creator: log $(CREATOR_PROFILE_LOG)"; \
	exit $$rc
# --- end CR0 ---

# --- CR9: the creator's speed gates (harness/scripts/creator_scroll.txt: expect-fps floors for
# idle, rows, the part grid resting and scrolling, a held value and roster browsing). Also
# complete an Empty Island and copy a resident using the controller keyboard.
CREATOR_SCROLL_LOG ?= $(BUILD)/creator_scroll.log
test-creator: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/creator
	@rc=0; \
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/creator_scroll.txt \
	    --shots $(SHOTS)/creator --quiet > $(CREATOR_SCROLL_LOG) 2>&1 || rc=1; \
	grep -E "harness: fps creator|expected|HANG|FAIL" $(CREATOR_SCROLL_LOG); \
	echo "test-creator: log $(CREATOR_SCROLL_LOG)"; \
	exit $$rc
	@$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/creator_cast_search.txt \
	    --shots $(SHOTS)/creator --quiet
# --- end CR9 ---
# --- CR-BODY: every build slider moved across its whole range in the ROM (harness/scripts/creator_sliders.txt),
# then tools/slider_shots_check.py compares the preview of the lowest and the highest step of each slider.
# CR-SLIDERX: then the same at the cheat Slider range x2, x3, x4 (creator_sliders_xN.txt, generated by tools/slider_scripts.py).
# Output: build/creator_sliders[_xN].log, the shots in build/shots/creator_sliders[_xN] ---
CREATOR_SLIDERS_LOG ?= $(BUILD)/creator_sliders.log
test-creator-sliders: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@rc=0; \
	for v in "" _x2 _x3 _x4; do \
	    rm -rf $(SHOTS)/creator_sliders$$v; mkdir -p $(SHOTS)/creator_sliders$$v; \
	    $(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/creator_sliders$$v.txt \
	        --shots $(SHOTS)/creator_sliders$$v --quiet > $(CREATOR_SLIDERS_LOG:.log=$$v.log) 2>&1 || rc=1; \
	    grep -E "expected|HANG|FAIL" $(CREATOR_SLIDERS_LOG:.log=$$v.log); \
	    echo "creator_sliders$$v:"; \
	    $(PYTHON) -I $(ROOT)/tools/slider_shots_check.py $(SHOTS)/creator_sliders$$v || rc=1; \
	done; \
	echo "test-creator-sliders: logs $(BUILD)/creator_sliders*.log (x1, then CR-SLIDERX's x2 x3 x4)"; \
	exit $$rc
# --- end CR-BODY ---
# --- SP7: the exorcism's speed, phase by phase (harness/scripts/exorcism_profile.txt, docs/EXORCISM_SPEED.md):
# the intro under its dialogue, the tools menu, the prayer rhythm, the holy water, the true name, the
# verdict and the result: fps + work per tick, the hottest functions and each phase's frame hashes.
# Reports, never gates. Output: build/exorcism_profile.log ---
EXORCISM_PROFILE_LOG ?= $(BUILD)/exorcism_profile.log
profile-exorcism: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/exorcism
	$(PREFIX)nm -n $(BUILD)/doomogachi.elf > $(BUILD)/doomogachi.nm
	@rc=0; \
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/exorcism_profile.txt \
	    --shots $(SHOTS)/exorcism --nm $(BUILD)/doomogachi.nm --no-fps-gates --quiet > $(EXORCISM_PROFILE_LOG) 2>&1 || rc=1; \
	grep -E "^harness: (fps|profile|vhash-seq)|^harness: +[0-9.]+% " $(EXORCISM_PROFILE_LOG) | head -120; \
	echo "profile-exorcism: log $(EXORCISM_PROFILE_LOG)"; \
	exit $$rc
# --- end SP7 ---

# --- M0: the life tour (docs/GBA.md "Life tour"): the island hub, news,
# island menu, roster, resident and apartments: fps and work ms (expect-fps
# floors) and the latency of the press that opens each one. Not part of
# `test` (like test-speed). ---
LIFE_LOG ?= $(BUILD)/life_speed.log
test-life: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/life
	@rc=0; \
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/life_speed.txt \
	    --shots $(SHOTS)/life --quiet > $(LIFE_LOG) 2>&1 || rc=1; \
	grep -E "harness: (fps|latency)|expected|HANG|FAIL" $(LIFE_LOG); \
	echo "test-life: log $(LIFE_LOG), shots $(SHOTS)/life"; \
	exit $$rc
# --- end M0 ---

# P-SCROLL: isolated GBA resident-card performance probe. Default to
# report-only for developer profiling; CI runs the same route with gates.
# The life_speed.txt timeline and historical floors are untouched.
ROSTER_SCROLL_LOG ?= $(BUILD)/roster_scroll.log
ROSTER_FPS_FLAGS ?= --no-fps-gates
profile-roster-scroll: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/roster
	@rc=0; \
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/roster_scroll.txt \
	    --shots $(SHOTS)/roster --nm $(BUILD)/doomogachi.nm $(ROSTER_FPS_FLAGS) --quiet > $(ROSTER_SCROLL_LOG) 2>&1 || rc=1; \
	grep -E 'harness: (fps|gaps|logic|latency)|expected|HANG|FAIL' $(ROSTER_SCROLL_LOG) || true; \
	echo "profile-roster-scroll: log $(ROSTER_SCROLL_LOG), shots $(SHOTS)/roster"; \
	exit $$rc


sizes: $(ELF)
	$(SIZE) -A $(ELF)

clean:
	rm -rf $(BUILD)

-include $(shell find $(OBJ) -name '*.d' 2>/dev/null)

# --- profile-invaded: where the invaded Hahaland map's time goes (docs/INVADED_SPEED.md) ---
INVADED_PROFILE_LOG ?= $(BUILD)/invaded_profile.log
profile-invaded: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/invaded
	$(NM_SYMS)
	@rc=0; \
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/invaded_profile.txt \
	    --shots $(SHOTS)/invaded --nm $(BUILD)/doomogachi.nm --no-fps-gates --worklog --quiet > $(INVADED_PROFILE_LOG) 2>&1 || rc=1; \
	cat $(INVADED_PROFILE_LOG); \
	exit $$rc

# --- profile-pause: the overworld pause panel vs the visit under it ---
PAUSE_PROFILE_LOG ?= $(BUILD)/pause_profile.log
profile-pause: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/pause
	$(NM_SYMS)
	@rc=0; \
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/pause_profile.txt \
	    --shots $(SHOTS)/pause --nm $(BUILD)/doomogachi.nm --no-fps-gates --quiet > $(PAUSE_PROFILE_LOG) 2>&1 || rc=1; \
	cat $(PAUSE_PROFILE_LOG); \
	exit $$rc

# --- profile-all: the speed tour with a PC profile of every scene (the road to 30 fps everywhere).
# The tour script with its vhash-seq lines dropped and `profile N` after every expect-fps; reports,
# never gates. Output: build/profile_all.log and a ranked markdown table (tools/profile_report.py) ---
PROFILE_ALL_LOG ?= $(BUILD)/profile_all.log
PROFILE_ALL_N ?= 8000000
profile-all: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/profile_all
	$(NM_SYMS)
	sed -e '/^vhash-seq/d' -e '/^expect-fps/a profile $(PROFILE_ALL_N)' $(SPEED_SCRIPT) > $(BUILD)/profile_all.txt
	@rc=0; \
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(BUILD)/profile_all.txt \
	    --shots $(SHOTS)/profile_all --nm $(BUILD)/doomogachi.nm --no-fps-gates --quiet > $(PROFILE_ALL_LOG) 2>&1 || rc=1; \
	$(PYTHON) $(GBA)/tools/profile_report.py $(PROFILE_ALL_LOG); \
	echo "profile-all: log $(PROFILE_ALL_LOG)"; \
	exit $$rc
# --- end profile-all ---

# --- profile-concert (SP6): where the Concert Hall's time goes (harness/scripts/concert_profile.txt): Nana's solo,
# Rivet's band, a 12-voice choir and the setup screen; fps + work per tick, a frame hash window (vhash-seq: compare two
# ROMs with tools/speedtable.py --compare) and the hottest functions of each. Reports, never gates.
# Output: build/concert_profile.log ---
CONCERT_PROFILE_LOG ?= $(BUILD)/concert_profile.log
CONCERT_PROFILE_N ?= 6000000
profile-concert: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/concert
	$(PREFIX)nm -n $(BUILD)/doomogachi.elf > $(BUILD)/doomogachi.nm
	sed -e '/^vhash-seq/d' -e '/^fps concert/a profile $(CONCERT_PROFILE_N)' $(GBA)/harness/scripts/concert_profile.txt \
	    > $(BUILD)/concert_profile_n.txt
	@rc=0; \
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/concert_profile.txt \
	    --shots $(SHOTS)/concert --no-fps-gates --quiet > $(CONCERT_PROFILE_LOG) 2>&1 || rc=1; \
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(BUILD)/concert_profile_n.txt \
	    --nm $(BUILD)/doomogachi.nm --no-fps-gates --quiet >> $(CONCERT_PROFILE_LOG) 2>&1 || rc=1; \
	grep -E "^harness: (fps concert|vhash-seq|profile)|^harness: +[0-9]" $(CONCERT_PROFILE_LOG); \
	echo "profile-concert: log $(CONCERT_PROFILE_LOG)"; \
	exit $$rc
# --- end profile-concert ---

# --- profile-studio: where the Music Studio's time goes (MS-P0, docs/MUSIC_STUDIO_ROADMAP.md):
# every tab and the PERFORM show, fps + work per tick and the hottest functions, plus the
# slow-frame report (--worklog). Reports, never gates. Output: build/studio_profile.log ---
STUDIO_PROFILE_LOG ?= $(BUILD)/studio_profile.log
profile-studio: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/studio
	$(NM_SYMS)
	@rc=0; \
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/studio_profile.txt \
	    --shots $(SHOTS)/studio --nm $(BUILD)/doomogachi.nm --no-fps-gates --worklog --quiet > $(STUDIO_PROFILE_LOG) 2>&1 || rc=1; \
	cat $(STUDIO_PROFILE_LOG); \
	exit $$rc
# --- end profile-studio ---
# --- profile-sung: the sung PERFORM window (gba/harness/scripts/studio_sung.txt, 330 ticks after the curtain) as a
# per-tick work log, and the slowest ticks in it (tools/worklog_spikes.py): which tick is the slowest one.
# SUNG_SLOW_MS=45 also profiles that window once more with only the frames over 45 ms counted as "slow", so the
# functions that cost extra in the spike frames are named (the 50.8 ms tick was part_mask, not a chibi).
# SUNG_GATE=--gate makes it fail when a tick is over the 50.2 ms line (3 vblanks) ---
SUNG_LOG ?= $(BUILD)/sung.log
SUNG_SLOW_MS ?= 31
SUNG_PROFILE_N ?= 95000000
SUNG_GATE ?=
profile-sung: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	$(NM_SYMS)
	@rc=0; \
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/studio_sung.txt \
	    --shots $(SHOTS)/sung --nm $(BUILD)/doomogachi.nm --no-fps-gates --worklog --quiet > $(SUNG_LOG) 2>&1 || rc=1; \
	$(PYTHON) $(ROOT)/tools/worklog_median.py $(SUNG_LOG) || rc=1; \
	$(PYTHON) $(ROOT)/tools/worklog_spikes.py $(SUNG_LOG) 14 $(SUNG_GATE) || rc=1; \
	sed -e '/^fps sung_all/d' -e '/^wait 330/d' -e 's/^fps end/profile $(SUNG_PROFILE_N)/' \
	    $(GBA)/harness/scripts/studio_sung.txt > $(BUILD)/sung_profile.txt; \
	HARNESS_SLOW_MS=$(SUNG_SLOW_MS) $(HARNESS) $(BUILD)/doomogachi.gba --script $(BUILD)/sung_profile.txt \
	    --nm $(BUILD)/doomogachi.nm --no-fps-gates --worklog --quiet > $(BUILD)/sung_prof_full.log 2>&1; \
	grep -E 'harness: (slow frame|slow frames|slow\+)' $(BUILD)/sung_prof_full.log > $(BUILD)/sung_spikes.log || true; \
	echo "hottest functions of the whole sung window (harness profile, share of cycles):"; \
	grep -E '^harness: +[0-9.]+% ' $(BUILD)/sung_prof_full.log | head -n 30; \
	$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/studio_sung.txt --no-fps-gates 2>&1 \
	    | grep -E '^stg:' | tail -n 1 > $(BUILD)/sung_stg.log || true; \
	echo "choir sprites (build/sung_stg.log; emit = frames with sprites, spr = sprite entries):"; cat $(BUILD)/sung_stg.log; \
	echo "frames over $(SUNG_SLOW_MS) ms, and what they spend extra time in (build/sung_spikes.log):"; \
	cat $(BUILD)/sung_spikes.log; \
	exit $$rc
# --- end profile-sung ---
# --- profile-play: the PLAY tab at rest and with the song looping, 330 ticks each (gba/harness/scripts/studio_play_idle.txt,
# studio_play_loop.txt), as per-tick work logs. tools/worklog_play.py lists the slowest ticks and the gaps between them (a beat
# means the player, no beat means drawing) and the loop's extra median / peak over idle. A second pass of each window runs with
# only the frames over PLAY_SLOW_MS counted as "slow", so the functions that cost extra in the spike frames are named
# (build/play_loop_spikes.log): mus_drv_tick and the song player = the player; ui_round_rect / plat_rect / vid_blit = drawing.
# Reports, never gates. Needs the harness (libmgba): CI runs it. ---
PLAY_LOG ?= $(BUILD)/play
PLAY_SLOW_MS ?= 29
PLAY_PROFILE_N ?= 95000000
profile-play: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	$(NM_SYMS)
	@rc=0; \
	for w in idle loop; do \
	  $(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/studio_play_$$w.txt \
	      --nm $(BUILD)/doomogachi.nm --no-fps-gates --worklog --quiet > $(PLAY_LOG)_$$w.log 2>&1 || rc=1; \
	  sed -e '/^fps play_/d' -e '/^wait 330/d' -e 's/^fps end/profile $(PLAY_PROFILE_N)/' \
	      $(GBA)/harness/scripts/studio_play_$$w.txt > $(BUILD)/play_$${w}_profile.txt; \
	  HARNESS_SLOW_MS=$(PLAY_SLOW_MS) $(HARNESS) $(BUILD)/doomogachi.gba --script $(BUILD)/play_$${w}_profile.txt \
	      --nm $(BUILD)/doomogachi.nm --no-fps-gates --worklog --quiet > $(BUILD)/play_$${w}_prof_full.log 2>&1 || rc=1; \
	  grep -E 'harness: (slow frame|slow frames|slow\+)' $(BUILD)/play_$${w}_prof_full.log > $(BUILD)/play_$${w}_spikes.log || true; \
	done; \
	$(PYTHON) $(ROOT)/tools/worklog_play.py $(PLAY_LOG)_loop.log $(PLAY_LOG)_idle.log || rc=1; \
	for w in idle loop; do \
	  echo "hottest functions of the PLAY $$w window (harness profile, share of cycles):"; \
	  grep -E '^harness: +[0-9.]+% ' $(BUILD)/play_$${w}_prof_full.log | head -n 20; \
	  echo "frames over $(PLAY_SLOW_MS) ms in the $$w window, and what they spend extra time in (build/play_$${w}_spikes.log):"; \
	  cat $(BUILD)/play_$${w}_spikes.log; \
	done; \
	exit $$rc
# --- end profile-play ---

# --- SA2: speed tour 2 (docs/GBA.md "Speed tour 2"): gba/harness/scripts/speed2_GROUP.txt for every group in
# SPEED2 (default: all of them), each with --worklog; tools/speed2.py prints one table per group (logic ticks/s,
# drawn fps, work avg / max, the presented frames by vblanks taken, frames over 33 / 50 ms, the load). Reports,
# never gates. profile-speed2 plays the same scripts with `profile SPEED2_PROFILE_N` after every window (the
# hottest functions, overlay-aware names). Logs: build/speed2_GROUP.log, build/speed2_GROUP_prof.log ---
SPEED2_ALL := $(patsubst $(GBA)/harness/scripts/speed2_%.txt,%,$(sort $(wildcard $(GBA)/harness/scripts/speed2_*.txt)))
SPEED2 ?= $(SPEED2_ALL)
SPEED2_PROFILE_N ?= 8000000
# S2-1: the windows a landed package raised carry `expect-fps MIN LABEL` floors; SPEED2_GATES=1 fails a run under them
SPEED2_GATES ?= 0
test-speed2: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/speed2
	@rc=0; for g in $(SPEED2); do \
	    $(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/speed2_$$g.txt \
	        --shots $(SHOTS)/speed2 $(if $(filter 1,$(SPEED2_GATES)),,--no-fps-gates) --worklog --quiet > $(BUILD)/speed2_$$g.log 2>&1 || rc=1; \
	    echo "### $$g (build/speed2_$$g.log)"; $(PYTHON) $(ROOT)/tools/speed2.py table $(BUILD)/speed2_$$g.log || rc=1; \
	done; exit $$rc
profile-speed2: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/speed2
	$(NM_SYMS)
	@rc=0; for g in $(SPEED2); do \
	    sed -e '/^fps start$$/b' -e '/^fps /a profile $(SPEED2_PROFILE_N)' -e '/^expect-fps /a profile $(SPEED2_PROFILE_N)' \
	        $(GBA)/harness/scripts/speed2_$$g.txt > $(BUILD)/speed2_$${g}_prof.txt; \
	    $(HARNESS) $(BUILD)/doomogachi.gba --script $(BUILD)/speed2_$${g}_prof.txt --nm $(BUILD)/doomogachi.nm \
	        --shots $(SHOTS)/speed2 --no-fps-gates --quiet > $(BUILD)/speed2_$${g}_prof.log 2>&1 || rc=1; \
	    echo "### $$g (build/speed2_$${g}_prof.log)"; $(PYTHON) $(GBA)/tools/profile_report.py $(BUILD)/speed2_$${g}_prof.log || rc=1; \
	done; exit $$rc
# --- end SA2 ---

# --- LV10: the generated Hell Breach level scripts (tools/breach_scripts.py): the autopilot plays each level
# on the game ROM (sync on), three fps windows and a vhash-seq per level, then tools/breach_fps.py's table.
# BREACH2="sewers factory ..." picks levels (default: the generated autopilot scripts);
# BREACH2_GATES=1 makes the scripts' expect-fps floors fail the run (the autopilot fights: combat is the
# one scene the 30 fps rule excepts, so the default only reports).
BREACH2 ?= $(filter-out player_four,$(patsubst $(GBA)/harness/scripts/breach_%.txt,%,$(wildcard $(GBA)/harness/scripts/breach_*.txt)))
test-breach2: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	$(NM_SYMS)
	@mkdir -p $(SHOTS)/breach2
	@rc=0; for g in $(BREACH2); do \
	    $(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/breach_$$g.txt --nm $(BUILD)/doomogachi.nm --check-mix \
	        --shots $(SHOTS)/breach2 $(if $(filter 1,$(BREACH2_GATES)),,--no-fps-gates) --worklog --quiet > $(BUILD)/breach2_$$g.log 2>&1 || { rc=1; echo "FAIL breach_$$g (build/breach2_$$g.log)"; tail -n 5 $(BUILD)/breach2_$$g.log; }; \
	done; \
	grep -h '^harness: mixed sound' $(foreach g,$(BREACH2),$(BUILD)/breach2_$(g).log); \
	$(PYTHON) $(ROOT)/tools/breach_fps.py $(foreach g,$(BREACH2),gba=$(BUILD)/breach2_$(g).log) || rc=1; exit $$rc

.PHONY: profile-cathedral-opening
# Sample the same seed and opening route as breach_cathedral.txt in an
# independent replay, so the instruction profiler cannot change the
# timing of the canonical opening/middle/late FPS measurement.
CATHEDRAL_PROFILE_N ?= 12000000
profile-cathedral-opening: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	$(NM_SYMS)
	@mkdir -p $(SHOTS)/cathedral_opening
	sed -n '/^fps start/q; p' $(GBA)/harness/scripts/breach_cathedral.txt > $(BUILD)/cathedral_opening_profile.txt
	@printf '\nfps start\nprofile %s\nfps cathedral opening sample\nshot cathedral_opening_profile\n' $(CATHEDRAL_PROFILE_N) >> $(BUILD)/cathedral_opening_profile.txt
	@$(HARNESS) $(BUILD)/doomogachi.gba --script $(BUILD)/cathedral_opening_profile.txt \
	    --nm $(BUILD)/doomogachi.nm --shots $(SHOTS)/cathedral_opening --worklog --require-3d-floor --quiet \
	    > $(BUILD)/cathedral_opening_profile.log 2>&1 || { tail -n 60 $(BUILD)/cathedral_opening_profile.log; exit 1; }
	@cat $(BUILD)/cathedral_opening_profile.log

.PHONY: test-cathedral-opening-player
test-cathedral-opening-player: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	$(NM_SYMS)
	@mkdir -p $(SHOTS)/cathedral_opening
	@$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/cathedral_opening_player.txt \
	    --nm $(BUILD)/doomogachi.nm --shots $(SHOTS)/cathedral_opening --worklog --require-3d-floor --no-fps-gates --quiet \
	    > $(BUILD)/cathedral_opening_player.log 2>&1 || { tail -n 60 $(BUILD)/cathedral_opening_player.log; exit 1; }
	@grep '^harness: fps cathedral opening player' $(BUILD)/cathedral_opening_player.log

.PHONY: test-breach-player
test-breach-player: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/player4
	$(NM_SYMS)
	@$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/breach_player_four.txt \
	    --nm $(BUILD)/doomogachi.nm --shots $(SHOTS)/player4 --worklog --require-3d-floor --quiet \
	    > $(BUILD)/breach_player_four.log 2>&1 || { tail -n 40 $(BUILD)/breach_player_four.log; exit 1; }
	@grep '^harness: fps player ' $(BUILD)/breach_player_four.log

.PHONY: test-breach-stationary
test-breach-stationary: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	$(NM_SYMS)
	@$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/breach_stationary.txt \
	    --nm $(BUILD)/doomogachi.nm --require-3d-floor --quiet > $(BUILD)/breach_stationary.log 2>&1 || { tail -n 20 $(BUILD)/breach_stationary.log; exit 1; }
	@grep '^harness: fps stationary ' $(BUILD)/breach_stationary.log
# --- end LV10 ---

.PHONY: capture-endgame
capture-endgame: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/endgame
	$(NM_SYMS)
	@$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/endgame_review.txt \
	    --nm $(BUILD)/doomogachi.nm --shots $(SHOTS)/endgame --require-3d-floor

# --- Whole-game GBA 3D performance census. Legacy levels plus mapped
# GBA-only pilot levels, both cameras and standalone free-play arena.
# Balanced walking gates 25 drawn FPS and 29 logic TPS. The Smooth
# combat tour gates 26 with turns and sustained fire (the floors:
# tools/breach_scripts.py). No picture may change while it is shown.
GBA3D_CENSUS_LOG ?= $(BUILD)/gba3d_census.log
.PHONY: test-3d-census
test-3d-census: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	@mkdir -p $(SHOTS)/3d_census
	$(NM_SYMS)
	@$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/3d_census.txt \
	    --nm $(BUILD)/doomogachi.nm --shots $(SHOTS)/3d_census --worklog --require-3d-floor --check-tears --quiet > $(GBA3D_CENSUS_LOG) 2>&1 || { tail -n 65 $(GBA3D_CENSUS_LOG); exit 1; }
	@$(PYTHON) $(ROOT)/tools/gba3d_census.py $(GBA3D_CENSUS_LOG) --csv $(BUILD)/gba3d_census.csv --require-worklog
	@grep '^harness: render tiers census ' $(GBA3D_CENSUS_LOG)
	@grep '^harness: full-screen 3D views all 240x160' $(GBA3D_CENSUS_LOG)
	@grep '^harness: torn pictures' $(GBA3D_CENSUS_LOG)

.PHONY: test-3d-fighting
test-3d-fighting: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	$(NM_SYMS)
	@$(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/3d_fighting.txt \
	    --nm $(BUILD)/doomogachi.nm --require-3d-floor --check-tears --quiet > $(BUILD)/gba3d_fighting.log 2>&1 || { tail -n 30 $(BUILD)/gba3d_fighting.log; exit 1; }
	@grep '^harness: fps fighting ' $(BUILD)/gba3d_fighting.log
	@grep '^harness: torn pictures' $(BUILD)/gba3d_fighting.log

# The pixels the fight view leaves out under the display's panels: painted in
# an unused colour, none may ever show (both cameras, every Breach and arena).
# At the same time a second run has the ROM compare every panel that it leaves
# in the page (panel.c) with the one on the screen.
.PHONY: test-hud-cover
test-hud-cover: harness
	@$(MAKE) --no-print-directory -f $(GBA)/Makefile rom ENGINE_TEST=0
	$(NM_SYMS)
	@run() { $(HARNESS) $(BUILD)/doomogachi.gba --script $(GBA)/harness/scripts/3d_fighting.txt --no-fps-gates \
	    --nm $(BUILD)/doomogachi.nm $$1 --quiet > $(BUILD)/$$2 2>&1 || { tail -n 12 $(BUILD)/$$2; return 1; }; }; \
	run --check-panels hud_panels.log & other=$$!; run --check-cover hud_cover.log; rc=$$?; \
	wait $$other && [ $$rc = 0 ]
	@grep '^harness: hidden pixels' $(BUILD)/hud_cover.log
	@grep '^harness: panels left' $(BUILD)/hud_panels.log
