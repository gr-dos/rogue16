#!/bin/sh
# tests/present.sh - the presentations on each display adapter
# (docs/PRESENTATION.md): ROGUET.EXE plays the walk game's first keys
# with no option, which must be the DOS presentation, and with
# --presentation=unix (on cga also --presentation unix, as ROGUE.BAT
# passes it on DOS: issue #10), and the screens it logs (as video memory held
# them, tests/README.md) are checked, byte and attribute:
#
#   DOS, colour (cga, ega, vgaonly): on the first screen the hero is
#     01h in yellow (0Eh), the floor FAh in light green (0Ah), the room's
#     top left corner C9h in brown (06h), and no @ is on the map; the
#     status line is Rogue's text, : and ( and all, in yellow; the
#     inventory on the next screen is Rogue's text, ] and ) and all.
#   DOS, monochrome (mda, hercules): the same bytes, all 07h (no
#     attribute line in the log, which only 07h and 70h leave out).
#   Unix, on each: @ on the map, no 01h anywhere, only 07h and 70h.
#   The cursor: in DOS, hidden on the map; in both, shown where a file
#     name is typed (S, n); in Unix, never hidden.
#
#   tests/present.sh ROGUET.EXE VIDEO.EXE
#
# DOSBOX, WORK and KEEP as for tests/compare.sh.
set -u

top=$(cd "$(dirname "$0")/.." && pwd)
DOSBOX=${DOSBOX:-dosbox-x}
work=${WORK:-$top/build/run/present}
roguet=$1 video=$2
rm -rf "$work" && mkdir -p "$work"
LC_ALL=C
export LC_ALL

# (the loop below is a pipeline's: it counts in files)
ok()     { echo x >> "$work/passed"; }

# check LOG WANT: the checks above on a log; WANT is colour, mono or unix.
# Prints a line for each failed check.
check() {
  tr -d '\r' < "$1" | awk -v want="$2" '
    function at(r, c) {         # the attribute of row r, column c (1-based)
      return (r in attr) ? substr(attr[r], 2 * c - 1, 2) : "07"
    }
    function find(s,    r, c) { # the first map cell holding s: row, col
      for (r = 1; r <= 22; r++)
        if ((c = index(line[r], s)) > 0) { fr = r; fc = c; return 1 }
      return 0
    }
    function expect(cond, what) { if (!cond) print what }
    function cell(s, what, a) { # a map cell holds s, with attribute a
      if (!find(s))
        print "no " what
      else if (at(fr, fc) != a)
        print what " is " at(fr, fc) ", not " a
    }
    /^=== / {
      n++; row = 0
      if (n == 1) firsthidden = / hidden$/
      if (/ hidden$/) anyhidden = 1
      prevhidden = / hidden$/
      next
    }
    row < 25 && /^[Ff]ile name:/ && !called { called = 1; callhidden = prevhidden }
    n == 1 && row < 25 { line[row++] = $0; next }
    n == 1 && /^attr / { attr[$2 + 0] = $3 }
    n == 2 && row < 25 { inv = inv $0 "\n"; row++ }
    /^attr / { anyattr = 1 }
    END {
      expect(called, "no file name prompt")
      expect(!callhidden, "the cursor is hidden at the file name prompt")
      if (want == "unix") {
        expect(!anyhidden, "the cursor is hidden")
        expect(find("@"), "no @ on the map")
        expect(!find("\001"), "a 01h on the map")
        expect(!anyattr, "an attribute other than 07h or 70h")
        exit
      }
      colour = want == "colour"
      expect(firsthidden, "the cursor is shown on the map")
      expect(!find("@"), "an @ on the map")
      cell("\001", "hero (01h)", colour ? "0E" : "07")
      cell("\372", "floor (FAh)", colour ? "0A" : "07")
      cell("\311", "top left corner (C9h)", colour ? "06" : "07")
      expect(line[23] ~ /^Level: 1 .*Str: 16\(16\)/, "the status line: " line[23])
      expect(at(23, 1) == (colour ? "0E" : "07"), "the status line is " at(23, 1))
      expect(inv ~ /ring mail \[protection 4\]/ && inv ~ /^a\) Some food/,
             "the inventory is not text")
      if (!colour)
        expect(!anyattr, "an attribute other than 07h or 70h")
    }'
}

