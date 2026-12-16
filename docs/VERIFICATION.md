# Verification

What has been checked, and how. Emulator results and hardware results
are kept apart: everything under "Emulator" was run under DOSBox-X by
`make test` and `make test-dist`, in CI on every change; "Hardware" is a
plan, with a table to record what each machine does.

## Emulator (DOSBox-X 2026.01.02)

All runs use `cputype=8086` (so a 186, 286 or later instruction is an
illegal opcode) at full speed, with headless SDL.

### 8086 compatibility

- `scripts/check-8086` disassembles every rogue16 object linked into
  `ROGUE.EXE` (Rogue's modules and `src/`) and rejects any instruction or
  operand an 8086 does not have; libc16 and libkitchen16 are checked the
  same way by their own builds. It finds none (`make check-8086`).
- Every game below runs on DOSBox-X's 8086.

### Play: the comparison tests (`make test`)

`ROGUET.EXE` is `ROGUE.EXE`'s objects with a keyboard that reads a key
script and logs the screen, read back from video memory, before every
key (`tests/README.md`). Each game is played three ways and compared:
on DOS (CGA), by the same patched source built for 32-bit Linux, and by
upstream's unpatched source built for 32-bit Linux. They must agree on
every screen, cursor, standout cell, the output, the exit status, the
save file and the score file.

| game | covers | screens | result |
|---|---|---:|---|
| `walk` | start-up, inventory, a step and a run each way, the cursor keys and with Ctrl, search and rest with counts, the status commands, help, identify, discoveries, version, redraw, options, call, an unknown command, Ctrl-C, quit, the score list (`-s`) | 159 | identical |
| `descend` | down the stairs of each level to level 5 (`tests/tools/descend`), fighting what is in the way; quit with 45 gold, so the score is kept; the score list | 716 | identical, score files' entries too |
| `save` | play, save (`S`), restore (`-r`), play on, quit, the score list | 25 + 20 | identical, save files byte for byte |
| `monkey1`–`monkey4` | 3,000 random commands each (`tests/tools/monkey`): movement, fighting, picking up, eating, quaffing, reading, wielding, wearing, rings, throwing, zapping; each ends in death on level 1, the tombstone and the score list | 850 to 1,939 | identical |
| `seeds` | 30 seeds across 16- and 32-bit edges (0, 32,767 and 32,768, 65,535 and 65,536, 2^31 − 1, ...): the dungeon each digs, a look about, quit | 30 × 7 | identical |
| `bignum` | gold and experience past 32,767 and 65,535: the status line, a level gained from experience 40,001 (level 13), a save with 70,000 gold and 100,000 experience restored, quits with 32,767, 32,768, 65,535, 65,536, 1,000,000 and 100 gold, the score list in order | 10 plays | identical, save and score files too |
| `oom` | each of the 53 allocations of `walk` failed in turn (DOS and the port only: upstream does not check) | 54 plays | status 1 and "rogue: out of memory" each time; the screens up to it identical |
| `doswalk`, `dosmonkey` | `walk` and `monkey1` in the DOS presentation (DOS and the port only) | as `walk`, `monkey1` | identical, every byte and attribute |
| `dossave`, `unixsave` | `save`, saved in one presentation and restored in the other | 25 + 20 | identical to `save`: save file byte for byte, the screens after the restore, the scores |
| `options` | `--help`, `/?`, a bad `--presentation=`, one in capitals; the value as the next argument, good, bad and missing | 8 plays | the usage, status 1 and its message, the scores |

That covers the issue's startup, movement, combat, inventory, levels,
save and restore, high scores and clean exit, and both presentations.
Every game but those in the DOS presentation plays with
`--presentation=unix`. 750 comparisons pass.

### Saves that go wrong (`tests/badsave.sh`)

A good save cut short at 17 lengths; with its version changed or cut
off; with screen-size records unterminated, negative, 0, too big or junk;
and with numbers at and past the edges of a 16-bit `int` and `unsigned
int`, bad string lengths, out-of-range string and room indexes and
unknown daemons written into it: on DOS and on the host, each damaged one
fails to restore with status 1 and a message and is left byte for byte,
each good one restores and is deleted. A save over an old one, to a
floppy that fills part way, says so, leaves the old save byte for byte
and no file of its own, and the game goes on and is saved over a
read-only save on C: and restored; on the host, the same under `ulimit
-f`, and a save over a read-only one that works. 259 checks pass (the
patches before 0007 and 0008 fail 58 of them).

### The screen left behind (`tests/video.sh`)

Rogue started from 50, 43 and 28 lines, pages 1 to 3, 40 columns and
graphics modes on `vgaonly`, `ega`, `cga`, `mda` and `hercules`: the
mode, lines, page and cursor are as before after it quits. 20 cases
pass (the first version of `src/dosscr.c`, which set back only the mode
number, fails 14).

### Curses (`tests/unit.sh`)

`printw` up to and past its 511 characters; what wrote each cell; the
DOS presentation's byte and attribute for every map symbol, corner,
standout and text cell, in colour and monochrome, and the Unix one. On
DOS with libkitchen16's `vsnprintf` and on the host under
AddressSanitizer; the cursor hidden and shown; and `stdscr` saved and
restored as `state.c` does, painting the same in every combination of
presentations; and `src/savedir.c`, `GRSAVE`'s directory: spaces, a
trailing `\`, a drive, a drive's root, a root or no program directory,
the longest `GRSAVE` that fits and one more, and bare names. 62 checks
pass on each.

### The presentations (`tests/present.sh`)

On `cga`, `ega`, `vgaonly`, `mda` and `hercules`, with no option: the
DOS presentation, checked in the log read back from video memory (hero
01h, floor FAh, corner C9h in their colours, or all 07h in mode 7; the
status line and inventory unchanged text); with `--presentation=unix`,
ASCII in 07h and 70h only; the cursor hidden on the DOS map, shown at a
file-name prompt, and never hidden in Unix. Also `mcga`, and `cga_mono`
(colour, as a CGA cannot know its monitor); `--monochrome`, and mode 2,
monochrome; and a game saved and restored DOS to DOS, DOS to Unix, Unix
to DOS and Unix to Unix on five adapters, the restored screen the same
as before the save, byte and attribute; and Rogue started with the
cursor already hidden (2000h, 0F00h) on every machine, in both
presentations: the cursor shown at the file-name prompt, and the
hidden shape set back at the end; and on cga, `--presentation unix` as
two arguments, as `ROGUE.BAT` passes it on DOS (issue #10), must show
the Unix presentation. 62 checks pass. A VGA on a
monochrome monitor cannot be emulated: it is in the hardware checklist. The reference observations
of Epyx's game are in `docs/PRESENTATION.md`.

### Display adapters

`walk`, `save`, `doswalk` and `dossave` are played again, and compared
the same way, on DOSBox-X's `mda`, `hercules`, `ega` and `vgaonly`
machines (CGA above), so the screen is read back from B000h in mode 7
and from B800h in mode 3 on each, in both presentations, monochrome on
`mda` and `hercules`. All pass (69 comparisons on each). On `mda` and `hercules` DOSBox-X starts in a mode 3
that has no memory at B800h; rogue16 sets mode 7 (`docs/DESIGN.md`).

### The release package (`make test-dist`)

`tests/check-dist` checks the zip: exactly `ROGUE.BAT` and
`ROGUE16/ROGUE.EXE`, `ROGUE.DOC`, `README.TXT`, `COPYING.TXT` and
`ROGUE16.LIC`; the EXE the one built; DOS text; every license notice
whole, and `ROGUE16.LIC` the repository's `LICENSE`; the `.sha256`. The zip is built twice
and must be the same bytes. Then `tests/test-dist.sh` unzips it into
`C:\GAMES` and, from `C:\WORK`, runs `C:\GAMES\ROGUE16\ROGUE.EXE` itself,
unmodified, with keys in the BIOS buffer: a new game and quit; a new
game and save; `-r`, restore and quit; `-s`. It checks the exit status
of each, that `ROGUE.SCR` and `ROGUE.SAV` are made in
`C:\GAMES\ROGUE16` and nowhere else, that the restore deletes the save,
and what each printed; on `mda`, `hercules`, `cga`, `ega` and `vgaonly`,
and on a CGA PC of 256 KB. Then, on a CGA PC, it plays the package as
GR-DOS installs it: through `ROGUE.BAT` from `C:\GAMES`, with
`GRSAVE=D:\SAVES` on another, empty drive, and with a copy of the games
directory in `D:\OLD\GAMES`. Each run's status, and the directory it
leaves, are checked:

- a new game; a save, restored with `-r` from `D:\OLD\GAMES`; a save
  from there, restored from `C:\GAMES`; `-s`
- a bare name saved and restored (`ROGUE MINE.SAV`); a relative one
  (`.\X.SAV`), saved and restored in `C:\GAMES`; the `file` option's
  bare name
- status 1 through the launcher: `--presentation=bad`, and a save that
  is not there
- the longest `GRSAVE` that fits, with an 8.3 name (79 characters), and
  a name one longer, refused, with the game going on
- `GRSAVE` set but of no use, each ending with status 1, a message, and
  nothing written: too long; no such drive; a write-protected one; a file
  where `SAVES` or `ROGUE16` should be; a missing directory above it
- `ROGUE.BAT` run where there is no `ROGUE16`, which says so

The saves and the score file must be in `D:\SAVES\ROGUE16`, and both
games directories unchanged. 137 checks pass, with the runs on each
adapter above.

### Memory

`docs/MEMORY.md`: every game passes on a PC of 256, 240 and 224 KB,
and fails on 216 KB.

### On GR-DOS

Not yet run: GR-DOS is not booted by these tests. The plan, for the
release candidate, with GR-DOS's own `scripts/run-dosbox` (its
`docs/run-dosbox.md`): unzip the package into `C:\GAMES`, then from
`C:\` run `C:\GAMES\ROGUE16\ROGUE.EXE` and play the hardware checklist
below; record the result here.

## Hardware

Not run yet. To run on each machine, with the release zip copied to it:

| machine | CPU | display (to record) | DOS (to record) |
|---|---|---|---|
| phaistos | NEC V20 (8088 compatible, 8-bit bus) | | |
| julian | 80286 | | |
| miles | 80386 | | |

### Checklist

For each machine, from a directory other than the game's:

1. `MEM`: record the free conventional memory.
2. Unzip `rogue16-VERSION-dos.zip` into `C:\GAMES` (or copy `ROGUE16\`).
3. `C:\GAMES\ROGUE16\ROGUE.EXE`: the screen clears and the first level is
   drawn in 80 × 25 text, the status line on the bottom line.
4. Move with `hjklyubn`, the cursor keys, and Shift (`HJKL`) and Ctrl
   with the cursor keys to run. The keypad 5 rests.
5. Fight a monster; read the messages and `--More--`.
6. `i` inventory, then space; `?` and `*` help; `/` identify.
7. Find the stairs and go down `>` at least once.
8. A standout mark is visible (a potion of detect monsters, if found; or
   `^F` is not available, so record whether one was seen).
9. `S`, `y`: the game saves to `C:\GAMES\ROGUE16\ROGUE.SAV` and ends;
   the screen and cursor are as before.
10. `C:\GAMES\ROGUE16\ROGUE.EXE -r`: the same game, at the same place;
    `ROGUE.SAV` is gone.
11. Play to death or `Q`: the tombstone, or the quit message, then the
    score list. Pick up gold first, so the score is kept.
12. `C:\GAMES\ROGUE16\ROGUE.EXE -s`: the score is listed.
13. `!` then `EXIT`: back in the game, redrawn.
14. On phaistos: time the first level's drawing and a run across a room
    (subjective: acceptable or not). On a CGA, note any snow.
15. The presentations (`docs/PRESENTATION.md`, "On real hardware"):
    the default draws the DOS symbols, in colour on CGA, EGA and VGA
    and in grey, nothing underlined, on MDA and Hercules;
    `--presentation=unix` draws ASCII; a save made in one restores in
    the other; in DOS's, the cursor is seen only where text is typed.

Record for each step: pass, fail (with what was seen), or not applicable.

### Results

| step | phaistos | julian | miles |
|---|---|---|---|
| 1–15 | not run | not run | not run |
