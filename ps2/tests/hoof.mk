# Run with make -C ps2 test-hoof; no EE SDK needed.
HOOF_MODEL := aging campaign control household life_ledger research resident successors traits vice world world_actions

.PHONY: test-hoof
HOOF_F3_SRCS := $(addprefix ../sequel/slice/field3d/,f3_field.c f3_tex.c)
# The PS2 build options of the shared field (F3_PS2_FLAGS in ps2/Makefile).
HOOF_F3_PS2 := -DF3_CULL_BACK=1
HOOF_HOST_FLAGS := -std=c99 -O2 -Wall -Wextra -Werror -DDOOMO_HOOF_SLICE=1 \
                   -DDOOMO_PLATFORM_PS2=1 -Itests/mock -Isrc -I../core/include
test-hoof: test-hoof-gs
	@mkdir -p build/hoof/tests
	$(CC) $(HOOF_HOST_FLAGS) tests/hoof_sky_test.c -lm -o build/hoof/tests/sky
	build/hoof/tests/sky
	$(CC) $(HOOF_HOST_FLAGS) $(HOOF_F3_PS2) -ffunction-sections -fdata-sections -Wl,--gc-sections \
		tests/hoof_geometric_test.c -lm -o build/hoof/tests/geometry
	build/hoof/tests/geometry
	@# The Dreamcast PVR build options of the shared field (dc/Makefile).
	$(CC) $(HOOF_HOST_FLAGS) -DF3_GUARD=64.0f -DF3_LITE_VERTS=1 -DF3_LOD=1 -DF3_OUTER_TILE=1300 -DF3_CULL_BACK=1 \
		-DF3_LOD_TREE_FAR=1500.0f -DF3_SORT_IN_PLACE=1 -ffunction-sections -fdata-sections -Wl,--gc-sections \
		tests/hoof_geometric_test.c -lm -o build/hoof/tests/pvr-geometry
	build/hoof/tests/pvr-geometry
	$(CC) $(HOOF_HOST_FLAGS) tests/hoof_gif_test.c tests/h3_soft_gs.c -lm -o build/hoof/tests/gif
	build/hoof/tests/gif
	$(CC) $(HOOF_HOST_FLAGS) -ffunction-sections -fdata-sections -Wl,--gc-sections \
		src/game2d.c ../core/src/font.c tests/game2d_present_test.c -o build/hoof/tests/present
	build/hoof/tests/present
	$(CC) $(HOOF_HOST_FLAGS) src/memcard.c tests/memcard_mock_test.c \
		../sequel/slice/slice.c ../sequel/slice/slice_save.c \
		$(addprefix ../sequel/prototype/,$(addsuffix .c,$(HOOF_MODEL))) -o build/hoof/tests/card
	build/hoof/tests/card
	$(CC) $(HOOF_HOST_FLAGS) -DHOOF_PS2_RASTER_REFERENCE=1 -DHOOF_POND_REFERENCE=1 \
		-Dhoof_park_prepare=ref_park_prepare -Dhoof_park_phase=ref_park_phase \
		-Dhoof_park_ps2_tick=ref_park_ps2_tick -Dhoof_park_view=ref_park_view \
		-Dhoof_park_evening_pose=ref_park_evening_pose \
		-Dhoof_park_pond_count=ref_pond_count -Dhoof_park_pond=ref_pond -Dhoof_park_pond_section=ref_pond_section \
		-Dhoof_park_lamp_count=ref_lamp_count -Dhoof_park_lamp=ref_lamp -Dhoof_park_site=ref_site -c ../sequel/slice/park_view.c \
		-o build/hoof/tests/field_reference.o
	$(CC) $(HOOF_HOST_FLAGS) -ffunction-sections -fdata-sections -Wl,--gc-sections \
		tests/hoof_field_test.c build/hoof/tests/field_reference.o ../sequel/slice/park_view.c \
		../sequel/slice/slice.c ../core/src/font.c ../core/src/game.c ../core/src/palette.c \
		../core/gen/art_data.c src/game2d.c -o build/hoof/tests/field
	build/hoof/tests/field
	$(CC) $(HOOF_HOST_FLAGS) -DHOOF_PS2_POLYGON_PREVIEW \
		-ffunction-sections -fdata-sections -Wl,--gc-sections \
		tests/hoof_polygon_preview.c ../sequel/slice/park_view.c ../sequel/slice/slice.c \
		../core/src/font.c ../core/src/game.c ../core/src/palette.c ../core/gen/art_data.c \
		src/game2d.c -o build/hoof/tests/polygon-preview
	build/hoof/tests/polygon-preview
	$(CC) $(HOOF_HOST_FLAGS) -DHOOF_PS2_POLYGON_PREVIEW -DHOOF_PS2_NATIVE -DHOOF_PS2_NATIVE_TEST \
		-ffunction-sections -fdata-sections -Wl,--gc-sections \
		tests/hoof_native_test.c src/game2d.c build/hoof/tests/field_reference.o \
		../sequel/slice/park_view.c ../sequel/slice/slice.c \
		../core/src/font.c ../core/src/game.c ../core/src/palette.c ../core/gen/art_data.c -o build/hoof/tests/native-gs
	build/hoof/tests/native-gs

