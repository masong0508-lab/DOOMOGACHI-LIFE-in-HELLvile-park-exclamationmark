# Host checks of Hoof's Dreamcast PVR field: the shared field3d world built
# with the Dreamcast's options (dc/Makefile, DC_HOOF_FIELD=pvr) and driven
# through a recording backend. No KallistiOS needed: make -C dc/tests/hoof_pvr test
ROOT := ../../..
BUILD ?= ../../build/hoof-pvr-host
F3_DC_FLAGS := -DF3_GUARD=64.0f -DF3_LITE_VERTS=1 -DF3_LOD=1 -DF3_OUTER_TILE=1300 -DF3_CULL_BACK=1 \
               -DF3_LOD_TREE_FAR=1500.0f -DF3_SORT_IN_PLACE=1
CFLAGS := -std=c99 -O2 -Wall -Wextra -Werror -DDOOMO_HOOF_SLICE=1 $(F3_DC_FLAGS) -ffunction-sections -fdata-sections \
          -I$(ROOT)/core/include -I$(ROOT)/sequel/slice
SCENE := $(addprefix $(ROOT)/sequel/slice/field3d/,f3_field.c f3_tex.c f3_hook.c)
CORE := $(addprefix $(ROOT)/core/,src/font.c src/game.c src/palette.c gen/art_data.c)
PARK := $(ROOT)/sequel/slice/park_view.c
HEADERS := $(wildcard $(ROOT)/sequel/slice/field3d/*.h $(ROOT)/sequel/slice/field3d/*.inc $(ROOT)/sequel/slice/*.h $(ROOT)/sequel/slice/*.inc)
.PHONY: test check-mesh-ram
test: check-mesh-ram $(BUILD)/field
	$(BUILD)/field
	@# Two saves' landforms (docs/sequel/OPEN_WORLD.md 7.1): the same budgets on hills.
	HOOF_SEED=00c0ffee $(BUILD)/field | grep -E "terrain|static|objects"
	HOOF_SEED=565e0810 $(BUILD)/field | grep -E "terrain|static|objects"

$(BUILD)/park.o: $(PARK) $(HEADERS) Makefile
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -Dhoof_park_view=unused_park_view -Dhoof_park_prepare=real_park_prepare \
	    -c $< -o $@

$(BUILD)/field: test_field.c $(SCENE) $(CORE) $(ROOT)/sequel/slice/slice.c $(BUILD)/park.o $(HEADERS)
	$(CC) $(CFLAGS) -Wl,--gc-sections $(filter %.c %.o,$^) -lm -o $@

# Budget the shared scene's BSS: an extra copy of the static mesh kept
# after boot makes the Dreamcast's 4 MiB free-RAM gate (elfsize.sh) fail.
SIZE ?= size
DC_HOOF_MESH_BSS_MAX := 3670016
check-mesh-ram: $(BUILD)/mesh-ram.o
	@$(SIZE) -A "$<" | awk -v max=$(DC_HOOF_MESH_BSS_MAX) '$$1 ~ /^\.bss($$|\.)/ { bytes += $$2 } END { printf "Hoof Dreamcast mesh BSS: %d B (limit %d B)\n", bytes, max; if (bytes == 0 || bytes > max) exit 1 }'

$(BUILD)/mesh-ram.o: $(ROOT)/sequel/slice/field3d/f3_field.c $(HEADERS)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@
