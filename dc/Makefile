# dc/Makefile - BOREagotchi TIME! for the Dreamcast (owner: dreamcast).
#
#   make -C dc            build/doomogachi.elf (+ .map, size report)
#   make -C dc disc       build/doomogachi.cdi (self-booting disc image), plus
#                         build/1ST_READ.BIN and build/IP.BIN
#   make -C dc all-disc   both of the above
#   make -C dc hoof       build/hoof-pvr/hoof.elf and its self-booting hoof.cdi:
#                         Hoof with the PVR 3D field (the default since Dec 20)
#   make -C dc hoof DC_HOOF_FIELD=soft   the 2x indexed field, separate build/hoof
#   make -C dc hoof-pvr-flycast          matched native/indexed route and captures
#   make -C dc test       the ELF + disc, the symbol checks (check-elf), and
#                         the Flycast harness scripts when dc/harness exists
#   make -C dc check-elf  checks on the linked ELF only (no emulator)
#   make -C dc host-test  the 2D layer on the host against the native runner
#                         (dc/tests/gfx2d), DC4's VMU file system, icons
#                         and controls (dc/tests/vmu) and DC5's sound mixer
#                         against musrender (dc/tests/audio); `make
#                         dc-host-test` needs no KOS
#   make -C dc vmu-test   DC4 on Flycast: saves over a power cycle, a full VMU,
#                         no VMU, the first-boot config record, and the stick /
#                         trigger / keyboard against the D-pad (dc/tests/vmu/
#                         run_flycast.sh; results in build/shots/vmu); part of
#                         `test` when Flycast is there
#   make -C dc disc-test  DC9C on Flycast: the CDI boots, the boot FMV (INTRO.DMV) plays and
#                         ends in the title, START skips it, a game is saved to the VMU
#                         through the menus and loaded after a restart, an old VMU image
#                         loads; each twice, identical (dc/tests/disc/run_flycast.sh);
#                         part of `make -C dc test`. INTRO=none builds the disc without
#                         the movie, INTRO_REQUIRED=1 fails when ffmpeg / numpy are missing
#   make -C dc audio-test DC5 on Flycast: the title, the invaded town and a
#                         combat level with sound (expect-audio, no
#                         underruns or late AICA refills, the effects), each
#                         compared with `runner --wav` (envelope r >= 0.9),
#                         and the title's content hash twice (dc/tests/audio/
#                         run_flycast.sh; results in build/shots/audio);
#                         part of `test` when Flycast is there
#   make -C dc ui-compare the six DC3 UI scripts on Flycast against the native
#                         runner (dc/harness/ui_compare.sh; shots and diffs in
#                         build/shots/ui); part of `test` when Flycast is there
#   make -C dc ow-test    DC7 on Flycast: the overworld in 3D in story_ch1/ch2,
#                         story_invasion, fp_island, side_sample_a and the
#                         Hellvile walks (dc/tests/overworld), each shot with a
#                         3D view against the host software PVR's (compare3d.py),
#                         no polygon dropped, no tick over 33.3 ms; results in
#                         build/shots/ow; part of `test` when Flycast is there
#   make -C dc family-test  DC9A on Flycast: every story_*, fp_* and side_* script of
#                         core/tests/scripts twice in dcrun (SCRIPTS="a b" for some),
#                         each must pass and repeat byte for byte (dc/tests/families;
#                         results in build/shots/families)
#   make -C dc family-test2  DC9B: the same for the minigame, house, creator, studio, fishing,
#                         cooking, library, dream, concert and exorcism scripts (results in
#                         build/shots/families2)
#   make -C dc v3d-test   DC6 part 1 on the host: the first-person view's polygons
#                         (software PVR) against the reference raycaster
#   make -C dc room-test  DC8 on Flycast: the house. The 58 room_ref golden
#                         frames drawn by the game's plat_room (identical to
#                         room_ref, pixel for pixel) and the house scripts
#                         (core/tests/scripts/home_*.txt) against the host
#                         software PVR's pictures of the same ticks
#                         (compare_house.py), no prim dropped, no tick over
#                         33.3 ms (dc/tests/house/run_flycast.sh); results in
#                         build/shots/house; part of `test` when Flycast is there
#   make -C dc sizes      section sizes against the 16 MB RAM budget
#   make -C dc PACK=/path/pack.dmpk disc
#                         the mature disc: the pack (built with `mpack.py build`, port dc) goes on
#                         the disc as PACK.DMP and dc/src/packdisc.c is linked (E10)
#   make -C dc check-talkdisc
#                         TD1 on the host: dc/src/talkdisc.c and core/src/talk_db.c over a real TALK_en.BIN
#   make -C dc talk-test  TD1 on Flycast: the CDI's TALK_EN.BIN opens and verifies, a greeting is generated
#                         and the Talk screen opens (dc/tests/talk, twice, byte-identical shots)
#   make -C dc clean
#
# Toolchain: KallistiOS and its sh-elf gcc (dc/tools/setup_kos.sh, see
# docs/DREAMCAST.md). The KOS environment (KOS_BASE, KOS_CFLAGS, ...) comes
# from <prefix>/kos/environ.sh. When it is not sourced, this Makefile
# sources it itself from DC_PREFIX (default /opt/toolchains/dc, then
# $HOME/dc) and runs again, so `make -C dc` works from any shell.
#
# Every core source listed by core/sources.mk is compiled and the objects
# are linked directly (never through an archive), so the core's weak stubs
# are overridden by the strong definitions. -ffunction-sections and
# -fdata-sections (in KOS_CFLAGS) with --gc-sections (KOS_LDFLAGS) drop the
# overridden weak defaults.

DC   := $(abspath $(patsubst %/,%,$(dir $(lastword $(MAKEFILE_LIST)))))
ROOT := $(abspath $(DC)/..)

ifeq ($(strip $(KOS_BASE)),)
# ---- no KOS environment: source environ.sh and run again --------------------
DC_PREFIX ?= $(firstword $(patsubst %/kos/environ.sh,%,$(wildcard /opt/toolchains/dc/kos/environ.sh $(HOME)/dc/kos/environ.sh)))
KOS_ENVIRON := $(if $(DC_PREFIX),$(wildcard $(DC_PREFIX)/kos/environ.sh))

