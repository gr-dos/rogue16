# Design

rogue16 is Rogue 5.4.4's own source (`vendor/rogue5.4.4`, with
`patches/`), linked with a small platform layer of rogue16's own (`src/`)
in place of curses and upstream's `mdport.c`. The game's code decides
everything the player sees; rogue16 only puts it on a DOS screen and
reads a PC keyboard.

## Layers

```text
Rogue 5.4.4 (build/src: vendor + patches)    the game, unchanged in kind
  |  curses calls            |  md_ calls
src/curses.c               src/mddos.c, mdkey.c, progdir.c, alloc.c,
  |  each cell painted       cmdline.c
src/present.c              the presentation: DOS or Unix
  |  plat_ calls (src/plat.h)
src/dosscr.c, doskey.c     the PC: video memory, INT 10h, INT 16h
```

- **`src/curses.c`, `curses.h`**: the curses Rogue uses, and no more:
  windows and subwindows of `chtype` cells (a character, a standout
  bit, and what wrote it: `A_GLYPH` for one character `addch` put in a
  window the size of the screen on a map line, `A_SCREEN` for other
  text in `stdscr`; `winch` leaves those two out, and a restore, which
  puts cells back with `addch`, gets them right by place), `addch`/`addstr`/`printw` and their `mv`/`w` forms, `clrtoeol`,
  `erase`, `clear`, `standout`, `touchwin`, `clearok`, `leaveok`,
  `refresh` (cells that changed since the last refresh, or all of them
  after `clearok`), `curs_set` (the cursor seen or not; the
  presentation sets where it starts), `getch` and `getnstr`, `unctrl`, and the rest as no-op
  macros (`raw`, `noecho`, `keypad`, ...). It knows nothing of DOS: it
  calls the six functions of `src/plat.h`. Its windows' memory comes
  from `src/alloc.c`, as the game's does, since Rogue uses a new window
  without checking it (`hw = newwin(...)`). `printw` formats with
  `vsnprintf` into 512 bytes: a longer result (Rogue's longest is a line
  of the screen) is cut off and returns `ERR`.
- **`src/present.c`, `present.h`**: how each cell is shown
  (`docs/PRESENTATION.md`): in the Unix presentation as curses holds
  it, in the DOS one with map symbols as CP437 bytes and colours. It
  reads `curscr`, which holds what is on the screen, and calls
  `plat_put` with a byte and an IBM attribute.
- **`src/cmdline.c`**: rogue16's own options, `--presentation=` (or
  `--presentation` and the value as the next argument, as `ROGUE.BAT`
  passes it), `--monochrome` and `--help`, taken out of `argv` before Rogue's `main` reads it
  (`patches/0009-presentation-option.patch`).
- **`src/plat.h`**: the platform: an 80 × 25 screen of cells, each a
  byte and an attribute, whether it shows colour, a cursor that can be
  hidden, and keys. `src/dosscr.c` and `src/doskey.c` are DOS's;
  `tests/host/hostplat.c` is the tests' Linux one; a Win16 front end
  would be one more pair (below).
- **`src/mddos.c`, `mdkey.c`, `progdir.c`**: the `md_` functions Rogue
  calls for its machine-dependent needs, in place of `mdport.c` (which
  rogue16 does not build): file names, the user's name, the shell,
  signals, and keys (`mdkey.c`, shared with the host tests).
- **`src/config.h`**: the configuration `configure` would write
  (`extern.h` includes it): upstream's defaults, the score file's name,
  checked allocation, and the calling convention of signal handlers.

The patches in `patches/` (`docs/PROVENANCE.md`) change Rogue only where
16-bit `int`, DOS files or libc16's conventions need it.

## Display

80 × 25 text mode on MDA, Hercules, CGA, EGA and VGA (`src/dosscr.c`):

- The current mode is kept if it is 80-column, 25-line text: 2 or 3 at
  B800h, or 7 at B000h, on whatever page is active. Otherwise rogue16
  sets mode 7 when the BIOS equipment word says the display is
  monochrome, else mode 3. Mode 2 or 3 with a monochrome display in the
  equipment word is not kept: an MDA or Hercules card has no B800h, and
  DOSBox-X starts its MDA and Hercules machines that way.
