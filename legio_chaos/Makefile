# legio_chaos -- Secret, for the Noise Engineering Legio
#
#   make setup        once, after cloning: open-legio's pinned GCC 13.3.1 into
#                     deps/open-legio/tools (needs node 24 or newer)
#   make              build -> build/ship/secret_legio.bin
#   make CONFIG=test  asserts on, and open-legio's USB log (cpu load once a second)
#   make flash        write build/ship/secret_legio.bin over USB DFU (dfu-util); the
#                     module in DFU mode first, see README.md
#   make dfu-list     show every DFU device attached
#   make test-host    the panel and the voice on this computer, no hardware
#
# Built on Noise Engineering's open-legio (deps/open-legio, MIT), not libDaisy:
# their board layer, their linker script and their compiler. The image is copied
# from the H750's 128 KB of internal flash into RAM at power-on, so 128 KB is the
# limit; the link fails past it.
#
# Two translation units, two sets of flags:
#   - src/legio_secret.cpp, the board: open-legio's own (its build.json, ship and
#     test configs), -ffast-math and -Werror included.
#   - src/engine.cpp and chaos_core: the Alchemy Lab's (libDaisy's core Makefile:
#     -O2, IEEE floats). chaos_core's divergence guard tests isfinite(), and
#     -ffast-math lets the compiler assume that is always true.
# engine.o and Registry.o link first, so chaos_core's models are constructed
# before the board's constructor starts the audio.

CONFIG ?= ship

ROOT       := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/..)
OPEN_LEGIO := $(ROOT)/deps/open-legio
CHAOS_CORE := $(ROOT)/common/chaos_core
GCC_DIR    := $(OPEN_LEGIO)/tools/gcc-13.3.1/bin
CXX        := $(GCC_DIR)/arm-none-eabi-g++
OBJCOPY    := $(GCC_DIR)/arm-none-eabi-objcopy
SIZE       := $(GCC_DIR)/arm-none-eabi-size

BUILD  := build/$(CONFIG)
TARGET := secret_legio

CPU := -mthumb -mcpu=cortex-m7 -mtune=cortex-m7 -mfloat-abi=hard -mfpu=fpv5-d16

# ── open-legio's flags, from its build.json ──────────────────────────────────
OL_DEFS  := -DLAC_MCU=1 -DBUG_ASSERT_SLIM=1
OL_FLAGS := -std=c++2b $(CPU) \
    -Wall -Wextra -Werror -Wno-unused-parameter -Wno-class-memaccess -Wno-multichar \
    -Wno-psabi -Wdouble-promotion -Wframe-larger-than=2048 \
    -ffast-math -fno-math-errno -fsingle-precision-constant \
    -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti \
    -fno-threadsafe-statics -fno-unwind-tables -fno-use-cxa-atexit -fvisibility=hidden
OL_INCS  := -I$(OPEN_LEGIO)/src/lacerti/prd/legio -I$(OPEN_LEGIO)/src/lacerti -I$(OPEN_LEGIO)/src

ifeq ($(CONFIG),ship)
OL_DEFS  += -DNDEBUG=1 -DRELEASE=1 -DLAC_SHIP=1 -DLAC_USE_LOG=0
OL_FLAGS += -O3 -fomit-frame-pointer -g1 -ggdb1
OL_EXTRA :=
else ifeq ($(CONFIG),test)
OL_DEFS  += -DDEVELOPMENT=1 -DLAC_TEST=1 -DLAC_USE_LOG=1
OL_FLAGS += -O3 -g -ggdb
OL_EXTRA := $(OPEN_LEGIO)/src/lacerti/utl/log.cpp
else
$(error CONFIG is ship or test (got $(CONFIG)))
endif

# ── Secret's flags, the Alchemy Lab's ────────────────────────────────────────
# chaos_core's headers as -isystem: their warnings are the Alchemy Lab build's to
# fix, not this one's to fail on. engine.cpp itself is held to -Werror.
SECRET_FLAGS := -std=gnu++17 $(CPU) -O2 -g -ggdb \
    -Wall -Wextra -Werror -Wno-unused-parameter \
    -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti \
    -fno-threadsafe-statics -fno-unwind-tables -fno-use-cxa-atexit
