#!/bin/sh
set -eu
for q in "$@"; do
    case $q in 2|4) when=sunset;; *) when=;; esac
    build/suite "$q" $when > "reports/lens-$q.txt"
    python3 -IB tools/png.py compose$q develop$q finished$q stats$q
    if [ "$q" -gt 1 ]; then python3 -IB tools/png.py sample$q half$q; fi
done
python3 -IB tools/png.py settings
