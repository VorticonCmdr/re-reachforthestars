#!/bin/sh
# verify.sh -- recompile every module in manifest.txt with MSC 4.0 (MASM
# for .asm sources) and
# compare it byte for byte with the original RFTS.EXE image.
#   tools/verify.sh            all modules
#   tools/verify.sh sfx        one module (adds -v diff output)
set -e
HERE=$(cd "$(dirname "$0")/.." && pwd)
IMAGE=${IMAGE:-$HERE/../compiler/rfts.unpacked.bin}
fail=0
grep -v '^#' "$HERE/manifest.txt" | { while read -r mod addr desc; do
  [ -z "$mod" ] && continue
  [ $# -gt 0 ] && [ "$1" != "$mod" ] && continue
  if [ -f "$HERE/src/$mod.asm" ]; then "$HERE/tools/masm.sh" "$mod" >/dev/null
  else "$HERE/tools/mscc.sh" "$mod" >/dev/null; fi
  python3 -I "$HERE/tools/omf.py" verify "$IMAGE" "$HERE/build/$mod.obj" "$addr" ${1:+-v} || fail=1
done
exit $fail; }
