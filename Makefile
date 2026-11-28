CC      ?= gcc
LD      ?= ld
OBJCOPY ?= objcopy

BUILD           := build
IMG             := $(BUILD)/aquaos.img

STAGE2_SECTORS  := 8
KERNEL_LBA      := 9
KERNEL_SECTORS  := 128

CFLAGS  := -m32 -ffreestanding -fno-pic -fno-pie -fno-stack-protector \
           -fno-builtin -mno-mmx -mno-sse -mno-sse2 -O2 -g -Wall -Wextra \
           -Ikernel/include
ASFLAGS := -m32

KERNEL_OBJS := \
    kernel/entry.o \
    kernel/isr_stubs.o \
    kernel/main.o \
    kernel/string.o \
    kernel/console.o \
    kernel/gdt.o \
    kernel/pic.o \
    kernel/idt.o \
    kernel/timer.o \
    kernel/keyboard.o \
    kernel/serial.o \
    kernel/ata.o \
    kernel/fs.o \
    kernel/cmos.o \
    kernel/shell.o \
    kernel/phone.o \
    kernel/ui.o \
    kernel/panic.o

.PHONY: all run clean dist

all: $(IMG)

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/stage1.o: boot/stage1.S | $(BUILD)
	$(CC) -m32 -c $< -o $@

$(BUILD)/stage1.bin: $(BUILD)/stage1.o
	$(LD) -m elf_i386 -Ttext=0x7C00 -o $(BUILD)/stage1.elf $<
	$(OBJCOPY) -O binary $(BUILD)/stage1.elf $@
	@sz=$$(stat -c %s $@); \
	[ "$$sz" -eq 512 ] || { echo "ERROR: stage1.bin is $$sz bytes, must be 512"; rm -f $@; exit 1; }

$(BUILD)/stage2.o: boot/stage2.S | $(BUILD)
	$(CC) -m32 -c $< -o $@

$(BUILD)/stage2.bin: $(BUILD)/stage2.o
	$(LD) -m elf_i386 -Ttext=0x7E00 -o $(BUILD)/stage2.elf $<
	$(OBJCOPY) -O binary $(BUILD)/stage2.elf $@
	@max=$$(( $(STAGE2_SECTORS) * 512 )); \
	sz=$$(stat -c %s $@); \
	[ "$$sz" -le "$$max" ] || { echo "ERROR: stage2.bin is $$sz bytes, max $$max"; rm -f $@; exit 1; }

kernel/%.o: kernel/%.c kernel/include/aquaos.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

kernel/%.o: kernel/%.S | $(BUILD)
	$(CC) $(ASFLAGS) -c $< -o $@

$(BUILD)/kernel.elf: $(KERNEL_OBJS) kernel/kernel.ld
	$(LD) -m elf_i386 -T kernel/kernel.ld -o $@ $(KERNEL_OBJS)

$(BUILD)/kernel.bin: $(BUILD)/kernel.elf
	$(OBJCOPY) -O binary $< $@
	@max=$$(( $(KERNEL_SECTORS) * 512 )); \
	sz=$$(stat -c %s $@); \
	[ "$$sz" -le "$$max" ] || { echo "ERROR: kernel.bin is $$sz bytes, max $$max (raise KERNEL_SECTORS in Makefile, boot/stage1.S, boot/stage2.S)"; rm -f $@; exit 1; }

$(IMG): $(BUILD)/stage1.bin $(BUILD)/stage2.bin $(BUILD)/kernel.bin
	@[ -f $@ ] || dd if=/dev/zero of=$@ bs=512 count=2880 status=none
	dd if=$(BUILD)/stage1.bin of=$@ bs=512 conv=notrunc status=none seek=0
	dd if=$(BUILD)/stage2.bin of=$@ bs=512 conv=notrunc status=none seek=1
	dd if=$(BUILD)/kernel.bin of=$@ bs=512 conv=notrunc status=none seek=$(KERNEL_LBA)

run: $(IMG)
	qemu-system-i386 -hda $(IMG) -m 128

run-curses: $(IMG)
	qemu-system-i386 -hda $(IMG) -m 128 -curses

run-headless: $(IMG)
	qemu-system-i386 -hda $(IMG) -m 128 -nographic

run-vnc: $(IMG)
	qemu-system-i386 -hda $(IMG) -m 128 \
		-display none -vnc 127.0.0.1:1

clean:
	rm -rf $(BUILD)

dist: $(IMG)
	mkdir -p dist
	cp $(IMG) dist/aquaos.img
