#!/bin/sh
# Build AquaOS and boot it in QEMU (if installed).
set -e
cd "$(dirname "$0")"
make
if ! command -v qemu-system-i386 >/dev/null 2>&1; then
    echo "qemu-system-i386 not found."
    echo "Install it (e.g. 'brew install qemu', 'apt install qemu-system-x86')"
    echo "then run: make run   (or: make run-curses / make run-headless)"
    exit 1
fi
exec make run
