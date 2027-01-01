#!/bin/sh
set -eu
mkdir -p build reports gallery media
make -s all build/play build/suite
make -s test optics >reports/Native.txt
python3 -IB tools/rom.py OpenSP.gba >reports/Cartridge.txt
grep -E '^ *[238]000000 .* \.(text|iwram|bss)$' build/opensp.map >> reports/Cartridge.txt
for test in metrics save cancel; do
  build/suite "$test" >reports/"$test".txt
done
python3 -IB tools/png.py standing waterside swim build verified recovery restored protected volatile
if [ ! -f milestones/01-Cube.gba ]; then
  echo "Standalone source export. The separate milestone comparisons need the full package."
  exit 0
fi
# Tagged early programs. No ROM mutation or patched execution.
build/play milestones/01-Cube.gba 0:63 cube 16:115 rotated >reports/Cube.txt
build/play milestones/02-Traversal.gba 0:270 valley 1:6 0:215 scalar 1:6 0:185 terrain 1:6 0:125 fine 1:6 0:125 rapid >reports/Bench.txt
python3 -IB tools/png.py cube rotated valley scalar terrain fine rapid
build/play milestones/03-Sandbox.gba 0:340 1:8 0:110 sandbox >reports/Sandbox.txt
python3 -IB tools/png.py sandbox
