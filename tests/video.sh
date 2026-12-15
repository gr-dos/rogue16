#!/bin/sh
# tests/video.sh - Rogue starts on the screen it finds and leaves it as
# it was (src/dosscr.c): for each adapter, each of several screens a user
# might start in (VIDEO.EXE, tests/dos/video.c, sets one) is set, its
# state recorded, ROGUET.EXE played to a quit, and the state recorded
# again. Where Rogue had to set a mode of its own (lines other than 25,
# 40 columns, graphics), all of the state must be back: mode, columns,
# lines, active page, and the cursor's shape and place. Where it kept
# the mode, all but the cursor's place, which is where Rogue left it.
#
#   tests/video.sh ROGUET.EXE VIDEO.EXE
#
# DOSBOX, WORK and KEEP as for tests/compare.sh.
set -u

top=$(cd "$(dirname "$0")/.." && pwd)
DOSBOX=${DOSBOX:-dosbox-x}
work=${WORK:-$top/build/run/video}
roguet=$1 video=$2
rm -rf "$work" && mkdir -p "$work"

# machine: the screens (MODE,ROWS,PAGE), each with "keep" if Rogue keeps
# the mode, "set" if it sets its own
cases='
vgaonly 3,50,0,set 3,43,0,set 3,28,0,set 3,50,1,set 3,25,2,keep 1,25,3,set 0,25,0,set 18,25,0,set
ega 3,43,0,set 3,43,1,set 3,25,1,keep 1,25,2,set 16,25,0,set
cga 3,25,3,keep 2,25,1,keep 1,25,3,set 4,25,0,set 6,25,0,set
mda 7,25,0,keep
hercules 7,25,0,keep
'
pass=0 fail=0
printf '%s\n' 'Q y \r' > "$work/QUIT.TXT"
echo "$cases" | while read -r machine screens; do
  [ -n "$machine" ] || continue
  d=$work/$machine
  mkdir -p "$d"
  cp "$roguet" "$d/ROGUET.EXE"
  cp "$video" "$d/VIDEO.EXE"
  cp "$work/QUIT.TXT" "$d/QUIT.TXT"
  {
    printf '@echo off\r\nset ROGUEOPTS=name=Tester\r\nset ROGUE16_KEYS=QUIT.TXT\r\n'
    i=0
    for s in $screens; do
      i=$((i + 1))
      set -- $(echo "$s" | tr ',' ' ')
      printf 'VIDEO set %s %s %s\r\nVIDEO info >B%s.TXT\r\n' $1 $2 $3 $i
      printf 'set ROGUE16_LOG=L%s.TXT\r\nROGUET <NUL >O%s.TXT\r\n' $i $i
      printf 'VIDEO info >A%s.TXT\r\n' $i
    done
  } > "$d/GAME.BAT"
  SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout -s KILL 300 \
    "$DOSBOX" -defaultconf -silent -nogui -nomenu \
    -set "dosbox machine=$machine" -set "cpu cputype=8086" -set "cpu cycles=max" \
    -c "mount c \"$d\"" -c "c:" -c "GAME.BAT" -c "exit" > "$d/dosbox.log" 2>&1
  i=0
  for s in $screens; do
    i=$((i + 1))
    set -- $(echo "$s" | tr ',' ' ')
    b=$(tr -d '\r' < "$d/B$i.TXT" 2>/dev/null) a=$(tr -d '\r' < "$d/A$i.TXT" 2>/dev/null)
    # what VIDEO set: in a graphics mode (above 3, but 7), the BIOS's
    # lines are the mode's own
    if [ "$1" -le 3 ] || [ "$1" = 7 ]; then
      want="mode $1 cols $( [ "$1" -le 1 ] && echo 40 || echo 80 ) rows $2 page $3 "
    else
      want="mode $1 cols "
    fi
    if [ $4 = keep ]; then b=${b% at *} a=${a% at *}; fi
    if [ -z "$b" ] || [ "${b#"$want"}" = "$b" ] ||
       [ "${b#* page $3 }" = "$b" ]; then
      echo "FAIL: $machine $s: VIDEO did not set it: '$b'"
      echo x >> "$work/failed"
    elif [ "$a" != "$b" ]; then
      echo "FAIL: $machine $s: before '$b', after '$a'"
      echo x >> "$work/failed"
    elif ! tr -d '\r' < "$d/L$i.TXT" 2>/dev/null | grep -q "^=== .*'Q'"; then
      echo "FAIL: $machine $s: Rogue did not play"
      echo x >> "$work/failed"
    else
      echo "ok: $machine $s: $a"
      echo x >> "$work/passed"
    fi
  done
done
pass=$(cat "$work/passed" 2>/dev/null | wc -l)
fail=$(cat "$work/failed" 2>/dev/null | wc -l)
echo "video: $pass passed, $fail failed"
if [ "$fail" -ne 0 ] || [ "${KEEP:-0}" = 1 ]; then
  echo "work directory: $work"
else
  rm -rf "$work"
fi
[ "$fail" -eq 0 ]
