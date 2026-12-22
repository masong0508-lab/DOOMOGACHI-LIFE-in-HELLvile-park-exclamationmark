# dc/tests/vmu/Makefile - host tests of the Dreamcast controls and VMU saves
# (DC4; owner: dreamcast). Host gcc only: no KallistiOS, no emulator.
#
#   make -C dc/tests/vmu test     test_vmu (the VMS format, the VMU file
#                                 system on a simulated card pulled out at
#                                 every write, the icons, the pad and
#                                 keyboard mapping), then dc/harness/
#                                 vmu_check.py on the card image it wrote
#   make -C dc/tests/vmu hcmd-test
#                                 the real mailbox, core inventory/save
#                                 codec and vmusave.c across two processes
#   make -C dc/tests/vmu SAN=1 BUILD=../../build/host-vmu-san test
#                                 the same under ASan/UBSan
#
# The core's objects (the pet's art, the palette) come from core/build
# (make -C core lib), with the native platform's objects for the plat_*
# calls the core links against.

HERE := $(abspath $(patsubst %/,%,$(dir $(lastword $(MAKEFILE_LIST)))))
ROOT := $(abspath $(HERE)/../../..)
CORE := $(ROOT)/core
DOOMO_CORE := $(CORE)
include $(CORE)/sources.mk

ifeq ($(SAN),1)
CORE_BUILD ?= $(CORE)/build-san
else
CORE_BUILD ?= $(CORE)/build
endif
BUILD ?= $(ROOT)/dc/build/host-vmu
override BUILD := $(abspath $(BUILD))
CC := gcc
OPT ?= -O2
ifeq ($(SAN),1)
OPT += -fsanitize=address,undefined -fno-omit-frame-pointer
LDFLAGS += -fsanitize=address,undefined
endif
CFLAGS := -std=c99 -Wall -Wextra -Werror $(OPT) -g -MMD -MP -D_POSIX_C_SOURCE=200809L \
          -I$(CORE_INC) -I$(ROOT)/dc/src -I$(ROOT)/dc/harness

