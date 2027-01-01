#!/bin/sh
# Optional. The historical comparison needs the world-optics-0.3.0 tag.
# Isolate the change by rebuilding 0.3 with just the Cinema tracer.
# Run from the project root with the same local dependencies as make.
set -eu
mkdir -p build/lens04
d=$(mktemp -d build/lens04/bridge.XXXXXX)
git archive world-optics-0.3.0 Makefile mods src tools tests | tar -x -C "$d"
cp src/tracer.c "$d"/src/
cd "$d"
ln -s ../../../.local .local
make >rebuild.log 2>&1
mkdir -p build/plates gallery/plates
clang -DOPENSP_TEST_REST_US=0 -O2 -Isrc -I.local/mgba-0.10.5/include -DMINIMAL_CORE=1 -DDISABLE_THREADING -DM_CORE_GBA -DBUILD_STATIC tests/optical_play.c .local/libmgba.a -framework CoreFoundation -o optics
shasum -a 256 OpenSP.gba
./optics OpenSP.gba plates
# The old script held the D-pad for 240 refreshes to tilt the camera.
# Faster preview changes the resulting pitch. Aim for its original state
# explicitly, and compensate the two world-clock waits in the shorter route.
sed -e 's/tap(B);until(5,220);run(0,75);/tap(B);until(5,220);run(0,79);/' \
    -e 's/probe(37)<80/probe(37)<27/' \
    -e 's/run(UP,200);run(0,140)/run(UP,200);run(0,135)/' \
    -e 's/{allPlates();immersion();}/{immersion();}/' tests/optical_play.c > tests/under.c
clang -DOPENSP_TEST_REST_US=0 -O2 -Isrc -I.local/mgba-0.10.5/include -DMINIMAL_CORE=1 -DDISABLE_THREADING -DM_CORE_GBA -DBUILD_STATIC tests/under.c .local/libmgba.a -framework CoreFoundation -o under
./under OpenSP.gba plates >under.log
cat under.log
grep -q 'Lens Q8 263066 1424 265451 phase 27 yaw 48 pitch 27 at clock 14324' under.log
set_names='colour mono range inverse false normal material ao light forward smooth glow fine focus night day underwater water-range surface'
if [ "${1:-}" = full ]; then
   ./optics OpenSP.gba full
   set_names="$set_names plus"
fi
for f in $set_names; do
    python3 -IB tools/png.py "plates/$f"
    expected=$(awk -v file="$f.png" '$2==file {print $1}' ../../../tests/plates.sha256)
    test -n "$expected"
    printf '%s  %s\n' "$expected" "gallery/plates/$f.png" | shasum -a 256 -c -
    echo "PASS $f"
done
