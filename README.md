# rogue16

Rogue: Exploring the Dungeons of Doom, version 5.4.4, for 16-bit DOS.
The original game by Michael Toy, Ken Arnold and Glenn Wichman, as the
Roguelike Restoration Project released it, built as `ROGUE.EXE`: a
large-model, real-mode 8086 program for any PC with an 8088 or better,
DOS 3 or later, and an MDA, Hercules, CGA, EGA or VGA display. It is a
port, not a new game: the same dungeons, monsters, commands and screens.

Built with Open Watcom and [libc16](https://github.com/gr-dos/libc16)
(and [libkitchen16](https://github.com/gr-dos/libkitchen16) for
`printf`), and nothing else, following
[hello16](https://github.com/gr-dos/hello16)'s conventions.

## Installing and playing

Download `rogue16-VERSION-dos.zip` from the
[releases](https://github.com/gr-dos/rogue16/releases) and unzip it
anywhere, `C:\GAMES` say. It holds a launcher and one directory, the
layout of a [GR-DOS](https://github.com/gr-dos/gr-dos) game package
(its `docs/games.md`):

    ROGUE.BAT             runs ROGUE16\ROGUE.EXE from C:\GAMES
    ROGUE16\ROGUE.EXE     the game
    ROGUE16\ROGUE.DOC     A Guide to the Dungeons of Doom
    ROGUE16\README.TXT    installing and playing
    ROGUE16\COPYING.TXT   the license notices of ROGUE.EXE
    ROGUE16\ROGUE16.LIC   rogue16's LICENSE

Type `ROGUE` in `C:\GAMES`, or run `C:\GAMES\ROGUE16\ROGUE.EXE` from
anywhere: it needs no `PATH` and nothing in the environment, and about
200 KB of free memory. Saves (`ROGUE.SAV`) and the top ten scores
(`ROGUE.SCR`) go in the directory `ROGUE.EXE` is in, wherever it was run
from; or, if `GRSAVE` is set, as GR-DOS sets it (`SET GRSAVE=D:\SAVES`),
in `D:\SAVES\ROGUE16`, which the game makes if it is not there; if it
cannot, it says why and does not start. A bare save name (`MINE.SAV`)
goes there too; one with a drive or directory is used as it is ([docs/DESIGN.md](docs/DESIGN.md#files)).

    ROGUE           a new game
    ROGUE -r        go on with the saved game
    ROGUE -s        the top ten scores
    ROGUE --help    these, and the presentations

The map is drawn in the DOS presentation by default: the PC's CP437
symbols and the colours of Epyx's DOS Rogue (in monochrome on MDA,
Hercules and a VGA's monochrome monitor, or with `--monochrome`). `--presentation=unix` shows Rogue 5.4.4's ASCII instead. A
save made in either restores in the other
([docs/PRESENTATION.md](docs/PRESENTATION.md)).

`dist/README.TXT` (the package's `README.TXT`) has the rest.

## Documents

- [docs/PROVENANCE.md](docs/PROVENANCE.md): the upstream chosen and why,
  its exact archive and checksum, the licenses, and every change.
- [docs/DESIGN.md](docs/DESIGN.md): how the port is built, the display,
  keys and files, and what differs from Rogue 5.4.4 on Unix.
- [docs/PRESENTATION.md](docs/PRESENTATION.md): the DOS and Unix
  presentations, the mapping to CP437 and colours, what it was observed
  from, and its limits.
- [docs/MEMORY.md](docs/MEMORY.md): size and memory, measured.
- [docs/VERIFICATION.md](docs/VERIFICATION.md): what is tested, under
  emulation, and the plan for real hardware.
- [tests/README.md](tests/README.md): how the tests work.

## Building

On Linux, with GNU make, `curl`, `unzip`, `xz`, `patch`, `sha256sum`,
`zip` and Perl 5.36 or later; the tests need `dosbox-x`, gcc with
`-m32` (`gcc-multilib`), and `mkfs.fat` and `mtools` (`dosfstools`,
`mtools`) for a floppy image:

    make                # build/ROGUE.EXE
    make test           # 8086 opcodes, and every game played the same
                        # on DOS (DOSBox-X, 8086) as by 32-bit builds
                        # of the same source and of upstream's
    make dist           # build/dist/rogue16-VERSION-dos.zip, .sha256
    make test-dist      # the package checked, rebuilt identically, and
                        # played from C:\GAMES under DOSBox-X
    make measure        # sizes and memory (docs/MEMORY.md)
    make check-vendor   # vendor/rogue5.4.4 against its manifest
    make clean

`make` fetches the pinned libc16 and libkitchen16 releases
(`scripts/fetch-libc16`, `scripts/fetch-libkitchen16`) and the Open
Watcom snapshot libc16 names, each checked by SHA-256, into `build/`.
To use local checkouts instead, built with their own `make`:

    make LIBC16_ROOT=../libc16 LIBK16_ROOT=../libkitchen16

The build is reproducible: the same commit gives the same `ROGUE.EXE`
and the same zip, byte for byte (`make test-dist` checks the zip).

### Layout

| | |
|---|---|
| `vendor/rogue5.4.4/` | Rogue 5.4.4's release, unmodified, with `vendor/rogue5.4.4.sha256` |
| `patches/` | the changes to Rogue's files, applied in order into `build/src` |
| `src/` | rogue16's own: curses subset, DOS screen and keys, `md_` functions, `config.h` |
| `dist/` | the package's `README.TXT` |
| `tests/` | the comparison tests, the package tests, their tools |
| `scripts/` | fetching, packaging, checks, measuring, releasing |

## Conventions

As [hello16](https://github.com/gr-dos/hello16)'s README sets them out:

1. **Build and test on Linux** with GNU make and Open Watcom; the
   compiler and linker flags are libc16's consumer flags in the large
   model (`wcc -zl -zld -x -ml -0 ...`, `wlink option nodefaultlibs`).
2. **libc16 only**, with libkitchen16 for `printf`; no Open Watcom
   runtime or headers.
3. **`main` is protected**: changes land only through a pull request,
   the `test` check of `ci.yml` (GitHub Actions, `app_id` 15368) must
   pass, administrators too (`enforce_admins`), with no force pushes or
   deletion; the same settings as hello16, applied with
   `gh api -X PUT repos/gr-dos/rogue16/branches/main/protection`
   (hello16's README, rule 3, has the JSON).
4. **Tests run under DOSBox-X** with `make test` and `make test-dist`.
5. **CI must pass before merging**: `.github/workflows/ci.yml`, job
   `test`, on every pull request and every push to `main`.
6. **`VERSION`**, DOS style: `0.01`, `0.02`, ... `1.00`. It is compiled
   into `ROGUE.EXE` as `rogue16 VERSION` and named in the package's
   `README.TXT` and file name. The game's own `v` command still shows
   Rogue's version, 5.4.4.
7. **Releases**, below.

### Releases

`.github/workflows/release.yml` runs on every push to `main`, which is
always a pull request's merge. To release, bump `VERSION` in the pull
request.

A release of a version is complete when the tag `v<VERSION>`, a
published GitHub release for it, and both assets,
`rogue16-<VERSION>-dos.zip` and `rogue16-<VERSION>-dos.zip.sha256`,
exist. `scripts/release`, hello16's unchanged, decides: if the release is
complete it does nothing; otherwise the workflow checks the vendored
source, builds, runs `make test` and `make test-dist` on the commit to
release (the merge commit for a new version, or the tagged commit on a
retry), and adds only what is missing: the tag, the release, each asset.
It never moves a tag or replaces an asset, and refuses any ref but
`main`. `tests/release.sh` tests its decisions; CI runs it.

**Recovering from a failed release:** re-run the failed workflow run, or
`gh workflow run release.yml --ref main` while `main`'s `VERSION` is
still that version. A draft release, more than one release, a release
without its tag, a half-uploaded asset, or a tag at another commit stop
the script for a person to fix (hello16's README, rule 7).

## License

rogue16's own files are under the MIT license (`LICENSE`). Rogue 5.4.4
and rogue16's changes to its files are under Rogue's BSD license
(`vendor/rogue5.4.4/LICENSE.TXT`). `COPYING.TXT` in the package has
every notice `ROGUE.EXE` needs.