- An EGA or VGA in 43 or 50 lines (or a VGA in 28) gets mode 3, 25 lines.
- When rogue16 set a mode, it sets back at the end the screen it found:
  the mode; its number of lines, from the BIOS's own font of the height
  it had (8 × 8, 8 × 14 or 8 × 16) and, on a VGA, the scan lines that
  height needs (350 or 400); the active page; and the cursor's shape and
  place. Not set back: what the screen showed (setting a mode clears it,
  as upstream's curses leaves its own screen too), a font or palette
  another program loaded, and a VGA's scan lines for 25-line text other
  than the BIOS's own. `tests/video.sh` starts Rogue from 43, 50 and 28
  lines, other pages, 40 columns and graphics modes, and checks the state
  afterwards.
- Cells are written straight into video memory, on the active page.
- By default the map is drawn in the DOS presentation
  (`docs/PRESENTATION.md`): CP437 symbols and the colours of Epyx's DOS
  Rogue in mode 3, the same symbols in 07h in modes 7 and 2, on a
  monochrome monitor a VGA or MCGA BIOS reports, or with
  `--monochrome`. With
  `--presentation=unix` it is Rogue 5.4.4's ASCII (`@`, `-`, `|`, `+`,
  `#`, `%`, ...). In both, text (messages, the inventory, the
  tombstone) is Rogue's own characters, and standout (what Rogue marks,
  such as the monsters or magic a potion of detection shows) is 70h,
  reverse video, which reads on every adapter, colour or monochrome.
  In the DOS presentation the cursor is hidden except while text is
  typed; in the Unix one it is always shown.
- On an original IBM CGA, writing video memory while the card draws
  makes "snow". rogue16 does not wait for retrace: Rogue writes little at
  a time, and the cost would be on every adapter. Clones and later
  adapters do not snow.

## Keys

