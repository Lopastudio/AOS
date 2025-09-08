# Makefile for MinimalOS with reliable global variables + PIT/IDT/Keyboard support

# Compiler and tools
ASM = nasm
CC = gcc
LD = ld

# Flags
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
KERNEL_OBJS = \
	$(BUILD_DIR)/kernel_entry.o \
	$(BUILD_DIR)/kernel.o \
	$(BUILD_DIR)/isr.o \
	$(BUILD_DIR)/idt.o \
	$(BUILD_DIR)/pic.o \
	$(BUILD_DIR)/pit.o \
	$(BUILD_DIR)/vga.o \
	$(BUILD_DIR)/keyboard.o \
	$(BUILD_DIR)/sound.o   # <-- add this


.PHONY: all clean run debug verify help

all: $(OS_IMAGE)

# Create build directory if it doesn't exist
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# Build bootloader (raw binary)
$(BOOTLOADER): boot.asm | $(BUILD_DIR)
	$(ASM) -f bin boot.asm -o $(BOOTLOADER)

# Build kernel entry stub
$(BUILD_DIR)/kernel_entry.o: kernel_entry.asm | $(BUILD_DIR)
	$(ASM) $(ASMFLAGS) kernel_entry.asm -o $@

# Build ISR assembly (for PIT/keyboard IRQ wrappers)
$(BUILD_DIR)/isr.o: isr.asm | $(BUILD_DIR)
	$(ASM) -f elf32 isr.asm -o $@

# Build kernel C files
$(BUILD_DIR)/kernel.o: kernel.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c kernel.c -o $@

$(BUILD_DIR)/idt.o: idt.c idt.h isr.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c idt.c -o $@

$(BUILD_DIR)/pic.o: pic.c pic.h io.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c pic.c -o $@

$(BUILD_DIR)/pit.o: pit.c pit.h io.h pic.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c pit.c -o $@

$(BUILD_DIR)/vga.o: vga.c vga.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c vga.c -o $@

$(BUILD_DIR)/keyboard.o: keyboard.c keyboard.h vga.h io.h pic.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c keyboard.c -o $@

$(BUILD_DIR)/sound.o: sound.c sound.h io.h pit.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c sound.c -o $@


# Link kernel
$(KERNEL): $(KERNEL_OBJS) linker.ld | $(BUILD_DIR)
	$(LD) $(LDFLAGS) $(KERNEL_OBJS) -o $(KERNEL)

# Build full floppy image (1.44MB)
$(OS_IMAGE): $(BOOTLOADER) $(KERNEL)
	@# Copy bootloader (first 512 bytes)
	dd if=$(BOOTLOADER) of=$(OS_IMAGE) bs=512 count=1 conv=notrunc status=none

	@# Ensure boot signature exists
	if [ "$$(hexdump -v -n2 -e '2/1 "%02X"' -s 510 $(OS_IMAGE))" != "55AA" ]; then \
		printf '\x55\xAA' | dd of=$(OS_IMAGE) bs=1 seek=510 conv=notrunc status=none; \
	fi

	@# Append kernel after boot sector
	dd if=$(KERNEL) of=$(OS_IMAGE) bs=512 seek=1 conv=notrunc status=none

	@# Pad to 1.44MB
	truncate -s 1474560 $(OS_IMAGE)

# Run in QEMU
run: $(OS_IMAGE)
	qemu-system-x86_64 -drive file=$(OS_IMAGE),format=raw,index=0,media=disk

# Debug in QEMU (logs interrupts, no reboot)
debug: $(OS_IMAGE)
	qemu-system-x86_64 -drive file=$(OS_IMAGE),format=raw,index=0,media=disk -d int,cpu_reset -no-reboot -soundhw pcspk

# Clean build
clean:
	rm -rf $(BUILD_DIR)

# Verify build artifacts
verify: $(OS_IMAGE)
	@echo "=== Build Verification ==="
	@ls -lh $(BUILD_DIR) || true
	@echo "Bootloader size:"; ls -lh $(BOOTLOADER) || true
	@echo "Kernel size:"; ls -lh $(KERNEL) || true
	@echo "OS image size:"; ls -lh $(OS_IMAGE) || true
	@echo "Boot signature (last 16 bytes of boot.bin):"
	@hexdump -C $(BOOTLOADER) | tail -n 1