.PHONY: test-hoof-gs
test-hoof-gs:
	@# The GS field: every view's GIF packet parses on the host GS and fits
	@# the triangle and packet budgets; previews go to build/hoof/tests/gs.
	@mkdir -p build/hoof/tests/gs
	$(CC) $(HOOF_HOST_FLAGS) -ffunction-sections -fdata-sections \
		-Dhoof_park_view=hoof_park_view_soft -Dhoof_park_prepare=hoof_park_prepare_soft \
		-Dhoof_park_ps2_tick=hoof_park_ps2_tick_soft -c ../sequel/slice/park_view.c \
		-o build/hoof/tests/gs_park.o
	$(CC) $(HOOF_HOST_FLAGS) $(HOOF_F3_PS2) -I../core/gen -ffunction-sections -fdata-sections -Wl,--gc-sections \
		tests/hoof3d_preview.c tests/hoof_preview_poses.c tests/h3_soft_gs.c src/hoof3d/h3_gif.c \
		$(HOOF_F3_SRCS) ../sequel/slice/field3d/f3_hook.c build/hoof/tests/gs_park.o \
		../sequel/slice/slice.c ../core/src/font.c ../core/src/game.c \
		../core/src/portrait*.c ../core/src/catalog.c ../core/src/part_meta.c \
		../core/gen/part_meta_data.c ../core/gen/parts_*.c ../core/src/resident.c ../core/src/look_pool.c ../core/src/options_store.c \
		../core/src/roster.c ../core/gen/roster_data.c ../core/src/gene.c ../core/gen/gene_table.c \
		../core/src/palette.c ../core/gen/art_data.c src/game2d.c -lm -o build/hoof/tests/gs_field
	@# The default town and three saves' landforms (OPEN_WORLD.md 7.1): the
	@# same budgets on hills. Side by side; each run's own result counts.
	@mkdir -p build/hoof/tests/gs-seed1 build/hoof/tests/gs-seed2 build/hoof/tests/gs-seed3
	@cd build/hoof/tests && run() { HOOF_SEED=$$1 ./gs_field $$2 > $$2.log 2>&1 || { cat $$2.log; echo "FAILED: $$2"; return 1; }; }; \
	{ ./gs_field gs > gs.log 2>&1 || { cat gs.log; echo "FAILED: gs"; false; }; } & a=$$!; \
	run 00c0ffee gs-seed1 & b=$$!; run 565e0810 gs-seed2 & c=$$!; run 4b90d777 gs-seed3 & d=$$!; \
	bad=0; for p in $$a $$b $$c $$d; do wait $$p || bad=1; done; \
	[ $$bad = 0 ] && cat gs.log && grep -hE "terrain|park |objects" gs-seed1.log gs-seed2.log gs-seed3.log
