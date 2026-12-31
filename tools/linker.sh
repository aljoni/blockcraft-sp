#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p .local
cd .local
d=zig-macos-aarch64-0.13.0
if ! test -f zig.tar.xz; then
  curl -fsSL --limit-rate 768k --max-time 180 https://ziglang.org/download/0.13.0/$d.tar.xz -o zig.tar.xz
fi
echo '46fae219656545dfaf4dce12fb4e8685cec5b51d721beee9389ab4194d43394c  zig.tar.xz' | shasum -a 256 -c -
tar -xf zig.tar.xz "$d/zig" "$d/LICENSE"
"$d/zig" ld.lld --version
