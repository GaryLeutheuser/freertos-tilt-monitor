MAKEFLAGS += --no-builtin-rules

# default build is debug
BUILD ?= debug

BUILD_DIR = build/$(BUILD)
TARGET = $(BUILD_DIR)/FreertosAccel.elf

CC = arm-none-eabi-gcc
SIZE = arm-none-eabi-size

# FreeRTOS kernel submodule. FreeRTOSConfig.h is in Inc/.
FREERTOS_DIR = third_party/freertos
FREERTOS_PORT_DIR = $(FREERTOS_DIR)/portable/GCC/ARM_CM4F

CPU_FLAGS = -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard

# Flags shared by app and kernel sources
COMMON_FLAGS = -std=gnu11 -ffreestanding -ffunction-sections -fdata-sections -fstack-usage -g3 -MMD -MP \
               -DSTM32F407xx
ifeq ($(BUILD),prod)
  COMMON_FLAGS += -Os
else ifeq ($(BUILD),debug)
  COMMON_FLAGS += -O0 -DDEBUG
else
  $(error BUILD must be debug or prod)
endif

# App sources: strict warnings. Third-party headers via -isystem so they
# don't trip them.
# Nothing reads errno, so sqrtf() can be one VSQRT (C11 7.12.1).
APP_MATH = -fno-math-errno

APP_WARNINGS = -Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow \
               -Wimplicit-fallthrough -Wundef -Wdouble-promotion -Wno-unused-parameter
CMSIS_INCLUDES = -isystem third_party/cmsis/core -isystem third_party/cmsis/device
FREERTOS_INCLUDES = -isystem $(FREERTOS_DIR)/include -isystem $(FREERTOS_PORT_DIR)
APP_INCLUDES = -IInc $(CMSIS_INCLUDES) $(FREERTOS_INCLUDES)

# Kernel sources: upstream code, so no strict warning set.
KERNEL_INCLUDES = -I$(FREERTOS_DIR)/include -I$(FREERTOS_PORT_DIR) -IInc $(CMSIS_INCLUDES)

LINK_FLAGS = -nostdlib -T stm32f407.ld \
             -Wl,--gc-sections,--orphan-handling=warn,-Map=$(BUILD_DIR)/FreertosAccel.map,--print-memory-usage
# -nostdlib, so add back libm (atan2f), newlib-nano and libgcc. libm first,
# it needs libc.
LINK_LIBS = -lm -lc_nano -lgcc

# Sources
APP_SRCS := $(wildcard Src/*.c) $(wildcard Src/*/*.c)
# Kernel core, ARM_CM4F port, heap_4.
KERNEL_SRCS := $(wildcard $(FREERTOS_DIR)/*.c) \
               $(FREERTOS_PORT_DIR)/port.c \
               $(FREERTOS_DIR)/portable/MemMang/heap_4.c

APP_OBJS := $(APP_SRCS:%.c=$(BUILD_DIR)/%.o)
KERNEL_OBJS := $(KERNEL_SRCS:%.c=$(BUILD_DIR)/%.o)
OBJS := $(APP_OBJS) $(KERNEL_OBJS)
DEPS := $(OBJS:.o=.d)

# Per-group flags (target-specific variables)
$(APP_OBJS): CFLAGS = $(COMMON_FLAGS) $(APP_MATH) $(APP_WARNINGS) $(APP_INCLUDES)
$(KERNEL_OBJS): CFLAGS = $(COMMON_FLAGS) $(KERNEL_INCLUDES)

$(TARGET): $(OBJS) stm32f407.ld makefile
	$(CC) $(CPU_FLAGS) $(LINK_FLAGS) $(filter %.o, $^) $(LINK_LIBS) -o $@ && $(SIZE) $@

$(BUILD_DIR)/%.o: %.c makefile
	mkdir -p $(@D)
	$(CC) -c $(CFLAGS) $(CPU_FLAGS) $< -o $@

.PHONY: clean
clean:
	rm -rf build/

.PHONY: flash
flash: $(TARGET)
	pyocd flash --target stm32f407vg $<

# Regenerate build/compile_commands.json (clangd, cppcheck) with bear.
.PHONY: compdb
compdb:
	mkdir -p build
	bear --output build/compile_commands.json -- $(MAKE) -B BUILD=$(BUILD)

# Host unit tests (Unity) for the pure-C modules. glibc libm, so floats can
# differ from newlib in the last bit.
UNITY_DIR = third_party/unity
TEST_DIR = build/test
TEST_CFLAGS = -std=gnu11 -g -O0 $(APP_MATH) $(APP_WARNINGS) -IInc -isystem $(UNITY_DIR)/src
TESTS = $(TEST_DIR)/test_tilt $(TEST_DIR)/test_fmt $(TEST_DIR)/test_level

$(TEST_DIR)/test_tilt: test/test_tilt.c Src/calc/tilt.c
$(TEST_DIR)/test_fmt: test/test_fmt.c Src/util/fmt.c
$(TEST_DIR)/test_level: test/test_level.c Src/calc/level.c

$(TESTS): $(TEST_DIR)/unity.o makefile
	mkdir -p $(@D)
	gcc $(TEST_CFLAGS) $(filter %.c %.o, $^) -lm -o $@

# Upstream code, so no strict warnings.
$(TEST_DIR)/unity.o: $(UNITY_DIR)/src/unity.c makefile
	mkdir -p $(@D)
	gcc -c -std=gnu11 -g -O0 $< -o $@

.PHONY: test
test: $(TESTS)
	@set -e; for t in $(TESTS); do $$t; done

-include $(DEPS)
