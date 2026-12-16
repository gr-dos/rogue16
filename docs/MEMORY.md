# Memory

The issue's aim: 256 KiB of memory or less. `make measure` measures it
(`scripts/measure`); the figures below are for version 0.01 with the
DOS presentation (`docs/PRESENTATION.md`), its hidden cursor and
monochrome detection, which added 1,890 bytes of code and 16 of data.

## ROGUE.EXE

| | bytes |
|---|---:|
| `ROGUE.EXE` | 136,664 |
| code (large model, one segment per module) | 119,196 |
| `DGROUP`: data, BSS and the 8,192-byte stack | 54,368 |
| loaded, before the heap | 173,568 |

## While playing

`ROGUET.EXE`, the test build (`ROGUE.EXE`'s objects but for the
keyboard and the test hooks, about 3 KB more code and two log buffers),
records the most memory its DOS block held, which grows with the heap
and never shrinks, and the most stack used, for each game in
`tests/games`:

| game | most memory | most stack |
|---|---:|---:|
| walk | 205,344 | 724 |
| save (play, save) | 195,216 | 2,908 |
| save (restore, play) | 195,424 | 1,804 |
| descend (to level 5) | 205,408 | 1,530 |
| monkey1 to monkey4 (3,000 random keys each) | 204,928 to 205,504 | 830 |
| seeds (30 dungeons) | 204,832 to 205,600 | 796 |
| bignum | 194,688 to 205,072 | 2,908 |

The most is reached at the end of a game: the top ten scores are read
into a table of 10 entries of 1,040 bytes (upstream keeps 1,024 bytes
for each name, the score file's format). During play the heap holds the
level's monsters and objects, the curses windows (three of 80 × 25
cells, 4,000 bytes each) and the item names.

**ROGUE.EXE needs about 206,000 bytes of free conventional memory.**

## On a 256 KB PC

`make test` plays every game on a DOSBox-X PC of 256 KB (`MEMKB=256`),
where 220,048 bytes are free after DOSBox-X's DOS, and `make test-dist`
plays the release package there. `make measure` plays them on smaller
PCs too:

| PC | free | every game |
|---|---:|---|
| 256 KB | 220,048 | passes |
| 240 KB | 221,872 | passes |
| 224 KB | 205,776 | passes, with 176 bytes to spare |
| 208 KB | 189,696 | fails: out of memory |

So a 256 KB PC runs rogue16 when DOS, drivers and TSRs leave it about
206 KB. MS-DOS 3.3 and its COMMAND.COM take some 50 to 60 KB, which
leaves 200 to 210 KB on a 256 KB PC with nothing else loaded: enough, but
little to spare. On 512 KB or 640 KB there is plenty.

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
