# PS2SDK's native GNU Make route, deliberately not requiring CMake:
#   make -C ps2
# Uses installed ps2dev EE toolchain, gsKit/dmaKit and PADMAN.
ifneq ($(filter test-hoof test-town town-preview,$(MAKECMDGOALS)),)
include tests/hoof.mk
.PHONY: test-town town-preview
test-town:
	bash tests/test_town_gs.sh
town-preview:
	$(MAKE) -C ../core -f Makefile -f ../ps2/tests/town_preview.mk town-preview
test-hoof: test-town
else
ifndef PS2SDK
$(error Set PS2SDK to your PS2SDK install directory)
endif
ifndef GSKIT
$(error Set GSKIT to your gsKit install directory)
endif

EE_BIN := build/doomogachi_ps2.elf
EE_OBJS := build/main.o build/padmap.o
EE_INCS += -I../core/include -Isrc -I$(GSKIT)/include
EE_CFLAGS += -std=c99 -DDOOMO_PLATFORM_PS2=1 -DDOOMO_HAS_TALK=1 -ffunction-sections -fdata-sections -MMD -MP
EE_LDFLAGS += -L$(GSKIT)/lib -Wl,--gc-sections
EE_LIBS := -lgskit_toolkit -lgskit -ldmakit -lmc -lpad -lm
include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal

.PHONY: all clean
all: $(EE_BIN)

# Minimal EE/GS-only animation: independent of PADMAN, libmc, SPU2,
# CDVD and the gameplay core. It is a troubleshooting ELF, never a ROM.
GS_ONLY_BIN := build/doomogachi_ps2_gs_only.elf
GS_CT16_BIN := build/doomogachi_ps2_gs_ct16.elf
GS_ALPHA_BIN := build/doomogachi_ps2_gs_alpha.elf
GS_TEXTURE_BIN := build/doomogachi_ps2_gs_texture.elf
.PHONY: gs-only gs-probes
gs-only: $(GS_ONLY_BIN)
# Cross-compile independent GS experiments, changing just one state each.
# They reuse the same source, renderer and libraries; no game data is added.
gs-probes: gs-only $(GS_CT16_BIN) $(GS_ALPHA_BIN) $(GS_TEXTURE_BIN)
build/gs_only.o: src/gs_only.c
	@mkdir -p build
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -c $< -o $@
$(GS_ONLY_BIN): build/gs_only.o
	$(EE_CC) -T$(EE_LINKFILE) $(EE_OPTFLAGS) -o $@ $< \
		$(EE_LDFLAGS) $(EXTRA_LDFLAGS) -lgskit_toolkit -lgskit -ldmakit -lm

build/gs_only_ct16.o: src/gs_only.c
	@mkdir -p build
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -DPS2_GS_PROBE_CT16=1 -c $< -o $@
$(GS_CT16_BIN): build/gs_only_ct16.o
	$(EE_CC) -T$(EE_LINKFILE) $(EE_OPTFLAGS) -o $@ $< \
		$(EE_LDFLAGS) $(EXTRA_LDFLAGS) -lgskit_toolkit -lgskit -ldmakit -lm

build/gs_only_alpha.o: src/gs_only.c
	@mkdir -p build
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -DPS2_GS_PROBE_ALPHA=1 -c $< -o $@
$(GS_ALPHA_BIN): build/gs_only_alpha.o
	$(EE_CC) -T$(EE_LINKFILE) $(EE_OPTFLAGS) -o $@ $< \
		$(EE_LDFLAGS) $(EXTRA_LDFLAGS) -lgskit_toolkit -lgskit -ldmakit -lm

# Isolated CT16 texture DMA/sprite probe matches the game's 320x240
# GS texture/VRAM format and has no controller, disc, audio or save calls.
build/gs_texture.o: src/gs_texture.c
	@mkdir -p build
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -c $< -o $@
$(GS_TEXTURE_BIN): build/gs_texture.o
	$(EE_CC) -T$(EE_LINKFILE) $(EE_OPTFLAGS) -o $@ $< \
		$(EE_LDFLAGS) $(EXTRA_LDFLAGS) -lgskit_toolkit -lgskit -ldmakit -lm

build/main.o: src/main.c src/padmap.h
	@mkdir -p build
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -c $< -o $@

