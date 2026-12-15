#!/bin/sh
# tests/compare.sh - play every game in tests/games with ROGUET.EXE under
# DOSBox-X and with the two host builds, and compare (tests/README.md):
#
#   - ROGUET.EXE on DOS against rogue-port, the same patched sources
#     built for 32-bit Linux: every screen before every key, the output,
#     the exit status, and the save and score files, byte for byte. So the
#     16-bit build plays exactly as a 32-bit one. Of the score files,
#     only the entries games reached: the rest hold random filler, which
#     a 16-bit int keeps differently (tests/host/scores.c).
#   Every play is in the Unix presentation (--presentation=unix), but
#   where a game says otherwise (its presentation line).
#   - rogue-port against rogue-upstream, Rogue 5.4.4 unpatched but for
#     its save file's name (the Makefile): the same, but for the 80-byte
#     record of the screen's size in the save file, whose unused bytes
#     upstream leaves as the stack had them (patches/0004-save-record.patch).
#     So the patches change nothing else.
#
#   tests/compare.sh ROGUET.EXE ROGUE-PORT ROGUE-UPSTREAM [GAME...]
#
# Standard input is NUL (/dev/null): after the tombstone, death() reads
# the Enter it waits for with fgets(stdin), not the keyboard.
#
# GAME is a name in tests/games (walk, save, ...); the default is all of
# them. MACHINE sets DOSBox-X's machine (default cga), MEMKB the
# machine's memory in KB (default 640), DOSBOX the program
# (default dosbox-x). The work is in build/run/compare (WORK); KEEP=1
# keeps it after a pass. Prints the memory and stack each DOS game used.
set -u

top=$(cd "$(dirname "$0")/.." && pwd)
abs() { (cd "$(dirname "$1")" && echo "$(pwd)/$(basename "$1")"); }
roguet=$(abs "$1") port=$(abs "$2") upstream=$(abs "$3")
scores=$(dirname "$port")/scores
shift 3
DOSBOX=${DOSBOX:-dosbox-x}
MACHINE=${MACHINE:-cga}
work=${WORK:-$top/build/run/compare}
games=${*:-$(cd "$top/tests/games" && ls *.game | sed 's/\.game$//')}

command -v "$DOSBOX" >/dev/null || { echo "$DOSBOX not found" >&2; exit 2; }
for f in "$roguet" "$port" "$upstream" "$scores"; do
  [ -f "$f" ] || { echo "$f not found" >&2; exit 2; }
done

rm -rf "$work"
mkdir -p "$work/dos" "$work/port" "$work/upstream"

# The host builds show a monochrome screen as an MDA or Hercules does
# (src/present.c, tests/host/hostplat.c).
case $MACHINE in
  mda|hercules) mono=ROGUE16_MONO=1 ;;
  *) mono= ;;
esac

# DOS records an exit status with ERRORLEVEL, which tests "at least".
{
  printf '@echo off\r\n'
  for n in 99 98 97 3 2 1; do
    printf 'if errorlevel %s goto e%s\r\n' $n $n
  done
  printf 'echo 0 >R%%1.TXT\r\ngoto end\r\n'
  for n in 99 98 97 3 2 1; do
    printf ':e%s\r\necho %s >R%%1.TXT\r\ngoto end\r\n' $n $n
  done
  printf ':end\r\n'
} > "$work/RC.BAT"

