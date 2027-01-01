#!/bin/sh
set -eu
# The original is used only for an in-memory save round trip.
before=${1:-.local/original.gba}
test "$(shasum -a 256 "$before"|cut -d' ' -f1)" = "$(head -1 reports/v03/SHA256SUMS|cut -d' ' -f1)"
make -j1 TEST_REST_US=150 cinema build/capture build/checkpoint04 build/suite build/replay build/legacy
make -j1 TEST_REST_US=150 test optics mod-test script-test world-test
make -j1 TEST_REST_US=150 -f tests/restore04.mk restore04
make -j1 TEST_REST_US=150 -f tests/lens04.mk lens04
# Use final two-MiB ROM, including boot menu and entire bank.
build/suite metrics OpenSP-Cinema.gba
build/suite save OpenSP-Cinema.gba
build/suite cancel OpenSP-Cinema.gba
build/suite 1
build/suite 2
build/replay OpenSP-Cinema.gba reports/World.events
build/legacy "$before" OpenSP-Cinema.gba
build/checkpoint04
python3 -IB tests/reel04.py
python3 -IB tests/determinism04.py
echo 'PASS integrated production qualification'
python3 -IB tests/diffstate04.py
