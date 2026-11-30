#!/bin/sh
# Сборка ARM64 freestanding-утилиты wlcmon2 (нужен aarch64-linux-gnu-gcc).
set -e
cd "$(dirname "$0")/../tool"
aarch64-linux-gnu-gcc -nostdlib -static -no-pie -fno-pie -O2 -ffreestanding \
  -fno-builtin -o wlcmon2 start.S wlcmon2.c
echo "built: tool/wlcmon2"
