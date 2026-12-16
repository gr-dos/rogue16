/*
 * present.c - how the cells of the screen are shown (src/present.h).
 *
 * The Unix presentation shows each cell as curses holds it: the
 * character, light grey (07h), or reverse video (70h) for standout.
 *
 * The DOS presentation shows Rogue's map symbols as Epyx's DOS Rogue
 * does, by the bytes and attributes observed on its screens
 * (docs/PRESENTATION.md has the table and where each came from).  Only
 * a map symbol is remapped: a cell curses marked A_GLYPH (one character
 * that waddch put in stdscr or hw), on the map's lines, 1 to LINES - 3.
 * Text, which waddstr and printw write, keeps its characters: messages,
 * the status line, the inventory, the tombstone.  The status line,
 * LINES - 2, is yellow, as Epyx's is.
 *
 * A room's corners are '-' in Rogue, as its top and bottom walls are;
 * the DOS presentation draws them from the cells around them: a '-'
 * with a wall to one side only (left or right), and a wall or door
 * above or below it only, is a corner.  So painting a cell repaints the
 * '-' cells beside it, whose corner it may make or unmake.
 *
 * On a monochrome screen (plat_colour is 0: MDA, Hercules, the
 * black-and-white mode 2, or a VGA's or MCGA's monochrome monitor), or
 * with --monochrome (present_mono), every cell is 07h, or 70h for
 * standout, as Epyx's are on an MDA; the symbols are the same.
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#include "curses.h"
#include "plat.h"
#include "present.h"

/* The host build of upstream's sources, which has no --presentation,
   is built with PRESENT_DEFAULT=PRESENT_UNIX (the Makefile). */
#ifndef PRESENT_DEFAULT
#define PRESENT_DEFAULT PRESENT_DOS
#endif

int present_mode = PRESENT_DEFAULT;
int present_mono = 0;

/* The IBM attributes the DOS presentation uses, by their colours. */
#define BROWN    0x06
#define MAGENTA  0x05
#define RED      0x04
#define LBLUE    0x09
#define LGREEN   0x0a
#define YELLOW   0x0e
#define STAIRS   0xa0           /* black on green, blinking */

/* The cell of curscr at y,x; a blank outside the screen. */
static chtype
at(int y, int x)
{
    if (y < 0 || x < 0 || y >= LINES || x >= COLS)
        return (chtype) ' ';
    return curscr->_y[y][x];
}

int
present_map_line(int y)
{
    return y >= 1 && y <= LINES - 3;
}

/* The map symbol in a cell, or 0 if it holds none. */
static int
glyph(chtype c)
{
    return (c & A_GLYPH) ? (int) (c & A_CHARTEXT) : 0;
}

/* Whether a cell beside a '-' is part of a room's wall: a symbol, but
   not a blank or a passage. */
static int
wallish(chtype c)
{
    int g = glyph(c);

    return g != 0 && g != ' ' && g != '#';
}

/* Whether a cell above or below a '-' is part of a room's side: as
   wallish, but not a floor either (the inside of the room). */
static int
sideish(chtype c)
{
    return wallish(c) && glyph(c) != '.';
}

/* The byte of a '-' at y,x: a corner, or a horizontal wall. */
static int
hwall(int y, int x)
{
    int left = wallish(at(y, x - 1)), right = wallish(at(y, x + 1));
    int up = sideish(at(y - 1, x)), down = sideish(at(y + 1, x));

    if (left != right)
    {
        if (down && !up)
            return right ? 0xc9 : 0xbb;         /* top left, top right */
        if (up && !down)
            return right ? 0xc8 : 0xbc;         /* bottom left, right */
    }
    return 0xcd;
}

/* Paint cell y,x as the presentation shows it. */
static void
put(int y, int x)
{
    chtype c = at(y, x);
    int ch = (int) (c & A_CHARTEXT), attr = PLAT_NORMAL;
    int colour;

    if (present_mode == PRESENT_DOS)
    {
        colour = plat_colour() && !present_mono;
        if (present_map_line(y) && (c & A_GLYPH))
        {
            switch (ch)
            {
            case '@': ch = 0x01; attr = YELLOW; break;      /* the hero */
            case '.': ch = 0xfa; attr = LGREEN; break;      /* floor */
            case '#': ch = 0xb1; break;                     /* passage */
            case '+': ch = 0xce; attr = BROWN; break;       /* door */
            case '-': ch = hwall(y, x); attr = BROWN; break;
            case '|': ch = 0xba; attr = BROWN; break;
            case '%': ch = 0xf0; attr = STAIRS; break;
            case '^': ch = 0x04; attr = MAGENTA; break;     /* trap */
            case '*': ch = 0x0f; attr = YELLOW; break;      /* gold */
            case ':': ch = 0x05; attr = RED; break;         /* food */
            case ')': ch = 0x18; attr = LBLUE; break;       /* weapon */
            case ']': ch = 0x08; attr = LBLUE; break;       /* armour */
            case '?': ch = 0x0d; attr = LBLUE; break;       /* scroll */
            case '!': ch = 0xad; attr = LBLUE; break;       /* potion */
            case '=': ch = 0x09; attr = LBLUE; break;       /* ring */
            case '/': ch = 0xe7; attr = LBLUE; break;       /* stick */
            case ',': ch = 0x0c; attr = LBLUE; break;       /* amulet */
            default: break;     /* monsters, magic ($), blanks: as they are */
            }
        }
        else if (y == LINES - 2 && (c & (A_GLYPH | A_SCREEN)))
            attr = YELLOW;                              /* the status line */
        if (!colour)
            attr = PLAT_NORMAL;
    }
    if (ch == ' ')
        attr = PLAT_NORMAL;     /* a blank looks the same in any colour */
    if (c & A_STANDOUT)
        attr = PLAT_STANDOUT;
    plat_put(y, x, ch, attr);
}

int
present_cursor(void)
{
    return present_mode == PRESENT_UNIX;
}

void
present_paint(int y, int x)
{
    put(y, x);
    if (present_mode == PRESENT_DOS && present_map_line(y))
    {
        if (glyph(at(y, x - 1)) == '-')
            put(y, x - 1);
        if (glyph(at(y, x + 1)) == '-')
            put(y, x + 1);
        if (present_map_line(y - 1) && glyph(at(y - 1, x)) == '-')
            put(y - 1, x);
        if (present_map_line(y + 1) && glyph(at(y + 1, x)) == '-')
            put(y + 1, x);
    }
}
