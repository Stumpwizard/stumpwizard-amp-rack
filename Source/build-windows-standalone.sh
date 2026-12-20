#!/usr/bin/env bash
set -euo pipefail
if [[ $# != 1 ]]; then echo "Usage: bash $0 OUTPUT_EXE" >&2; exit 2; fi
out=$(realpath -m -- "$1")
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"
zig=${ZIG:-zig}
[[ "$("$zig" version)" == 0.13.0 ]] || { echo "Use Zig 0.13.0" >&2; exit 1; }
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
rc_extra=()
cxx_extra=()
libs=()
if [[ -n "${STUMPWIZARD_ASIO_SDK:-}" ]]; then
  [[ -f "$STUMPWIZARD_ASIO_SDK/common/iasiodrv.h" ]] || { echo "Point STUMPWIZARD_ASIO_SDK to the SDK root" >&2; exit 2; }
  rc_extra=(/D STUMPWIZARD_ASIO)
  cxx_extra=(-DSTUMPWIZARD_ASIO "-I$STUMPWIZARD_ASIO_SDK/common")
  libs=(-ladvapi32)
fi
"$zig" rc /D STUMPWIZARD_STANDALONE "${rc_extra[@]}" /fo "$work/version.res" Resources.rc
"$zig" c++ -target x86_64-windows-gnu -march=x86_64 -std=c++17 -O2 \
  -DSTUMPWIZARD_STANDALONE -DUNICODE -D_UNICODE -Ithird_party "${cxx_extra[@]}" \
  -municode -Wl,--subsystem,windows -Wl,--stack,16777216 \
  Standalone.cpp Plugin.cpp "$work/version.res" \
  -luser32 -lgdi32 -lole32 -luuid -lavrt "${libs[@]}" -o "$work/app.exe"
# Check the linked image, including compiler/runtime code, for VEX/EVEX instructions.
${OBJDUMP:-objdump} -d -w "$work/app.exe" |
  awk '$1 ~ /^[[:xdigit:]]+:$/ && $2 ~ /^(62|c4|c5)$/ {print; bad=1} END {exit bad}'
${OBJDUMP:-objdump} -p "$work/app.exe" > "$work/headers"
grep -q '(Windows GUI)' "$work/headers"
install -m 755 "$work/app.exe" "$out"
