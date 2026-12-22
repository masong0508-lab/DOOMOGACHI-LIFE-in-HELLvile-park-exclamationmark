# Host-side opening journey and two-bank storage regressions.
# make test                     strict C99 + UBSan
# make test SAN=address,undefined   add ASan in a separate build directory
SAN ?= undefined
BUILD ?= build
OUT := $(BUILD)/$(SAN)
FLAGS := -std=c99 -O2 -g -Wall -Wextra -Werror -pedantic -fsanitize=$(SAN) -fno-sanitize-recover=all
PROTO := aging campaign control household life_ledger research resident successors traits world world_actions
MODEL := $(addprefix $(OUT)/,$(addsuffix .o,slice $(PROTO)))
TESTS := $(OUT)/test_slice $(OUT)/test_slice_save $(OUT)/test_score $(OUT)/test_studio $(OUT)/test_relief $(OUT)/test_relief_story $(OUT)/test_park_view $(OUT)/test_game $(OUT)/test_home_care $(OUT)/test_home_shop $(OUT)/test_home_work $(OUT)/test_home_plans $(OUT)/test_crowd_pick

.PHONY: test
test: $(TESTS)
	$(OUT)/test_slice
	$(OUT)/test_slice_save
	$(OUT)/test_score
	$(OUT)/test_studio
	$(OUT)/test_relief
	$(OUT)/test_relief_story
	$(OUT)/test_park_view
	$(OUT)/test_crowd_pick
	$(OUT)/test_game ../../ps2/tests/fixtures/hoof_home_plans.hfs
	$(OUT)/test_home_care ../../ps2/tests/fixtures/hoof_home_plans.hfs
	$(OUT)/test_home_shop ../../ps2/tests/fixtures/hoof_home_plans.hfs
	$(OUT)/test_home_work ../../ps2/tests/fixtures/hoof_home_plans.hfs
	$(OUT)/test_home_plans ../../ps2/tests/fixtures/hoof_home_plans.hfs

$(OUT)/test_home_plans: $(MODEL) $(OUT)/test_home_plans.o
	$(CC) $(FLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(OUT)/test_home_work: $(MODEL) $(OUT)/test_home_work.o
	$(CC) $(FLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(OUT)/test_home_shop: $(MODEL) $(OUT)/test_home_shop.o
	$(CC) $(FLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(OUT)/test_home_care: $(MODEL) $(OUT)/test_home_care.o
	$(CC) $(FLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(OUT)/game.o $(OUT)/park_view.o $(OUT)/peg_watch.o $(OUT)/test_game.o: CPPFLAGS += -I../../core/include -DHOOF_HOST_TESTS=1
# Exercise the same part names and field bounds as the consoles.
CREATOR_TABLES := ../../core/src/catalog.c ../../core/src/part_meta.c ../../core/src/palette.c ../../core/gen/part_meta_data.c ../../core/gen/art_data.c
$(OUT)/test_game: $(CREATOR_TABLES) $(MODEL) $(addprefix $(OUT)/,slice_save.o score.o studio.o rehearsal.o game.o park_view.o peg_watch.o test_game.o)
	$(CC) $(FLAGS) -Wno-overlength-strings -I../../core/include -ffunction-sections -fdata-sections \
		-Wl,--gc-sections $(LDFLAGS) $^ $(LDLIBS) -o $@

$(OUT)/test_park_view.o: CPPFLAGS += -I../../core/include
$(OUT)/test_park_view.o: override CFLAGS += -finstrument-functions
$(OUT)/test_park_view: $(MODEL) $(OUT)/test_park_view.o
	$(CC) $(FLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(OUT)/test_relief: $(OUT)/test_relief.o
	$(CC) $(FLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(OUT)/test_relief_story: $(OUT)/test_relief_story.o
	$(CC) $(FLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(OUT)/score.o $(OUT)/test_score.o $(OUT)/studio.o $(OUT)/test_studio.o: CPPFLAGS += -I../../core/include
$(OUT)/test_score: $(OUT)/score.o $(OUT)/test_score.o
	$(CC) $(FLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(OUT)/test_studio: $(MODEL) $(addprefix $(OUT)/,score.o studio.o rehearsal.o test_studio.o)
	$(CC) $(FLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(OUT)/test_crowd_pick: $(OUT)/test_crowd_pick.o
	$(CC) $(FLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@
$(OUT)/test_slice: $(MODEL) $(OUT)/test_slice.o
	$(CC) $(FLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(OUT)/test_slice_save: $(MODEL) $(OUT)/slice_save.o $(OUT)/test_slice_save.o
	$(CC) $(FLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

vpath %.c ../prototype
$(OUT)/%.o: %.c Makefile | $(OUT)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(FLAGS) -MMD -MP -c $< -o $@

$(OUT):
	mkdir -p $@

-include $(wildcard $(OUT)/*.d)
