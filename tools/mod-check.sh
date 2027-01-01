#!/bin/sh
# Run via make mod-check. All save images are memory-backed.
set -eu
mkdir -p reports gallery
python3 -IB tests/mod_fixtures.py
peer=${ALPHA_ROM:-.local/preserved/OpenSP.gba}
if [ -f "$peer" ]; then
    expected=$(awk '$2=="OpenSP.gba"{print $1}' reports/alpha/Release.sha256)
    actual=$(shasum -a 256 "$peer" | awk '{print $1}')
    test "$expected" = "$actual" || { echo "Unrecognised alpha ROM" >&2; exit 1; }
    printf 'Licensed alpha SHA-256 %s\n' "$actual" >reports/ModSave.txt
elif [ -n "${ALPHA_ROM:-}" ]; then
    echo "Missing alpha ROM" >&2; exit 1
else
    peer=build/empty.gba
    echo "Local alpha unavailable. Comparing packed and empty loader builds only." >reports/ModSave.txt
fi
build/mod-play save "$peer" >>reports/ModSave.txt
build/mod-play speed >reports/Miami.txt
build/mod-play control >reports/Control.txt
build/mod-play >reports/ModBanks.txt
build/mod-play pair >reports/ModPairs.txt
python3 -IB tools/png.py mods-rejected mods-mixed mods-ink mods-camp mods-preview mods-sky mods-sky-stock mods-original
for variant in original miami; do
    python3 -IB tools/png.py "$variant-day" "$variant-dusk" "$variant-neon" "$variant-night" "$variant-river" "$variant-build" "$variant-photo"
done
cmp build/original-photo.rgb build/miami-photo.rgb
for scene in day dusk neon night river build; do
    if cmp -s "build/original-$scene.rgb" "build/miami-$scene.rgb"; then
        echo "No visual difference in $scene" >&2; exit 1
    fi
done
grep '^PASS' reports/Mod*.txt