Rogue's own keys, unchanged (ROGUE.DOC; `?` in the game). Read with
INT 16h (`src/doskey.c`, through libc16's `getch`); the extended keys
are mapped in `src/mdkey.c`:

| key | as |
|---|---|
| ← ↓ ↑ → | `h` `j` `k` `l` |
| Home PgUp End PgDn | `y` `u` `b` `n` |
| Ctrl or Alt and those | `^H` `^J` `^K` `^L` `^Y` `^U` `^B` `^N` (run) |
| keypad 5 | `.` (rest) |
| other extended keys | ignored |

The keypad is optional in the issue and costs nothing to keep. One
deviation: upstream's `mdport.c` maps the keypad's 5 (curses `KEY_B2`)
to `u`, which reads as a slip; rogue16 maps it to `.`, which is what a
5 in the middle of the arrows means. Ctrl-C is key 3, which Rogue's
`readchar` takes as "Really quit?". Ctrl-Break does not end the game
(`md_init` ignores `SIGINT`, libc16's INT 23h), and critical
errors (a drive not ready) fail the call instead of asking "Abort,
Retry, Fail?" over the screen.

## Files

| file | where | name |
|---|---|---|
| saved game | the directory `ROGUE.EXE` is in, or `GRSAVE`'s (below) | `ROGUE.SAV` (upstream: `rogue.save` in `$HOME`) |
| top ten scores | the directory `ROGUE.EXE` is in, or `GRSAVE`'s (below) | `ROGUE.SCR` (upstream: `$progname.scr`) |

"The directory `ROGUE.EXE` is in" is the program's full path, which DOS
3 and later put after the environment (`src/progdir.c`), up to its last
`\`. So the files are the installation's wherever the game is run from,
with no `PATH` and nothing in the environment. On DOS 2, which does not
pass the path, they are in the current directory.

- The save prompt offers that name; the player can type another.
  `ROGUEOPTS=file=...` sets it too, as upstream's option does, and
  `ROGUE FILE` restores from a file by name. The save file is in Rogue
  5.4.4's format as it writes it on a 32-bit little-endian machine: every
  number is 4 bytes, little-endian (`patches/0003-int16.patch`).
- A save is complete or not there: it is written to a new file,
  `ROGUEnnn.TMP` in the save's directory, every write, the flush and the
  close checked, and only then takes the save's name, an old save there
  moved aside (`ROGUEnnn.BAK`) and deleted after. If anything fails (a
  full disk, a write-protected floppy) the new file is deleted, an old
  save is left as it was, the reason shown, and the game goes on, to be
  saved again, elsewhere if need be (`patches/0005-save-errors.patch`,
  `0007-save-replace.patch`; upstream ended the program anyway, and
  deleted an old save before writing).
- A restored game deletes its save file, as upstream's does, but only
  once it has read the whole game: a save cut short or damaged, with a
  header that does not end or parse, or with a number too big for a
  16-bit `int` or that indexes nothing, is reported and left as it is
  (`patches/0006-restore-checks.patch`, `0008-restore-hardening.patch`).
- The score file is opened in binary mode, read and written in place.
  It is not locked: DOS runs one program at a time (upstream's
  `LOCKFILE` is for many players on one Unix machine).
- Rogue refuses to restore a save file with more than one link
  (`save.c`, `st_nlink`), so that a game cannot be restarted from a
  hard link to it. A DOS file has one link, and libc16's `stat` says so;
  a copy of a save file restores, on DOS as on Unix.

### GRSAVE: saves outside C:\GAMES

GR-DOS ships rogue16 in `C:\GAMES` and reformats C: on every update, so
saves and scores must not stay beside `ROGUE.EXE` there. Its convention
(gr-dos's `docs/games.md`, as z16 implements it): if the environment
variable `GRSAVE` names a directory, a game keeps them in a directory of
it named after its own, so `GRSAVE=D:\SAVES` puts rogue16's in
`D:\SAVES\ROGUE16` (issue #8).

- `src/savedir.c` makes the name, from `GRSAVE` and the program's
  directory (`progdir`), and `src/mddos.c`'s `md_gethomedir` returns it
  in place of the program's directory: the default save name and the
  score file follow. Spaces around `GRSAVE` are ignored and a trailing
  `\` is allowed.
- Unset, empty or only spaces, `GRSAVE` is not used, and the files go
  beside `ROGUE.EXE` as before.
- Set, it is used or the program ends: never a quiet fall back to
  `C:\GAMES`, which a GR-DOS update erases. `md_gethomedir`, which `main`
  calls first, before the screen is set up, makes `GRSAVE`'s directory
  and the game's in it when they are missing, and opens the score file
  there for writing. If `ROGUE.EXE` is in a root directory (or DOS 2 gives
  no program path, so there is no name for the directory), if `GRSAVE`,
  the name and an 8.3 file would pass DOS's 79 characters, or if the
  directory cannot be written (no such drive, a write-protected disk, a
  file in the way, a directory above `GRSAVE`'s missing), it says what is
  wrong and to set `GRSAVE` to a directory that can be written or clear
  it, and exits with status 1, before the game starts.
- `md_savename` puts a bare save name (`MINE.SAV`: not empty, and no
  drive, `\`, `/` or `:`) in that directory: typed at the save prompt, set with the `file`
  option, or given to restore (`ROGUE MINE.SAV`, or `-r` with the `file`
  option's). Patch 0011 calls it in `save_game` and `restore`. A name
  with a drive or directory is used as it is. A bare name that would
  pass 79 characters there is refused, not used elsewhere: the save
  says "the name is too long" and the game goes on, to be saved under
  another; the restore says so and ends with status 1.
- The release package has `ROGUE.BAT`, GR-DOS's launcher, beside
  `ROGUE16\`: it runs `ROGUE16\ROGUE.EXE` from the games directory with
  its arguments, or says how to run it if `ROGUE16` is not there. It
  does not change directory, as Zork's launchers do for their story
  files: `ROGUE.EXE` finds its own directory, so a relative name
  (`.\MINE.SAV`) means the directory the player is in, and the status
  is `ROGUE.EXE`'s. `ROGUE16\ROGUE16.LIC` is rogue16's `LICENSE`, which GR-DOS
  checks against the repository's.

## What upstream's defaults keep

- No wizard mode (`MASTER`), as upstream's default build: so `xcrypt.c`
  is not built.
- `ALLSCORES`, the top ten of all players, ten scores.
- No load-average or user-count checks.

## Differences from Rogue 5.4.4 on Unix

Only where a Unix terminal and DOS differ:

- The map's symbols and colours, by default (Display, above);
  `--presentation=unix` shows 5.4.4's ASCII. `--presentation=` and
  `--help` are new options; Rogue reads the rest of the command line as
  5.4.4 does.
- File names and places, above.
- `!` runs `COMSPEC` (else `C:\COMMAND.COM`) with libc16's `spawnl`;
  `EXIT` comes back.
- Ctrl-Z is not a command: DOS has no job control.
- The keypad's 5 is `.`, above.
- The new score's line in the score list is not shown in standout:
  upstream prints the list to standard output after curses has ended,
  with the terminal's raw standout codes (`md_raw_standout`); DOS's
  standard output has no such codes, so the line is plain.
- Out of memory, the game ends with a message (`src/alloc.c`) where
  upstream would write through a null pointer (`docs/MEMORY.md`); that
  includes the curses windows.
- A save that fails (a full disk) is deleted, and the game goes on; a
  save that does not restore whole is kept (Files, above).

## 16-bit int

Upstream assumes a 32-bit `int` in a few places, which
`patches/0003-int16.patch` fixes without changing results:

- The random number generator, `RN`, computed `seed * 11109 + 13849`
  in `int` and shifted it right 16 bits: `seed` is `long`.
- Gold (`purse`), scores, experience (`s_exp`) and the experience table
  `e_levels` (up to 8,000,000) pass 32,767: `long`, with `%ld` where
  they are printed or scanned.
- `rnd()` reduced `abs((int) RN)`: it takes `RN % range` of the
  unsigned value, which is what the 32-bit code computed.
- The save file's numbers are written 4 bytes each, little-endian, byte
  by byte (`state.c`), not as the machine's `int`.

The comparison tests (`tests/README.md`) are what show this is enough:
the 16-bit build and a 32-bit build of the same source give the same
screens before every key, the same files, the same exit status.

Upstream's files are compiled without `-we` and at warning level 1
(`UP_CFLAGS` in the Makefile), as their style draws warnings from any
compiler; one is left at that level: `state.c`'s `endian = 0x01020304`,
which 16 bits truncate to 0x0304. It only tells big-endian machines from
little-endian ones for the shorts in the save file: its first byte is
still not 0x01, so a PC is still little-endian, as the save file
comparisons show.
rogue16's own files build with every warning as an error.

## A Win16 front end

Not part of the MVP, but kept feasible: the game and `src/curses.c`
reach the machine only through `src/plat.h` (six functions: start and
end the screen, put a cell, place the cursor, read and flush keys) and
the `md_` functions. A Win16 build would supply a `plat_` pair over a
window of fixed-pitch text (a 80 × 25 grid of cells, painted on
`WM_PAINT`) and keys from `WM_CHAR`/`WM_KEYDOWN`, and its own `md_`
file. The large model and 16-bit `int` are already what Win16 needs;
the one structural change is that a Windows program cannot block in
`plat_getkey`, so it would run the game in the message loop's idle time
or pump messages from inside `plat_getkey`.

## Build

Open Watcom C (`wcc`), large model (`-ml`), 8086 instructions only
(`-0`; `scripts/check-8086` checks every object), signed `char` (`-j`),
size optimised; linked with libc16 and libkitchen16 and no other
library (`nodefaultlibs`), an 8,192-byte stack. The patched sources are
compiled exactly as rogue16's own, but for warnings.
