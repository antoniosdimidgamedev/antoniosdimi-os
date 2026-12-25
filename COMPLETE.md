# Custom OS

## Build

Requires NASM, GCC for i686, GNU binutils, Make, xorriso, and QEMU i386:

```bash
sudo apt-get install nasm gcc-i686-linux-gnu binutils-i686-linux-gnu make xorriso qemu-system-x86
make clean
make
```

`make` creates both `custom_os.img` (raw disk) and `custom_os.iso` (bootable CD).
To build only the ISO, run `make iso`.

## Start with QEMU

Desktop/graphical terminal:

```bash
make run
```

Boot the CD image instead:

```bash
qemu-system-i386 -machine pc,usb=off -cdrom custom_os.iso -boot d -m 128
```

Or use the Make target `make run-iso`.

Terminal-only VGA display:

```bash
make run-headless
```

## Shell and desktop

At the prompt, type `help` for Linux-like commands. The available commands include
`clear`, `echo`, `uname`, `hostname`, `pwd`, `ls`, `whoami`, `uptime`, `free`,
`cat`, `gui`, `shutdown`, `reboot`, and `exit`.

Type `gui` or `startx` for the VGA desktop environment. Press `ESC` to return to
the shell. At an empty prompt, press `SPACE` or type `shutdown` to power off;
type `reboot` to reset the machine.

The guest reads the emulated PS/2 keyboard. QEMU forwards normal host keyboard
input to it; USB passthrough is not needed (and this kernel does not yet include
a USB host-controller/keyboard driver).

The GUI's update loop is driven by the PIT at 30 frames per second. VGA hardware
scanout remains controlled by the emulator/display.
