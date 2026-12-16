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
# scores.
#
# Then, on a CGA PC, it plays the package as GR-DOS installs it
# (C:\GAMES, its docs/games.md), through its launcher, ROGUE.BAT, from
# C:\GAMES, with GRSAVE=D:\SAVES, D: another drive, and a copy of the
# games directory in D:\OLD\GAMES. It checks each run's status and the
# directory it leaves:
#
#    1. a new game, quit
#    2. S, y: saved in D:\SAVES\ROGUE16\ROGUE.SAV, both directories made
#    3. ROGUE -r from D:\OLD\GAMES: restored from there, and deleted
#    4. S, y from D:\OLD\GAMES; 5. ROGUE -r from C:\GAMES restores it
#    6. ROGUE -s
#    7. S, n, MINE.SAV: a bare name, saved in D:\SAVES\ROGUE16;
#    8. ROGUE MINE.SAV restores it from there
#    9. S, n, .\X.SAV: a relative name, saved in C:\GAMES, the current
#       directory; 10. ROGUE .\X.SAV restores it
#   11. ROGUEOPTS=file=OPT.SAV, S, y: in D:\SAVES\ROGUE16 too
#   12. ROGUE --presentation=bad and 13. ROGUE NOSUCH.SAV: status 1
#   14. the longest GRSAVE that fits, with an 8.3 name: saved there;
#   15. a name one longer: refused, and the game goes on
#   16-21. GRSAVE set but of no use: too long, no such drive, a
#       write-protected one, a file in the way of SAVES or of ROGUE16, a
#       directory above it missing: status 1, a message, nothing written
#   22. ROGUE from C:\WORK, with no ROGUE16 there: it says so
#
# and that the score file went in D:\SAVES\ROGUE16, and that nothing in
# either games directory changed. A game that waits for a key the test
# did not give is stopped after a time (TIMEOUT: 120 s, and 300 s for
# the play through the launcher) and fails.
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

