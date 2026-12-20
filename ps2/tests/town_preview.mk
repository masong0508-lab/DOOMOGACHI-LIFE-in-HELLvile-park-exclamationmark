# Reuse the host game's actual resident painter and tile maps. The native
# overworld is replaced by the PS2 indexed renderer at the same camera.
.PHONY: town-preview
TOWN_SOURCES := ../ps2/tests/town3d_preview.c ../ps2/tests/t3_soft_upload.c \
                ../ps2/tests/h3_soft_gs.c ../ps2/src/town3d/t3_town.c \
                ../ps2/src/town3d/t3_tex.c ../ps2/src/ref_overworld.c
TOWN_OUT ?= ../ps2/build/town
town-preview: $(CORE_OBJS) $(filter-out $(BUILD)/obj/native/overworld.o,$(PLAT_OBJS))
	@mkdir -p $(TOWN_OUT)
	$(CC) $(filter-out -MMD -MP,$(HOST_CFLAGS)) -I../ps2/tests/mock -I../ps2/src \
	      -Dps2_indexed_fb=nat_fb $(TOWN_SOURCES) $^ -lm -o $(TOWN_OUT)/preview
	$(TOWN_OUT)/preview $(TOWN_OUT)
