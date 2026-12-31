#!/bin/sh
# Build the exact standalone macOS mCore ABI used by the headless tests.
# The archive pin and source list are specific to 0.10.5.
set -eu
cd "$(dirname "$0")/.."
mkdir -p .local/mgba-obj .local/tmp
export TMPDIR="$PWD/.local/tmp"
cd .local
pin=91d6fbd32abcbdf030d58d3f562de25ebbc9d56040d513ff8e5c19bee9dacf14
url=https://codeload.github.com/mgba-emu/mgba/tar.gz/refs/tags/0.10.5
if [ ! -f mgba.tar.gz ]; then
    curl -fLsS --max-time 150 --limit-rate 2m "$url" -o mgba.tar.gz.part
    printf '%s  mgba.tar.gz.part\n' "$pin" | shasum -a 256 -c -
    mv mgba.tar.gz.part mgba.tar.gz
fi
printf '%s  mgba.tar.gz\n' "$pin" | shasum -a 256 -c -
src=mgba-0.10.5
if [ ! -s libmgba.a ] || [ ! -f "$src/include/mgba/core/core.h" ] || [ "${REBUILD:-0}" = 1 ]; then
tar -xzf mgba.tar.gz "$src"/CMakeLists.txt "$src"/LICENSE "$src"/include "$src"/src
# Supply version metadata without Git lookups or CMake.
sed -e 's/${GIT_REV}/-1/g' -e 's/${GIT_[A-Z_]*}/archive/g' \
    -e 's/${BINARY_NAME}/mgba/g' -e 's/${PROJECT_NAME}/mGBA/g' \
    -e 's/${VERSION_STRING}/0.10.5/g' "$src/src/core/version.c.in" > mgba-obj/version.c
abi="-I$src/include -DMINIMAL_CORE=1 -DDISABLE_THREADING -DM_CORE_GBA -DBUILD_STATIC"
flags="-std=c11 -O2 -DNDEBUG -D_DARWIN_C_SOURCE -DHAVE_LOCALTIME_R -DHAVE_STRDUP -DHAVE_STRNDUP -DHAVE_STRLCPY -DHAVE_LOCALE -DHAVE_XLOCALE -DHAVE_SNPRINTF_L -DHAVE_STRTOF_L"
# Match the source groups in mGBA's CMakeLists files, selecting only the GBA,
# memory/POSIX virtual files, built-in audio dependencies and software video.
objects=
for f in mgba-obj/version.c "$src"/src/arm/*.c "$src"/src/core/*.c \
    "$src"/src/gb/audio.c "$src"/src/gba/*.c "$src"/src/gba/cart/*.c \
    "$src"/src/gba/cheats/*.c "$src"/src/gba/renderers/*.c \
    "$src"/src/gba/sio/gbp.c "$src"/src/gba/sio/joybus.c \
    "$src"/src/util/*.c "$src"/src/util/vfs/vfs-mem.c "$src"/src/util/vfs/vfs-fifo.c \
    "$src"/src/util/vfs/vfs-fd.c "$src"/src/util/vfs/vfs-dirent.c \
    "$src"/src/platform/posix/memory.c "$src"/src/third-party/inih/ini.c \
    "$src"/src/third-party/blip_buf/blip_buf.c
do
    case "$f" in */core/scripting.c|*/util/gui.c|*/util/memory.c) continue;; esac
    obj=mgba-obj/$(printf '%s' "$f" | tr '/' '_').o
    objects="$objects $obj"
    if [ ! -f "$obj" ] || [ "$f" -nt "$obj" ] || [ ../tools/mgba.sh -nt "$obj" ]; then
        clang $abi $flags -I"$src/src" -c "$f" -o "$obj"
        sleep 0.10
    fi
done
ar rcs libmgba.a $objects
fi
abi="-I$src/include -DMINIMAL_CORE=1 -DDISABLE_THREADING -DM_CORE_GBA -DBUILD_STATIC"
cat > mgba-obj/link.c <<'END'
#include <mgba/core/core.h>
int main(void) {
    if (mCoreFind("mgba-0.10.5/LICENSE")) return 1;
    struct mCore *core = mCoreCreate(mPLATFORM_GBA);
    if (!core || !core->init(core)) return 2;
    mCoreInitConfig(core, NULL);
    core->deinit(core);
    return 0;
}
END
clang $abi mgba-obj/link.c libmgba.a -framework CoreFoundation -o mgba-obj/link
./mgba-obj/link
echo 'PASS mGBA 0.10.5 GBA-only link and initialization'