# Each game: a directory in each build's tree with its keys, which is C:\
# on DOS, with ROGUET.EXE and GAME.BAT, its steps. The host builds play
# their steps now, with C:\ for their home directory too (mdhost.c).
for game in $games; do
  spec=$top/tests/games/$game.game
  [ -f "$spec" ] || { echo "no game $game" >&2; exit 2; }
  time=0 pid=0 i=0 envs='' builds='port upstream' pres=--presentation=unix
  d=$work/dos/$game
  for b in dos port upstream; do mkdir -p "$work/$b/$game"; done
  cp "$roguet" "$d/ROGUET.EXE"
  cp "$work/RC.BAT" "$d/RC.BAT"
  printf '@echo off\r\nset ROGUEOPTS=name=Tester\r\n' > "$d/GAME.BAT"
  while read -r word rest; do
    case $word in
      ''|'#'*) continue ;;
      time) time=$rest
            printf 'set ROGUE16_TIME=%s\r\n' "$rest" >> "$d/GAME.BAT" ;;
      pid)  pid=$rest
            printf 'set ROGUE16_PID=%s\r\n' "$rest" >> "$d/GAME.BAT" ;;
      env)  # env NAME [VALUE]: set (or, with no value, unset) for the
            # plays that follow
            set -- $rest
            name=$1 value=${2:-}
            envs=$(printf '%s\n' $envs | grep -v "^$name=" | tr '\n' ' ')
            [ -n "$value" ] && envs="$envs $name=$value"
            printf 'set %s=%s\r\n' "$name" "$value" >> "$d/GAME.BAT" ;;
      expect) # expect STATUS [TEXT]: the last play's exit status, and
            # text its standard error (host) holds
            printf '%s\n' "$rest" > "$work/port/$game/X$i.TXT" ;;
      noupstream) # the game is not upstream's: compare DOS and port only
            builds=port
            : > "$work/port/$game/NOUPSTREAM" ;;
      presentation) # presentation dos|unix: for the plays that follow
            # (default unix); upstream has only unix, so dos is noupstream
            pres=--presentation=$rest
            if [ "$rest" != unix ]; then
              builds=port
              : > "$work/port/$game/NOUPSTREAM"
            fi ;;
      like) # like GAME: each play's save file, output and exit status are
            # GAME's, its screens too where both were in unix, and so is
            # the score file: a game the same but for its presentations
            echo "$rest" > "$work/dos/$game/LIKE" ;;
      play)
        i=$((i + 1))
        echo "$pres" > "$d/P$i.TXT"
        args='' keys=''
        for a in $rest; do
          case $a in *.keys) keys=$a ;; *) args="$args $a" ;; esac
        done
        for b in dos port upstream; do
          if [ -n "$keys" ]; then
            cp "$top/tests/games/$keys" "$work/$b/$game/K$i.TXT"
          else
            : > "$work/$b/$game/K$i.TXT"
          fi
        done
        printf 'set ROGUE16_KEYS=K%s.TXT\r\nset ROGUE16_LOG=L%s.TXT\r\n' $i $i \
          >> "$d/GAME.BAT"
        printf 'ROGUET %s%s <NUL >O%s.TXT\r\ncall RC %s\r\n' "$pres" "$args" $i $i >> "$d/GAME.BAT"
        printf 'if exist ROGUE.SAV copy ROGUE.SAV S%s.SAV >NUL\r\n' $i >> "$d/GAME.BAT"
        for b in $builds; do
          eval "exe=\$$b"
          # upstream's main has no --presentation: it is always unix
          if [ $b = port ]; then barg="$pres$args"; else barg=$args; fi
          (cd "$work/$b/$game" &&
            env ROGUE16_KEYS=K$i.TXT ROGUE16_LOG=L$i.TXT ROGUE16_TIME=$time \
            ROGUE16_PID=$pid ROGUE16_HOME='C:\' ROGUEOPTS=name=Tester TZ=UTC \
            $mono $envs "$exe" $barg < /dev/null > O$i.TXT 2> E$i.TXT
            echo $? > R$i.TXT
            for s in 'C:\ROGUE.SAV' 'C:\rogue.save'; do
              if [ -f "$s" ]; then cp "$s" S$i.SAV; fi
            done
            true)
        done ;;
      *) echo "$spec: unknown line: $word $rest" >&2; exit 2 ;;
    esac
  done < "$spec"
  SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout -s KILL 600 \
    "$DOSBOX" -defaultconf -silent -nogui -nomenu \
    -set "dosbox machine=$MACHINE" -set "cpu cputype=8086" \
    -set "cpu cycles=max" ${MEMKB:+-set "dosbox memsize=0" -set "dosbox memsizekb=$MEMKB"} \
    -c "mount c \"$d\"" -c "c:" -c "GAME.BAT" -c "exit" \
    > "$d/dosbox.log" 2>&1
done

pass=0 fail=0
ok()     { pass=$((pass + 1)); }
not_ok() { echo "FAIL: $*"; fail=$((fail + 1)); }

# A file as the comparison sees it: LF line ends, and the DOS log's
# memory line moved out. With UPSTREAM=1, a save file less its screen-size
# record, the 80 bytes after the version string (28 bytes).
norm() {
  if [ ! -f "$1" ]; then echo "(missing)"; return; fi
  case $1 in
    *.SAV) if [ "${UPSTREAM:-0}" = 1 ]; then
             head -c 28 "$1"; tail -c +109 "$1"
           else
             cat "$1"
           fi ;;
    *.SCR) cat "$1" ;;
    *) tr -d '\r' < "$1" | grep -av '^=== memory ' ;;
  esac
}

