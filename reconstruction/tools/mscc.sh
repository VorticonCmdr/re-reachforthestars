#!/bin/sh
# mscc.sh -- compile reconstruction sources with the original MSC 4.0 under emu2.
#   tools/mscc.sh sfx [map ...]      -> build/SFX.OBJ ...
# Base flags /AM /J (medium model, unsigned char) as SSG used.
# Extra CL flags: MSCFLAGS="/Ox" tools/mscc.sh sfx
# Other output folder (under reconstruction/): OUT=build/link tools/mscc.sh sfx
# Needs: compiler/msc40 (toolchain) and compiler/bin/emu2 (see README).
set -e
HERE=$(cd "$(dirname "$0")/.." && pwd)          # reconstruction/
ROOT=$(cd "$HERE/.." && pwd)
EMU2=${EMU2:-$ROOT/compiler/bin/emu2}
MSC=$ROOT/compiler/msc40
FLAGS=${MSCFLAGS:-}
OUT=${OUT:-build}
mkdir -p "$HERE/$OUT"
OUTD=$(echo "$OUT" | tr a-z/ A-Z\\\\)
for m in "$@"; do
  M=$(echo "$m" | tr a-z A-Z)
  rm -f "$HERE/$OUT/$m.obj" "$HERE/$OUT/$M.OBJ"
  EMU2_DRIVE_C="$MSC" EMU2_DRIVE_D="$HERE" EMU2_DEFAULT_DRIVE=D EMU2_CWD='\' \
    "$EMU2" "$MSC/CL.EXE" /AM /J /c $FLAGS /ID:\\INCLUDE "/FoD:\\$OUTD\\$M.OBJ" "D:\\SRC\\$M.C" \
    -- 'PATH=C:\' 'INCLUDE=C:\INCLUDE' 'TMP=D:\BUILD' 2>&1 | tr -d '\r' | grep -v -e '^Microsoft (R)' -e '^Copyright' -e '^$' || true
done
