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

That covers the issue's startup, movement, combat, inventory, levels,
save and restore, high scores and clean exit. 106 comparisons pass.

### Display adapters

`walk` and `save` are played again, and compared the same way, on
DOSBox-X's `mda`, `hercules`, `ega` and `vgaonly` machines (CGA above),
so the screen is read back from B000h in mode 7 and from B800h in mode 3
on each. All pass. On `mda` and `hercules` DOSBox-X starts in a mode 3
that has no memory at B800h; rogue16 sets mode 7 (`docs/DESIGN.md`).

### The release package (`make test-dist`)

`tests/check-dist` checks the zip: exactly `ROGUE16/ROGUE.EXE`,
`ROGUE.DOC`, `README.TXT` and `COPYING.TXT`; the EXE the one built; DOS
text; every license notice whole; the `.sha256`. The zip is built twice
and must be the same bytes. Then `tests/test-dist.sh` unzips it into
`C:\GAMES` and, from `C:\WORK`, runs `C:\GAMES\ROGUE16\ROGUE.EXE` itself,
unmodified, with keys in the BIOS buffer: a new game and quit; a new
game and save; `-r`, restore and quit; `-s`. It checks the exit status
of each, that `ROGUE.SCR` and `ROGUE.SAV` are made in
`C:\GAMES\ROGUE16` and nowhere else, that the restore deletes the save,
and what each printed; on `mda`, `hercules`, `cga`, `ega` and `vgaonly`,
and on a CGA PC of 256 KB. 78 checks pass.

### Memory

`docs/MEMORY.md`: every game passes on a PC of 256, 240 and 224 KB.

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

Record for each step: pass, fail (with what was seen), or not applicable.

### Results

| step | phaistos | julian | miles |
|---|---|---|---|
| 1–14 | not run | not run | not run |
