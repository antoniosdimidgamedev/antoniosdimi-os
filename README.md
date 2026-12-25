# Antoniosdimi OS

A small, freestanding 32-bit x86 hobby OS with a BIOS bootloader, VGA text
console, PS/2 keyboard input, a built-in command shell, and a simple text-mode
desktop.

## Build and run

Install NASM, `gcc-i686-linux-gnu`, `binutils-i686-linux-gnu`, Make, xorriso,
and QEMU (`qemu-system-x86`), then run:

```sh
make
make run
```

`make` produces a raw disk image (`custom_os.img`) and bootable CD image
(`custom_os.iso`). To boot the ISO, use `make run-iso`. See
[COMPLETE.md](COMPLETE.md) for direct QEMU commands and shell controls.

QEMU forwards host keyboard input through its emulated PS/2 keyboard; USB
passthrough is not required. The guest does not yet have a USB keyboard driver.

The shell commands are built-in demonstrations, not full Linux utilities. This
OS currently has no filesystem or POSIX/Linux compatibility layer.

The text GUI update loop runs at 30 FPS using the PIT; display scanout frequency
is set by the VGA device/emulator.
