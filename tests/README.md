# Tests

`make test` and `make test-dist` run everything here; CI runs both on
every pull request (`.github/workflows/ci.yml`), and the release
workflow before it publishes (`release.yml`). They need DOSBox-X, gcc
with `-m32` (`gcc-multilib`), `patch`, `zip`, Perl 5.36 or later, and
`dosfstools` and `mtools` (`tests/badsave.sh`'s floppy image).
`docs/VERIFICATION.md` says what they cover and what they found.

## The idea: one game, three builds

Rogue is deterministic once its random seed is fixed, and the seed comes
from the time and the process id. So each game is a fixed list of keys,
a time and a process id, played three ways:

| build | what | made from |
|---|---|---|
| `build/test/ROGUET.EXE` | DOS, under DOSBox-X's 8086 | the objects of `ROGUE.EXE`, but for the keyboard |
| `build/host/rogue-port` | 32-bit Linux | the same patched sources (`build/src`) and `src/` |
| `build/host/rogue-upstream` | 32-bit Linux | Rogue 5.4.4 unpatched (`vendor/rogue5.4.4`), but for the save file's name |

`tests/compare.sh` plays each game in `tests/games` with all three and
compares, byte for byte:

- **DOS against port:** the screen (every cell's byte and attribute),
  the cursor and the standout cells before every key, what the program printed, its exit status, each save
  file, and the score file's used entries. So the 16-bit build plays
  exactly as a 32-bit one: nothing in `int`'s size, the compiler, libc16
  or the DOS screen and keyboard changes the game.
- **port against upstream:** the same, the save files but for the
  80 bytes `patches/0004-save-record.patch` zeroes, and the score files
  whole. So rogue16's patches change nothing a player can see.

The two host builds share rogue16's curses (`src/curses.c`) and keys
(`src/mdkey.c`), so the comparison is of the game, not of two curses.

### The test builds' keyboards

- **DOS** (`tests/dos/feedkey.c`, in place of `src/doskey.c`): keys from
  the file `ROGUE16_KEYS` names; before each, the screen is read from
  video memory (B000h in mode 7, B800h otherwise, at the active page)
  and written to the log `ROGUE16_LOG` names. At the end of the keys it
  logs the last screen and exits with status 98. At exit it logs the
  most memory the program's DOS block held and the most stack used
  (the stack is filled with a pattern at the first key).
  `tests/dos/fixtime.c` replaces libc16's `time` and `getpid` with
  `ROGUE16_TIME` and `ROGUE16_PID`.
- **Host** (`tests/host/hostplat.c`, `mdhost.c`): the same, with the
  screen in memory, and `ROGUE16_HOME` for the directory DOS's build
  would use (the tests give `C:\`, so that the prompts read the same).
  With `ROGUE16_MONO` set, its screen is monochrome, as on an MDA or
  Hercules (`plat_colour`); `compare.sh` sets it on those machines.

A log has, for each key, a header (the key's number and label, and the
cursor, with ` hidden` after it when it is not shown), the 25 lines of characters, a line for each line with standout
(70h) cells, marking them with `^`, and, for each line with any other
attribute than 07h and 70h, its 80 attributes in hex (`attr 23
0E0E...`). So a Unix-presentation screen logs only characters and
standout, and a DOS-presentation one logs its bytes (CP437) and colours.

### Key scripts

`tests/common/keyscript.c` reads them. Spaces, tabs and newlines only
lay a script out; `#` starts a comment to the end of the line.

| write | for |
|---|---|
| a character | itself |
| `\s` `\r` `\e` `\t` `\b` | space, Enter, Escape, Tab, Backspace |
| `\\` `\^` `\#` `\{` | the character |
| `^X`, `^?` | Ctrl-X, Delete |
| `{left}` `{right}` `{up}` `{down}` `{home}` `{end}` `{pgup}` `{pgdn}` `{kp5}` | the PC's extended keys |
| `{cleft}` ... `{cpgdn}` | the same with Ctrl |

### Games

A game, `tests/games/NAME.game`, is lines of:

| line | means |
|---|---|
| `time T` | the time Rogue reads: its seed |
| `pid P` | the process id Rogue reads |
| `play [ARGS] [KEYS.keys]` | run Rogue with ARGS (`-r`, `-s`) and those keys (or none) |
| `env NAME [VALUE]` | set (or with no value, unset) a variable for the plays after it |
| `expect STATUS [TEXT]` | the last play's exit status, and text in its standard error (host) |
| `noupstream` | compare DOS and the port only: the game uses what upstream lacks |
| `presentation dos\|unix` | the presentation of the plays after it, passed to DOS and the port as `--presentation=`; the default is `unix`, and `dos` makes the game `noupstream` (upstream has only Unix's) |
| `like GAME` | each play's save file, output and exit status must be GAME's, its screens too where both played in Unix, and its score file: the same game in other presentations |

The steps of a game share a directory, so a save or a score carries on.
Standard input is empty (NUL, `/dev/null`): after the tombstone Rogue
reads its Enter with `fgets`.

| game | what |
|---|---|
| `walk` | the commands a player tries first, one by one |
| `save` | save, restore, play on |
| `descend` | to level 5 by the stairs (`tests/tools/descend` wrote the keys, from the host build's screens) |
| `monkey1`–`4` | 3,000 random commands each (`tests/tools/monkey SEED 3000`) |
| `seeds` | 30 seeds (time and process id), across 16- and 32-bit edges: the dungeon each digs |
| `bignum` | gold and experience past 32,767 and 65,535 (set by the test builds, `ROGUE16_PURSE` and `ROGUE16_EXP`, `tests/common/setstate.c`): the status line, levels from experience, save and restore, the score list's order |
| `oom` | each of the 53 allocations of `walk` made to fail in turn (`ROGUE16_FAILALLOC=N`, `src/alloc.c`'s test build): status 1 and "rogue: out of memory" every time |

The host builds' standard error is kept apart (`E1.TXT`, ...) and
compared between port and upstream.

### Options

    tests/compare.sh ROGUET.EXE ROGUE-PORT ROGUE-UPSTREAM [GAME...]

`MACHINE` sets DOSBox-X's machine (`cga`, `mda`, `hercules`, `ega`,
`vgaonly`); `MEMKB` the PC's memory in KB; `KEEP=1` keeps
`build/run/compare`, where every log is. `make test` plays every game on
a CGA; `walk`, `save`, `doswalk` and `dossave` on each other adapter;
and every game on a 256 KB PC.

| game | presentation |
|---|---|
| `doswalk`, `dosmonkey` | `walk` and `monkey1`'s keys in the DOS presentation: DOS's bytes and colours must be the host's |
| `dossave`, `unixsave` | `save`, saved in one presentation and restored in the other: `like save` |
| `options` | `--help`, `/?`, `--presentation=` with a bad value and in capitals; `--presentation VALUE`, good, bad and missing (issue #10) |

The test builds differ from `ROGUE.EXE` only in their keyboard, time and
process id, the state `ROGUE16_PURSE` and `ROGUE16_EXP` set, and an
allocator that fails when `ROGUE16_FAILALLOC` says; none of these is set
but in the games that use them.

## Saves that go wrong

`tests/badsave.sh ROGUET.EXE ROGUE-PORT` (in `make test`): a good save,
cut short at 17 lengths, with its version changed or without its NUL,
with screen-size records without a NUL, negative, 0, too big or junk,
and with numbers written into it: at the edges of a 16-bit `int` and
`unsigned int`, negative or huge string lengths, string and room indexes
out of range, unknown daemons (each of the save's numbers, and each
header record, is enciphered alone, with a key that does not depend on
the data, so the script can write any value). Each damaged one must fail
to restore with status 1, say why, and be left byte for byte; each good
one must restore and be deleted. Then a save that fails part way, over
an old save: on DOS, to a floppy image all but 12 KB full; on the host,
under `ulimit -f`. The game must say so, leave the old save byte for
byte and no file of its own, and go on; on DOS it is saved again over a
read-only save on C: and restored, and on the host over a read-only one
too.

## The screen Rogue leaves

`tests/video.sh ROGUET.EXE VIDEO.EXE` (in `make test`): on VGA, EGA,
CGA, MDA and Hercules machines, `VIDEO.EXE` (`tests/dos/video.c`) sets
a screen (43, 50 or 28 lines; pages 1 to 3; 40 columns; graphics
modes), Rogue plays to a quit, and the mode, lines, page and cursor must
be as before.

## Curses and the presentations

`tests/unit.sh CURSTEST.EXE CURSTEST` (in `make test`):
`tests/common/curstest.c` tests `src/curses.c`, `src/present.c` and
`src/savedir.c` (`GRSAVE`'s directory) on their own, on DOS with libkitchen16's `vsnprintf` and on the host under
AddressSanitizer: `printw` up to its 511 characters, and past them cut
off with `ERR`; what wrote each cell (`A_GLYPH`, `A_SCREEN`), which
`winch` leaves out; and the byte and attribute painted for each map
symbol, corner, standout and text cell in the DOS presentation, in
colour and monochrome, and in the Unix one.

`tests/present.sh ROGUET.EXE VIDEO.EXE` (in `make test`): on `cga`,
`ega`, `vgaonly`, `mcga`, `cga_mono`, `mda` and `hercules`, Rogue with
no option shows the DOS presentation, with `--presentation=unix` the
Unix one, and with `--monochrome` or in mode 2 the monochrome one,
checked in its log byte and attribute. Started with the cursor hidden
(`VIDEO cursor 2000`), Rogue shows it where text is typed and sets the
hidden shape back at the end. A game is saved and restored
across the presentations, and the screen after must be the screen
before (`docs/PRESENTATION.md`, "Tests").

## 8086 instructions

`scripts/check-8086` (from libc16) disassembles each of rogue16's objects
with `wdis` and fails on any instruction or operand an 8086 lacks. All
DOSBox-X runs also use `cputype=8086`.

## The release package

`make test-dist`: `tests/check-dist` checks the zip's layout and text
files; the zip is built a second time and must be the same bytes; then
`tests/test-dist.sh` unzips it into `C:\GAMES` and plays the release's
own `ROGUE.EXE`, with keys put in the BIOS keyboard buffer by
`STUFF.EXE` (`tests/dos/stuff.c`), from another directory, on each
adapter and on a 256 KB PC; then through its launcher, `ROGUE.BAT`, from
`C:\GAMES`, with `GRSAVE=D:\SAVES` on another drive, as GR-DOS runs it,
and from a moved copy of the games directory: saves, restores and
scores in `D:\SAVES\ROGUE16`, statuses and directories left as they
should be, `GRSAVE` set but of no use refused before the game starts,
and `C:\GAMES` unchanged.

## The release script

`tests/release.sh` (from hello16) checks `scripts/release`'s decisions
against stub `git` and `gh`, and the release workflow's Plan step.
