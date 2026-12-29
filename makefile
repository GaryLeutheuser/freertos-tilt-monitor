MAKEFLAGS += --no-builtin-rules

# default build is debug
BUILD ?= debug

BUILD_DIR = build/$(BUILD)
TARGET = $(BUILD_DIR)/FreertosAccel.elf

CC = arm-none-eabi-gcc
SIZE = arm-none-eabi-size

# FreeRTOS kernel (git submodule, pinned to a release tag). The app's
# FreeRTOSConfig.h lives in Inc/.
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

# App sources: strict warnings. Kernel and CMSIS headers come in via -isystem
# so their contents don't trip -Wundef/-Wconversion/-Werror here.
APP_WARNINGS = -Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow \
               -Wimplicit-fallthrough -Wundef -Wdouble-promotion -Wno-unused-parameter
CMSIS_INCLUDES = -isystem third_party/cmsis/core -isystem third_party/cmsis/device
FREERTOS_INCLUDES = -isystem $(FREERTOS_DIR)/include -isystem $(FREERTOS_PORT_DIR)
APP_INCLUDES = -IInc $(CMSIS_INCLUDES) $(FREERTOS_INCLUDES)

# Kernel sources: upstream code, so no strict warning set. They need Inc/ for
# FreeRTOSConfig.h, and CMSIS in case the config pulls in device headers.
KERNEL_INCLUDES = -I$(FREERTOS_DIR)/include -I$(FREERTOS_PORT_DIR) -IInc $(CMSIS_INCLUDES)

LINK_FLAGS = -nostdlib -T stm32f407.ld \
             -Wl,--gc-sections,--orphan-handling=warn,-Map=$(BUILD_DIR)/FreertosAccel.map,--print-memory-usage
# -nostdlib drops the default libraries, so name the ones we want after the
# objects: newlib-nano for the few libc routines the kernel calls (memset,
# memcpy), and libgcc for compiler helpers. No syscalls or startup files are
# pulled in; startup.c does that job.
LINK_LIBS = -lc_nano -lgcc

# Sources
APP_SRCS := $(wildcard Src/*.c) $(wildcard Src/*/*.c)
# Kernel core (tasks, queues, lists, timers, event groups, stream buffers,
# co-routines; unused ones are dropped by --gc-sections), the GCC Cortex-M4F
# port, and the heap_4 allocator.
KERNEL_SRCS := $(wildcard $(FREERTOS_DIR)/*.c) \
               $(FREERTOS_PORT_DIR)/port.c \
               $(FREERTOS_DIR)/portable/MemMang/heap_4.c

APP_OBJS := $(APP_SRCS:%.c=$(BUILD_DIR)/%.o)
KERNEL_OBJS := $(KERNEL_SRCS:%.c=$(BUILD_DIR)/%.o)
OBJS := $(APP_OBJS) $(KERNEL_OBJS)
DEPS := $(OBJS:.o=.d)

# Per-group flags (target-specific variables)
$(APP_OBJS): CFLAGS = $(COMMON_FLAGS) $(APP_WARNINGS) $(APP_INCLUDES)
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

-include $(DEPS)
