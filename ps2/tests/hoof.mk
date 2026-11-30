# Run with make -C ps2 test-hoof; no EE SDK needed.
HOOF_MODEL := aging campaign control household life_ledger research resident successors traits vice world world_actions

.PHONY: test-hoof
HOOF_HOST_FLAGS := -std=c99 -O2 -Wall -Wextra -Werror -DDOOMO_HOOF_SLICE=1 \
                   -DDOOMO_PLATFORM_PS2=1 -Itests/mock -Isrc -I../core/include
test-hoof:
	@mkdir -p build/hoof/tests
	$(CC) $(HOOF_HOST_FLAGS) -ffunction-sections -fdata-sections -Wl,--gc-sections \
		src/game2d.c tests/game2d_present_test.c -o build/hoof/tests/present
	build/hoof/tests/present
	$(CC) $(HOOF_HOST_FLAGS) src/memcard.c tests/memcard_mock_test.c \
		../sequel/slice/slice.c ../sequel/slice/slice_save.c \
		$(addprefix ../sequel/prototype/,$(addsuffix .c,$(HOOF_MODEL))) -o build/hoof/tests/card
	build/hoof/tests/card
