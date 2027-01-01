#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=build/dispatch
mkdir -p "$d"
export TMPDIR="$PWD/$d"
export ZIG_GLOBAL_CACHE_DIR="$TMPDIR/zig-cache"
export ZIG_LOCAL_CACHE_DIR="$TMPDIR/zig-cache"
ld=${LDARM:-".local/zig-macos-aarch64-0.13.0/zig ld.lld"}
arm="--target=arm-none-eabi -mcpu=arm7tdmi -mfloat-abi=soft -ffreestanding -fno-builtin -fstack-usage -fno-unwind-tables -fno-stack-protector -ffunction-sections -fdata-sections -Isrc -O2 -marm"
clang -O2 -Isrc -Itests -I.local/mgba-0.10.5/include -DMINIMAL_CORE=1 -DDISABLE_THREADING \
    -DM_CORE_GBA -DBUILD_STATIC tests/dispatch/read.c .local/libmgba.a -framework CoreFoundation -o "$d/read"
clang --target=arm-none-eabi -mcpu=arm7tdmi -mfloat-abi=soft -c src/boot.s -o "$d/boot.o"
clang $arm -Wall -Wextra -Werror -c tests/dispatch/trial.c -o "$d/trial.o"
for placement in rom iwram rom-bytes iwram-bytes; do
    echo "$placement"
    extra=""
    case $placement in iwram*) extra="-DINTERNAL";; esac
    case $placement in *-bytes) extra="$extra -DBYTE_FETCH";; esac
    clang $arm $extra -Wall -Wextra -Werror -c tests/dispatch/interpreters.c -o "$d/$placement.o"
    $ld --threads=1 -T src/cart.ld --gc-sections "$d/boot.o" "$d/trial.o" "$d/$placement.o" -Map="$d/$placement.map" -o "$d/$placement.elf"
    python3 -IB tools/rom.py "$d/$placement.elf" "$d/$placement.gba"
    grep -E ' (stackRun|registerRun)$' "$d/$placement.map"
    cat "$d/$placement.su"
    "$d/read" "$d/$placement.gba"
done
