#!/bin/sh
# link.sh -- build a whole RFTS.EXE from the reconstructed sources with
# MSC 4.0's LINK under emu2, into build/link/, and compare it with the
# original (tools/execmp.py); then EXEPACK it to build/link/RFTSP.EXE and
# compare that with game/RFTS.EXE byte for byte.
#
# win.c is compiled with /NT UTIL_TEXT so that it shares one
# code segment with the assembly part (frame 0F96 in the original), which is
# src/asm.asm, assembled with MASM 5.1 (tools/masm.sh). Without it,
# tools/asmblob.py makes a stand-in object from the original bytes. globals.c (tools/commons.py)
# must come last, and the objects get the link names of maps/linknames.txt.
set -e
HERE=$(cd "$(dirname "$0")/.." && pwd)
ROOT=$(cd "$HERE/.." && pwd)
EMU2=${EMU2:-$ROOT/compiler/bin/emu2}
MSC=$ROOT/compiler/msc40
B=$HERE/build/link
# link order = order of the code segments in the original image
MODS="main sysrep colony fleet newgame setup ai win asm sfx map prod combat report save globals"
mkdir -p "$B"
for m in $MODS; do
  case $m in
    asm) if [ -f "$HERE/src/asm.asm" ]; then OUT=build/link "$HERE/tools/masm.sh" asm | { grep -v "^ *[0-9]* *Bytes symbol space" || true; }
         else python3 -I "$HERE/tools/asmblob.py" "$B/asm.obj"; fi ;;
    win) OUT=build/link MSCFLAGS="/NT UTIL_TEXT" "$HERE/tools/mscc.sh" $m ;;
    *) OUT=build/link "$HERE/tools/mscc.sh" $m ;;
  esac
done | grep -v -e '^D:' -e "warning 63: function 'turn_end'" || true
# the uninitialised globals get their link names (tools/commons.py)
python3 -I "$HERE/tools/objren.py" "$HERE/maps/linknames.txt" $(for m in $MODS; do echo "$B/$m.obj"; done)
OBJS=$(echo $MODS | sed 's/ /+/g')
printf '%s\r\nRFTS.EXE\r\nRFTS.MAP /MAP\r\n;\r\n' "$OBJS" > "$B/RFTS.LNK"
rm -f "$B/RFTS.EXE"
( cd "$B" && EMU2_DRIVE_C="$MSC" EMU2_DRIVE_D="$B" EMU2_DEFAULT_DRIVE=D EMU2_CWD='\' \
    "$EMU2" "$MSC/LINK.EXE" @RFTS.LNK -- 'PATH=C:\' 'LIB=C:\LIB' 'TMP=D:\' 2>&1 | tr -d '\r' \
    | grep -v -e '^Microsoft (R)' -e '^Copyright' -e '^$' ) || true
[ -f "$B/RFTS.EXE" ] || { echo "link failed"; exit 1; }
python3 -I "$HERE/tools/execmp.py" "$B/RFTS.EXE" "$ROOT/game/RFTS.EXE" || true   # sizes differ by the padding EXEPACK drops
# compress as the original was, and compare the files
rm -f "$B/RFTSP.EXE"
( cd "$B" && EMU2_DRIVE_C="$MSC" EMU2_DRIVE_D="$B" EMU2_DEFAULT_DRIVE=D EMU2_CWD='\' \
    "$EMU2" "$MSC/EXEPACK.EXE" RFTS.EXE RFTSP.EXE -- 'PATH=C:\' >/dev/null 2>&1 ) || true
if cmp -s "$B/RFTSP.EXE" "$ROOT/game/RFTS.EXE"; then
  echo "IDENTICAL  build/link/RFTSP.EXE = game/RFTS.EXE ($(wc -c < "$B/RFTSP.EXE" | tr -d ' ') bytes)"
else
  echo "DIFFERENT  build/link/RFTSP.EXE: $(cmp -l "$B/RFTSP.EXE" "$ROOT/game/RFTS.EXE" | wc -l | tr -d ' ') bytes differ from game/RFTS.EXE"
  exit 1
fi
