# Presentation

rogue16 shows Rogue's screen in one of two ways:

    ROGUE                       the DOS presentation (the default)
    ROGUE --presentation=dos    the same
    ROGUE --presentation=unix   Rogue 5.4.4's ASCII, as on a Unix terminal
    ROGUE --monochrome          the DOS presentation without colours
    ROGUE --help                the usage (also ROGUE /?)

The option goes with any other: `ROGUE --presentation=unix -r`,
`ROGUE -s --presentation=dos`. Its value may be in any case, and may
also be the next argument, `--presentation unix`: a DOS batch file
splits its arguments at `=`, so that is what `ROGUE.BAT` passes on (issue
#10). Anything but `dos` or `unix`, or no value, is an error, with exit
status 1.

The **DOS presentation** draws the map with the IBM PC's own symbols
(code page 437) and colours, as Epyx's DOS Rogue (A.I. Design, 1985)
drew it. On a colour screen there is a yellow smiley for the hero, green
dots for the floor, brown double-line walls with real corners, and blue
objects. On MDA and Hercules, the same symbols are shown in monochrome.
The **Unix presentation** is the screen rogue16 has always shown: Rogue
5.4.4's `@`, `.`, `-`, `|`, `+`, `#`, ... in light grey, with standout in
reverse video.

Only the screen changes. The game is the same in both: its dungeons,
random numbers, commands, messages, save files and scores. A game saved
in one presentation is restored in the other with the same save file,
byte for byte, and plays on the same (tested, below). The choice is not
saved: each run takes it from the command line.

## How it works

`src/present.c` sits between curses and the screen (`docs/DESIGN.md`,
"Layers"). Rogue still writes its ASCII symbols to curses windows, and
curses still holds them, so Rogue's logic and save file never see a
CP437 byte. When curses paints a cell, the presentation chooses the byte
and attribute that video memory gets.

To tell a map symbol from text, curses records what wrote each cell
(`src/curses.h`, `A_GLYPH` and `A_SCREEN`; `winch` never returns them,
so Rogue never sees them):

- A **map symbol** is a single character that `addch` put on one of
  the map's lines (1 to 22) of a window the size of the screen:
  `stdscr`, or Rogue's `hw` when a potion or scroll of detection shows
  its finds. The DOS presentation remaps it.
- **Text** is what `addstr` and `printw` write: messages, `--More--`,
  the status line, the inventory, the help, the tombstone and the score
  list. It is never remapped, so `@`, `:` or `]` in a message, the
  inventory or `Str: 16(16)` stays as Rogue wrote it. A window smaller
  than the screen, such as the inventory list beside the map, is text,
  whatever wrote it. So is a single character on the message line or
  the status line.

**After a restore** the screen is classified as it was. The save file
holds `stdscr` as Rogue's characters only: its format is upstream's,
and the classification is never saved. On a restore, Rogue puts each
cell back with `addch`. Because the classification goes by place,
characters on the map's lines become map symbols and the rest become
text, as during play. Rogue can only save from its command prompt.
There, the map's lines hold nothing but the map. The text Rogue writes
over the map (the tombstone, the winner's screen, the score list) comes
only after the game has ended, when there is nothing to save. Blanks are
always 07h, whatever wrote them, so a blank with no kind and a restored
one look the same, attribute and all.

Rogue draws a room's corners as `-`, the same as the top and bottom
walls. The DOS presentation works out each corner from the cells around
it. A `-` that has a wall (anything but a blank or a passage) on one
side only, and a wall or door above or below it but not both, is a
corner: top left `╔`, top right `╗`, bottom left `╚` or bottom right `╝`.
Any other `-` is `═`. When a cell is painted, the `-` cells beside it are
painted again, so a corner appears once the wall below it is seen.

## The mapping

Every byte and attribute here was observed on Epyx's DOS Rogue (see
"Reference" below). The colour attributes are IBM text attributes:
background in the high nibble, foreground in the low one.

| Rogue 5.4.4 | what | DOS byte | glyph | colour attribute | mono |
|---|---|---|---|---|---|
| `@` | the hero | 01h | ☺ | 0Eh yellow | 07h |
| `.` | floor | FAh | · | 0Ah light green | 07h |
| `#` | passage | B1h | ▒ | 07h light grey | 07h |
| `+` | door | CEh | ╬ | 06h brown | 07h |
| `-` | top or bottom wall | CDh | ═ | 06h brown | 07h |
| `-` | corner (from its neighbours) | C9h BBh C8h BCh | ╔ ╗ ╚ ╝ | 06h brown | 07h |
| `\|` | side wall | BAh | ║ | 06h brown | 07h |
| `%` | stairs | F0h | ≡ | A0h black on green, blinking | 07h |
| `^` | trap | 04h | ♦ | 05h magenta | 07h |
| `*` | gold | 0Fh | ☼ | 0Eh yellow | 07h |
| `:` | food | 05h | ♣ | 04h red | 07h |
| `)` | weapon | 18h | ↑ | 09h light blue | 07h |
| `]` | armour | 08h | ◘ | 09h light blue | 07h |
| `?` | scroll | 0Dh | ♪ | 09h light blue | 07h |
| `!` | potion | ADh | ¡ | 09h light blue | 07h |
| `=` | ring | 09h | ○ | 09h light blue | 07h |
| `/` | staff or wand | E7h | τ | 09h light blue | 07h |
| `,` | the Amulet of Yendor | 0Ch | ♀ | 09h light blue | 07h |
| `A`–`Z` | monsters | unchanged | | 07h | 07h |
| `$` | magic (detection) | unchanged | | 07h | 07h |
| standout | anything Rogue marks | (as above) | | 70h reverse | 70h |
| text | messages, inventory, help | unchanged | | 07h | 07h |
| status line | the bottom line's text | unchanged | | 0Eh yellow | 07h |

In the Unix presentation every cell is its own character with 07h, or
70h for standout.

## The cursor

In the DOS presentation the cursor is hidden, as on Epyx's screen,
except while text is typed: a file name to save to, a name to call an
object, or a string option (`o`). There it shows where the text goes.
It also shows at "[Press return to continue]" after the tombstone,
which Rogue reads as a line (`wgetnstr`). Rogue asks for it with curses's
`curs_set(1)` around its `get_str` (`patches/0010-text-cursor.patch`), and
`wgetnstr` does the same. The presentation only sets the start: hidden
in DOS, shown in Unix. In the Unix presentation the cursor is always
shown, as before. A cursor is hidden by setting its shape's start line
to 20h (INT 10h, AH=01h), which hides it on MDA, Hercules, CGA, EGA and
VGA. If the cursor was already hidden when rogue16 started (bit 5 of
its start line, or a start line past its end line, as some programs
leave it), rogue16 shows it with the BIOS's usual underline when text
is typed: lines 11–12 in mode 7, 6–7 otherwise, which an EGA's or VGA's
BIOS scales to its cells. In the Unix presentation it is shown from the
start. rogue16 always sets back the shape it found, hidden or not, when
it ends or runs the shell (`!`).

**Monochrome**: every cell is 07h, or 70h for standout, as Epyx's game
does on an MDA, where its symbols are all 07h. The colour attributes
would be wrong there: 09h, for instance, underlines on an MDA. rogue16
chooses monochrome by itself wherever the PC can say:

| display | how it is known | |
|---|---|---|
| MDA, Hercules; an EGA or VGA on a monochrome TTL monitor | mode 7 | monochrome |
| a CGA in black and white text (`MODE BW80`) | mode 2 | monochrome |
| a VGA or MCGA on a monochrome analog monitor | mode 3, and the BIOS's active display code (INT 10h AX=1A00h) is 07h or 0Bh (or 01h, 05h) | monochrome |
| CGA, EGA, VGA, MCGA on a colour monitor | mode 3 | colour |
| a CGA, or an EGA in mode 3, on a monochrome monitor (composite, or TTL taking CGA's signals) | cannot be known: the adapter does not know its monitor | colour, unless `--monochrome` |

`--monochrome` asks for monochrome whatever the PC says, for the last
row. On a CGA, `MODE BW80` before `ROGUE` does the same. A VGA on a
monochrome monitor already shows colours as greys (the BIOS sums them),
so the symbols stay readable even before rogue16 knows. DOSBox-X has no
VGA with a monochrome monitor, so that row is untested in emulation; it
is in the hardware checklist below.

## Reference

The reference is Epyx's DOS Rogue as sold today (`ROGUE.EXE`, 71,520
bytes, "(C)Copyright 1985 Epyx Incorporated", "A.I. Design"), run under
DOSBox-X, and Epyx's manual
([archived](https://britzl.github.io/roguearchive/files/misc/EpyxRogueDOSManual/manual.htm)),
whose list of symbols shows each glyph.

The game was observed, not read. A small resident program of our own
(not in this repository) hooked the timer interrupt, copied the 4,000
bytes of text-mode video memory to a file at intervals and whenever the
keyboard buffer was empty, and fed scripted keys into the BIOS keyboard
buffer. Ten random-walk games on `machine=cga` gave 5,103 screens.
Seven games on `mda`, and one each on `hercules` and on `cga` with
Epyx's `/bw` option, gave 3,678 more. The bytes and attributes
above were counted from these screens. No Epyx code, data, picture or
text is in rogue16: only the observed facts in the table, and this
description. rogue16's code is its own.

What was seen:

- **The game's own list of symbols** (`F2`, or `/` then `*`): each symbol with
  its attribute, as the table has it. In this list the passage is B2h
  (▓), but on the map it is always B1h (▒), so rogue16 uses B1h.
- **On the map**, every symbol has the list's attribute: the hero 01h/0Eh
  (3,452 cells), the floor FAh/0Ah, passages B1h/07h, walls and corners
  06h, doors CEh/06h, stairs F0h/A0h. Food is 05h/04h; the weapon,
  armour, ring and scroll are 09h; gold is 0Eh. Monsters are letters at
  07h.
- **The status line** is on line 23 in yellow (0Eh). Messages on line
  0 are 07h. The inventory is plain 07h text. Epyx's "More" prompt is
  reverse video (70h).
- **The screen's mode** is 3 with blinking on (CGA mode register 29h),
  so the stairs' A0h blinks.
- **On `mda` and `hercules`**, mode 7, every map symbol is the same byte
  with 07h. Epyx's More prompt and clock are 78h there.
- **`/bw` on `cga`** gives the same attributes as colour.

## Differences from Epyx's DOS Rogue

rogue16 is Rogue 5.4.4. It takes Epyx's look, not its game:

- The **status line** keeps 5.4.4's text (`Level: 1  Gold: 0  Hp: ...
  Exp: 1/0`). It is coloured yellow, as Epyx's (`Level:1 Hits:12(12)
  Str:16(16) Gold:0 Armor:5`) is.
- **Messages and prompts** are 5.4.4's: `--More--` is plain text, where
  Epyx shows a reverse-video "More". There is no clock, title picture or
  title box.
- **Standing in a passage**, Epyx shows the hero (7Eh) and monsters
  (70h) on a grey ground. rogue16 shows only what curses holds, not what
  lies under a monster, so it cannot tell. Reverse video in rogue16
  means Rogue's own standout, as in the Unix presentation.
- Epyx's passage in its symbol list is ▓ (B2h); its map uses ▒ (B1h), as
  rogue16 does.

## Limitations

- **Bolts.** A wand's bolt is drawn with `-`, `|`, `/` and `\` as it
  flies. In the DOS presentation `-` and `|` look like walls (═, ║), and
  `/` like a staff (τ). 5.4.4 has the same `/` ambiguity in ASCII. The
  bolt is gone at the next key.
- **Corners** follow what is visible. A wall end seen in a dark room
  with nothing beside it is ═ until its side wall is seen. A monster or
  the hero in the doorway under a corner keeps the corner. An object
  just inside the wall end of a dark room can make a ═ look like a
  corner until more is seen.
- **The font** is code page 437, which every PC's ROM font is. If DOS
  has loaded another code page into an EGA or VGA (`DISPLAY.SYS`,
  `MODE CON CP SELECT=850`), some symbols differ: in 850, F0h is a soft
  hyphen and E7h is þ. Use `--presentation=unix` then, or select 437.
- **Blinking** stairs need blinking on, which is how the BIOS sets a
  text mode. A program that turned blinking off (for 16 background
  colours) and left it off shows the stairs on bright green, not
  blinking. rogue16 does not change it.
- **Not remapped**: the symbols in the help screens, in `/` (identify)
  and in the discoveries list, which are text. The tombstone and the
  score list are also text.

## Tests

- `tests/unit.sh`: `tests/common/curstest.c` builds a room on `stdscr`
  and checks each painted byte and attribute, on DOS and on the host.
  It covers the corners (and that they come and go with their
  neighbours), walls, doors, the hero, floor, passage and every object,
  monsters and magic unchanged, standout as 70h, text and an overlay
  window not remapped, the status line, a full redraw, monochrome,
  `--monochrome`, and the Unix presentation. It saves and restores
  `stdscr` as Rogue's `state.c` does (each cell from `winch`, back with
  `mvwaddch`). The screen after must be the same bytes and attributes
  as before, for each of saved in DOS or Unix and restored in DOS or
  Unix, in colour and monochrome, with map punctuation in the message
  and status lines. Text must come back as text and map symbols as
  map symbols. It also checks the cursor: hidden, shown by
  `curs_set(1)` and while `wgetnstr` reads, and hidden again.
- `tests/present.sh` (`make test`): `ROGUET.EXE` with no option, on
  `cga`, `ega`, `vgaonly`, `mcga`, `cga_mono` (a CGA's monochrome
  monitor, which cannot be detected: colour), `mda` and `hercules`, must
  show the DOS presentation. The hero is 01h, the floor FAh and a corner C9h, each
  with its colour, or 07h on MDA and Hercules, where no cell has an
  attribute but 07h and 70h. The status line and inventory are Rogue's
  text. With `--presentation=unix`, each shows `@` and only 07h and 70h.
  The cursor is hidden on the DOS map, shown at the save's "File name:"
  prompt in both presentations, and never hidden in Unix. The same
  holds when Rogue starts with the cursor already hidden (shape 2000h,
  and 0F00h, set by `VIDEO.EXE`) on every machine, and the hidden shape
  is set back when Rogue ends. On the colour
  machines `--monochrome` gives the monochrome screen, and so does mode
  2 on `cga` (set by `VIDEO.EXE`). On `cga`, `ega`, `vgaonly`, `mda` and
  `hercules`, a game is saved and restored four ways: DOS to DOS, DOS to
  Unix, Unix to DOS and Unix to Unix. In each, the restored screen,
  lines 1 to 24 with every attribute and standout, must be the screen
  before the save as the restoring presentation showed it.
- `tests/compare.sh`: `doswalk` and `dosmonkey` (3,000 random commands)
  are played in the DOS presentation, and every screen's bytes and
  attributes on DOS must be the host build's. `doswalk` runs on every
  adapter, monochrome on `mda` and `hercules`. `dossave` saves in DOS and
  restores in Unix, and `unixsave` does the reverse. Each must be
  `save`, played all in Unix: the same save file byte for byte, outputs
  and exit statuses, screens after the restore, and score file. The
  differential games against upstream stay in the Unix presentation and
  select it explicitly (`--presentation=unix`).

## On real hardware

Not run yet (`docs/VERIFICATION.md`, "Hardware"). On each machine,
after the checklist there:

1. `ROGUE`: the first room is drawn in double lines with real corners,
   the hero is a smiley, and the floor is dots. No cursor blinks on
   the map. `S`, `n` shows it after "File name:"; Escape hides it
   again. On colour, check the
   colours against the table: a yellow hero, green floor, brown walls
   and a yellow status line.
2. Find stairs: ≡, blinking black on green (colour).
3. `i`: the inventory is plain text, its `)` and `]` unchanged.
4. On an MDA or Hercules card: everything readable, light grey, nothing
   underlined. On a VGA with a monochrome monitor (an IBM 8503, say):
   the same, without asking. On a CGA or EGA with a monochrome monitor:
   `ROGUE --monochrome`, or `MODE BW80` then `ROGUE` on a CGA, gives
   plain grey.
5. `S` to save, then `ROGUE --presentation=unix -r`: the same game,
   restored, in ASCII. Save again, then `ROGUE -r`: back in the DOS
   presentation.
6. On a CGA, note any snow. The DOS presentation writes the same cells
   as the Unix one, so it should be no worse.