build/padmap.o: src/padmap.c src/padmap.h ../core/include/doomo/input.h
	@mkdir -p build
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -c $< -o $@

clean:
	rm -rf build

# Experimental real game target: link shared C99 core directly. This
# remains separate from the fully green PS2-0 diagnostic until its title,
# portraits, scene navigation and performance run on PCSX2.
DOOMO_CORE := $(abspath ../core)
include ../core/sources.mk
GAME_CORE_OBJS := $(patsubst $(DOOMO_CORE)/%.c,build/core/%.o,$(CORE_SRCS))
PS2_VIDEO ?= 480i
PS2_CADENCE ?= 0
ifeq ($(PS2_VIDEO),480p)
GAME_SUFFIX := _480p
GAME_VIDEO_FLAGS := -DPS2_PROGRESSIVE=1
else ifneq ($(PS2_VIDEO),480i)
$(error PS2_VIDEO must be 480i or 480p)
endif
ifeq ($(PS2_CADENCE),1)
GAME_SUFFIX := $(GAME_SUFFIX)_cadence
GAME_CADENCE_FLAGS := -DPS2_CADENCE=1
else ifneq ($(PS2_CADENCE),0)
$(error PS2_CADENCE must be 0 or 1)
endif
# Story's town: gs (default since Dec 20) draws it in 3D with the GS at
# full resolution, with the indexed town as its fallback when the GS town
# cannot start; Play! holds 30 ticks a second in a walked town
# (PS2_TOWN_BENCH). soft keeps the indexed (EE) town only and adds
# "_softtown" to the file names.
PS2_TOWN ?= gs
ifeq ($(PS2_TOWN),soft)
TOWN_SUFFIX := _softtown
GAME_SUFFIX := $(GAME_SUFFIX)$(TOWN_SUFFIX)
TOWN_FLAGS :=
TOWN_OBJS := build/ref_overworld.o
GAME2D_OBJ := build/game2d.o
else ifeq ($(PS2_TOWN),gs)
TOWN_SUFFIX :=
TOWN_FLAGS := -DPS2_TOWN_GS=1
TOWN_OBJS := build/ref_overworld_soft.o build/town_gs.o build/town3d/t3_town.o build/town3d/t3_tex.o build/town3d/t3_ps2.o
GAME2D_OBJ := build/game2d_gstown.o
else
$(error PS2_TOWN must be gs or soft)
endif
# CI-only town timing disc: opens a story town and walks it (see
# PS2_TOWN_BENCH in game_main.c). Never the shipped game.
PS2_TOWN_BENCH ?= 0
ifeq ($(PS2_TOWN_BENCH),1)
GAME_SUFFIX := $(GAME_SUFFIX)_townbench
TOWN_FLAGS := $(TOWN_FLAGS) -DPS2_TOWN_BENCH=1
else ifneq ($(PS2_TOWN_BENCH),0)
$(error PS2_TOWN_BENCH must be 0 or 1)
endif
GAME_MAIN := build/game_main$(GAME_SUFFIX).o
GAME_OBJS := $(GAME_MAIN) $(GAME2D_OBJ) build/memcard.o build/audio.o build/synth.o build/talkdisc.o build/wallclock.o $(TOWN_OBJS) build/ref_view3d.o build/padmap.o $(GAME_CORE_OBJS)
GAME_LIBS := $(EE_LIBS) -laudsrv -lcdvd
GAME_BIN := build/doomogachi_ps2_game$(GAME_SUFFIX).elf
# CI-only synthetic Start -> Story -> New Story acceptance diagnostic.
# Shared core and subsystem startup are unchanged; just substitute
# deterministic button pulses at the game-input boundary. Never ship.
STORY_PROBE_BIN := build/doomogachi_ps2_story_probe$(TOWN_SUFFIX).elf
STORY_PROBE_OBJS := $(filter-out $(GAME_MAIN),$(GAME_OBJS)) build/game_main_story_probe$(TOWN_SUFFIX).o
STORY_IDLE_BIN := build/doomogachi_ps2_story_idle$(TOWN_SUFFIX).elf
STORY_IDLE_OBJS := $(filter-out $(GAME_MAIN),$(GAME_OBJS)) build/game_main_story_idle$(TOWN_SUFFIX).o
.PHONY: story-probe story-idle
story-probe: $(STORY_PROBE_BIN)
story-idle: $(STORY_IDLE_BIN)
$(STORY_PROBE_BIN): $(STORY_PROBE_OBJS)
	@mkdir -p $(@D)
	$(EE_CC) -T$(EE_LINKFILE) $(EE_OPTFLAGS) -o $@ $(STORY_PROBE_OBJS) $(EE_LDFLAGS) $(EXTRA_LDFLAGS) $(GAME_LIBS)