# the inventory; save, not to ROGUE.SAV (S n), which asks for a file
# name, and Escape out of it; quit
printf 'i \\s\\e S n \\e Q y \\r\n' > "$work/KEYS.TXT"
# rows LOG WHICH: one screen of a log below its message line (lines 1
# to 24, with their standout and attribute lines): the screen before the
# S key (WHICH=S), or the first (WHICH=first)
rows() {
  tr -d '\r' < "$1" | awk -v which="$2" '
    /^=== / {
      n++; row = 0
      take = which == "first" ? n == 1 : index($0, " \047S\047 at ") > 0
      next
    }
    !take { next }
    row < 25 { if (row++ > 0) print; next }
    /^(standout|attr) / { if ($2 + 0 > 0) print }'
}

# verdict NAME OUTPUT: ok if OUTPUT is empty, else a FAIL line for each
# of its lines
verdict() {
  if [ -z "$2" ]; then
    ok
    echo "ok: $1"
  else
    echo "$2" | while read -r l; do echo "FAIL: $1: $l"; done
    echo x >> "$work/failed"
  fi
}

# cursor LOG WANT: a play started with the cursor hidden: shown at the
# save's File name prompt; on the first screen hidden (WANT=dos) or
# shown (WANT=unix). Prints a line for each failed check.
cursor() {
  tr -d '\r' < "$1" | awk -v want="$2" '
    /^=== / {
      n++
      h = / hidden$/
      if (n == 1) first = h
      prev = h
      next
    }
    /^[Ff]ile name:/ && !called { called = 1; callhidden = prev }
    END {
      if (!n) { print "no screens"; exit }
      if (want == "dos" && !first) print "the cursor is shown on the map"
      if (want == "unix" && first) print "the cursor is hidden on the map"
      if (!called) print "no file name prompt"
      else if (callhidden) print "the cursor is hidden at the file name prompt"
    }'
}

# Walk a step and save (S, y: to C:\ROGUE.SAV); restored, quit.
printf 'h j S y\n' > "$work/SAVE.TXT"
printf '\\e Q y \\r\n' > "$work/REST.TXT"
# a file name prompt (S, n), Escape, quit
printf 'S n \\e Q y \\r\n' > "$work/HIDE.TXT"
U=--presentation=unix

