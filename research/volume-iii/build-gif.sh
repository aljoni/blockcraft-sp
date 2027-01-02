#!/bin/sh
set -eu
cd "$(dirname "$0")"
# The reverse journey replays the three intervening poses in reverse.
# No in-between positions are computed. Each stored frame has its own palette.
tmp=$(mktemp -d)
trap 'for n in 0 1 2 3 4 5 6 7; do unlink "$tmp/$n.png"; done; rmdir "$tmp"' EXIT
i=0
for a in 15 10 0 -10 -15 -10 0 10; do
  cp "plates/$a.png" "$tmp/$i.png"
  i=$((i+1))
done
ffmpeg -nostdin -v error -y -framerate 4 -i "$tmp/%d.png" -filter_complex \
  '[0:v]split[a][b];[a]palettegen=stats_mode=single:reserve_transparent=0[p];[b][p]paletteuse=new=1:dither=sierra2_4a' \
  -map_metadata -1 -gifflags 0 -loop 0 orbit.gif
