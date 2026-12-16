# Provenance

rogue16 is Rogue 5.4.4, unchanged but for the patches in `patches/`,
built for 16-bit DOS with rogue16's own platform code in `src/`.

## The upstream: Rogue 5.4.4

| | |
|---|---|
| Release | Rogue 5.4.4, the Roguelike Restoration Project (rogueforge.net), 2007 (`vers.c`: `rogue (rogueforge) 09/05/07`) |
| Archive | `rogue5.4.4-src.tar.gz` |
| SHA-256 | `7d37a61fc098bda0e6fac30799da347294067e8e079e4b40d6c781468e08e8a1` |
| Fetched from | <https://web.archive.org/web/2020id_/http://rogue.rogueforge.net/files/rogue5.4/rogue5.4.4-src.tar.gz> (rogueforge.net itself is gone) |
| Vendored as | `vendor/rogue5.4.4/`, every file of the archive, byte for byte |
| Manifest | `vendor/rogue5.4.4.sha256` (55 files) |
| License | BSD 3-clause: `vendor/rogue5.4.4/LICENSE.TXT` |

`scripts/check-vendor` checks the vendored tree against the manifest
(CI runs it). `scripts/check-vendor --tar` also downloads the archive,
checks its SHA-256 and compares every file with `vendor/rogue5.4.4`.

The same source is in two other places, which were compared with it file
by file:

- **[Davidslv/rogue](https://github.com/Davidslv/rogue)**, the
  repository the issue names: commit `cf9bd26` ("Rogue - version 5.4.4")
  holds the same files, plus a `.gitignore` and `README.md`. Its later
  commits, up to `f4653c2a2ee6981a73abe9dfda055134285e1e79`, are changes
  of its own, not upstream's, so rogue16 starts from the release.
- **Fedora's `rogue` package** builds from `rogue-5.4.4.tar.gz` of
  [phs/rogue](https://github.com/phs/rogue) (SHA-512 `21ce904a…743f`),
  the same files; Fedora's own patches make it 5.4.5 and are not used.

## The candidates

The issue asked for 5.4.4 to be weighed against other historically
authentic sources and existing DOS ports, not assumed.

| Candidate | What it is | Verdict |
|---|---|---|
| **Rogue 5.4.4** (rogueforge, 2007) | The last release of the Toy, Arnold and Wichman line (BSD 4.x's Rogue 5.4) restored by the Roguelike Restoration Project, with Kisseberth's portable save files (`state.c`) and platform layer (`mdport.c`) | **Chosen.** The last and most fixed version of the original game, under a license that allows redistribution, and its platform code is already in one file to replace |
| Rogue 3.6 and 5.2 (Roguelike Restoration Project) | Earlier versions of the same game, restored the same way, BSD licensed | Earlier games with fewer monsters and features, and fewer fixes; 5.4 is the version BSD shipped and players know |
| Epyx / A.I. Design PC Rogue 1.1 to 1.48 (1983–85) | The original commercial DOS port, 16-bit, with its own graphics characters; a 1.48 source tree is circulated | **Excluded:** no license allows redistribution, and Epyx asserts rights in its ports' enhancements. Nothing of it is used |
| 5.4.4 for DOS with DJGPP and PDCurses (`mdport.c`'s `__DJGPP__`) | A 32-bit protected-mode build of the same source | Needs a 386 and a DPMI host, so not an 8088 port; the source is 5.4.4 itself |
| BSD games' `rogue` (Timothy Stoehr, 1988) | A clone written from scratch | Not the historical code |

## Licensing

- **Rogue 5.4.4**: BSD 3-clause, in three notices in `LICENSE.TXT`:
  Michael Toy, Ken Arnold and Glenn Wichman for the game; Nicholas J.
  Kisseberth for `state.c` and `mdport.c`; David Burren for `xcrypt.c`.
  rogue16 builds neither `mdport.c` (replaced by `src/mddos.c`) nor
  `xcrypt.c` (the wizard password; there is no wizard mode), but keeps
  every notice, verbatim, in the package's `COPYING.TXT`.
- **The game's text**: the guide, `rogue.doc.in`, is part of the same
  release under the same license; it ships as `ROGUE.DOC`. The game has
  no other assets: its screens are text.
- **rogue16's own files** (`src/`, `tests/`, `scripts/`, `dist/`): MIT,
  `LICENSE`. rogue16's patches to Rogue's files are under Rogue's
  license, as the files they change.
- **libc16 and libkitchen16**, linked into `ROGUE.EXE`: MIT; their
  notices are in `COPYING.TXT`. `scripts/release` and `tests/release.sh`
  come from gr-dos/hello16 (MIT).
- No proprietary runtime: `ROGUE.EXE` links only libc16 and libkitchen16,
  built with Open Watcom, and needs nothing at run time but DOS.
- No Epyx code or assets. The DOS presentation (`src/present.c`) shows
  the map with the CP437 bytes and colours that Epyx's DOS Rogue was
  observed to show. Its screens were read back from video memory while
  it ran (`docs/PRESENTATION.md`, "Reference"). rogue16 holds only the
  table of those facts; its code is written independently.

## The changes

Upstream's files are changed only by `patches/`, applied in order to a
copy of the vendored tree (`build/src`) by `make`, with no fuzz:

| Patch | Files | Why |
|---|---|---|
| `0001-dos-files.patch` | `main.c`, `save.c`, `mach_dep.c` | The save file is `ROGUE.SAV` (8.3); save and score files are opened in binary mode, as DOS needs (upstream's DJGPP and Win32 builds set `_fmode` instead, which libc16 does not have); `main` takes no `envp` and `save.c` no `environ` (libc16 has neither) |
| `0002-libc16-conventions.patch` | `extern.h`, `main.c`, `rip.c` | Signal handlers are `__cdecl`, as libc16 calls them (`ROGUE16_SIGFN`, empty elsewhere); `rip.c`'s local K&R declaration of `localtime` is dropped for `<time.h>`'s, whose calling convention it hid |
| `0003-int16.patch` | `extern.c`, `rogue.h`, `score.h`, `main.c`, `command.c`, `io.c`, `fight.c`, `rip.c`, `save.c`, `state.c` | 16-bit `int`: gold, scores, experience, the dungeon number, the random seed and the experience levels table are `long`, as they pass 32,767 (the seed, `e_levels` up to 8,000,000); the random number generator keeps 32-bit arithmetic; `state.c` writes every `int` and `long` as 4 little-endian bytes, as upstream writes an `int` on a 32-bit PC, so the save file is the same from every build |
| `0004-save-record.patch` | `save.c` | The 80-byte screen-size record in the save file was written with the stack's old bytes after its text; it is zeroed first, so save files compare byte for byte |
| `0005-save-errors.patch` | `save.c`, `state.c` | Upstream ignores every write error when saving, then ends the program: a full disk lost the game, leaving a partial file that looked like a save. Every write, the flush and the close are checked before the screen is left; on failure the partial file is deleted, the reason shown, and the game goes on, to be saved elsewhere. Overwriting an existing save deletes that file, not the previous save's name (upstream deleted `file_name`, the wrong one; 0007 keeps it until the new save is whole) |
| `0006-restore-checks.patch` | `save.c`, `state.c` | Upstream deletes a save it could not read, cut short or damaged, and starts the game from what it read. The header and the whole game are checked first: a save that does not read whole is reported and left as it is, and only a good one is used (and deleted, as upstream). A number an `int` or `unsigned int` cannot hold (16-bit on DOS) is a damaged save, not truncated into one; so is a negative string length; no more list items are read after an error |
| `0007-save-replace.patch` | `save.c` | A save is written to a new file (`ROGUEnnn.TMP`) in its directory and given the save's name only when whole: an old save there is moved aside, made writable first as DOS renames no read-only file, and deleted only after; if the rename fails it gets its name back. So a failed save leaves an old one byte for byte |
| `0008-restore-hardening.patch` | `save.c`, `state.c` | The version is compared bounded, its NUL included; the screen-size record must end within its 80 bytes and hold two numbers from 1 to 1000 (`strtol`; `sscanf`'s `%d` overflows). Every reader of one number sets it to 0 after an error, and locals are set before use. Negative lengths and counts, string and stone indexes below -1, room indexes out of the table, unknown daemons and windows over 1000 × 1000 are damage. Upstream's daemon reader wrote `d_list[count]`, past the table, after its loop; an empty slot is now cleared in the loop |
| `0009-presentation-option.patch` | `main.c` | `md_cmdline` (`src/cmdline.c`) is called first: it takes rogue16's own options, `--presentation=dos\|unix` and `--help`, out of `argv`, so `main` reads the rest as before |
| `0010-text-cursor.patch` | `options.c` | `get_str`, which reads a line of text (a file name, a name to call something, a string option), sets `curs_set(1)` while it reads and then sets back what it was, so the DOS presentation, which hides the cursor, shows it where the text goes |
| `0011-grsave-names.patch` | `save.c` | A save's name is given to `md_savename` (`src/mddos.c`) at the save prompt, whether typed or the `file` option's, and in `restore`, for the file it opens, deletes and then names in `file_name`; a bare name too long for `GRSAVE`'s directory is refused, by the save with a message (the game goes on) and by the restore with status 1: with GR-DOS's `GRSAVE` set, a bare name is in `GRSAVE`'s directory (`docs/DESIGN.md`, "GRSAVE"); without it, nothing changes |

Each patch is a commit message and a `diff` against the tree before it;
to change one, apply the patches before it to a git copy of
`vendor/rogue5.4.4`, commit the change, and write that commit's message
and diff in its place.

Everything else is rogue16's own, in `src/` (`docs/DESIGN.md`):
the curses subset, the DOS screen and keyboard, the `md_` functions in
place of `mdport.c`, the program's directory, `config.h` in place of
the one `configure` writes, and checked allocation.

The tests (`tests/README.md`) show what the patches change: every game
plays identically, screen for screen and byte for byte in its files,
in a 32-bit build of the patched source and of upstream's own.
