/*
 * curses.h - rogue16's curses: only the part of the curses interface
 * Rogue 5.4.4 uses (docs/DESIGN.md, "Curses"), over the screen and
 * keyboard of src/plat.h.  Not a general curses library.
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#ifndef ROGUE16_CURSES_H
#define ROGUE16_CURSES_H

#include <stdio.h>
#include <stdarg.h>

/* The most characters one printw call writes (src/curses.c). */
#define PRINTW_MAX 511

typedef unsigned char bool;
typedef unsigned short chtype;

#ifndef TRUE
#define TRUE  1
#define FALSE 0
#endif
#define ERR   (-1)
#define OK    0

/* A cell: the character in the low byte, attributes above it. */
#define A_CHARTEXT 0x00ffU
#define A_STANDOUT 0x0100U
#define A_ATTRIBUTES 0xff00U

/*
 * rogue16: what wrote a cell, for the presentation (src/present.c).
 * winch leaves these out, so Rogue never sees them; they are not saved.
 *   A_GLYPH   one character added by waddch to a window the size of the
 *             screen (stdscr, Rogue's hw), on the map's lines
 *             (present_map_line): a map symbol
 *   A_SCREEN  other text in stdscr: what waddstr or printw add (messages,
 *             the status line, the tombstone), and waddch off the map
 * A cell with neither is text in another window, or a blank.
 */
#define A_GLYPH  0x0200U
#define A_SCREEN 0x0400U
#define A_KIND   (A_GLYPH | A_SCREEN)

/* Keys that the keyboard gives besides characters (src/plat.h). */
#define KEY_CODE_YES 0x100

typedef struct _win_st {
    short _cury, _curx;     /* cursor, relative to the window */
    short _maxy, _maxx;     /* number of lines and columns */
    short _begy, _begx;     /* top left corner on the screen */
    chtype _attrs;          /* attributes added by waddch */
    bool _clear;            /* clearok: clear the screen on refresh */
    bool _leaveit;            /* leaveok: leave the cursor where it falls */
    bool _touched;          /* changed or moved since its last refresh */
    bool _sub;              /* a subwindow: its lines are its parent's */
    chtype **_y;            /* the lines */
    short *_firstch;        /* first changed column of each line, or -1 */
    short *_lastch;         /* last changed column of each line */
} WINDOW;

extern WINDOW *stdscr, *curscr;
extern int LINES, COLS;

WINDOW *initscr(void);
int     endwin(void);
bool    isendwin(void);
WINDOW *newwin(int lines, int cols, int y, int x);
WINDOW *subwin(WINDOW *orig, int lines, int cols, int y, int x);
int     delwin(WINDOW *win);
int     mvwin(WINDOW *win, int y, int x);

int     wmove(WINDOW *win, int y, int x);
int     waddch(WINDOW *win, chtype ch);
int     waddstr(WINDOW *win, const char *s);
int     wprintw(WINDOW *win, const char *fmt, ...);
int     mvwprintw(WINDOW *win, int y, int x, const char *fmt, ...);
int     printw(const char *fmt, ...);
int     mvprintw(int y, int x, const char *fmt, ...);
chtype  winch(WINDOW *win);
int     wclrtoeol(WINDOW *win);
int     werase(WINDOW *win);
int     wclear(WINDOW *win);
int     wstandout(WINDOW *win);
int     wstandend(WINDOW *win);
int     touchwin(WINDOW *win);
int     clearok(WINDOW *win, bool bf);
int     leaveok(WINDOW *win, bool bf);
int     wrefresh(WINDOW *win);
int     wgetch(WINDOW *win);
int     wgetnstr(WINDOW *win, char *str, int n);
int     mvcur(int oldrow, int oldcol, int newrow, int newcol);
int     curs_set(int visibility);
int     flushinp(void);
int     baudrate(void);
char   *unctrl(chtype c);
int     erasechar(void);
int     killchar(void);

/* Terminal modes: a PC console is always "raw", without echo. */
#define raw()           ((void) 0)
#define noraw()         ((void) 0)
#define cbreak()        ((void) 0)
#define nocbreak()      ((void) 0)
#define echo()          ((void) 0)
#define noecho()        ((void) 0)
#define halfdelay(t)    ((void) 0)
#define keypad(w, b)    ((void) 0)
#define idlok(w, b)     ((void) 0)

#define getyx(w, y, x)  ((y) = (w)->_cury, (x) = (w)->_curx)
#define getmaxy(w)      ((w)->_maxy)
#define getmaxx(w)      ((w)->_maxx)

#define addch(c)            waddch(stdscr, (c))
#define addstr(s)           waddstr(stdscr, (s))
#define move(y, x)          wmove(stdscr, (y), (x))
#define clear()             wclear(stdscr)
#define erase()             werase(stdscr)
#define clrtoeol()          wclrtoeol(stdscr)
#define inch()              winch(stdscr)
#define refresh()           wrefresh(stdscr)
#define standout()          wstandout(stdscr)
#define standend()          wstandend(stdscr)
#define getch()             wgetch(stdscr)
#define mvaddch(y, x, c)    (wmove(stdscr, (y), (x)) == ERR ? ERR : waddch(stdscr, (c)))
#define mvaddstr(y, x, s)   (wmove(stdscr, (y), (x)) == ERR ? ERR : waddstr(stdscr, (s)))
#define mvinch(y, x)        (wmove(stdscr, (y), (x)) == ERR ? (chtype) ERR : winch(stdscr))
#define mvwaddch(w, y, x, c) (wmove((w), (y), (x)) == ERR ? ERR : waddch((w), (c)))
#define mvwaddstr(w, y, x, s) (wmove((w), (y), (x)) == ERR ? ERR : waddstr((w), (s)))
#define mvwinch(w, y, x)    (wmove((w), (y), (x)) == ERR ? (chtype) ERR : winch(w))

#endif
