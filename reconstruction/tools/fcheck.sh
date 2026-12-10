#!/bin/sh
# fcheck.sh MODULE [-v] -- compile and compare every function by name
# (address from maps/symbols.txt). Use while a module is in progress.
HERE=$(cd "$(dirname "$0")/.." && pwd)
MOD=$1
"$HERE/tools/mscc.sh" "$1" >/dev/null || exit 1
shift
python3 -I "$HERE/tools/omf.py" funcs "${IMAGE:-$HERE/../compiler/rfts.unpacked.bin}" "$HERE/build/$MOD.obj" "$HERE/maps/symbols.txt" "$@"