.DEFAULT_GOAL := all
.PHONY: all $(MAKECMDGOALS)
all $(filter-out all,$(MAKECMDGOALS)):
ifeq ($(KOS_ENVIRON),)
	@if [ "$@" = clean ]; then rm -rf "$(DC)/build"; exit 0; fi; \
	printf '\n*** KallistiOS not found (no /opt/toolchains/dc/kos/environ.sh or ~/dc/kos/environ.sh).\n    Install it with dc/tools/setup_kos.sh, or source your own environ.sh first,\n    or set DC_PREFIX=<prefix>. Details: docs/DREAMCAST.md section 1.\n\n' >&2; exit 1
else
	@bash -c '. "$(KOS_ENVIRON)" && exec "$(MAKE)" --no-print-directory -f "$(DC)/Makefile" $@'
endif

else
# ---- KOS environment present ---------------------------------------------------
DOOMO_CORE := $(ROOT)/core
include $(ROOT)/core/sources.mk

KOS_WRAP := $(KOS_BASE)/utils/build_wrappers
CC       := $(KOS_WRAP)/kos-cc
OBJCOPY  := $(KOS_CC_BASE)/bin/$(KOS_CC_PREFIX)-objcopy
NM       := $(KOS_CC_BASE)/bin/$(KOS_CC_PREFIX)-nm
SIZE     := $(KOS_CC_BASE)/bin/$(KOS_CC_PREFIX)-size
STRIP    := $(KOS_CC_BASE)/bin/$(KOS_CC_PREFIX)-strip
PYTHON   ?= python3

BUILD := $(DC)/build
OBJ   := $(BUILD)/obj
ELF   := $(BUILD)/doomogachi.elf
MAP   := $(BUILD)/doomogachi.map
CDI   := $(BUILD)/doomogachi.cdi

# kos-cc adds KOS_CFLAGS (-O2 -m4-single -ml -ffunction-sections
# -fdata-sections -g -Wall, the KOS include paths, ...) to every compile and
# KOS_LDFLAGS + KOS_LIBS to the link.
# The core keeps to C99 (ARCHITECTURE.md); gnu99 is for the KOS headers.
DEFS   := -DDOOMO_PLATFORM_DC=1
# TD1: Talk is built in; its database TALK_en.BIN goes on the disc (dc/src/talkdisc.c)
DEFS   += -DDOOMO_HAS_TALK=1
# TD2: the read-only views of the Talk screen that dcrun's talk-* commands use (dc/src/talkhc.c)
DEFS   += -DDOOMO_TALK_DEBUG=1
# DC5b: MUSIC_IRQ=0 builds the music engine's legacy bridge instead of its IRQ tier
MUSIC_IRQ ?= 1
DEFS   += -DDC_MUSIC_IRQ=$(MUSIC_IRQ)
# E10: an optional mature content pack on the disc (PACK=/path/pack.dmpk)
PACK   ?=
ifneq ($(strip $(PACK)),)
DEFS   += -DDOOMO_PACK_ON_DISC=1
endif
CFLAGS := -std=gnu99 -Wall -Wextra -Werror -fno-strict-aliasing -MMD -MP \
          -I$(CORE_INC) -I$(DC)/src -I$(DC)/harness $(DEFS)
LDFLAGS := -Wl,-Map,$(MAP)