launcher() {  # launcher NAME MACHINE: GRSAVE, through ROGUE.BAT
  name=$1 machine=$2
  d=$work/$name
  rm -rf "$d"
  mkdir -p "$d/GAMES" "$d/WORK" "$d/D/OLD/GAMES" "$d/E" \
    "$d/D/AAAAAAAA/BBBBBBBB/CCCCCCCC/DDDDDDDD/EEEEEEEE/FFFFFFFF" \
    "$d/D/BLOCK1" "$d/D/BLOCK2/SAVES"
  : > "$d/D/BLOCK1/SAVES"
  : > "$d/D/BLOCK2/SAVES/ROGUE16"
  unzip -q "$zip" -d "$d/GAMES"
  unzip -q "$zip" -d "$d/D/OLD/GAMES"
  tree() { (cd "$1" && find . -type f | sort | xargs sha256sum); }
  tree "$d/GAMES" > "$d/before"
  cp "$stuff" "$d/STUFF.EXE"
  # CK N: run N's status in RN.TXT, and the directory it left in WN.TXT.
  # A run whose output is checked runs ROGUE16\ROGUE.EXE itself: a batch
  # file's output cannot be redirected, and DOSBox-X's COMMAND /C does
  # not pass on the status. Runs 12 and 13 check that ROGUE.BAT does.
  sed 's/$/\r/' > "$d/CK.BAT" <<'EOF'
@echo off
if errorlevel 1 goto e1
echo 0 >C:\R%1.TXT
goto w
:e1
echo 1 >C:\R%1.TXT
:w
cd >C:\W%1.TXT
EOF
  sed 's/$/\r/' > "$d/T.BAT" <<'EOF'
@echo off
set ROGUEOPTS=name=Tester
set GRSAVE=D:\SAVES
cd \GAMES
C:\STUFF -c i_Qy^M
call ROGUE
call C:\CK 1
C:\STUFF -c Sy
call ROGUE
call C:\CK 2
if exist D:\SAVES\ROGUE16\ROGUE.SAV echo yes >C:\K2.TXT
D:
cd \OLD\GAMES
C:\STUFF -c Qy^M
call ROGUE -r
call C:\CK 3
if not exist D:\SAVES\ROGUE16\ROGUE.SAV echo yes >C:\K3.TXT
C:\STUFF -c Sy
call ROGUE
call C:\CK 4
if exist D:\SAVES\ROGUE16\ROGUE.SAV echo yes >C:\K4.TXT
C:
C:\STUFF -c Qy^M
ROGUE16\ROGUE.EXE -r >C:\O5.TXT
call C:\CK 5
if not exist D:\SAVES\ROGUE16\ROGUE.SAV echo yes >C:\K5.TXT
C:\STUFF -c
call ROGUE -s
call C:\CK 6
C:\STUFF -c SnMINE.SAV^M
call ROGUE
call C:\CK 7
if exist D:\SAVES\ROGUE16\MINE.SAV echo yes >C:\K7.TXT
C:\STUFF -c Qy^M
call ROGUE MINE.SAV
call C:\CK 8
if not exist D:\SAVES\ROGUE16\MINE.SAV echo yes >C:\K8.TXT
C:\STUFF -c Sn.\X.SAV^M
call ROGUE
call C:\CK 9
if exist C:\GAMES\X.SAV echo yes >C:\K9.TXT
C:\STUFF -c Qy^M
call ROGUE .\X.SAV
call C:\CK 10
if not exist C:\GAMES\X.SAV echo yes >C:\K10.TXT
set ROGUEOPTS=name=Tester,file=OPT.SAV
C:\STUFF -c Sy
call ROGUE
call C:\CK 11
if exist D:\SAVES\ROGUE16\OPT.SAV echo yes >C:\K11.TXT
set ROGUEOPTS=name=Tester
C:\STUFF -c
call ROGUE --presentation=bad
call C:\CK 12
C:\STUFF -c
call ROGUE NOSUCH.SAV
call C:\CK 13
set GRSAVE=@L58@
set ROGUEOPTS=name=Tester,file=ABCDEFGH.SAV
C:\STUFF -c Sy
call ROGUE
call C:\CK 14
if exist @L58@\ROGUE16\ABCDEFGH.SAV echo yes >C:\K14.TXT
set ROGUEOPTS=name=Tester,file=ABCDEFGHI.SAV
C:\STUFF -c SyQy^M
call ROGUE
call C:\CK 15
if not exist @L58@\ROGUE16\ABCDEFGHI.SAV echo yes >C:\K15.TXT
set ROGUEOPTS=name=Tester
set GRSAVE=@L58@H
C:\STUFF -c Qy^M
ROGUE16\ROGUE.EXE >C:\O16.TXT
call C:\CK 16
set GRSAVE=Q:\SAVES
C:\STUFF -c Qy^M
ROGUE16\ROGUE.EXE >C:\O17.TXT
call C:\CK 17
set GRSAVE=E:\SAVES
C:\STUFF -c Qy^M
ROGUE16\ROGUE.EXE >C:\O18.TXT
call C:\CK 18
set GRSAVE=D:\BLOCK1\SAVES
C:\STUFF -c Qy^M
ROGUE16\ROGUE.EXE >C:\O19.TXT
call C:\CK 19
set GRSAVE=D:\BLOCK2\SAVES
C:\STUFF -c Qy^M
ROGUE16\ROGUE.EXE >C:\O20.TXT
call C:\CK 20
set GRSAVE=D:\NOPE\SAVES
C:\STUFF -c Qy^M
ROGUE16\ROGUE.EXE >C:\O21.TXT
call C:\CK 21
set GRSAVE=D:\SAVES
cd \WORK
C:\STUFF -c
COMMAND /C C:\GAMES\ROGUE >C:\O22.TXT
C:\STUFF -c
cd \
EOF
  L58='D:\AAAAAAAA\BBBBBBBB\CCCCCCCC\DDDDDDDD\EEEEEEEE\FFFFFFFF\G'
  sed -i 's/@L58@/'"$(printf '%s' "$L58" | sed 's/\\/\\\\/g')"'/g' "$d/T.BAT"
  SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout -s KILL "${TIMEOUT:-300}" \
    "$DOSBOX" -defaultconf -silent -nogui -nomenu \
    -set "dosbox machine=$machine" -set "cpu cputype=8086" \
    -set "cpu cycles=max" \
    -c "mount c \"$d\"" -c "mount d \"$d/D\"" -c "mount e \"$d/E\" -ro" \
    -c "c:" -c "T.BAT" -c "exit" > "$d/dosbox.log" 2>&1

  txt() { tr -d '\r' < "$d/$1.TXT" 2>/dev/null | sed 's/ *$//'; }
  for i in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21; do
    case $i in 12|13|16|17|18|19|20|21) want=1 ;; *) want=0 ;; esac
    rc=$(txt R$i)
    if [ "$rc" = $want ]; then ok; else not_ok "$name: run $i: status '$rc', not $want"; fi
  done
  for i in 1 2 6 7 8 9 10 11 12 13 14 15; do
    w=$(txt W$i)
    if [ "$w" = 'C:\GAMES' ]; then ok; else not_ok "$name: run $i left the directory '$w', not C:\\GAMES"; fi
  done
  for i in 3 4; do
    w=$(txt W$i)
    if [ "$w" = 'D:\OLD\GAMES' ]; then ok; else not_ok "$name: run $i left the directory '$w', not D:\\OLD\\GAMES"; fi
  done
  s='D:\SAVES\ROGUE16'
  for k in "2 S did not save $s\\ROGUE.SAV" \
    "3 ROGUE -r from D:\\OLD\\GAMES did not restore $s\\ROGUE.SAV" \
    "4 S from D:\\OLD\\GAMES did not save $s\\ROGUE.SAV" \
    "5 ROGUE -r from C:\\GAMES did not restore it" \
    "7 MINE.SAV was not saved in $s" "8 ROGUE MINE.SAV did not restore it" \
    "9 .\\X.SAV was not saved in C:\\GAMES" "10 ROGUE .\\X.SAV did not restore it" \
    "11 file=OPT.SAV was not saved in $s" \
    "14 ABCDEFGH.SAV was not saved in the longest GRSAVE's directory" \
    "15 ABCDEFGHI.SAV, too long a path, was saved"; do
    if [ -f "$d/K${k%% *}.TXT" ]; then ok; else not_ok "$name: run ${k%% *}: ${k#* }"; fi
  done
  if txt O5 | grep -q '^Top Ten Scores:' && ! txt O5 | grep -q 'Hello'; then ok
  else not_ok "$name: run 5: ROGUE -r did not restore the game"; fi
  for k in "16 too long" "17 cannot write in Q:\\SAVES\\ROGUE16" \
    "18 cannot write in E:\\SAVES\\ROGUE16" "19 cannot write in D:\\BLOCK1\\SAVES\\ROGUE16" \
    "20 cannot write in D:\\BLOCK2\\SAVES\\ROGUE16" "21 cannot write in D:\\NOPE\\SAVES\\ROGUE16"; do
    i=${k%% *} what=${k#* }
    if txt O$i | grep -qF "$what" && txt O$i | grep -q '^Set GRSAVE to a directory'; then ok
    else not_ok "$name: run $i: no message '$what': $(txt O$i | head -2 | tr '\n' ' ')"; fi
  done
  if [ -f "$d/D/SAVES/ROGUE16/ROGUE.SCR" ]; then ok
  else not_ok "$name: no ROGUE.SCR in $s"; fi
  if [ "$(tree "$d/GAMES")" = "$(cat "$d/before")" ]; then ok
  else not_ok "$name: C:\\GAMES changed: $(cd "$d/GAMES" && find . -type f | tr '\n' ' ')"; fi
  if [ "$(tree "$d/D/OLD/GAMES")" = "$(cat "$d/before")" ]; then ok
  else not_ok "$name: D:\\OLD\\GAMES changed"; fi
  extra=$(find "$d/WORK" "$d/E" "$d/D/NOPE" -mindepth 1 2>/dev/null)
  if [ -z "$extra" ]; then ok; else not_ok "$name: files written where GRSAVE could not be used: $extra"; fi
  if [ ! -s "$d/D/BLOCK1/SAVES" ] && [ ! -s "$d/D/BLOCK2/SAVES/ROGUE16" ]; then ok
  else not_ok "$name: a file in GRSAVE's way was written"; fi
  if txt O22 | grep -q '^ROGUE16.ROGUE.EXE not found'; then ok
  else not_ok "$name: run 22: ROGUE from C:\\WORK did not say ROGUE16 is missing"; fi
}

rm -rf "$work"
for m in $MACHINES; do run "$m" "$m"; done
run cga-256k cga 256
launcher cga-grsave cga

echo "test-dist: $pass passed, $fail failed"
if [ "$fail" -ne 0 ] || [ "${KEEP:-0}" = 1 ]; then
  echo "work directory: $work"
else
  rm -rf "$work"
fi
[ "$fail" -eq 0 ]
