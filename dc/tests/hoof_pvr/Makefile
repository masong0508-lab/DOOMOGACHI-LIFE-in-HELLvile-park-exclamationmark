ROOT := ../../..
BUILD ?= ../../build/hoof-pvr-host
CFLAGS := -std=c99 -O2 -Wall -Wextra -Werror -DHOOF_PVR_FIELD=1 -ffunction-sections -fdata-sections \
          -I./mock -I$(ROOT)/core/include -I$(ROOT)/dc/hoof -I$(ROOT)/dc/src -I$(ROOT)/sequel/slice
FRONT := $(ROOT)/dc/hoof/pvr_field.c
SCENE := $(addprefix $(ROOT)/ps2/src/hoof3d/,h3_field.c h3_tex.c)
CORE := $(addprefix $(ROOT)/core/,src/font.c src/game.c src/palette.c gen/art_data.c)
PARK := $(ROOT)/sequel/slice/park_view.c
HEADERS := $(wildcard $(ROOT)/dc/hoof/*.h $(ROOT)/ps2/src/hoof3d/*.h $(ROOT)/sequel/slice/*.h)
.PHONY: test check-mesh-ram
test: check-mesh-ram $(BUILD)/vertex $(BUILD)/field
	$(BUILD)/vertex
	$(BUILD)/field
	$(BUILD)/field 0
	$(BUILD)/field 8
	$(BUILD)/field 18
	$(BUILD)/field 19

$(BUILD)/vertex: test_vertex.c $(HEADERS)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $< -o $@

$(BUILD)/park.o: $(PARK) $(HEADERS)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -Dhoof_park_view=unused_park_view -Dhoof_park_prepare=unused_park_prepare \
	    -Dhoof_park_ps2_tick=unused_park_ps2_tick -c $< -o $@

$(BUILD)/field: test_field.c $(FRONT) $(SCENE) $(CORE) $(ROOT)/sequel/slice/slice.c $(BUILD)/park.o $(HEADERS)
	$(CC) $(CFLAGS) -Wl,--gc-sections $(filter %.c %.o,$^) -lm -o $@

# Budget the shared scene's BSS separately: retaining an extra copy of the
# static mesh once boot is complete makes the native 4 MiB free-RAM gate fail.
SIZE ?= size
DC_HOOF_MESH_BSS_MAX := 3670016
check-mesh-ram: $(BUILD)/mesh-ram.o
	@$(SIZE) -A "$<" | awk -v max=$(DC_HOOF_MESH_BSS_MAX) '$$1 ~ /^\.bss($$|\.)/ { bytes += $$2 } END { printf "Hoof Dreamcast mesh BSS: %d B (limit %d B)\n", bytes, max; if (bytes == 0 || bytes > max) exit 1 }'

$(BUILD)/mesh-ram.o: $(ROOT)/ps2/src/hoof3d/h3_field.c $(HEADERS)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@
