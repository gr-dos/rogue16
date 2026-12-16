# Memory

The issue's aim: 256 KiB of memory or less. `make measure` measures it
(`scripts/measure`); the figures below are for version 0.03: 0.01 with
the DOS presentation (`docs/PRESENTATION.md`), its hidden cursor and
monochrome detection, GR-DOS's `GRSAVE` (`docs/DESIGN.md`), and
`--presentation VALUE` (issue #10), which added 3,629 bytes of code and
176 of data.

## ROGUE.EXE

| | bytes |
|---|---:|
| `ROGUE.EXE` | 138,442 |
| code (large model, one segment per module) | 120,935 |
| `DGROUP`: data, BSS and the 8,192-byte stack | 54,528 |
| loaded, before the heap | 175,472 |

## While playing

`ROGUET.EXE`, the test build (`ROGUE.EXE`'s objects but for the
keyboard and the test hooks, about 3 KB more code and two log buffers),
records the most memory its DOS block held, which grows with the heap
and never shrinks, and the most stack used, for each game in
`tests/games`:

| game | most memory | most stack |
|---|---:|---:|
| walk | 207,248 | 724 |
| save (play, save) | 197,120 | 2,908 |
| save (restore, play) | 197,328 | 1,808 |
| descend (to level 5) | 207,312 | 1,530 |
| monkey1 to monkey4 (3,000 random keys each) | 206,832 to 207,408 | 830 |
| seeds (30 dungeons) | 206,736 to 207,504 | 796 |
| bignum | 196,592 to 206,976 | 2,908 |

The most is reached at the end of a game: the top ten scores are read
into a table of 10 entries of 1,040 bytes (upstream keeps 1,024 bytes
for each name, the score file's format). During play the heap holds the
level's monsters and objects, the curses windows (three of 80 × 25
cells, 4,000 bytes each) and the item names.

**ROGUE.EXE needs at most about 207,000 bytes of free conventional
memory**: the test build's figure, with its 3 KB of test code and its
log buffers.

## On a 256 KB PC

`make test` plays every game on a DOSBox-X PC of 256 KB (`MEMKB=256`),
and `make test-dist` plays the release package there. `make measure`
plays them all on smaller PCs too, to find the least that will do:

| PC | every game |
|---|---|
| 256 KB | passes |
| 240 KB | passes |
| 224 KB | passes |
| 216 KB | fails: out of memory |
| 212 KB | fails: out of memory |
| 208 KB | fails: out of memory |

So rogue16 runs on a DOSBox-X PC of 224 KB, 32 KB below the aim. On a
real 256 KB PC, MS-DOS 3.3 and its COMMAND.COM take some 50 to 60 KB,
which leaves about what the game needs: enough with nothing else
loaded, but little room for drivers and TSRs. On 512 KB or 640 KB there
is plenty.

DOSBox-X's own memory map makes its PCs of 240 and 256 KB leave about
the same free, and the most memory above is the test build's. So the
least PC is found by playing the games, not by comparing their figures
with what a PC has free. These docs once did that (PR #4), and gave a
224 KB PC 176 bytes to spare where it has some 8 KB.

Out of memory, rogue16 ends the game with "rogue: out of memory" and
exit status 1 (`src/alloc.c`). Upstream does not check what `malloc`
returns; on DOS the write through the null pointer would overwrite the
interrupt vectors and hang the machine.

Every allocation goes through it, the curses windows too. The test
builds can make any one allocation fail (`ROGUE16_FAILALLOC=N`): the
`oom` game (`tests/games/oom.game`) fails each of the 53 a game of
`walk` makes, one game at a time, from the item names and windows at
start-up to the score list at the end, on DOS and on the host, and
every one ends with status 1 and the message, never a hang.

## The stack

8,192 bytes, of which the games used at most 2,908 (saving, which keeps
the old save's name on the stack rather than in `DGROUP`). It is kept that
large for the recursive maze digging of some deeper levels, which the
test games do not reach, and for the BIOS and DOS, which run on it.