# machine: the plays besides the default and Unix ones: mono (also
# --monochrome, expected monochrome), bw (also mode 2, VIDEO.EXE),
# saves (the saves across the presentations), split (also
# --presentation unix, as two arguments, expected Unix)
cases='
cga mono bw saves split
ega mono saves
vgaonly mono saves
mcga mono
cga_mono mono
mda saves
hercules saves
'
echo "$cases" | while read -r machine extra; do
  [ -n "$machine" ] || continue
  d=$work/$machine
  mkdir -p "$d"
  cp "$roguet" "$d/ROGUET.EXE"
  cp "$video" "$d/VIDEO.EXE"
  cp "$work/KEYS.TXT" "$work/SAVE.TXT" "$work/REST.TXT" "$work/HIDE.TXT" "$d/"
  {
    printf '@echo off\r\nset ROGUEOPTS=name=Tester\r\nset ROGUE16_KEYS=KEYS.TXT\r\n'
    printf 'set ROGUE16_TIME=1782940000\r\nset ROGUE16_PID=100\r\n'
    printf 'set ROGUE16_LOG=LDOS.TXT\r\nROGUET <NUL >ODOS.TXT\r\n'
    printf 'set ROGUE16_LOG=LUNIX.TXT\r\nROGUET %s <NUL >OUNIX.TXT\r\n' $U
    # started with the cursor hidden: 2000h, and 0F00h (start past end)
    printf 'set ROGUE16_KEYS=HIDE.TXT\r\n'
    for h in 'HD:2000:' "HU:2000:$U" 'HF:0F00:'; do
      set -- $(echo "$h" | tr ':' ' ')
      printf 'VIDEO cursor %s\r\nVIDEO info >B%s.TXT\r\n' $2 $1
      printf 'set ROGUE16_LOG=L%s.TXT\r\nROGUET %s <NUL >NUL\r\n' $1 "${3:-}"
      printf 'VIDEO info >A%s.TXT\r\n' $1
    done
    # then the usual cursor again (the BIOS's: 14-line cells on mda and
    # hercules, 8 on the others)
    case $machine in mda|hercules) usual=0B0C ;; *) usual=0607 ;; esac
    printf 'VIDEO cursor %s\r\nset ROGUE16_KEYS=KEYS.TXT\r\n' $usual
    case " $extra " in *" mono "*)
      printf 'set ROGUE16_LOG=LMONO.TXT\r\nROGUET --monochrome <NUL >OMONO.TXT\r\n' ;;
    esac
    case " $extra " in *" saves "*)
      # saved in, restored in: dos dos, dos unix, unix dos, unix unix
      i=0
      for p in ':' ":$U" "$U:" "$U:$U"; do
        i=$((i + 1))
        printf 'set ROGUE16_KEYS=SAVE.TXT\r\nset ROGUE16_LOG=LS%s.TXT\r\n' $i
        printf 'ROGUET %s <NUL >NUL\r\n' "${p%%:*}"
        printf 'set ROGUE16_KEYS=REST.TXT\r\nset ROGUE16_LOG=LR%s.TXT\r\n' $i
        printf 'ROGUET %s -r <NUL >NUL\r\n' "${p#*:}"
      done ;;
    esac
    case " $extra " in *" split "*)
      printf 'set ROGUE16_KEYS=KEYS.TXT\r\nset ROGUE16_LOG=LSPLIT.TXT\r\nROGUET --presentation unix <NUL >OSPLIT.TXT\r\n' ;;
    esac
    case " $extra " in *" bw "*)
      printf 'set ROGUE16_KEYS=KEYS.TXT\r\nVIDEO set 2 25 0\r\n'
      printf 'set ROGUE16_LOG=LBW.TXT\r\nROGUET <NUL >OBW.TXT\r\n' ;;
    esac
  } > "$d/GAME.BAT"
  SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout -s KILL 300 \
    "$DOSBOX" -defaultconf -silent -nogui -nomenu \
    -set "dosbox machine=$machine" -set "cpu cputype=8086" -set "cpu cycles=max" \
    -c "mount c \"$d\"" -c "c:" -c "GAME.BAT" -c "exit" > "$d/dosbox.log" 2>&1
  # what can be detected: mda and hercules are monochrome; cga_mono, a
  # CGA's monochrome monitor, cannot be told from a colour one
  case $machine in mda|hercules) want=mono ;; *) want=colour ;; esac
  plays="DOS:$want UNIX:unix"
  case " $extra " in *" mono "*) plays="$plays MONO:mono" ;; esac
  case " $extra " in *" bw "*) plays="$plays BW:mono" ;; esac
  case " $extra " in *" split "*) plays="$plays SPLIT:unix" ;; esac
  for p in $plays; do
    log=$d/L${p%%:*}.TXT
    name="$machine ${p%%:*} (${p#*:})"
    if [ ! -f "$log" ]; then
      verdict "$name" "no log"
    else
      verdict "$name" "$(check "$log" "${p#*:}")"
    fi
  done
  for h in HD:dos HU:unix HF:dos; do
    k=${h%%:*}
    name="$machine started with the cursor hidden ($k, ${h#*:})"
    out=$(cursor "$d/L$k.TXT" "${h#*:}" 2>/dev/null)
    [ -f "$d/L$k.TXT" ] || out="no log"
    b=$(tr -d '\r' < "$d/B$k.TXT" 2>/dev/null) a=$(tr -d '\r' < "$d/A$k.TXT" 2>/dev/null)
    b=${b% at *} a=${a% at *}
    if [ -z "$b" ] || [ "$a" != "$b" ]; then
      out="${out:+$out
}the shape is not set back: before '$b', after '$a'"
    fi
    verdict "$name" "$out"
  done
  case " $extra " in *" saves "*)
    # each restored screen is its presentation's screen before the save
    # (as saved and restored in it: LS1 for dos, LS4 for unix)
    set -- 'dos dos 1 1' 'dos unix 2 4' 'unix dos 3 1' 'unix unix 4 4'
    for c in "$@"; do
      set -- $c
      name="$machine saved in $1, restored in $2"
      before=$(rows "$d/LS$4.TXT" S) after=$(rows "$d/LR$3.TXT" first)
      if [ -z "$before" ] || [ -z "$after" ]; then
        verdict "$name" "no screen (LS$4, LR$3)"
      elif [ "$before" != "$after" ]; then
        verdict "$name" "$(printf '%s\n' "$before" > "$d/a"
                           printf '%s\n' "$after" > "$d/b"
                           diff "$d/a" "$d/b" | head -6)"
      else
        verdict "$name" ""
      fi
    done ;;
  esac
done
pass=$(cat "$work/passed" 2>/dev/null | wc -l)
fail=$(cat "$work/failed" 2>/dev/null | wc -l)
echo "present: $pass passed, $fail failed"
if [ "$fail" -ne 0 ] || [ "${KEEP:-0}" = 1 ]; then
  echo "work directory: $work"
else
  rm -rf "$work"
fi
[ "$fail" -eq 0 ]
