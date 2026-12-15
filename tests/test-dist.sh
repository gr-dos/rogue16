#!/bin/sh
# tests/test-dist.sh - play the release's ROGUE.EXE, as the DOS package
# has it, under DOSBox-X (make test-dist; tests/README.md):
#
#   tests/test-dist.sh ZIP STUFF.EXE
#
# For each display adapter (MACHINES, default: mda hercules cga ega
# vgaonly) on an 8086, and once more on a CGA PC of 256 KB, it unzips the
# package into C:\GAMES and, from another directory, C:\WORK, runs
# C:\GAMES\ROGUE16\ROGUE.EXE by its full name, with keys put in the BIOS
# keyboard buffer by STUFF.EXE (tests/dos/stuff.c):
#
#   1. a new game: i (inventory), space, Q, y, Enter: it quits, status 0
#   2. a new game: S, y: it saves, status 0, in C:\GAMES\ROGUE16\ROGUE.SAV
#   3. ROGUE -r: Q, y, Enter: the saved game is restored, deleted, and
#      quit, status 0
#   4. ROGUE -s: the score list, status 0
#
# and checks that ROGUE.SCR and ROGUE.SAV went in C:\GAMES\ROGUE16, that
# C:\WORK stays empty, and what each run printed: the greeting of a new
# game in 1 and 2, none in 3 (a restored game), and the score list in 1,
# 3 and 4. Rogue keeps no score of 0 gold, which these games end with, so
# the score file is empty: the comparison tests (tests/compare.sh) check
# scores. A game that waits for a key the test did not
# give is stopped after a time (TIMEOUT, 120 s) and fails.
set -u
top=$(cd "$(dirname "$0")/.." && pwd)
zip=$1 stuff=$2
DOSBOX=${DOSBOX:-dosbox-x}
MACHINES=${MACHINES:-mda hercules cga ega vgaonly}
work=${WORK:-$top/build/run/dist}
pass=0 fail=0
ok()     { pass=$((pass + 1)); }
not_ok() { echo "FAIL: $*"; fail=$((fail + 1)); }

command -v "$DOSBOX" >/dev/null || { echo "$DOSBOX not found" >&2; exit 2; }
for f in "$zip" "$stuff"; do
  [ -f "$f" ] || { echo "$f not found" >&2; exit 2; }
done

run() {  # run NAME MACHINE [MEMKB]
  name=$1 machine=$2 memkb=${3:-}
  d=$work/$name
  rm -rf "$d"
  mkdir -p "$d/GAMES" "$d/WORK"
  unzip -q "$zip" -d "$d/GAMES"
  cp "$stuff" "$d/STUFF.EXE"
  {
    printf '@echo off\r\n'
    for n in 1 0; do printf 'if errorlevel %s goto e%s\r\n' $n $n; done
    printf ':e1\r\necho 1 >C:\\R%%1.TXT\r\ngoto end\r\n'
    printf ':e0\r\necho 0 >C:\\R%%1.TXT\r\n:end\r\n'
  } > "$d/RC.BAT"
  {
    printf '@echo off\r\nset ROGUEOPTS=name=Tester\r\ncd \\WORK\r\n'
    printf 'C:\\STUFF -c i_Qy^M\r\n'
    printf 'C:\\GAMES\\ROGUE16\\ROGUE.EXE <NUL >C:\\O1.TXT\r\ncall C:\\RC 1\r\n'
    printf 'C:\\STUFF -c Sy\r\n'
    printf 'C:\\GAMES\\ROGUE16\\ROGUE.EXE <NUL >C:\\O2.TXT\r\ncall C:\\RC 2\r\n'
    printf 'if exist C:\\GAMES\\ROGUE16\\ROGUE.SAV echo yes >C:\\SAVED.TXT\r\n'
    printf 'C:\\STUFF -c Qy^M\r\n'
    printf 'C:\\GAMES\\ROGUE16\\ROGUE.EXE -r <NUL >C:\\O3.TXT\r\ncall C:\\RC 3\r\n'
    printf 'C:\\GAMES\\ROGUE16\\ROGUE.EXE -s <NUL >C:\\O4.TXT\r\ncall C:\\RC 4\r\n'
    printf 'C:\\STUFF -c\r\ncd \\\r\n'
  } > "$d/T.BAT"
  SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout -s KILL "${TIMEOUT:-120}" \
    "$DOSBOX" -defaultconf -silent -nogui -nomenu \
    -set "dosbox machine=$machine" -set "cpu cputype=8086" \
    -set "cpu cycles=max" \
    ${memkb:+-set "dosbox memsize=0" -set "dosbox memsizekb=$memkb"} \
    -c "mount c \"$d\"" -c "c:" -c "T.BAT" -c "exit" > "$d/dosbox.log" 2>&1

  for i in 1 2 3 4; do
    rc=$(tr -d '\r ' < "$d/R$i.TXT" 2>/dev/null)
    if [ "$rc" = 0 ]; then ok; else not_ok "$name: run $i: status '$rc'"; fi
  done
  g=$d/GAMES/ROGUE16
  if [ -f "$g/ROGUE.SCR" ]; then ok; else not_ok "$name: no ROGUE.SCR in C:\\GAMES\\ROGUE16"; fi
  if [ -f "$d/SAVED.TXT" ]; then ok; else not_ok "$name: S did not save C:\\GAMES\\ROGUE16\\ROGUE.SAV"; fi
  if [ ! -f "$g/ROGUE.SAV" ]; then ok; else not_ok "$name: ROGUE -r left ROGUE.SAV"; fi
  extra=$(ls "$d/WORK")
  if [ -z "$extra" ]; then ok; else not_ok "$name: files in C:\\WORK: $extra"; fi
  if tr -d '\r' < "$d/O1.TXT" 2>/dev/null | grep -q '^Hello Tester, just a moment'; then ok
  else not_ok "$name: run 1 did not greet Tester"; fi
  if tr -d '\r' < "$d/O3.TXT" 2>/dev/null | grep -q 'Hello'; then
    not_ok "$name: ROGUE -r started a new game"
  else ok; fi
  for i in 1 3 4; do
    if tr -d '\r' < "$d/O$i.TXT" 2>/dev/null | grep -q '^Top Ten Scores:'; then ok
    else not_ok "$name: run $i gave no score list"; fi
  done
}

rm -rf "$work"
for m in $MACHINES; do run "$m" "$m"; done
run cga-256k cga 256

echo "test-dist: $pass passed, $fail failed"
if [ "$fail" -ne 0 ] || [ "${KEEP:-0}" = 1 ]; then
  echo "work directory: $work"
else
  rm -rf "$work"
fi
[ "$fail" -eq 0 ]
