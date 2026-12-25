
CC := i686-linux-gnu-gcc
AS := i686-linux-gnu-as
LD := i686-linux-gnu-ld
OBJCOPY := i686-linux-gnu-objcopy
NASM := nasm
QEMU := qemu-system-i386
XORRISO := xorriso

COMMON_CFLAGS := -m32 -ffreestanding -fno-stack-protector -fno-pie \
	-fno-asynchronous-unwind-tables -Wall -Wextra
BOOT_BIN := boot.bin
KERNEL_BIN := kernel.bin
OS_IMAGE := custom_os.img
ISO_IMAGE := custom_os.iso
ISO_BOOT_IMAGE := iso-boot.img
IMAGE_SIZE := 64M
FLOPPY_IMAGE_SIZE := 1474560

.PHONY: all clean kernel image iso run run-headless run-iso

all: image iso

kernel: $(KERNEL_BIN)

$(BOOT_BIN): boot/bootloader.asm
	$(NASM) -f bin -o $@ $<

entry.o: kernel/entry.s
	$(AS) --32 -o $@ $<

kernel.o: kernel/kernel.c kernel/kernel.h
	$(CC) $(COMMON_CFLAGS) -c -o $@ $<

keyboard.o: drivers/keyboard.c kernel/kernel.h
	$(CC) $(COMMON_CFLAGS) -c -o $@ $<

shutdown.o: system/shutdown.c kernel/kernel.h
	$(CC) $(COMMON_CFLAGS) -c -o $@ $<

pit.o: drivers/pit.c drivers/pit.h
	$(CC) $(COMMON_CFLAGS) -c -o $@ $<

$(KERNEL_BIN): entry.o kernel.o keyboard.o shutdown.o pit.o config/linker.ld
	$(LD) -m elf_i386 -T config/linker.ld -nostdlib entry.o kernel.o \
		keyboard.o shutdown.o pit.o -o kernel.elf
	$(OBJCOPY) -O binary kernel.elf $@
	@test "$$(wc -c < $@)" -le 16384 || { echo "Kernel exceeds bootloader's 32-sector limit" >&2; exit 1; }

image: $(BOOT_BIN) $(KERNEL_BIN)
	truncate -s $(IMAGE_SIZE) $(OS_IMAGE)
	dd if=$(BOOT_BIN) of=$(OS_IMAGE) bs=512 count=1 conv=notrunc status=none
	dd if=$(KERNEL_BIN) of=$(OS_IMAGE) bs=512 seek=1 conv=notrunc status=none
	@echo "OS image created: $(OS_IMAGE)"

$(ISO_BOOT_IMAGE): $(BOOT_BIN) $(KERNEL_BIN)
	truncate -s $(FLOPPY_IMAGE_SIZE) $@
	dd if=$(BOOT_BIN) of=$@ bs=512 count=1 conv=notrunc status=none
	dd if=$(KERNEL_BIN) of=$@ bs=512 seek=1 conv=notrunc status=none

$(ISO_IMAGE): $(ISO_BOOT_IMAGE)
	$(XORRISO) -as mkisofs -b $(ISO_BOOT_IMAGE) -c boot.catalog \
		-V ANTONIOSDI_OS -o $@ $(ISO_BOOT_IMAGE)
	@echo "Bootable ISO created: $(ISO_IMAGE)"

iso: $(ISO_IMAGE)

run: image
	$(QEMU) -machine pc,usb=off -drive file=$(OS_IMAGE),format=raw,if=ide -boot c -m 128

run-headless: image
	$(QEMU) -machine pc,usb=off -drive file=$(OS_IMAGE),format=raw,if=ide -boot c -m 128 -display curses -serial none -monitor none

run-iso: iso
	$(QEMU) -machine pc,usb=off -cdrom $(ISO_IMAGE) -boot d -m 128

clean:
	rm -f *.o *.elf $(BOOT_BIN) $(KERNEL_BIN) $(OS_IMAGE) \
		$(ISO_IMAGE) $(ISO_BOOT_IMAGE)
