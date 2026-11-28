# AquaOS

A real, from-scratch hobby operating system for x86 (32-bit), with a
latest-iPhone "Pro OLED"-inspired interface: black OLED theme, iOS-style
status bar, home screen with an app grid and dock, and a handful of mini
apps. Written in C and assembly with its own bootloader — no GRUB, no
Linux, nothing borrowed.

> AquaOS is an original hobby project for learning how operating systems
> work. It is not affiliated with, endorsed by, or derived from Apple Inc.
> A from-scratch OS also cannot run on real iPhone hardware (Apple locks
> the bootloader and iPhones are ARM); AquaOS runs on standard x86 PCs and
> emulators, with an iPhone-style interface.

## Features

- Custom 512-byte MBR bootloader (stage 1) + protected-mode loader (stage 2)
  - BIOS disk reads (CHS, retries), disk geometry query, A20 gate, GDT,
    kernel relocated from 0x10000 to 1 MiB
- 32-bit kernel linked at 0x100000, flat memory model
- GDT, IDT, PIC remapping, full exception handlers with kernel panic
- PIT timer (100 Hz), PS/2 keyboard driver (scancode set 1, shift support)
- VGA 80x25 text console with scrolling + serial console on COM1 (115200)
- ATA PIO disk driver (IDENTIFY, LBA read/write, with timeouts and graceful
  fallback when no disk is attached)
- AquaFS: a minimal filesystem (superblock + 8-entry file table at LBA 144,
  data at LBA 145) — the Notes app saves to disk and persists across
  reboots and rebuilds
- RTC wall-clock time
- iPhone-style UI: status bar (time / battery / airplane mode), lock screen
  with Face ID-style unlock animation, app grid, dock, home indicator,
  dark (OLED) and light themes
- Control Center (press `c` on the home screen): Airplane/Wi-Fi/Bluetooth/
  Flashlight toggles, brightness slider, now-playing card
- Apps: Phone (dial pad + call screen), Messages, Terminal (with a small
  shell), Notes, Clock, Calc, Settings, About

## Build

Requires only `gcc` (32-bit target), GNU `binutils` and `make`:

```sh
make
```

This produces `build/aquaos.img`, a bootable 1.44 MB floppy image with the
bootloader and kernel laid out at fixed sectors.

## Run

With QEMU installed:

```sh
make run            # GUI window (disk attached as IDE — notes persist)
make run-curses     # in a terminal
make run-headless   # -nographic; output on serial, input via stdin
make run-vnc        # headless + VNC on 127.0.0.1:5901
```

Saved notes live in a reserved zone of `build/aquaos.img`, so they survive
reboots and rebuilds. Deleting the image file starts with a fresh disk.
(The bootloader still works if you attach the image as a floppy instead —
you just lose persistence.)

Or write the image to a USB stick / floppy for real hardware (at your own
risk) and boot a legacy-BIOS machine from it.

## Run on an Android phone

Android devices cannot boot an x86 kernel directly (no BIOS, locked
bootloaders), but AquaOS runs on a phone through an x86 emulator, no root
needed:

**Option A — Termux (text console, recommended)**

1. Install [Termux](https://f-droid.org/packages/com.termux/) (F-Droid build)
2. In Termux:
   ```sh
   pkg install qemu-system-i386 git make clang
   git clone https://github.com/jordansklar2-alt/Aquoas
   cd Aquoas && make
   qemu-system-i386 -drive format=raw,if=floppy,file=build/aquaos.img -m 128 -nographic
   ```
3. AquaOS detects the serial console and shows a text UI. Type digits to
   open apps (`3` = Terminal), Enter to unlock. Quit with `Ctrl-a` then `x`.

**Option B — Limbo PC Emulator (graphical)**

1. Install the Limbo x86 emulator APK
2. Copy `build/aquaos.img` to the phone
3. New machine: architecture `qemu/pc`, RAM `128` MB, **Hard Disk A** =
   `aquaos.img`, boot device: hard disk, and start — full VGA graphics,
   touch-keyboard input, and persistent notes

**Option C — graphics via VNC from Termux**

```sh
make run-vnc
```
then open any VNC Viewer app on the phone and connect to `127.0.0.1:5901`.

## Layout

```
boot/          stage1.S (MBR), stage2.S (PM loader)
kernel/
  entry.S      kernel entry, BSS zeroing, gdt_flush
  isr_stubs.S  interrupt stubs (exceptions, IRQs) + idt_load
  main.c       kmain
  ui.c         lock screen, home screen, status bar, apps
  phone.c      Phone and Messages apps
  shell.c      Terminal app + shell commands
  console.c    VGA text console
  keyboard.c   PS/2 keyboard
  timer.c      PIT timer
  serial.c     COM1 (doubles as the console when headless, e.g. Termux)
  ata.c        ATA PIO disk driver
  fs.c         AquaFS minimal filesystem
  cmos.c       RTC
  gdt.c pic.c idt.c panic.c string.c
  kernel.ld    linker script (kernel at 1 MiB)
```

Disk layout (512-byte sectors): stage 1 = LBA 0, stage 2 = LBA 1 (8 sectors),
kernel = LBA 9 (up to 128 sectors = 64 KiB), AquaFS = LBA 144 (superblock +
file table) and LBA 145 (data, 127 sectors). Boot info (drive, memory size)
is passed to the kernel at physical 0x500.

## Roadmap

- Paging + higher-half kernel mapping
- Physical page allocator and kmalloc/kfree
- Disk driver (ATA PIO), a filesystem, persistent notes
- ELF user programs, syscalls, user mode
- VESA graphics mode for real rounded corners and smooth UI
- SMP, ACPI, USB

## License

MIT — see [LICENSE](LICENSE).