SECRET_INCS  := -isystem $(CHAOS_CORE)/include

LDSCRIPT := $(OPEN_LEGIO)/src/lacerti/mcu/stm/h750/STM32H750IB_SRAM_FLASH.lds
LDFLAGS  := $(CPU) -nostdlib -nodefaultlibs -Wl,--gc-sections -Wl,--no-warn-rwx-segments \
    -T$(LDSCRIPT) -Wl,-Map,$(BUILD)/$(TARGET).map
LDLIBS   := -lm -lc -lgcc

# Engine first: see the top of this file.
OBJS := $(BUILD)/engine.o $(BUILD)/Registry.o $(BUILD)/legio_secret.o
ifneq ($(OL_EXTRA),)
OBJS += $(BUILD)/log.o
endif

.PHONY: all setup clean flash dfu-list test-host

all: $(BUILD)/$(TARGET).bin

$(CXX):
	@echo "No compiler at $(CXX). Run: make setup"; exit 2

setup:
	@test -f $(OPEN_LEGIO)/scripts/setup.ts || { \
		echo "deps/open-legio is empty. Run: git submodule update --init deps/open-legio"; exit 2; }
	cd $(OPEN_LEGIO) && node scripts/setup.ts

$(BUILD):
	mkdir -p $@

$(BUILD)/engine.o: src/engine.cpp src/engine.h | $(BUILD) $(CXX)
	$(CXX) $(SECRET_FLAGS) $(SECRET_INCS) -Isrc -MMD -MP -c $< -o $@

$(BUILD)/Registry.o: $(CHAOS_CORE)/src/Registry.cpp | $(BUILD) $(CXX)
	$(CXX) $(SECRET_FLAGS) $(SECRET_INCS) -MMD -MP -c $< -o $@

$(BUILD)/legio_secret.o: src/legio_secret.cpp src/engine.h | $(BUILD) $(CXX)
	$(CXX) $(OL_FLAGS) $(OL_DEFS) $(OL_INCS) -Isrc -MMD -MP -c $< -o $@

$(BUILD)/log.o: $(OL_EXTRA) | $(BUILD) $(CXX)
	$(CXX) $(OL_FLAGS) $(OL_DEFS) $(OL_INCS) -MMD -MP -c $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJS)
	$(CXX) $(LDFLAGS) $(OBJS) $(LDLIBS) -o $@
	$(SIZE) $@

$(BUILD)/$(TARGET).bin: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@
	@ls -l $@ | awk '{printf "%s: %d bytes of 131072 (%.1f KB free)\n", $$9, $$5, (131072 - $$5) / 1024}'

-include $(wildcard $(BUILD)/*.d)

clean:
	rm -rf build

# The panel and the voice on this computer, no hardware (tools/panel_test.cpp).
HOST_CXX ?= c++
test-host:
	mkdir -p build/host
	$(HOST_CXX) -std=gnu++17 -O2 -Wall -Wextra -Werror -Wno-unused-parameter $(SECRET_INCS) -Isrc \
		src/engine.cpp $(CHAOS_CORE)/src/Registry.cpp tools/panel_test.cpp -o build/host/panel_test
	./build/host/panel_test

# ── Flashing ─────────────────────────────────────────────────────────────────
# The STM32's own ROM bootloader, at 0x08000000 on the Seed's USB: hold BOOT on
# the back of the module, tap RESET, let go of BOOT (README.md). dfu-util can't
# use the firmware's own "Legio Hot Swap" interface (it stops at SET_ADDRESS),
# so the ROM bootloader it is. The run ends "Error during download get_status"
# and make Error 74, after "File downloaded successfully": the reset on leave.
DFU_UTIL   ?= dfu-util
DFU_VIDPID ?= 0483:df11

dfu-list:
	@$(DFU_UTIL) -l

flash: build/ship/$(TARGET).bin
	@$(DFU_UTIL) -l 2>/dev/null | grep -q "$(DFU_VIDPID)" || { \
		echo "No DFU device. On the back of the Legio: hold BOOT, tap RESET, let go of BOOT."; \
		exit 2; }
	$(DFU_UTIL) -a 0 -s 0x08000000:leave -D build/ship/$(TARGET).bin -d ,$(DFU_VIDPID)