build/game_main_story_probe$(TOWN_SUFFIX).o: src/game_main.c src/padmap.h src/game2d.h src/scripted_story.h
	@mkdir -p build
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) $(TOWN_FLAGS) -DPS2_SCRIPTED_STORY_PROBE=1 -c $< -o $@
# Build the identical diagnostic, except it sends zero synthetic buttons.
$(STORY_IDLE_BIN): $(STORY_IDLE_OBJS)
	@mkdir -p $(@D)
	$(EE_CC) -T$(EE_LINKFILE) $(EE_OPTFLAGS) -o $@ $(STORY_IDLE_OBJS) $(EE_LDFLAGS) $(EXTRA_LDFLAGS) $(GAME_LIBS)
build/game_main_story_idle$(TOWN_SUFFIX).o: src/game_main.c src/padmap.h src/game2d.h src/scripted_story.h
	@mkdir -p build
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) $(TOWN_FLAGS) -DPS2_SCRIPTED_STORY_PROBE=1 -DPS2_STORY_IDLE_CONTROL=1 -c $< -o $@
# Preserve GAME_BIN (DWARF) for source-level debugging, but put a
# separately verified no-DWARF image on the disc to save storage.
GAME_DISC_BIN := build/doomogachi_ps2_disc$(GAME_SUFFIX).elf
PS2_EE_STRIP ?= mips64r5900el-ps2-elf-strip

.PHONY: game
game: $(GAME_BIN)
$(GAME_BIN): $(GAME_OBJS)
	@mkdir -p $(@D)
	$(EE_CC) -T$(EE_LINKFILE) $(EE_OPTFLAGS) -o $@ $(GAME_OBJS) $(EE_LDFLAGS) $(EXTRA_LDFLAGS) $(GAME_LIBS)

# Strip debugging symbols only, never the program's loaded sections.
# check_disc_elf.py compares the *actual bytes* and entry point that the
# PS2 EE loader sees. Any discrepancy fails the ISO build closed.
$(GAME_DISC_BIN): $(GAME_BIN) tools/check_disc_elf.py
	$(PS2_EE_STRIP) --strip-debug -o $@ $<
	python3 tools/check_disc_elf.py $< $@

$(GAME_MAIN): src/game_main.c src/padmap.h src/game2d.h
	@mkdir -p build
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) $(GAME_VIDEO_FLAGS) $(GAME_CADENCE_FLAGS) $(TOWN_FLAGS) -c $< -o $@

build/game2d.o: src/game2d.c src/game2d.h src/indexed_blit.h src/indexed_present.h
	@mkdir -p build
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -c $< -o $@
build/game2d_gstown.o: src/game2d.c src/game2d.h src/indexed_blit.h src/indexed_present.h src/town3d/t3_hook.h
	@mkdir -p build
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -DPS2_TOWN_GS=1 -c $< -o $@

build/memcard.o: src/memcard.c src/save_journal.h
	@mkdir -p build
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -c $< -o $@

build/audio.o: src/audio.c src/synth.h
	@mkdir -p build
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -c $< -o $@

build/synth.o: src/synth.c src/synth.h
	@mkdir -p build
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -c $< -o $@

build/talkdisc.o: src/talkdisc.c src/talk_path.h
	@mkdir -p build
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -c $< -o $@

build/wallclock.o: src/wallclock.c src/bcd.h
	@mkdir -p build
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -c $< -o $@

build/core/%.o: $(DOOMO_CORE)/%.c
	@mkdir -p $(@D)
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -c $< -o $@