CORE_OBJS   := $(patsubst $(CORE)/%.c,$(CORE_BUILD)/obj/%.o,$(CORE_SRCS))
NATIVE_PLAT := $(filter-out $(CORE)/native/runner_main.c,$(sort $(wildcard $(CORE)/native/*.c)))
NATIVE_OBJS := $(patsubst $(CORE)/%.c,$(CORE_BUILD)/obj/%.o,$(NATIVE_PLAT))

OWN := $(BUILD)/vms.o $(BUILD)/padmap.o $(BUILD)/save_icon.o $(BUILD)/vmupet.o $(BUILD)/png.o $(BUILD)/test_vmu.o
HCMD_OWN := $(BUILD)/hcmd.o $(BUILD)/vmusave.o $(BUILD)/test_hcmd.o $(BUILD)/plat_native_vmu.o \
            $(BUILD)/vms.o $(BUILD)/save_icon.o
HCMD_NATIVE := $(filter-out $(CORE_BUILD)/obj/native/plat_native.o,$(NATIVE_OBJS))
SAVE_CALLS := plat_save_write plat_save_read plat_save_erase plat_save_scratch \
              plat_save_stream_begin plat_save_stream_write plat_save_stream_end plat_save_read_at

.PHONY: all test hcmd-test corelib clean
all: $(BUILD)/test_vmu

corelib:
	@$(MAKE) --no-print-directory -C $(CORE) lib $(NATIVE_OBJS) BUILD=$(CORE_BUILD) SAN=$(SAN)

$(CORE_OBJS) $(NATIVE_OBJS): corelib

$(BUILD)/%.o: $(ROOT)/dc/src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/png.o: $(ROOT)/dc/harness/png.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/test_vmu.o: $(HERE)/test_vmu.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/test_vmu: corelib $(OWN)
	$(CC) $(LDFLAGS) -o $@ $(OWN) $(CORE_OBJS) $(NATIVE_OBJS) -lm

$(BUILD)/hcmd.o: $(ROOT)/dc/src/hcmd.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -I$(ROOT)/dc/tests/mock -c $< -o $@

$(BUILD)/vmusave.o: $(ROOT)/dc/src/vmusave.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -I$(ROOT)/dc/tests/mock -c $< -o $@

$(BUILD)/test_hcmd.o: $(HERE)/test_hcmd.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -I$(ROOT)/dc/tests/mock -c $< -o $@

$(BUILD)/plat_native_vmu.o: $(CORE)/native/plat_native.c
	@mkdir -p $(dir $@)
	# Leave all save calls to vmusave.c and the console's weak streaming defaults.
	$(CC) $(CFLAGS) $(foreach fn,$(SAVE_CALLS),-D$(fn)=unused_$(fn)) \
	    -Dplat_test_flags=unused_plat_test_flags -c $< -o $@

$(BUILD)/test_hcmd: corelib $(HCMD_OWN)
	$(CC) $(LDFLAGS) -o $@ $(HCMD_OWN) $(CORE_OBJS) $(HCMD_NATIVE) -lm

hcmd-test: $(BUILD)/test_hcmd
	@mkdir -p $(BUILD)/out
	$(BUILD)/test_hcmd write $(BUILD)/out/hcmd-card.bin
	$(BUILD)/test_hcmd read $(BUILD)/out/hcmd-card.bin
	python3 -I $(ROOT)/dc/harness/vmu_check.py $(BUILD)/out/hcmd-card.bin --expect DOOMO0.SYS

test: $(BUILD)/test_vmu hcmd-test hoof-cache-test media-test
	@mkdir -p $(BUILD)/out
	$(BUILD)/test_vmu $(BUILD)/out
	python3 -I $(ROOT)/dc/harness/vmu_check.py $(BUILD)/out/card.bin \
	    --expect DOOMO0.SYS --expect DOOMO1.SYS --expect DOOMOCFG.SYS

# Count and fault the actual Hoof card/console adapters without building or
# exercising the unrelated core scenes or software-PVR rendering suite.
HOOF_CACHE_MODEL := aging campaign control household life_ledger research resident successors traits world world_actions
HOOF_CACHE_SRCS := $(ROOT)/dc/hoof/card.c $(ROOT)/dc/hoof/console.c \
                  $(ROOT)/dc/src/vms.c \
                  $(ROOT)/sequel/slice/slice.c $(ROOT)/sequel/slice/slice_save.c \
                  $(addprefix $(ROOT)/sequel/prototype/,$(addsuffix .c,$(HOOF_CACHE_MODEL)))
HOOF_CACHE_HEADERS := $(wildcard $(ROOT)/dc/hoof/*.h $(ROOT)/dc/tests/mock/*.h \
                     $(ROOT)/dc/tests/mock/dc/*.h $(ROOT)/dc/tests/mock/dc/maple/*.h \
                     $(ROOT)/sequel/slice/*.h $(ROOT)/sequel/prototype/*.h)
$(BUILD)/test_hoof_cache: $(HERE)/test_hoof_cache.c $(HOOF_CACHE_SRCS) $(HOOF_CACHE_HEADERS)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -ffunction-sections -fdata-sections -I$(ROOT)/dc/tests/mock \
	    -I$(ROOT)/dc/hoof -I$(ROOT)/sequel/slice $(HOOF_CACHE_SRCS) $< \
	    $(LDFLAGS) -Wl,--gc-sections -o $@

.PHONY: hoof-cache-test
hoof-cache-test: $(BUILD)/test_hoof_cache
	$(BUILD)/test_hoof_cache

# The real original-game adapter across media replacement at every block,
# including same-pointer reinsertion and settings waiting to be written.
$(BUILD)/test_media: $(HERE)/test_media.c $(ROOT)/dc/src/vmusave.c $(ROOT)/dc/src/vms.c \
                    $(wildcard $(ROOT)/dc/src/*.h $(ROOT)/dc/tests/mock/*.h \
                    $(ROOT)/dc/tests/mock/dc/*.h $(ROOT)/dc/tests/mock/dc/maple/*.h)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -ffunction-sections -fdata-sections -I$(ROOT)/dc/tests/mock \
	    $(ROOT)/dc/src/vmusave.c $(ROOT)/dc/src/vms.c $< \
	    $(LDFLAGS) -Wl,--gc-sections -o $@

.PHONY: media-test
media-test: $(BUILD)/test_media
	$(BUILD)/test_media
	$(BUILD)/test_media boot-removal

clean:
	rm -rf $(BUILD)

-include $(wildcard $(BUILD)/*.d)
