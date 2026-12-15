#!/bin/sh
# tests/unit.sh - the unit test of src/curses.c (tests/common/curstest.c):
# CURSTEST.EXE under DOSBox-X, with the pinned libkitchen16's vsnprintf,
# and the host build, with AddressSanitizer.
#
#   tests/unit.sh CURSTEST.EXE CURSTEST
#
# MACHINE and DOSBOX as for tests/compare.sh; the work is in
# build/run/unit (WORK).
set -u

top=$(cd "$(dirname "$0")/.." && pwd)
DOSBOX=${DOSBOX:-dosbox-x}
MACHINE=${MACHINE:-cga}
work=${WORK:-$top/build/run/unit}
rm -rf "$work" && mkdir -p "$work"
cp "$1" "$work/CURSTEST.EXE"

SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout -s KILL 300 \
  "$DOSBOX" -defaultconf -silent -nogui -nomenu \
  -set "dosbox machine=$MACHINE" -set "cpu cputype=8086" -set "cpu cycles=max" \
  -c "mount c \"$work\"" -c "c:" -c "CURSTEST >OUT.TXT" -c "exit" \
  > "$work/dosbox.log" 2>&1

rc=0
echo "DOS:"
if [ -f "$work/OUT.TXT" ]; then
  tr -d '\r' < "$work/OUT.TXT"
  tr -d '\r' < "$work/OUT.TXT" | grep -q '^curstest: [0-9]* passed, 0 failed$' || rc=1
else
  echo "no output"; rc=1
fi
echo "host:"
"$2" || rc=1
exit $rc