# Perspective town and first-person raycaster share the indexed scene surface.
build/ref_overworld.o: src/ref_overworld.c src/frame_ref.h src/game2d.h src/town_diagnostics.h $(DOOMO_CORE)/include/doomo/town_camera.h
	@mkdir -p build
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -c $< -o $@
build/ref_overworld_soft.o: src/ref_overworld.c src/frame_ref.h src/game2d.h src/town_diagnostics.h $(DOOMO_CORE)/include/doomo/town_camera.h
	@mkdir -p build
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -Dplat_overworld=plat_overworld_soft -c $< -o $@
build/town_gs.o: src/town_gs.c src/town3d/t3_hook.h src/game2d.h
	@mkdir -p build
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -c $< -o $@
# The GS town (src/town3d) reuses the Hoof field's GIF packet builder.
build/town3d/%.o: src/town3d/%.c src/town3d/t3_town.h src/town3d/t3_int.h src/hoof3d/h3_gif.h
	@mkdir -p $(@D)
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -c $< -o $@
build/ref_view3d.o: src/ref_view3d.c src/frame_ref.h src/game2d.h
	@mkdir -p build
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -c $< -o $@

# The sequel shares the hardware entry, controller and GS staging code.
# Its 240x160 surface, memory-card transport and game entry are separate objects.
include tests/hoof.mk
HOOF_SRCS := $(addprefix prototype/,$(HOOF_MODEL)) slice/game slice/slice slice/slice_save slice/park_view slice/peg_watch slice/score slice/studio prototype/rehearsal ports/ground
HOOF_NATIVE_SUFFIX := $(if $(filter 1,$(HOOF_NATIVE)),_native)
HOOF_NATIVE_FLAGS := $(if $(HOOF_NATIVE_SUFFIX),-DHOOF_PS2_NATIVE=1 -DHOOF_PS2_POLYGON_PREVIEW=1)
HOOF_DIR := build/hoof$(HOOF_NATIVE_SUFFIX)
HOOF_VIDEO_SUFFIX := $(if $(filter 480p,$(PS2_VIDEO)),_480p)
# PS2_FIELD=gs (default) draws the field with the GS renderer (src/hoof3d
# and sequel/slice/field3d). Since Dec 20 it holds 30 game ticks a second on
# Play!: one packet per tick, back faces skipped, and a late frame gives up
# its odd field instead of costing a third. PS2_FIELD=soft keeps the indexed
# park_view.c field and builds separate _soft files. HOOF_NATIVE=1 is a
# separate opt-in: GS terrain under the indexed field, so it always uses the
# soft field and keeps its own _native names.
ifeq ($(HOOF_NATIVE),1)
ifeq ($(PS2_FIELD),gs)
$(error HOOF_NATIVE=1 draws terrain under the indexed field; build it with PS2_FIELD=soft)
endif
PS2_FIELD := soft
endif
PS2_FIELD ?= gs
# Objects keep _gs for the GS build; the shipped files name the soft one _soft.
HOOF_FIELD_OBJ := $(if $(filter gs,$(PS2_FIELD)),_gs)
HOOF_FIELD_SUFFIX := $(if $(filter soft,$(PS2_FIELD)),$(if $(filter 1,$(HOOF_NATIVE)),,_soft))
HOOF_FIELD_FLAGS := $(if $(filter gs,$(PS2_FIELD)),-DHOOF_GS_FIELD=1)
HOOF_PARK_RENAME := -Dhoof_park_view=hoof_park_view_soft -Dhoof_park_prepare=hoof_park_prepare_soft \
                    -Dhoof_park_ps2_tick=hoof_park_ps2_tick_soft
HOOF_GS_OBJS := $(if $(filter gs,$(PS2_FIELD)),$(addprefix $(HOOF_DIR)/hoof3d/,h3_gif.o h3_ps2.o) \
                $(addprefix $(HOOF_DIR)/sequel/slice/field3d/,f3_field.o f3_tex.o f3_hook.o))
HOOF_MAIN := $(HOOF_DIR)/game_main$(HOOF_VIDEO_SUFFIX)$(HOOF_FIELD_OBJ).o
HOOF_OBJS := $(addprefix $(HOOF_DIR)/sequel/,$(addsuffix .o,$(filter-out slice/park_view,$(HOOF_SRCS)))) \
             $(HOOF_DIR)/sequel/slice/park_view$(HOOF_FIELD_OBJ).o $(HOOF_GS_OBJS) \
             $(HOOF_MAIN) $(addprefix $(HOOF_DIR)/,game2d$(HOOF_FIELD_OBJ).o memcard.o) build/audio.o build/synth.o build/padmap.o $(GAME_CORE_OBJS)
