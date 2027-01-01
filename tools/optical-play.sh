#!/bin/sh
# Run from the source root after building. A complete 128 spp run is opt-in.
set -eu
mkdir -p build/plates gallery/plates reports
export TMPDIR="$PWD/build/plates"
rom=${1:-OpenSP.gba}
quality=${2:-proof}
report=${3:-reports/Plates.txt}
case "$quality" in
    full|proof) ;;
    *) echo "Use full or proof for the second argument" >&2; exit 1 ;;
esac
clang -DOPENSP_TEST_REST_US="${TEST_REST_US:-2500}" -O2 -Isrc -I.local/mgba-0.10.5/include \
  -DMINIMAL_CORE=1 -DDISABLE_THREADING -DM_CORE_GBA -DBUILD_STATIC tests/optical_play.c \
  .local/libmgba.a -framework CoreFoundation -o build/plates/optical-play
shasum -a 256 "$rom" > "$report"
for group in plates "$quality"; do
    build/plates/optical-play "$rom" "$group" >> "$report"
done
if [ -n "${4:-}" ]; then
    shasum -a 256 "$4" >> "$report"
    build/plates/optical-play "$4" baseline >> "$report"
    cmp build/plates/colour.rgb build/plates/base-colour.rgb
    cmp build/plates/fine.rgb build/plates/base-fine.rgb
    echo "PASS byte-identical RGB24 captures for sunset Photo and Fine" >> "$report"
fi
python3 -IB tools/png.py $(awk '/^capture plates\//{print $2}' "$report")
clang -O2 -std=c11 -Ibuild -Isrc -Wall -Wextra -Werror -fsanitize=undefined,bounds \
  -fno-sanitize-recover=all tests/depth_compare.c src/tracer.c src/world.c -o build/plates/compare
build/plates/compare "$report" > build/plates/comparison.txt
python3 -IB tests/depth_metrics.py "$report" >> build/plates/comparison.txt
cat build/plates/comparison.txt >> "$report"
