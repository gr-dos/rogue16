#!/bin/sh
# tests/present.sh - the presentations on each display adapter
# (docs/PRESENTATION.md): ROGUET.EXE plays the walk game's first keys
# with no option, which must be the DOS presentation, and with
# --presentation=unix, and the screens it logs (as video memory held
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
#   tests/present.sh ROGUET.EXE
#
# DOSBOX, WORK and KEEP as for tests/compare.sh.
set -u

top=$(cd "$(dirname "$0")/.." && pwd)
DOSBOX=${DOSBOX:-dosbox-x}
work=${WORK:-$top/build/run/present}
roguet=$1
rm -rf "$work" && mkdir -p "$work"
LC_ALL=C
export LC_ALL

pass=0 fail=0
ok()     { pass=$((pass + 1)); }
not_ok() { echo "FAIL: $*"; fail=$((fail + 1)); }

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
for machine in cga ega vgaonly mda hercules; do
  d=$work/$machine
  mkdir -p "$d"
  cp "$roguet" "$d/ROGUET.EXE"
  cp "$work/KEYS.TXT" "$d/KEYS.TXT"
  {
    printf '@echo off\r\nset ROGUEOPTS=name=Tester\r\nset ROGUE16_KEYS=KEYS.TXT\r\n'
    printf 'set ROGUE16_TIME=1782940000\r\nset ROGUE16_PID=100\r\n'
    printf 'set ROGUE16_LOG=LDOS.TXT\r\nROGUET <NUL >ODOS.TXT\r\n'
    printf 'set ROGUE16_LOG=LUNIX.TXT\r\nROGUET --presentation=unix <NUL >OUNIX.TXT\r\n'
  } > "$d/GAME.BAT"
  SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout -s KILL 300 \
    "$DOSBOX" -defaultconf -silent -nogui -nomenu \
    -set "dosbox machine=$machine" -set "cpu cputype=8086" -set "cpu cycles=max" \
    -c "mount c \"$d\"" -c "c:" -c "GAME.BAT" -c "exit" > "$d/dosbox.log" 2>&1
  case $machine in mda|hercules) want=mono ;; *) want=colour ;; esac
  for p in DOS:$want UNIX:unix; do
    log=$d/L${p%%:*}.TXT
    if [ ! -f "$log" ]; then
      not_ok "$machine ${p#*:}: no log"
      continue
    fi
    out=$(check "$log" "${p#*:}")
    if [ -z "$out" ]; then
      ok
      echo "ok: $machine ${p#*:}"
    else
      echo "$out" | while read -r l; do echo "FAIL: $machine ${p#*:}: $l"; done
      fail=$((fail + 1))
    fi
  done
done
echo "present: $pass passed, $fail failed"
if [ "$fail" -ne 0 ] || [ "${KEEP:-0}" = 1 ]; then
  echo "work directory: $work"
else
  rm -rf "$work"
fi
[ "$fail" -eq 0 ]