HOOF_BIN := build/hoof_ps2$(HOOF_NATIVE_SUFFIX)$(HOOF_VIDEO_SUFFIX)$(HOOF_FIELD_SUFFIX).elf
.PHONY: hoof
hoof: $(HOOF_BIN)

$(HOOF_BIN): $(HOOF_OBJS)
	$(EE_CC) -T$(EE_LINKFILE) $(EE_OPTFLAGS) -o $@ $^ $(EE_LDFLAGS) $(EXTRA_LDFLAGS) $(GAME_LIBS)
$(HOOF_MAIN): src/game_main.c src/game2d.h src/padmap.h
	@mkdir -p $(@D)
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) $(GAME_VIDEO_FLAGS) $(HOOF_FIELD_FLAGS) -DDOOMO_HOOF_SLICE=1 $(HOOF_NATIVE_FLAGS) -c $< -o $@
$(HOOF_DIR)/sequel/slice/park_view_gs.o: ../sequel/slice/park_view.c
	@mkdir -p $(@D)
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -DDOOMO_HOOF_SLICE=1 $(HOOF_PARK_RENAME) -c $< -o $@
$(HOOF_DIR)/sequel/slice/park_view.o: ../sequel/slice/park_view.c
	@mkdir -p $(@D)
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -DDOOMO_HOOF_SLICE=1 $(HOOF_NATIVE_FLAGS) -c $< -o $@
$(HOOF_DIR)/game2d_gs.o: src/game2d.c src/game2d.h src/hoof3d/h3_hook.h
	@mkdir -p $(@D)
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -DDOOMO_HOOF_SLICE=1 -DHOOF_GS_FIELD=1 -c $< -o $@
$(HOOF_DIR)/game2d.o: src/game2d.c src/game2d.h
	@mkdir -p $(@D)
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -DDOOMO_HOOF_SLICE=1 $(HOOF_NATIVE_FLAGS) -c $< -o $@
$(HOOF_DIR)/hoof3d/%.o: src/hoof3d/%.c src/hoof3d/h3_gif.h src/hoof3d/h3_field.h
	@mkdir -p $(@D)
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -DDOOMO_HOOF_SLICE=1 -c $< -o $@
# The GS field skips static triangles that face away from the camera on
# closed solids and the terrain (as on the Dreamcast): about a fifth fewer
# triangles to transform, the same picture (Dec 20).
F3_PS2_FLAGS := -DF3_CULL_BACK=1
$(HOOF_DIR)/sequel/slice/field3d/%.o: ../sequel/slice/field3d/%.c
	@mkdir -p $(@D)
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -DDOOMO_HOOF_SLICE=1 $(F3_PS2_FLAGS) -c $< -o $@
$(HOOF_DIR)/sequel/%.o: ../sequel/%.c
	@mkdir -p $(@D)
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -DDOOMO_HOOF_SLICE=1 $(HOOF_NATIVE_FLAGS) -c $< -o $@
$(HOOF_DIR)/%.o: src/%.c
	@mkdir -p $(@D)
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -DDOOMO_HOOF_SLICE=1 $(HOOF_NATIVE_FLAGS) -c $< -o $@
-include $(HOOF_OBJS:.o=.d)

# PS2-4 CD image for PCSX2 / PS2 homebrew disc launch. The English
# language bank comes from the SAME generator as PS1 and Dreamcast, not
# a new hand-maintained dialogue file. The audio modules come from PS2SDK.
TALK_BIN := ../core/build/talk/TALK_en.BIN
AUDSRV_IRX := $(PS2SDK)/iop/irx/audsrv.irx
FREESD_IRX := $(PS2SDK)/iop/irx/freesd.irx
DISC_ROOT := build/disc$(GAME_SUFFIX)
DISC_ISO := build/doomogachi_ps2_game$(GAME_SUFFIX).iso
# Default: compact DVD ISO with no unnecessary mkisofs 300 KiB tail pad.
# Set PS2_ISO_PAD=1 when making an image specifically for physical burning.
PS2_ISO_PAD ?= 0
ISO_PAD_OPT := $(if $(filter 1,$(PS2_ISO_PAD)),-pad,-no-pad)
PS2_ZSTD_LEVEL ?= 15

