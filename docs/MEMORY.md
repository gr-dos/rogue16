# Memory

The issue's aim: 256 KiB of memory or less. `make measure` measures it
(`scripts/measure`); the figures below are for version 0.01.

## ROGUE.EXE

| | bytes |
|---|---:|
| `ROGUE.EXE` | 131,556 |
| code (large model, one segment per module) | 114,252 |
| `DGROUP`: data, BSS and the 8,192-byte stack | 54,208 |
| loaded, before the heap | 168,464 |

## While playing

`ROGUET.EXE`, the test build (`ROGUE.EXE`'s objects but for the
keyboard, about 2 KB more code and two log buffers), records the most
memory its DOS block held, which grows with the heap and never shrinks,
and the most stack used, for each game in `tests/games`:

| game | most memory | most stack |
|---|---:|---:|
| walk | 199,744 | 720 |
| save (play, save) | 189,616 | 1,698 |
| save (restore, play) | 189,824 | 1,794 |
| monkey1 to monkey4 (3,000 random keys each) | 199,328 to 199,904 | 824 |

The most is reached at the end of a game: the top ten scores are read
into a table of 10 entries of 1,040 bytes (upstream keeps 1,024 bytes
for each name, the score file's format). During play the heap holds the
level's monsters and objects, the curses windows (three of 80 × 25
cells, 4,000 bytes each) and the item names.

**ROGUE.EXE needs about 200,000 bytes of free conventional memory.**

## On a 256 KB PC

`make test` plays every game on a DOSBox-X PC of 256 KB (`MEMKB=256`),
where 220,048 bytes are free after DOSBox-X's DOS, and `make test-dist`
plays the release package there. `make measure` plays them on smaller
PCs too:

| PC | free | every game |
|---|---:|---|
| 256 KB | 220,048 | passes |
| 240 KB | 221,872 | passes |
| 224 KB | 205,776 | passes |
| 208 KB | 189,696 | fails: out of memory |

So a 256 KB PC runs rogue16 when DOS, drivers and TSRs leave it about
200 KB. MS-DOS 3.3 and its COMMAND.COM take some 50 to 60 KB, which
leaves 200 to 210 KB on a 256 KB PC with nothing else loaded: enough, but
little to spare. On 512 KB or 640 KB there is plenty.

Out of memory, rogue16 ends the game with "rogue: out of memory" and
exit status 1 (`src/alloc.c`). Upstream does not check what `malloc`
returns; on DOS the write through the null pointer would overwrite the
interrupt vectors and hang the machine.

## The stack

8,192 bytes, of which the games used at most 1,794. It is kept that
large for the recursive maze digging of some deeper levels, which the
test games do not reach, and for the BIOS and DOS, which run on it.
