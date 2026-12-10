#!/bin/sh
# masm.sh -- assemble reconstruction sources with MASM under emu2.
#   tools/masm.sh asm                -> build/asm.obj (and build/asm.lst)
# MASM 5.1 by default; MASMVER=40 or 50 for the others in compiler/.
# /MX keeps the case of public and external names, as C needs.
# Other output folder (under reconstruction/): OUT=build/link tools/masm.sh asm
set -e
HERE=$(cd "$(dirname "$0")/.." && pwd)          # reconstruction/
ROOT=$(cd "$HERE/.." && pwd)
EMU2=${EMU2:-$ROOT/compiler/bin/emu2}
MASM=$ROOT/compiler/masm${MASMVER:-51}
OUT=${OUT:-build}
mkdir -p "$HERE/$OUT"
OUTD=$(echo "$OUT" | tr a-z/ A-Z\\\\)
for m in "$@"; do
  M=$(echo "$m" | tr a-z A-Z)
  rm -f "$HERE/$OUT/$m.obj" "$HERE/$OUT/$M.OBJ" "$HERE/$OUT/$m.lst" "$HERE/$OUT/$M.LST"
  EMU2_DRIVE_C="$MASM" EMU2_DRIVE_D="$HERE" EMU2_DEFAULT_DRIVE=D EMU2_CWD='\' \
    "$EMU2" "$MASM/MASM.EXE" /MX "D:\\SRC\\$M.ASM,D:\\$OUTD\\$M.OBJ,D:\\$OUTD\\$M.LST;" \
    -- 'PATH=C:\' 2>&1 | tr -d '\r' | grep -v -e '^Microsoft (R)' -e '^Copyright' -e '^$' \
    -e 'symbol space free' -e '^ *0 Warning Errors' -e '^ *0 Severe  Errors' || true
done
