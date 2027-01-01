#!/bin/sh
# Run from the target source root. Supports a second checkout at the 0.4 tag.
set -eu
case "${1-}" in
  --release|'') ;;
  *) echo 'Usage: sh tools/verify-source.sh [--release]' >&2; exit 2 ;;
esac
test "$#" -le 1
test -f cinema/ticks.bin && test -f tests/capture.c || {
    echo 'Run from the root of an OpenSP Cinema checkout.' >&2
    exit 2
}
driver=$(CDPATH= cd "$(dirname "$0")/.." && pwd)
unset TRACE CANCEL TAKE SNAPS FULL_LCD
clang --version
python3 --version
make -j1 TEST_REST_US=150 cinema build/capture build/replay build/suite
if [ "${1-}" = --release ]; then
    # Fail on a single byte of drift, including compiled ARM code.
    python3 -IB tools/validate.py
else
    # Host toolchains may change ARM instruction selection on hosted runners.
    python3 -IB tools/rom.py OpenSP-Cinema.gba
    shasum -a 256 OpenSP.gba OpenSP-Cinema.gba
    awk '$2 ~ /^build\/.*\.(ospk|oscn)$/ {print}' SHA256SUMS > build/content.sha256
    test "$(wc -l <build/content.sha256)" -eq 13
    shasum -a 256 -c build/content.sha256
fi
make -j1 test optics mod-test script-test world-test
make -j1 TEST_REST_US=150 -f tests/restore04.mk restore04
make -j1 TEST_REST_US=150 -f tests/lens04.mk lens04
build/suite save OpenSP-Cinema.gba
build/suite cancel OpenSP-Cinema.gba
build/replay OpenSP-Cinema.gba reports/World.events
python3 -IB tests/reel04.py
python3 -IB "$driver/tests/source_replay.py"
echo 'PASS OpenSP source verification'
