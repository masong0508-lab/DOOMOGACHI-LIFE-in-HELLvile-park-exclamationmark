ROOT := ../../..
BUILD ?= ../../build/hoof-pvr-host
CFLAGS := -std=c99 -O2 -Wall -Wextra -Werror -DHOOF_PVR_FIELD=1 -ffunction-sections -fdata-sections \
          -I./mock -I$(ROOT)/core/include -I$(ROOT)/dc/hoof -I$(ROOT)/dc/src -I$(ROOT)/sequel/slice
FRONT := $(ROOT)/dc/hoof/pvr_field.c
SCENE := $(addprefix $(ROOT)/ps2/src/hoof3d/,h3_field.c h3_tex.c)
CORE := $(addprefix $(ROOT)/core/,src/font.c src/game.c src/palette.c gen/art_data.c)
PARK := $(ROOT)/sequel/slice/park_view.c
HEADERS := $(wildcard $(ROOT)/dc/hoof/*.h $(ROOT)/ps2/src/hoof3d/*.h $(ROOT)/sequel/slice/*.h)
.PHONY: test
test: $(BUILD)/vertex $(BUILD)/field
	$(BUILD)/vertex
	$(BUILD)/field
	$(BUILD)/field 0
	$(BUILD)/field 8
	$(BUILD)/field 18

$(BUILD)/vertex: test_vertex.c $(HEADERS)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $< -o $@

$(BUILD)/park.o: $(PARK) $(HEADERS)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -Dhoof_park_view=unused_park_view -Dhoof_park_prepare=unused_park_prepare \
	    -Dhoof_park_ps2_tick=unused_park_ps2_tick -c $< -o $@

$(BUILD)/field: test_field.c $(FRONT) $(SCENE) $(CORE) $(ROOT)/sequel/slice/slice.c $(BUILD)/park.o $(HEADERS)
	$(CC) $(CFLAGS) -Wl,--gc-sections $(filter %.c %.o,$^) -lm -o $@