# Both discs may be built together. The BOOT2 filename follows SYSTEM.CNF
# inside each ISO, while the volume, executable and card identities differ.
HOOF_DISC_ROOT := build/hoof-disc$(HOOF_NATIVE_SUFFIX)$(HOOF_VIDEO_SUFFIX)$(HOOF_FIELD_SUFFIX)
HOOF_DISC_BIN := $(HOOF_DISC_ROOT)/DOOMOG.ELF
HOOF_ISO := build/hoof_ps2$(HOOF_NATIVE_SUFFIX)$(HOOF_VIDEO_SUFFIX)$(HOOF_FIELD_SUFFIX).iso

.PHONY: hoof-disc
hoof-disc: $(HOOF_ISO)
$(HOOF_DISC_BIN): $(HOOF_BIN) tools/check_disc_elf.py
	@mkdir -p $(@D)
	$(PS2_EE_STRIP) --strip-debug -o $@ $<
	python3 tools/check_disc_elf.py $< $@
$(HOOF_ISO): $(HOOF_DISC_BIN) SYSTEM.CNF $(AUDSRV_IRX) $(FREESD_IRX)
	cp $(AUDSRV_IRX) $(HOOF_DISC_ROOT)/AUDSRV.IRX
	cp $(FREESD_IRX) $(HOOF_DISC_ROOT)/FREESD.IRX
	cp SYSTEM.CNF $(HOOF_DISC_ROOT)/SYSTEM.CNF
	xorriso -as mkisofs -iso-level 1 $(ISO_PAD_OPT) -V UNIVERSES_HOOF -o $@ $(HOOF_DISC_ROOT)
	python3 tools/check_ps2_boot.py --iso $@ --source SYSTEM.CNF

.PHONY: talk-bank disc
talk-bank:
	$(MAKE) -C ../core talk
disc: $(GAME_DISC_BIN) talk-bank $(AUDSRV_IRX) $(FREESD_IRX)
	@command -v xorriso >/dev/null || (echo 'Install xorriso to build the PS2 ISO' && false)
	@rm -rf $(DISC_ROOT)
	@mkdir -p $(DISC_ROOT)
	cp $(GAME_DISC_BIN) $(DISC_ROOT)/DOOMOG.ELF
	cp $(TALK_BIN) $(DISC_ROOT)/TALK_EN.BIN
	cp $(AUDSRV_IRX) $(DISC_ROOT)/AUDSRV.IRX
	cp $(FREESD_IRX) $(DISC_ROOT)/FREESD.IRX
	cp SYSTEM.CNF $(DISC_ROOT)/SYSTEM.CNF
	xorriso -as mkisofs -iso-level 1 $(ISO_PAD_OPT) -V BOREAGOTCHI_TIME -o $(DISC_ISO) $(DISC_ROOT)
	python3 tools/check_ps2_boot.py --iso $(DISC_ISO) --source SYSTEM.CNF
	@echo "PS2 disc image ready: $(DISC_ISO)"

# BIOS-free Play! emulator smoke; runs on a desktop Linux host with
# Flatpak, Xvfb and ImageMagick import installed. DOES NOT certify the
# game is playable; the two screenshots and log are review evidence.
.PHONY: play-smoke
play-smoke: disc
	@command -v xvfb-run >/dev/null || (echo 'Install xvfb-run/xauth' && false)
	xvfb-run -a -s '-screen 0 1280x720x24' \
		python3 tools/play_biosfree_smoke.py $(DISC_ISO) \
		--out build/play-smoke --seconds 35

# Compact storage pipeline, independent of the game's memory/runtime:
#   make -C ps2 compact
# Keep the native ISO, plus byte-exact checked DVD CHD (PCSX2) and
# ISO.ZST archival file. No separate game assets or dummy filler.
.PHONY: compact
compact: disc
	@command -v chdman >/dev/null || (echo 'Install mame-tools (chdman)' && false)
	@command -v zstd >/dev/null || (echo 'Install zstd' && false)
	python3 tools/compact_iso.py --iso $(DISC_ISO) --out-dir build/compact$(GAME_SUFFIX) --zstd-level $(PS2_ZSTD_LEVEL)

-include $(EE_OBJS:.o=.d) $(GAME_OBJS:.o=.d) $(STORY_PROBE_OBJS:.o=.d) $(STORY_IDLE_OBJS:.o=.d) \
	build/gs_only.d build/gs_only_ct16.d build/gs_only_alpha.d build/gs_texture.d
endif
