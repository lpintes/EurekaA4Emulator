#!/usr/bin/env bash
# Assembles CLKTEST.COM from clktest.s with GNU binutils for Z80
# (Ubuntu/Debian: apt install binutils-z80).  The COM is committed, so only
# whoever changes the source needs this.
set -euo pipefail
cd "$(dirname "$0")"

prefix=${Z80PREFIX:-z80-unknown-coff-}
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

"${prefix}as" -march=z180 -o "$work/clktest.o" clktest.s
# A CP/M program is loaded at 0100h.
"${prefix}ld" -Ttext=0x100 -o "$work/clktest.elf" "$work/clktest.o"
"${prefix}objcopy" -O binary "$work/clktest.elf" CLKTEST.COM

# The log at 2000h (LOG in clktest.s) must lie above the program.
size=$(stat -c %s CLKTEST.COM)
if (( 0x100 + size > 0x2000 )); then
  echo "CLKTEST.COM has $size bytes and reaches into LOG at 2000h" >&2
  exit 1
fi
echo "CLKTEST.COM: $size bytes"
