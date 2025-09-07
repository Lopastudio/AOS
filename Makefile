# Makefile for MinimalOS with reliable global variables

# Compiler and tools
ASM = nasm
CC = gcc
LD = ld

# Flags - using the approach that worked before
ASMFLAGS = -f elf32
CFLAGS = -m32 -ffreestanding -fno-builtin -fno-stack-protector -nostdlib -fno-pie -fno-pic -fno-asynchronous-unwind-tables -fno-unwind-tables -Wall -Wextra -O2
LDFLAGS = -m elf_i386 -T linker.ld -static

# Build directory
BUILD_DIR = build

# Output files
BOOTLOADER = $(BUILD_DIR)/boot.bin
KERNEL = $(BUILD_DIR)/kernel.bin
OS_IMAGE = $(BUILD_DIR)/os.img

# Object files (in build directory)
KERNEL_OBJS = $(BUILD_DIR)/kernel_entry.o $(BUILD_DIR)/kernel.o $(BUILD_DIR)/keyboard.o  $(BUILD_DIR)/vga.o

.PHONY: all clean run debug install-deps

all: $(OS_IMAGE)

# Create build directory if it doesn't exist
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# Build bootloader
$(BOOTLOADER): boot.asm | $(BUILD_DIR)
	$(ASM) -f bin boot.asm -o $(BOOTLOADER)

# Build kernel entry
$(BUILD_DIR)/kernel_entry.o: kernel_entry.asm | $(BUILD_DIR)
	$(ASM) $(ASMFLAGS) kernel_entry.asm -o $(BUILD_DIR)/kernel_entry.o

$(BUILD_DIR)/keyboard.o: keyboard.asm | $(BUILD_DIR)
	$(ASM) $(ASMFLAGS) keyboard.asm -o $(BUILD_DIR)/keyboard.o

# Build kernel - using kernel.c to avoid triple faults
$(BUILD_DIR)/kernel.o: kernel.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c kernel.c -o $(BUILD_DIR)/kernel.o

# Build VGA driver
$(BUILD_DIR)/vga.o: vga.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c vga.c -o $(BUILD_DIR)/vga.o

# Link kernel
$(KERNEL): $(KERNEL_OBJS) linker.ld | $(BUILD_DIR)
	$(LD) $(LDFLAGS) $(KERNEL_OBJS) -o $(KERNEL)

# Create OS image
$(OS_IMAGE): $(BOOTLOADER) $(KERNEL) | $(BUILD_DIR)
	# Create empty image and copy bootloader + kernel
	cat $(BOOTLOADER) $(KERNEL) > $(OS_IMAGE)

# Run with QEMU
run: $(OS_IMAGE)
	qemu-system-x86_64 -drive file=$(OS_IMAGE),format=raw,index=0,media=disk

# Run with debugging
debug: $(OS_IMAGE)
	qemu-system-x86_64 -drive file=$(OS_IMAGE),format=raw,index=0,media=disk -d int,cpu_reset -no-reboot

# Clean build files
clean:
	rm -rf $(BUILD_DIR)

# Verify build components
verify: $(OS_IMAGE)
	@echo "=== Build Verification ==="
	@echo "Build directory contents:"
	@ls -la $(BUILD_DIR)/ 2>/dev/null || echo "Build directory not found"
	@echo ""
	@echo "Bootloader size:"
	@ls -la $(BOOTLOADER) 2>/dev/null || echo "Bootloader not built"
	@echo "Kernel size:"
	@ls -la $(KERNEL) 2>/dev/null || echo "Kernel not built"
	@echo "OS image size:"
	@ls -la $(OS_IMAGE) 2>/dev/null || echo "OS image not built"
	@echo ""
	@if [ -f $(BOOTLOADER) ]; then \
		echo "Boot signature check:"; \
		hexdump -C $(BOOTLOADER) | tail -1; \
	fi

# Show help
help:
	@echo "MinimalOS Build System with Global Variables"
	@echo "==========================================="
	@echo ""
	@echo "Targets:"
	@echo "  all            - Build the complete OS image"
	@echo "  run            - Build and run the OS in QEMU"
	@echo "  debug          - Build and run with GDB debugging support"
	@echo "  clean          - Remove all build files"
	@echo "  help           - Show this help message"
	@echo ""
	@echo "Build output directory: $(BUILD_DIR)/"