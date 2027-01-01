#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=build/landlab
mkdir -p "$d"
export TMPDIR="$PWD/$d"
export ZIG_GLOBAL_CACHE_DIR="$TMPDIR/zig-cache"
export ZIG_LOCAL_CACHE_DIR="$TMPDIR/zig-cache"
ld=".local/zig-macos-aarch64-0.13.0/zig ld.lld"
if [ -n "$(printenv LDARM || :)" ]; then ld=$LDARM; fi
arm="--target=arm-none-eabi -mcpu=arm7tdmi -mfloat-abi=soft -ffreestanding -fno-builtin -fno-unwind-tables -fno-stack-protector -ffunction-sections -fdata-sections -Isrc -O2"
clang -O2 -Isrc -Itests -I.local/mgba-0.10.5/include -DMINIMAL_CORE=1 -DDISABLE_THREADING \
    -DM_CORE_GBA -DBUILD_STATIC tests/terrain/read.c .local/libmgba.a -framework CoreFoundation -o "$d/read"
clang --target=arm-none-eabi -mcpu=arm7tdmi -mfloat-abi=soft -c src/boot.s -o "$d/boot.o"
for land in alpine archipelago; do
    echo "$land"
    python3 -IB tests/terrain/prepare.py "$land"
    clang --target=arm-none-eabi -mcpu=arm7tdmi -mfloat-abi=soft -c "$d/data.s" -o "$d/data.o"
    for mode in arm thumb; do
        echo "$mode"
        clang $arm -m"$mode" -Wall -Wextra -Werror -c tests/terrain/bench.c -o "$d/bench.o"
        file=$d/$land-$mode
        $ld --threads=1 -T src/cart.ld --gc-sections "$d/boot.o" "$d/bench.o" "$d/data.o" -o "$file.elf"
        python3 -IB tools/rom.py "$file.elf" "$file.gba" > "$file.log"
        "$d/read" "$file.gba" "$(cat "$d/expected")"
    done
done
