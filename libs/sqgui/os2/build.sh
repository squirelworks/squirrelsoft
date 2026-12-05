#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
out="$root/build"
mkdir -p "$out"
for source in os2/demo.c os2/window.c src/sqgui_draw.c; do
    name=${source##*/}
    "${ZIG:-zig}" cc -target x86-linux-musl -march=i386 -O2 -ffreestanding \
        -fno-pic -fno-stack-protector -ffunction-sections -fdata-sections \
        -I"$root/include" -c "$root/$source" -o "$out/os2-${name%.c}.o"
done
"${ZIG:-zig}" ld.lld -m elf_i386 --gc-sections -T "$root/os2/demo.ld" \
    "$out/os2-demo.o" "$out/os2-window.o" "$out/os2-sqgui_draw.o" -o "$out/sqguidemo"