same() {
  what=$1 a=$2 b=$3
  norm "$a" > "$work/a"; norm "$b" > "$work/b"
  if cmp -s "$work/a" "$work/b"; then
    ok
  else
    not_ok "$what"
    diff "$work/a" "$work/b" | head -20 | sed 's/^/    /'
  fi
}

for game in $games; do
  d=$work/dos/$game p=$work/port/$game u=$work/upstream/$game
  up=1
  [ -f "$p/NOUPSTREAM" ] && up=0
  for k in "$p"/K*.TXT; do
    i=$(basename "$k" .TXT | cut -c2-)
    for f in L O R; do
      same "$game step $i: $f$i, DOS and port" "$d/$f$i.TXT" "$p/$f$i.TXT"
      [ $up = 1 ] &&
        same "$game step $i: $f$i, port and upstream" "$p/$f$i.TXT" "$u/$f$i.TXT"
    done
    if [ $up = 1 ]; then
      same "$game step $i: standard error, port and upstream" "$p/E$i.TXT" "$u/E$i.TXT"
    fi
    if [ -f "$p/S$i.SAV" ] || [ -f "$d/S$i.SAV" ]; then
      same "$game step $i: save file, DOS and port" "$d/S$i.SAV" "$p/S$i.SAV"
      [ $up = 1 ] && UPSTREAM=1 same "$game step $i: save file, port and upstream" \
        "$p/S$i.SAV" "$u/S$i.SAV"
    fi
    if [ -f "$p/X$i.TXT" ]; then
      read -r want text < "$p/X$i.TXT"
      got=$(cat "$p/R$i.TXT")
      if [ "$got" = "$want" ]; then ok
      else not_ok "$game step $i: status $got, not $want"; fi
      if [ -n "${text:-}" ]; then
        if grep -qF "$text" "$p/E$i.TXT"; then ok
        else not_ok "$game step $i: standard error lacks '$text': $(cat "$p/E$i.TXT")"; fi
      fi
    fi
    mem=
    [ -f "$d/L$i.TXT" ] && mem=$(tr -d '\r' < "$d/L$i.TXT" | grep -a '^=== memory ' | sed 's/^=== //')
    [ -n "$mem" ] && echo "$game step $i: $mem"
  done
  if [ -f "$d/LIKE" ]; then
    like=$(cat "$d/LIKE") l=$work/dos/$(cat "$d/LIKE")
    for k in "$d"/P*.TXT; do
      i=$(basename "$k" .TXT | cut -c2-)
      for f in O R; do
        same "$game step $i: $f$i, as $like's" "$d/$f$i.TXT" "$l/$f$i.TXT"
      done
      if [ -f "$d/S$i.SAV" ] || [ -f "$l/S$i.SAV" ]; then
        same "$game step $i: save file, as $like's" "$d/S$i.SAV" "$l/S$i.SAV"
      fi
      if [ "$(cat "$k")" = --presentation=unix ] &&
         [ "$(cat "$l/P$i.TXT" 2>/dev/null)" = --presentation=unix ]; then
        same "$game step $i: L$i, as $like's" "$d/L$i.TXT" "$l/L$i.TXT"
      fi
    done
  fi
  for f in "$d/ROGUE.SCR" "$p/C:\\ROGUE.SCR"; do
    if [ -f "$f" ]; then "$scores" "$f"; else echo "(missing)"; fi > "$f.txt"
  done
  same "$game: score file's entries, DOS and port" "$d/ROGUE.SCR.txt" \
    "$p/C:\\ROGUE.SCR.txt"
  [ -f "$d/LIKE" ] && same "$game: score file, as $like's" "$d/ROGUE.SCR" \
    "$work/dos/$like/ROGUE.SCR"
  [ $up = 1 ] && same "$game: score file, port and upstream" "$p/C:\\ROGUE.SCR" "$u/ROGUE.SCR"
done

echo "compare ($MACHINE): $pass passed, $fail failed"
if [ "$fail" -ne 0 ] || [ "${KEEP:-0}" = 1 ]; then
  echo "work directory: $work"
else
  rm -rf "$work"
fi
[ "$fail" -eq 0 ]