DC_SRCS   := $(sort $(wildcard $(DC)/src/*.c))
dc_obj     = $(patsubst $(DC)/%.c,$(OBJ)/dc/%.o,$(1))
core_obj   = $(patsubst $(DOOMO_CORE)/%.c,$(OBJ)/core/%.o,$(1))
DC_OBJS   := $(call dc_obj,$(DC_SRCS))
CORE_OBJS := $(call core_obj,$(CORE_SRCS))
ALL_OBJS  := $(DC_OBJS) $(CORE_OBJS)

# The sequel uses the same PVR and Maple drivers with its own main loop,
# VMU files, boot metadata and output directory.
ifeq ($(HOOF_SLICE),1)
include $(DC)/hoof/sources.mk
# DC_HOOF_FIELD picks the park field: pvr (the default since Dec 20: it
# walks at 30 ticks a second and plays the full household route on
# Flycast), the shared field3d world (sequel/slice/field3d) drawn in 3D by
# the PVR through dc/hoof/f3_pvr.c (build/hoof-pvr), or soft, the 2x
# indexed field (build/hoof).
DC_HOOF_FIELD ?= pvr
BUILD := $(DC)/build/hoof$(if $(filter pvr,$(DC_HOOF_FIELD)),-pvr)
# DC_TOUR=1 (make -C dc hoof-tour): the PVR disc shows the field view tour
# (dc/hoof/tour.c) instead of the game, in a build directory of its own.
ifeq ($(DC_TOUR),1)
DC_HOOF_FIELD := pvr
BUILD := $(DC)/build/hoof-tour
endif
OBJ := $(BUILD)/obj
ELF := $(BUILD)/hoof.elf
MAP := $(BUILD)/hoof.map
CDI := $(BUILD)/hoof.cdi
CFLAGS := $(filter-out -DDOOMO_HAS_TALK=1 -DDOOMO_TALK_DEBUG=1,$(CFLAGS)) \
          -DDOOMO_HOOF_SLICE=1 -I$(ROOT)/sequel/slice -I$(DC)/hoof
LDFLAGS := -Wl,-Map,$(MAP)
# Hoof has its own VMU access and never mounts the first game's files.
DC_OBJS := $(call dc_obj,$(filter-out $(DC)/src/vmusave.c,$(DC_SRCS)) $(addprefix $(DC)/hoof/,console.c frame.c card.c))
ifeq ($(DC_HOOF_FIELD),pvr)
# field3d's build options for the PVR (sequel/slice/field3d/f3_field.c): a
# 64-pixel guard band, no GS-only vertex fields, near/far terrain and kerb
# LOD, 1300-unit outer ground tiles (the PVR fogs per pixel), back faces of
# closed solids skipped, the static mesh sorted in place (main RAM).
CFLAGS += -DHOOF_PVR_FIELD=1 -DF3_GUARD=64.0f -DF3_LITE_VERTS=1 -DF3_LOD=1 -DF3_OUTER_TILE=1300 \
          -DF3_CULL_BACK=1 -DF3_LOD_TREE_FAR=1500.0f -DF3_SORT_IN_PLACE=1
HOOF_GAME_SRCS += $(addprefix $(ROOT)/sequel/slice/field3d/,f3_field.c f3_tex.c f3_hook.c)
DC_OBJS += $(call dc_obj,$(DC)/hoof/f3_pvr.c $(if $(filter 1,$(DC_TOUR)),$(DC)/hoof/tour.c))
CFLAGS += $(if $(filter 1,$(DC_TOUR)),-DHOOF_DC_TOUR=1)
$(OBJ)/sequel/slice/park_view.o: CFLAGS += -Dhoof_park_view=hoof_park_view_soft -Dhoof_park_prepare=hoof_park_prepare_soft
# The SH4 has no fast divide: let the field's divisions by constants be
# multiplies (the PS2 build keeps its exact arithmetic).
$(OBJ)/sequel/slice/field3d/f3_field.o: CFLAGS += -freciprocal-math -fno-math-errno
# Its build options live in this file: rebuild the field when they change.
$(OBJ)/sequel/slice/field3d/f3_field.o $(OBJ)/dc/hoof/f3_pvr.o: $(DC)/Makefile
endif
CORE_OBJS := $(call core_obj,$(CORE_SRCS))
ALL_OBJS := $(DC_OBJS) $(CORE_OBJS) $(patsubst $(ROOT)/sequel/%.c,$(OBJ)/sequel/%.o,$(HOOF_GAME_SRCS))
$(OBJ)/sequel/%.o: $(ROOT)/sequel/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@
endif

.PHONY: hoof
hoof:
	@$(MAKE) --no-print-directory -f $(DC)/Makefile HOOF_SLICE=1 all-disc

# The field view tour on Flycast: twelve views, the 2x field then the PVR
# field, shots in build/hoof-tour/shots, a side-by-side sheet and the
# frame times (dc/hoof/tour.c).
.PHONY: hoof-tour
hoof-tour:
	@$(MAKE) --no-print-directory -f $(DC)/Makefile HOOF_SLICE=1 DC_TOUR=1 DC_HOOF_FIELD=pvr all-disc
	@test -f "$(FLYCAST)" || { echo "hoof-tour requires Flycast" >&2; exit 1; }
	$(MAKE) -C $(HARNESS)
	@mkdir -p $(DC)/build/hoof-tour/shots
	$(NM) $(DC)/build/hoof-tour/hoof.elf >$(DC)/build/hoof-tour/hoof.nm
	$(DCRUN) $(FLYCAST) $(DC)/build/hoof-tour/hoof.cdi --nm $(DC)/build/hoof-tour/hoof.nm --fresh \
	    --run-dir $(DC)/build/hoof-tour/run --script $(DC)/hoof/tour.txt --shots $(DC)/build/hoof-tour/shots \
	    --timeout 600 --verbose >$(DC)/build/hoof-tour/tour.log 2>&1
	@grep "TOUR time" $(DC)/build/hoof-tour/tour.log
	$(PYTHON) $(DC)/hoof/tour_sheet.py $(DC)/build/hoof-tour/shots $(DC)/build/hoof-tour/tour.log

.PHONY: all elf disc all-disc test check-elf check-packdisc check-talkdisc talk-test talk-speed host-test harness-test ui-compare bone-test vmu-test disc-test audio-test ow-test room-test v3d-test family-test family-test2 sizes clean
.DEFAULT_GOAL := all

all: elf
elf: $(ELF)
	@$(MAKE) --no-print-directory -f $(DC)/Makefile sizes

$(ELF): $(ALL_OBJS)
	$(CC) $(LDFLAGS) -o $@ $(ALL_OBJS)

$(OBJ)/dc/%.o: $(DC)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ)/core/%.o: $(DOOMO_CORE)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# ---- disc --------------------------------------------------------------------------
# 1ST_READ.BIN (scrambled binary), IP.BIN (from ip.txt), an ISO with the
# boot sector, then cdi4dc's self-booting CDI (dc/tools/mkcdi.sh)
disc: $(CDI)
all-disc: elf disc

# E10: validate the pack for port dc first; a changed PACK rebuilds packdisc.o (stamp) and the disc
PACKSTAMP := $(BUILD)/pack.stamp
.PHONY: FORCE
FORCE:
$(PACKSTAMP): FORCE
	@mkdir -p $(BUILD); p="$(strip $(PACK))"; c=""; [ -z "$$p" ] || c=$$(cksum < "$$p" 2>/dev/null); \
	echo "$$p $$c" | cmp -s - $@ || echo "$$p $$c" > $@
$(OBJ)/dc/src/packdisc.o: $(PACKSTAMP)

# TD1: Talk's database (the full English bank, core/tools/talkc.py) goes on the disc root as TALK_EN.BIN
TALK_DIR := $(ROOT)/core/build/talk
TALK_BIN := $(TALK_DIR)/TALK_en.BIN
TALK_SRC := $(wildcard $(ROOT)/core/tools/talkc*.py) $(ROOT)/core/include/doomo/talk.h $(ROOT)/core/gen/txt_dict.c \
            $(ROOT)/core/data/story/register.tsv $(shell find $(ROOT)/core/data/talk -type f 2>/dev/null)
$(TALK_BIN): $(TALK_SRC)
	@$(MAKE) --no-print-directory -C $(ROOT)/core $(TALK_BIN)

# DC9C: the boot FMV, INTRO.DMV on the disc root (dc/tools/mkfmv.py encodes
# trailer/assets/dippinn_logo.mp4; needs ffmpeg and numpy). Without them the
# disc is built without an intro, with a warning; INTRO_REQUIRED=1 fails instead.
# INTRO=/path/x.dmv uses a ready-made file, INTRO=none builds no intro.
INTRO          ?=
INTRO_REQUIRED ?= 0
INTRO_SRC      := $(ROOT)/trailer/assets/dippinn_logo.mp4
INTRO_DMV      := $(BUILD)/INTRO.DMV
FMV_TOOLS      := $(shell command -v ffmpeg >/dev/null 2>&1 && $(PYTHON) -I -c "import numpy" >/dev/null 2>&1 && echo yes)
ifeq ($(strip $(INTRO)),none)
INTRO_FILE :=
else ifneq ($(strip $(INTRO)),)
INTRO_FILE := $(strip $(INTRO))
else ifeq ($(FMV_TOOLS),yes)
INTRO_FILE := $(INTRO_DMV)
else ifeq ($(INTRO_REQUIRED),1)
$(error INTRO_REQUIRED=1 but ffmpeg or python3 numpy is missing (apt install ffmpeg python3-numpy), or pass INTRO=file.dmv)
else
$(warning no ffmpeg or numpy: the disc is built without the boot FMV (INTRO.DMV))
INTRO_FILE :=
endif

$(INTRO_DMV): $(INTRO_SRC) $(DC)/tools/mkfmv.py
	@mkdir -p $(BUILD)
	$(PYTHON) -I $(DC)/tools/mkfmv.py $(INTRO_SRC) $@

ifeq ($(HOOF_SLICE),1)
$(CDI): $(ELF) $(DC)/hoof/ip.txt $(DC)/tools/mkcdi.sh
	sh $(DC)/tools/mkcdi.sh $(ELF) $(DC)/hoof/ip.txt $(BUILD)/disc $(CDI)
else
$(CDI): $(ELF) $(DC)/ip.txt $(DC)/tools/mkcdi.sh $(DC)/tools/talkpack.py $(PACKSTAMP) $(INTRO_FILE) $(TALK_BIN)
	@if [ -n "$(strip $(PACK))" ]; then $(PYTHON) -I $(ROOT)/tools/mpack/mpack.py validate "$(strip $(PACK))" --port dc || exit 1; fi
	sh $(DC)/tools/mkcdi.sh $(ELF) $(DC)/ip.txt $(BUILD)/disc $(CDI) "$(strip $(PACK))" "$(INTRO_FILE)" $(TALK_DIR)

endif

# ---- checks ------------------------------------------------------------------------
sizes: $(ELF)
	@sh $(DC)/tools/elfsize.sh $(ELF) $(SIZE) $(NM)

check-elf: $(ELF)
	@sh $(DC)/tools/check_elf.sh $(ELF) $(NM) $(if $(filter 1,$(HOOF_SLICE)),hoof,first)

# The Flycast harness (DC1) lives in dc/harness. When its Makefile is in
# the tree, harness-test runs its self-test (no emulator); when the Flycast
# core is there (make -C dc/harness flycast, or flycast_libretro.so in the
# toolchain prefix next to kos/) it also boots the ELF and the CDI with
# dc/tests/boot.txt and runs ui-compare. Missing parts are skipped with a
# note. Flycast cannot open an ELF over 16 MiB (the debug info makes ours
# about 17 MB), so the harness boots a copy without debug sections; the
# symbols come from doomogachi.nm.
HARNESS := $(DC)/harness
FLYCAST ?= $(firstword $(wildcard $(HARNESS)/build/flycast_libretro.so \
                                  $(abspath $(KOS_BASE)/..)/flycast_libretro.so))
DCRUN   := $(HARNESS)/build/dcrun
HOOFRUN := sh $(HARNESS)/dcrun_verdict.sh $(DCRUN)
SHOTS   := $(BUILD)/shots
ELF_RUN := $(BUILD)/doomogachi-nodebug.elf
RUNNER  := $(ROOT)/core/build/runner
.PHONY: hoof-flycast hoof-cadence hoof-pvr-flycast hoof-field-capture
hoof-pvr-flycast:
	@$(MAKE) --no-print-directory -f $(DC)/Makefile HOOF_SLICE=1 DC_HOOF_FIELD=soft hoof-field-capture
	@$(MAKE) --no-print-directory -f $(DC)/Makefile HOOF_SLICE=1 DC_HOOF_FIELD=pvr hoof-field-capture
	$(PYTHON) $(DC)/hoof/check_pvr_field.py $(DC)/build/hoof $(DC)/build/hoof-pvr
	@$(MAKE) --no-print-directory -f $(DC)/Makefile HOOF_SLICE=1 DC_HOOF_FIELD=pvr hoof-walk-speed

# The 30 Hz gate while walking, in real time (dc/hoof/walk_speed.txt).
.PHONY: hoof-walk-speed
hoof-walk-speed: $(CDI) $(BUILD)/hoof.nm
	@test -f "$(FLYCAST)" || { echo "hoof-walk-speed requires Flycast" >&2; exit 1; }
	@$(MAKE) --no-print-directory -C $(HARNESS) all
	$(HOOFRUN) $(FLYCAST) $(CDI) --nm $(BUILD)/hoof.nm --fresh --run-dir $(BUILD)/walk-run \
	    --script $(DC)/hoof/walk_speed.txt --shots $(BUILD)/walk-speed --timeout 300 >$(BUILD)/walk-speed.log 2>&1 || \
	    { tail -40 $(BUILD)/walk-speed.log; exit 1; }
	@grep -E "ticks:|work over" $(BUILD)/walk-speed.log

ifeq ($(HOOF_SLICE),1)
$(BUILD)/hoof.nm: $(ELF)
	$(NM) $(ELF) >$@

hoof-field-capture: $(CDI) $(BUILD)/hoof.nm
	@test -f "$(FLYCAST)" || { echo "hoof-field-capture requires Flycast" >&2; exit 1; }
	@$(MAKE) --no-print-directory -C $(HARNESS) all
	mkdir -p $(BUILD)/field-capture
	$(HOOFRUN) $(FLYCAST) $(CDI) --nm $(BUILD)/hoof.nm --fresh --sync \
	    --run-dir $(BUILD)/field-capture-run --script $(DC)/hoof/field.txt \
	    --shots $(BUILD)/field-capture --timeout 300 >$(BUILD)/field-capture.log 2>&1 || \
	    { tail -80 $(BUILD)/field-capture.log; exit 1; }
	$(HOOFRUN) $(FLYCAST) $(CDI) --nm $(BUILD)/hoof.nm --fresh --sync --run-dir $(BUILD)/pond-capture-run --script $(DC)/hoof/pond_capture.txt --shots $(BUILD)/field-capture --timeout 300 >$(BUILD)/pond-capture.log 2>&1 || { tail -80 $(BUILD)/pond-capture.log; exit 1; }

hoof-cadence: $(CDI) $(BUILD)/hoof.nm
	@test -f "$(FLYCAST)" || { echo "hoof-cadence requires Flycast" >&2; exit 1; }
	@$(MAKE) --no-print-directory -C $(HARNESS) all
	$(HOOFRUN) $(FLYCAST) $(CDI) --nm $(BUILD)/hoof.nm --fresh --run-dir $(BUILD)/cadence-run \
	    --script $(DC)/hoof/cadence.txt --refresh-trace $(BUILD)/hoof-cadence.csv --timeout 300
	$(PYTHON) $(DC)/hoof/check_cadence.py $(BUILD)/hoof-cadence.csv

hoof-flycast: $(CDI) $(BUILD)/hoof.nm
	@test -f "$(FLYCAST)" || { echo "hoof-flycast requires Flycast" >&2; exit 1; }
	@$(MAKE) --no-print-directory -C $(HARNESS) all
	$(HOOFRUN) $(FLYCAST) $(CDI) --nm $(BUILD)/hoof.nm --fresh --sync --run-dir $(BUILD)/run \
	    --script $(DC)/hoof/field.txt --shots $(SHOTS) --timeout 300
	$(HOOFRUN) $(FLYCAST) $(CDI) --nm $(BUILD)/hoof.nm --sync --run-dir $(BUILD)/run \
	    --script $(DC)/hoof/continue.txt --shots $(SHOTS) --timeout 300
	$(HOOFRUN) $(FLYCAST) $(CDI) --nm $(BUILD)/hoof.nm --sync --run-dir $(BUILD)/run \
	    --script $(DC)/hoof/relief.txt --shots $(SHOTS) --timeout 300
	$(HOOFRUN) $(FLYCAST) $(CDI) --nm $(BUILD)/hoof.nm --sync --run-dir $(BUILD)/run \
	    --script $(DC)/hoof/relief_continue.txt --shots $(SHOTS) --timeout 300
	cp $(BUILD)/run/system/dc/vmu_save_A1.bin $(BUILD)/relief-saved-vmu.bin
	$(HOOFRUN) $(FLYCAST) $(CDI) --nm $(BUILD)/hoof.nm --sync --run-dir $(BUILD)/run \
	    --script $(DC)/hoof/relief_readonly.txt --shots $(SHOTS) --timeout 300
	cmp $(BUILD)/relief-saved-vmu.bin $(BUILD)/run/system/dc/vmu_save_A1.bin
	$(HOOFRUN) $(FLYCAST) $(CDI) --nm $(BUILD)/hoof.nm --sync --run-dir $(BUILD)/run \
	    --script $(DC)/hoof/home_day.txt --shots $(SHOTS) --timeout 300 >$(BUILD)/home-day.log 2>&1
	cat $(BUILD)/home-day.log
	cp $(BUILD)/run/system/dc/vmu_save_A1.bin $(BUILD)/home-day-saved-vmu.bin
	$(HOOFRUN) $(FLYCAST) $(CDI) --nm $(BUILD)/hoof.nm --sync --run-dir $(BUILD)/run \
	    --script $(DC)/hoof/home_day_routine.txt --shots $(SHOTS) --timeout 300 >$(BUILD)/home-day-routine.log 2>&1
	cat $(BUILD)/home-day-routine.log
	cp $(BUILD)/run/system/dc/vmu_save_A1.bin $(BUILD)/home-day-routine-vmu.bin
	$(HOOFRUN) $(FLYCAST) $(CDI) --nm $(BUILD)/hoof.nm --sync --run-dir $(BUILD)/run \
	    --script $(DC)/hoof/home_day_readonly.txt --shots $(SHOTS) --timeout 300 >$(BUILD)/home-day-readonly.log 2>&1
	cat $(BUILD)/home-day-readonly.log
	cmp $(BUILD)/home-day-routine-vmu.bin $(BUILD)/run/system/dc/vmu_save_A1.bin
	$(HOOFRUN) $(FLYCAST) $(CDI) --nm $(BUILD)/hoof.nm --sync --run-dir $(BUILD)/run \
	    --script $(DC)/hoof/home_day_care.txt --shots $(SHOTS) --timeout 300 >$(BUILD)/home-day-care.log 2>&1
	cat $(BUILD)/home-day-care.log
	cp $(BUILD)/run/system/dc/vmu_save_A1.bin $(BUILD)/home-day-care-vmu.bin
	$(HOOFRUN) $(FLYCAST) $(CDI) --nm $(BUILD)/hoof.nm --sync --run-dir $(BUILD)/run \
	    --script $(DC)/hoof/home_day_care_restart.txt --shots $(SHOTS) --timeout 300 >$(BUILD)/home-day-care-restart.log 2>&1
	cat $(BUILD)/home-day-care-restart.log
	cp $(BUILD)/run/system/dc/vmu_save_A1.bin $(BUILD)/home-day-care-restored-vmu.bin
	$(HOOFRUN) $(FLYCAST) $(CDI) --nm $(BUILD)/hoof.nm --sync --run-dir $(BUILD)/run \
	    --script $(DC)/hoof/home_day_shop.txt --shots $(SHOTS) --timeout 300 >$(BUILD)/home-day-shop.log 2>&1
	cat $(BUILD)/home-day-shop.log
	cp $(BUILD)/run/system/dc/vmu_save_A1.bin $(BUILD)/home-day-shop-vmu.bin
	$(HOOFRUN) $(FLYCAST) $(CDI) --nm $(BUILD)/hoof.nm --sync --run-dir $(BUILD)/run \
	    --script $(DC)/hoof/home_day_shop_restart.txt --shots $(SHOTS) --timeout 300 >$(BUILD)/home-day-shop-restart.log 2>&1
	cat $(BUILD)/home-day-shop-restart.log
	# Keep the complete care/pantry run; branch only the already earned relief VMU.
	mkdir -p $(BUILD)/work-run/system/dc
	cp $(BUILD)/relief-saved-vmu.bin $(BUILD)/work-run/system/dc/vmu_save_A1.bin
	cp $(BUILD)/relief-saved-vmu.bin $(BUILD)/home-day-work-source-vmu.bin
	$(HOOFRUN) $(FLYCAST) $(CDI) --nm $(BUILD)/hoof.nm --sync --run-dir $(BUILD)/work-run \
	    --script $(DC)/hoof/home_work_cancel.txt --shots $(SHOTS) --timeout 300 >$(BUILD)/home-day-work-cancel.log 2>&1
	cat $(BUILD)/home-day-work-cancel.log
	cp $(BUILD)/work-run/system/dc/vmu_save_A1.bin $(BUILD)/home-day-work-cancel-vmu.bin
	$(HOOFRUN) $(FLYCAST) $(CDI) --nm $(BUILD)/hoof.nm --sync --run-dir $(BUILD)/work-run \
	    --script $(DC)/hoof/home_work_day.txt --shots $(SHOTS) --timeout 300 >$(BUILD)/home-day-work-day.log 2>&1
	cat $(BUILD)/home-day-work-day.log
	cp $(BUILD)/work-run/system/dc/vmu_save_A1.bin $(BUILD)/home-day-work-day-vmu.bin
	$(HOOFRUN) $(FLYCAST) $(CDI) --nm $(BUILD)/hoof.nm --sync --run-dir $(BUILD)/work-run \
	    --script $(DC)/hoof/home_work_restart.txt --shots $(SHOTS) --timeout 300 >$(BUILD)/home-day-work-restart.log 2>&1
	cat $(BUILD)/home-day-work-restart.log
	cp $(BUILD)/work-run/system/dc/vmu_save_A1.bin $(BUILD)/home-day-work-restart-vmu.bin
	$(HOOFRUN) $(FLYCAST) $(CDI) --nm $(BUILD)/hoof.nm --sync --run-dir $(BUILD)/work-run \
	    --script $(DC)/hoof/home_work_wages.txt --shots $(SHOTS) --timeout 300 >$(BUILD)/home-day-work-wages.log 2>&1
	cat $(BUILD)/home-day-work-wages.log
	cp $(BUILD)/work-run/system/dc/vmu_save_A1.bin $(BUILD)/home-day-work-wages-vmu.bin
	$(HOOFRUN) $(FLYCAST) $(CDI) --nm $(BUILD)/hoof.nm --sync --run-dir $(BUILD)/work-run \
	    --script $(DC)/hoof/home_work_wages_restart.txt --shots $(SHOTS) --timeout 300 >$(BUILD)/home-day-work-wages-restart.log 2>&1
	cat $(BUILD)/home-day-work-wages-restart.log
	cp $(BUILD)/work-run/system/dc/vmu_save_A1.bin $(BUILD)/home-day-work-wages-restart-vmu.bin
	$(PYTHON) $(DC)/hoof/district_scripts.py $(BUILD)
	mkdir -p $(BUILD)/district-market-run/system/dc $(BUILD)/district-household-run/system/dc
	cp $(BUILD)/home-day-work-cancel-vmu.bin $(BUILD)/district-market-run/system/dc/vmu_save_A1.bin
	cp $(BUILD)/home-day-work-day-vmu.bin $(BUILD)/district-household-run/system/dc/vmu_save_A1.bin
	@set -e; for plan in bulk shift market-restart; do \
	    $(HOOFRUN) $(FLYCAST) $(CDI) --nm $(BUILD)/hoof.nm --sync --run-dir $(BUILD)/district-market-run \
	        --script $(BUILD)/district-scripts/$$plan.txt --shots $(SHOTS) --timeout 300 >$(BUILD)/district-$$plan.log 2>&1; \
	    cat $(BUILD)/district-$$plan.log; \
	    cp $(BUILD)/district-market-run/system/dc/vmu_save_A1.bin $(BUILD)/district-$$plan-vmu.bin; \
	done
	@set -e; for plan in learn personal outing household-restart; do \
	    $(HOOFRUN) $(FLYCAST) $(CDI) --nm $(BUILD)/hoof.nm --sync --run-dir $(BUILD)/district-household-run \
	        --script $(BUILD)/district-scripts/$$plan.txt --shots $(SHOTS) --timeout 300 >$(BUILD)/district-$$plan.log 2>&1; \
	    cat $(BUILD)/district-$$plan.log; \
	    cp $(BUILD)/district-household-run/system/dc/vmu_save_A1.bin $(BUILD)/district-$$plan-vmu.bin; \
	done
	$(HOOFRUN) $(FLYCAST) $(CDI) --nm $(BUILD)/hoof.nm --fresh --sync --run-dir $(BUILD)/guest-run \
	    --device 1 keyboard --device 2 none --device 3 none --device 4 none \
	    --script $(DC)/hoof/guest.txt --shots $(SHOTS) --timeout 300
	$(HOOFRUN) $(FLYCAST) $(CDI) --nm $(BUILD)/hoof.nm --fresh --sync --run-dir $(BUILD)/finder-run \
	    --script $(DC)/hoof/finder.txt --shots $(SHOTS) --timeout 300
	$(PYTHON) $(DC)/harness/lcd_check.py $(SHOTS) finder-far finder-here finder-next
	$(PYTHON) $(DC)/hoof/check_flycast.py $(BUILD)
else
hoof-flycast hoof-cadence:
	@$(MAKE) --no-print-directory -f $(DC)/Makefile HOOF_SLICE=1 $@
endif

harness-test: $(ELF) $(CDI) $(ELF_RUN)
	@if [ ! -f $(HARNESS)/Makefile ]; then \
	    echo "note: dc/harness (the Flycast harness, DC1) is not in this tree: boot scripts skipped"; exit 0; \
	fi; \
	$(MAKE) --no-print-directory -C $(HARNESS) test || exit 1; \
	if [ -z "$(FLYCAST)" ]; then \
	    echo "note: no Flycast core (make -C dc/harness flycast): boot scripts and ui-compare skipped"; exit 0; \
	fi; \
	for img in $(ELF_RUN) $(CDI); do \
	    n=$$(basename $$img | tr . _); \
	    $(DCRUN) $(FLYCAST) $$img --nm $(BUILD)/doomogachi.nm --fresh \
	        --run-dir $(BUILD)/run --script $(DC)/tests/boot.txt --shots $(SHOTS)/$$n \
	        --timeout 300 || exit 1; \
	done; \
	$(MAKE) --no-print-directory -f $(DC)/Makefile ui-compare || exit 1; \
	$(MAKE) --no-print-directory -f $(DC)/Makefile vmu-test || exit 1; \
	$(MAKE) --no-print-directory -f $(DC)/Makefile disc-test || exit 1; \
	$(MAKE) --no-print-directory -f $(DC)/Makefile audio-test || exit 1; \
	$(MAKE) --no-print-directory -f $(DC)/Makefile ow-test || exit 1; \
	$(MAKE) --no-print-directory -f $(DC)/Makefile room-test || exit 1; \
	$(MAKE) --no-print-directory -f $(DC)/Makefile bone-test

# Both authored Bone maps must be enterable and render on a *disc boot*,
# not just exist as weak references in the shared map table. Screenshots of
# first/third person go to build/shots/bone-levels for visual inspection.
bone-test: $(CDI) $(BUILD)/doomogachi.nm
	@if [ -z "$(FLYCAST)" ]; then echo "bone-test: Flycast is required" >&2; exit 1; fi
	@$(MAKE) --no-print-directory -C $(HARNESS) all
	$(DCRUN) $(FLYCAST) $(CDI) --nm $(BUILD)/doomogachi.nm --fresh \
	    --run-dir $(BUILD)/bone-run --script $(DC)/tests/bone_levels.txt \
	    --shots $(SHOTS)/bone-levels --timeout 300

$(ELF_RUN): $(ELF)
	$(STRIP) --strip-debug -o $@ $(ELF)

# DC3: the six UI scripts on Flycast against the native runner (host build)
ui-compare: $(CDI) $(BUILD)/doomogachi.nm
	@if [ -z "$(FLYCAST)" ]; then echo "ui-compare: no Flycast core (make -C dc/harness flycast)" >&2; exit 1; fi
	@$(MAKE) --no-print-directory -C $(HARNESS) all
	@$(MAKE) --no-print-directory -C $(ROOT)/core runner
	sh $(HARNESS)/ui_compare.sh $(FLYCAST) $(DCRUN) $(CDI) $(BUILD)/doomogachi.nm $(RUNNER) $(SHOTS)/ui

# DC4: the VMU saves and the controls on Flycast
vmu-test: $(CDI) $(BUILD)/doomogachi.nm
	@if [ -z "$(FLYCAST)" ]; then echo "vmu-test: no Flycast core (make -C dc/harness flycast)" >&2; exit 1; fi
	@$(MAKE) --no-print-directory -C $(HARNESS) all
	sh $(DC)/tests/vmu/run_flycast.sh $(FLYCAST) $(DCRUN) $(CDI) $(BUILD)/doomogachi.nm $(SHOTS)/vmu

# DC9C: the disc image, the boot FMV and a game saved and loaded after a restart, each twice
disc-test: $(CDI) $(BUILD)/doomogachi.nm
	@if [ -z "$(FLYCAST)" ]; then echo "disc-test: no Flycast core (make -C dc/harness flycast)" >&2; exit 1; fi
	@if [ ! -f $(BUILD)/disc/cd/INTRO.DMV ]; then echo "disc-test: the disc has no INTRO.DMV (needs ffmpeg and numpy, or INTRO=file.dmv)" >&2; exit 1; fi
	@$(MAKE) --no-print-directory -C $(HARNESS) all
	sh $(DC)/tests/disc/run_flycast.sh $(FLYCAST) $(DCRUN) $(CDI) $(BUILD)/doomogachi.nm $(SHOTS)/disc

AUDIO_IRQ_RUNNER := $(BUILD)/host-audio/dcsnd_runner_irq
# DC5: the sound on Flycast against the native runner's musrender
audio-test: $(CDI) $(BUILD)/doomogachi.nm
	@if [ -z "$(FLYCAST)" ]; then echo "audio-test: no Flycast core (make -C dc/harness flycast)" >&2; exit 1; fi
	@$(MAKE) --no-print-directory -C $(HARNESS) all
	@$(MAKE) --no-print-directory -C $(ROOT)/core runner
	@if [ "$(MUSIC_IRQ)" = 1 ]; then $(MAKE) --no-print-directory -C $(DC)/tests/audio $(AUDIO_IRQ_RUNNER); fi
	sh $(DC)/tests/audio/run_flycast.sh $(FLYCAST) $(DCRUN) $(CDI) $(BUILD)/doomogachi.nm $(RUNNER) $(SHOTS)/audio \
	    $(if $(filter 1,$(MUSIC_IRQ)),$(AUDIO_IRQ_RUNNER))

# DC7: the overworld on Flycast against the host software PVR (dc/tests/gfx2d)
HOSTRUN := $(BUILD)/host/dc2d_runner
ow-test: $(CDI) $(BUILD)/doomogachi.nm
	@if [ -z "$(FLYCAST)" ]; then echo "ow-test: no Flycast core (make -C dc/harness flycast)" >&2; exit 1; fi
	@$(MAKE) --no-print-directory -C $(HARNESS) all
	@$(MAKE) --no-print-directory -C $(ROOT)/core runner
	@$(MAKE) --no-print-directory -C $(DC)/tests/gfx2d $(HOSTRUN)
	DCRUN_NO_DROPS=1 sh $(DC)/tests/overworld/run_flycast.sh $(FLYCAST) $(DCRUN) $(CDI) $(BUILD)/doomogachi.nm $(RUNNER) $(HOSTRUN) $(SHOTS)/ow

# DC9A: the story, free-play and side-mission scripts on Flycast, each twice, identical
family-test: $(CDI) $(BUILD)/doomogachi.nm
	@if [ -z "$(FLYCAST)" ]; then echo "family-test: no Flycast core (make -C dc/harness flycast)" >&2; exit 1; fi
	@$(MAKE) --no-print-directory -C $(HARNESS) all
	sh $(DC)/tests/families/run_flycast.sh $(FLYCAST) $(DCRUN) $(CDI) $(BUILD)/doomogachi.nm $(SHOTS)/families $(SCRIPTS)

# DC9B: the minigames, house (home_visit plays the Talk screen since TD1; home_talk_* need dcrun's talk-* commands, TD3), creator, studio, fishing and cooking, library, dream, concert and exorcism scripts, each twice, identical
FAMILY2 := mg_*.txt home_defend.txt home_editor.txt home_flats.txt home_gallery.txt home_haunt.txt home_mart.txt home_rooms.txt home_tutorial.txt home_visit.txt creator*.txt studio*.txt fishing.txt cooking.txt library_*.txt dream*.txt concert_*.txt life_exorcism.txt
family-test2: $(CDI) $(BUILD)/doomogachi.nm
	@if [ -z "$(FLYCAST)" ]; then echo "family-test2: no Flycast core (make -C dc/harness flycast)" >&2; exit 1; fi
	@$(MAKE) --no-print-directory -C $(HARNESS) all
	FAMILY_GLOBS="$(FAMILY2)" sh $(DC)/tests/families/run_flycast.sh $(FLYCAST) $(DCRUN) $(CDI) $(BUILD)/doomogachi.nm $(SHOTS)/families2 $(SCRIPTS)

# DC8: the house on Flycast: room_ref's golden frames and the house scripts
ROOMTEST := $(BUILD)/host/dcroom_test
room-test: $(CDI) $(BUILD)/doomogachi.nm
	@if [ -z "$(FLYCAST)" ]; then echo "room-test: no Flycast core (make -C dc/harness flycast)" >&2; exit 1; fi
	@$(MAKE) --no-print-directory -C $(HARNESS) all
	@$(MAKE) --no-print-directory -C $(ROOT)/core runner
	@$(MAKE) --no-print-directory -C $(DC)/tests/gfx2d $(HOSTRUN) $(ROOMTEST)
	sh $(DC)/tests/house/run_flycast.sh $(FLYCAST) $(DCRUN) $(CDI) $(BUILD)/doomogachi.nm $(RUNNER) $(HOSTRUN) $(ROOMTEST) $(SHOTS)/house

# TD3: the Talk screens' frame-time table (dc/tests/talk/speed2_talk.txt, on the CDI: the bank is a disc file)
talk-speed: $(CDI) $(BUILD)/doomogachi.nm $(ELF_RUN)
	@if [ -z "$(FLYCAST)" ]; then echo "talk-speed: no Flycast core (make -C dc/harness flycast)" >&2; exit 1; fi
	@$(MAKE) --no-print-directory -C $(HARNESS) all
	cd $(ROOT) && FLYCAST=$(FLYCAST) sh dc/harness/speed2.sh $(SHOTS)/speed2_talk talk

$(BUILD)/doomogachi.nm: $(ELF)
	$(NM) $(ELF) >$@
harness-test: $(BUILD)/doomogachi.nm

# E10: the disc pack reader against a real pack, host cc only (KOS file calls mocked)
check-packdisc:
	@sh $(DC)/tests/packdisc_host.sh

# TD1: the disc Talk reader against a real TALK_en.BIN (talk_db.c on top), host cc only
check-talkdisc:
	@sh $(DC)/tests/talkdisc_host.sh

# TD1 on Flycast: the CDI's Talk bank opens and verifies, one greeting is generated, the Talk screen opens;
# TD2: then the pad and keyboard scripts twice each, against the native runner's pictures (run_screens.sh)
talk-test: $(CDI) $(BUILD)/doomogachi.nm
	@if [ -z "$(FLYCAST)" ]; then echo "note: no Flycast core: talk-test skipped"; exit 0; fi; \
	$(MAKE) --no-print-directory -C $(HARNESS) all && $(MAKE) --no-print-directory -C $(ROOT)/core runner-dc-talk && \
	sh $(DC)/tests/talk/run_flycast.sh $(FLYCAST) $(DCRUN) $(CDI) $(BUILD)/doomogachi.nm $(SHOTS)/talk && \
	sh $(DC)/tests/talk/run_screens.sh $(FLYCAST) $(DCRUN) $(CDI) $(BUILD)/doomogachi.nm $(ROOT)/core/build/runner-dc-talk $(SHOTS)/talk-screens

# DC3: the portable 2D layer against the native runner, on the host
# (dc/tests/gfx2d: unit tests + the UI scripts through the software PVR);
# DC4: the VMU file system, the icons and the controls (dc/tests/vmu);
# DC5: the sound mixer's units and its WAVs against musrender (dc/tests/audio)
v3d-test:
	@$(MAKE) --no-print-directory -C $(DC)/tests/gfx2d v3d-test

host-test:
	@$(MAKE) --no-print-directory -C $(DC)/tests/gfx2d test
	@$(MAKE) --no-print-directory -C $(DC)/tests/vmu test
	@$(MAKE) --no-print-directory -C $(DC)/tests/audio test

test: all-disc check-elf check-packdisc check-talkdisc host-test harness-test talk-test

clean:
	rm -rf $(BUILD)

-include $(ALL_OBJS:.o=.d)
endif
