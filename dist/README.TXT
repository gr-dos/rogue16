rogue16 @VERSION@: Rogue 5.4.4 for 16-bit DOS
==========================================

Rogue: Exploring the Dungeons of Doom, by Michael Toy, Ken Arnold and
Glenn Wichman, as version 5.4.4 has it: the same dungeons, monsters,
commands and screens, on any PC with an 8088 or better, DOS 3 or later,
and an MDA, Hercules, CGA, EGA or VGA display in 80x25 text mode.

  https://github.com/gr-dos/rogue16


Installing
----------

ROGUE.EXE is the whole game. It needs nothing set in the environment,
so it can go anywhere, on any drive. Unzip the package in C:\GAMES, say:

    C:\GAMES\ROGUE.BAT               runs the game, from C:\GAMES
    C:\GAMES\ROGUE16\ROGUE.EXE      the game
    C:\GAMES\ROGUE16\ROGUE.DOC      A Guide to the Dungeons of Doom
    C:\GAMES\ROGUE16\README.TXT     this file
    C:\GAMES\ROGUE16\COPYING.TXT    the license notices of ROGUE.EXE
    C:\GAMES\ROGUE16\ROGUE16.LIC    rogue16's own license

In C:\GAMES, type ROGUE: ROGUE.BAT runs ROGUE16\ROGUE.EXE, with what
you typed after ROGUE. Or run ROGUE.EXE by
its full name, C:\GAMES\ROGUE16\ROGUE.EXE, from any directory. It needs
no PATH, and about 200 KB of free conventional memory: a 256 KB PC will
do. This is the layout of GR-DOS's C:\GAMES, which ships rogue16.


Playing
-------

    ROGUE              a new game
    ROGUE -r           go on with the saved game
    ROGUE ROGUE.SAV    go on with the saved game in that file
    ROGUE -s           the top ten scores
    ROGUE --help       these, and the presentations

The map is drawn with the PC's own symbols and colours, as Epyx's DOS
Rogue drew it: a smiley for you, double-line walls, coloured objects,
in grey on a monochrome screen. To see Rogue 5.4.4's letters and
punctuation instead (@ for you, - and | for walls), add
--presentation=unix to any of the above (or --presentation unix);
--presentation=dos is the default. Either one restores a game saved in
the other. MDA, Hercules and a VGA's monochrome monitor get grey by
themselves; on a CGA or EGA driving a monochrome monitor, add
--monochrome.

ROGUE.DOC, and the / command (what is this?), use the letters; on the
DOS screen they are:

    @  you: a smiley              *  gold: a sun
    .  floor: a small dot         :  food: a club
    #  passage: a shaded block    )  weapon: an up arrow
    +  door: a double cross       ]  armour: a dark square
    -  |  walls: double lines     ?  scroll: a note
    %  stairs: three bars         !  potion: an upside-down !
    ^  trap: a diamond            =  ring: a circle
    A-Z  monsters, as letters     /  staff or wand: a tau
                                  ,  the Amulet of Yendor: a female sign

ROGUE.DOC tells how to play. Type ? in the game for the commands, and
Q to quit; S saves the game and ends the program. The cursor keys and
Home, PgUp, End and PgDn move as h j k l y u b n, and with Ctrl they
run; the 5 of the keypad rests, as . does.

The game is saved, and the top ten scores kept, in the directory
ROGUE.EXE is in, whatever directory it was run from:

    ROGUE.SAV    the saved game, named when you save; ROGUE -r reads it,
                 and the game deletes it once it is restored
    ROGUE.SCR    the top ten scores

To save elsewhere, type another name when the game asks for one, or set
the file option: SET ROGUEOPTS=file=A:\MINE.SAV. ROGUEOPTS takes
Rogue's other options too (ROGUE.DOC, "Options"), such as
SET ROGUEOPTS=name=Rodney,terse. A saved game is in Rogue 5.4.4's own
format, as it writes it on a 32-bit PC.

To keep saves and scores apart from the game, as GR-DOS does, set
GRSAVE to a directory: SET GRSAVE=D:\SAVES. Then both go in a directory
of it named after ROGUE.EXE's, D:\SAVES\ROGUE16, which the game makes
when it starts, if it is not there. A name with no drive or directory
(MINE.SAV), typed or set with ROGUEOPTS, or given as ROGUE MINE.SAV, is
in D:\SAVES\ROGUE16 too; one with a drive or directory (A:MINE.SAV,
.\MINE.SAV) is used as it is. Spaces around GRSAVE's value, and a \ at
its end, do not matter; empty, it is not used. If GRSAVE is set but
cannot be used (its directory cannot be made or written, ROGUE.EXE is
in a root directory, or GRSAVE, ROGUE16 and an 8.3 name would pass
DOS's 79 characters), the game says why and does not start: it never
saves beside ROGUE.EXE instead. Set GRSAVE to a directory that can be
written, or clear it: SET GRSAVE=


What is different from Rogue 5.4.4 on Unix
-------------------------------------------

The game is the same. What a Unix terminal did, DOS does its own way:

- The map is in the PC's symbols and colours, unless you ask for
  --presentation=unix (above). Messages and the inventory are Rogue's
  own text either way.
- The save file is ROGUE.SAV, not rogue.save in your home directory,
  and the score file is ROGUE.SCR, beside ROGUE.EXE, or in GRSAVE's
  directory (above).
- There is no lock on the score file, as DOS runs one program at a time.
- ! runs COMMAND.COM (or COMSPEC); type EXIT to come back.
- Ctrl-C asks whether to quit, as an interrupt did on Unix.
- Ctrl-Z is not a command: DOS has no jobs to stop.
- The 5 of the keypad rests (.), where 5.4.4's curses took it as u.

The project's docs/DESIGN.md has the details.


Files
-----

    ..\ROGUE.BAT the launcher, beside the ROGUE16 directory
    ROGUE.EXE    the game
    ROGUE.DOC    A Guide to the Dungeons of Doom, by Michael C. Toy and
                 Kenneth C. R. C. Arnold, from Rogue 5.4.4
    README.TXT   this file
    COPYING.TXT  the license notices of everything in ROGUE.EXE: Rogue's
                 (Toy, Arnold and Wichman; Kisseberth; Burren), rogue16's,
                 and those of libc16 and libkitchen16, its C library
    ROGUE16.LIC  rogue16's license (MIT), also in COPYING.TXT

Built from github.com/gr-dos/rogue16, version @VERSION@, with Rogue 5.4.4
from rogueforge.net, Open Watcom C, libc16 @LIBC16@ and libkitchen16
@LIBK16@.
