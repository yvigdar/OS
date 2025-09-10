
# Compiler and emulator settings
CC = i386-elf-gcc
AS = nasm
LD = i386-elf-ld
QEMU = qemu-system-i386 -serial file:com1.out

TARGET=os.img

# Flags
CFLAGS = -ffreestanding -O2 -Wall -Wextra -fno-PIE -nostdlib
LDFLAGS = -nostdlib -T link.ld
QEMU_FLAGS = -m 4G -drive format=raw,file=$(TARGET)

# DirectoriesQEMU_FLAGS
SRC_DIR = src
BUILD_DIR = build

# Files
BOOTLOADER = $(SRC_DIR)/bootloader/bootloader.s
ASM_SRCS = $(filter-out $(BOOTLOADER), $(shell find $(SRC_DIR) -name '*.s'))
C_SRCS = $(shell find $(SRC_DIR) -name '*.c')

# Output Files
BOOTLOADER_BIN = $(BUILD_DIR)/bootloader/bootloader.bin
ASM_OBJS = $(ASM_SRCS:$(SRC_DIR)/%.s=$(BUILD_DIR)/%_s.o)
C_OBJS = $(C_SRCS:$(SRC_DIR)/%.c=$(BUILD_DIR)/%_c.o)
KERNEL_BIN = $(BUILD_DIR)/kernel.bin


.PHONY: all setup clean run

all: setup $(TARGET)

setup:
	@mkdir -p $(BUILD_DIR)
	@$(shell find $(SRC_DIR) -type d | sed 's/^$(SRC_DIR)/$(BUILD_DIR)/' | xargs mkdir -p)

# Compile C files
$(BUILD_DIR)/%_c.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

# Assemble ASM files
$(ASM_OBJS): $(BUILD_DIR)/%_s.o: $(SRC_DIR)/%.s
	$(AS) -f elf32 $< -o $@

# Assemble bootloader
$(BOOTLOADER_BIN): $(BOOTLOADER)
	$(AS) -f bin $< -o $@

# Link everything except bootloader
$(KERNEL_BIN): $(C_OBJS) $(ASM_OBJS)
	$(LD) $(LDFLAGS) -o $@ $^

# Create final disk image
$(TARGET): $(BOOTLOADER_BIN) $(KERNEL_BIN)
	dd if=/dev/zero of=$@ bs=512 count=32768
	dd if=$(BOOTLOADER_BIN) of=$@ conv=notrunc bs=512 count=1
	dd if=$(KERNEL_BIN) of=$@ conv=notrunc bs=512 seek=1

# Run the OS in QEMU
run: all
	$(QEMU) $(QEMU_FLAGS)

# Clean build directory
clean:
	rm -rf $(BUILD_DIR)

