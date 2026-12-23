# Host check of the PS1 3D field's world (test_world.c): the park, the
# town's far ground and every district in a slot on four landforms must
# fit their tables, and every view its per-frame budget.
#   make -C sequel/ports/ps1/field3d test
ROOT := ../../../..
SLICE := $(ROOT)/sequel/slice
PROTO := $(ROOT)/sequel/prototype
OUT := build
CFLAGS := -std=c99 -O2 -w -I$(ROOT)/core/include -I$(ROOT)/core/gen -I$(SLICE) -DDOOMO_HOOF_SLICE=1
SRC := test_world.c p3_world.c $(SLICE)/slice.c $(SLICE)/score.c $(SLICE)/park_view.c \
       $(ROOT)/core/src/palette.c $(ROOT)/core/src/font.c $(ROOT)/core/gen/art_data.c \
       $(PROTO)/aging.c $(PROTO)/campaign.c $(PROTO)/control.c $(PROTO)/household.c $(PROTO)/life_ledger.c \
       $(PROTO)/research.c $(PROTO)/resident.c $(PROTO)/successors.c $(PROTO)/traits.c $(PROTO)/world.c \
       $(PROTO)/world_actions.c

test: $(OUT)/test_world
	$(OUT)/test_world

$(OUT)/test_world: $(SRC) p3.h p3_town.inc $(wildcard $(SLICE)/*.h $(SLICE)/*.inc)
	@mkdir -p $(OUT)
	$(CC) $(CFLAGS) $(SRC) -lm -o $@

.PHONY: test
