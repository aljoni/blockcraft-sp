#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=build/landlab
export TMPDIR="$PWD/$d"
export ZIG_GLOBAL_CACHE_DIR="$TMPDIR/zig-cache"
export ZIG_LOCAL_CACHE_DIR="$TMPDIR/zig-cache"
ld=".local/zig-macos-aarch64-0.13.0/zig ld.lld"
if [ -n "$(printenv LDARM || :)" ]; then ld=$LDARM; fi
arm="--target=arm-none-eabi -mcpu=arm7tdmi -mfloat-abi=soft -ffreestanding -fno-builtin -fno-unwind-tables -fno-stack-protector -ffunction-sections -fdata-sections -Isrc -Ibuild -O2 -marm"
clang -O2 -Isrc -Itests -I.local/mgba-0.10.5/include -DMINIMAL_CORE=1 -DDISABLE_THREADING \
    -DM_CORE_GBA -DBUILD_STATIC tests/terrain/exhibit.c .local/libmgba.a -framework CoreFoundation -o "$d/exhibit"
clang --target=arm-none-eabi -mcpu=arm7tdmi -mfloat-abi=soft -c tests/terrain/land.s -o "$d/land.o"
for src in src/paint.c src/world.c src/hw.c src/runtime.c tests/terrain/spawn.c; do
    clang $arm -Wall -Wextra -Werror -c "$src" -o "$d/$(basename "$src" .c).o"
done
clang --target=arm-none-eabi -mcpu=arm7tdmi -mfloat-abi=soft -c src/runtime.s -o "$d/div.o"
$ld --threads=1 -T src/cart.ld --gc-sections "$d/boot.o" "$d/land.o" "$d/paint.o" "$d/world.o" "$d/hw.o" "$d/runtime.o" "$d/div.o" "$d/spawn.o" -o "$d/views.elf"
python3 -IB tools/rom.py "$d/views.elf" "$d/views.gba" > "$d/views.log"
"$d/exhibit" "$d/views.gba"
