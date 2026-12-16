/*
 * curses.c - rogue16's curses (src/curses.h): windows held in memory and
 * copied to the screen of src/plat.h by wrefresh.  It implements the
 * calls Rogue 5.4.4 makes, as ncurses behaves for them; nothing else.
 * docs/DESIGN.md, "Layers", says what it covers.
 *
 * Its memory comes from src/alloc.c, which ends the game when there is
 * none: Rogue uses the windows it makes without checking for a null
 * pointer (hw = newwin(...)), so newwin and subwin return NULL only for
 * a size or place that cannot be.
 *
 * curscr holds what is on the screen.  wrefresh copies the window's
 * changed cells to the screen where they differ from curscr; with
 * clearok on the window or on curscr it repaints the whole screen.
 * src/present.c says how each cell of curscr is shown.
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#include <stdlib.h>
#include <string.h>
#include "alloc.h"
#include "curses.h"
#include "plat.h"
#include "present.h"

WINDOW *stdscr = NULL, *curscr = NULL;
int LINES = 0, COLS = 0;

static bool started = FALSE;    /* initscr has been called */
static bool ended = TRUE;       /* the screen is not in curses mode */
static int visibility = 1;      /* curs_set: 0 invisible, 1 or 2 seen */
static int shown = -1;          /* what the last refresh showed, or -1 */

#define BLANK ((chtype) ' ')

/* Mark columns first to last of line y as changed. */
static void
touchline(WINDOW *win, int y, int first, int last)
{
    if (win->_firstch[y] < 0 || first < win->_firstch[y])
        win->_firstch[y] = (short) first;
    if (last > win->_lastch[y])
        win->_lastch[y] = (short) last;
    win->_touched = TRUE;
}

static WINDOW *
allocwin(int lines, int cols, int y, int x)
{
    WINDOW *win;
    int i;

    if (lines <= 0 || cols <= 0)
        return NULL;
    win = (WINDOW *) rogue16_calloc(1, sizeof(WINDOW));
    win->_y = (chtype **) rogue16_malloc(lines * sizeof(chtype *));
    win->_firstch = (short *) rogue16_malloc(lines * sizeof(short));
    win->_lastch = (short *) rogue16_malloc(lines * sizeof(short));
    win->_maxy = (short) lines;
    win->_maxx = (short) cols;
    win->_begy = (short) y;
    win->_begx = (short) x;
    for (i = 0; i < lines; i++)
    {
        win->_firstch[i] = -1;
        win->_lastch[i] = -1;
    }
    return win;
}

WINDOW *
newwin(int lines, int cols, int y, int x)
{
    WINDOW *win;
    chtype *cells;
    int i, n;

    if (lines == 0)
        lines = LINES - y;
    if (cols == 0)
        cols = COLS - x;
    win = allocwin(lines, cols, y, x);
    if (win == NULL)
        return NULL;
    cells = (chtype *) rogue16_malloc(lines * cols * sizeof(chtype));
    for (n = lines * cols, i = 0; i < n; i++)
        cells[i] = BLANK;
    for (i = 0; i < lines; i++)
        win->_y[i] = cells + i * cols;
    return win;
}

/* A window inside orig, sharing its cells; y and x are screen positions. */
WINDOW *
subwin(WINDOW *orig, int lines, int cols, int y, int x)
{
    WINDOW *win;
    int i, oy, ox;

    oy = y - orig->_begy;
    ox = x - orig->_begx;
    if (lines == 0)
        lines = orig->_maxy - oy;
    if (cols == 0)
        cols = orig->_maxx - ox;
    if (oy < 0 || ox < 0 || oy + lines > orig->_maxy || ox + cols > orig->_maxx)
        return NULL;
    win = allocwin(lines, cols, y, x);
    if (win == NULL)
        return NULL;
    win->_sub = TRUE;
    for (i = 0; i < lines; i++)
        win->_y[i] = orig->_y[oy + i] + ox;
    return win;
}

int
delwin(WINDOW *win)
{
    if (win == NULL)
        return ERR;
    if (!win->_sub)
        free(win->_y[0]);
    free(win->_y);
    free(win->_firstch);
    free(win->_lastch);
    free(win);
    return OK;
}

int
mvwin(WINDOW *win, int y, int x)
{
    if (y < 0 || x < 0 || y + win->_maxy > LINES || x + win->_maxx > COLS)
        return ERR;
    win->_begy = (short) y;
    win->_begx = (short) x;
    return OK;
}

WINDOW *
initscr(void)
{
    if (!started)
    {
        LINES = PLAT_LINES;
        COLS = PLAT_COLS;
        stdscr = newwin(LINES, COLS, 0, 0);
        curscr = newwin(LINES, COLS, 0, 0);
        visibility = present_cursor();
        started = TRUE;
    }
    plat_scr_init();
    ended = FALSE;
    curscr->_clear = TRUE;      /* the first refresh paints the screen */
    return stdscr;
}

int
endwin(void)
{
    if (!ended)
    {
        plat_scr_end();         /* which shows the cursor */
        shown = -1;
        ended = TRUE;
    }
    return OK;
}

bool
isendwin(void)
{
    return (bool) (started && ended);
}

int
wmove(WINDOW *win, int y, int x)
{
    if (y < 0 || x < 0 || y >= win->_maxy || x >= win->_maxx)
        return ERR;
    win->_cury = (short) y;
    win->_curx = (short) x;
    win->_touched = TRUE;
    return OK;
}

/* Put one printable cell at the cursor and move past it. */
static int
putcell(WINDOW *win, chtype c)
{
    int y = win->_cury, x = win->_curx;

    if (win->_y[y][x] != c)
    {
        win->_y[y][x] = c;
        touchline(win, y, x, x);
    }
    win->_touched = TRUE;
    if (++x < win->_maxx)
    {
        win->_curx = (short) x;
        return OK;
    }
    if (++y < win->_maxy)
    {
        win->_cury = (short) y;
        win->_curx = 0;
        return OK;
    }
    /* the bottom right corner: no scrolling, the cursor stays there */
    return ERR;
}

/* waddch, with kind (A_GLYPH, A_SCREEN or 0) for the cells it writes. */
static int
addch_kind(WINDOW *win, chtype ch, chtype kind)
{
    chtype attrs = (chtype) (((ch & A_ATTRIBUTES) & ~A_KIND)
                             | win->_attrs | kind);
    unsigned c = ch & A_CHARTEXT;
    char *s;

    switch (c)
    {
    case '\n':
        wclrtoeol(win);
        win->_curx = 0;
        if (win->_cury + 1 >= win->_maxy)
            return ERR;
        win->_cury++;
        return OK;
    case '\r':
        win->_curx = 0;
        win->_touched = TRUE;
        return OK;
    case '\b':
        if (win->_curx > 0)
            win->_curx--;
        win->_touched = TRUE;
        return OK;
    case '\t':
        do
            if (putcell(win, (chtype) (' ' | attrs)) == ERR)
                return ERR;
        while (win->_curx % 8 != 0);
        return OK;
    default:
        if (c < ' ' || c == 0x7f)
        {
            for (s = unctrl((chtype) c); *s != '\0'; s++)
                if (putcell(win, (chtype) ((unsigned char) *s | attrs)) == ERR)
                    return ERR;
            return OK;
        }
        return putcell(win, (chtype) (c | attrs));
    }
}

/*
 * A single character in a window the size of the screen is a map symbol
 * on the map's lines; elsewhere it is text, as waddstr's (A_SCREEN in
 * stdscr).  So where a character goes, not only how, says what it is,
 * and rs_read_window, which puts every saved cell back with waddch,
 * gives each the kind it had: only Rogue's map is on the map's lines
 * whenever it can save.
 */
int
waddch(WINDOW *win, chtype ch)
{
    chtype kind = win == stdscr ? A_SCREEN : 0;

    if (win->_maxy == LINES && win->_maxx == COLS
        && present_map_line(win->_cury))
        kind = A_GLYPH;
    return addch_kind(win, ch, kind);
}

int
waddstr(WINDOW *win, const char *s)
{
    chtype kind = win == stdscr ? A_SCREEN : 0;

    while (*s != '\0')
        if (addch_kind(win, (chtype) (unsigned char) *s++, kind) == ERR)
            return ERR;
    return OK;
}

static int
vwprintw(WINDOW *win, const char *fmt, va_list ap)
{
    /*
     * Rogue's longest is a line of the screen; the rest of a longer one
     * is cut off, and ERR says so (ncurses's has no limit).
     */
    static char buf[PRINTW_MAX + 1];
    int n;

    n = vsnprintf(buf, sizeof buf, fmt, ap);
    if (n < 0)
        return ERR;
    if (waddstr(win, buf) == ERR || n > PRINTW_MAX)
        return ERR;
    return OK;
}

int
wprintw(WINDOW *win, const char *fmt, ...)
{
    va_list ap;
    int r;

    va_start(ap, fmt);
    r = vwprintw(win, fmt, ap);
    va_end(ap);
    return r;
}

int
mvwprintw(WINDOW *win, int y, int x, const char *fmt, ...)
{
    va_list ap;
    int r;

    if (wmove(win, y, x) == ERR)
        return ERR;
    va_start(ap, fmt);
    r = vwprintw(win, fmt, ap);
    va_end(ap);
    return r;
}

int
printw(const char *fmt, ...)
{
    va_list ap;
    int r;

    va_start(ap, fmt);
    r = vwprintw(stdscr, fmt, ap);
    va_end(ap);
    return r;
}

int
mvprintw(int y, int x, const char *fmt, ...)
{
    va_list ap;
    int r;

    if (wmove(stdscr, y, x) == ERR)
        return ERR;
    va_start(ap, fmt);
    r = vwprintw(stdscr, fmt, ap);
    va_end(ap);
    return r;
}

chtype
winch(WINDOW *win)
{
    return (chtype) (win->_y[win->_cury][win->_curx] & ~A_KIND);
}

int
wclrtoeol(WINDOW *win)
{
    int y = win->_cury, x;
    chtype *line = win->_y[y];

    for (x = win->_curx; x < win->_maxx; x++)
        if (line[x] != BLANK)
        {
            line[x] = BLANK;
            touchline(win, y, x, x);
        }
    win->_touched = TRUE;
    return OK;
}

int
werase(WINDOW *win)
{
    int y, x;

    for (y = 0; y < win->_maxy; y++)
        for (x = 0; x < win->_maxx; x++)
            win->_y[y][x] = BLANK;
    win->_cury = win->_curx = 0;
    touchwin(win);
    return OK;
}

int
wclear(WINDOW *win)
{
    werase(win);
    win->_clear = TRUE;
    return OK;
}

int
wstandout(WINDOW *win)
{
    win->_attrs = A_STANDOUT;
    return OK;
}

int
wstandend(WINDOW *win)
{
    win->_attrs = 0;
    return OK;
}

int
touchwin(WINDOW *win)
{
    int y;

    for (y = 0; y < win->_maxy; y++)
    {
        win->_firstch[y] = 0;
        win->_lastch[y] = (short) (win->_maxx - 1);
    }
    win->_touched = TRUE;
    return OK;
}

int
clearok(WINDOW *win, bool bf)
{
    win->_clear = bf;
    return OK;
}

int
leaveok(WINDOW *win, bool bf)
{
    win->_leaveit = bf;
    return OK;
}

int
wrefresh(WINDOW *win)
{
    int y, x, sy, sx, first, last;
    bool repaint;

    if (!started)
        return ERR;
    if (ended)
    {
        plat_scr_init();
        ended = FALSE;
    }
    repaint = (bool) (win == curscr || win->_clear || curscr->_clear);
    if (win != curscr)
    {
        if (win->_clear)
            touchwin(win);
        for (y = 0; y < win->_maxy; y++)
        {
            first = win->_firstch[y];
            if (first < 0)
                continue;
            last = win->_lastch[y];
            sy = win->_begy + y;
            for (x = first; x <= last; x++)
            {
                sx = win->_begx + x;
                if (sy >= LINES || sx >= COLS)
                    break;
                if (curscr->_y[sy][sx] != win->_y[y][x])
                {
                    curscr->_y[sy][sx] = win->_y[y][x];
                    if (!repaint)
                        present_paint(sy, sx);
                }
            }
            win->_firstch[y] = win->_lastch[y] = -1;
        }
        if (!win->_leaveit)
        {
            curscr->_cury = (short) (win->_begy + win->_cury);
            curscr->_curx = (short) (win->_begx + win->_curx);
        }
    }
    if (repaint)
    {
        for (sy = 0; sy < LINES; sy++)
            for (sx = 0; sx < COLS; sx++)
                present_paint(sy, sx);
        win->_clear = FALSE;
        curscr->_clear = FALSE;
    }
    plat_cursor(curscr->_cury, curscr->_curx);
    shown = visibility != 0;
    plat_cursor_show(shown);
    win->_touched = FALSE;
    return OK;
}

int
wgetch(WINDOW *win)
{
    if (win->_touched || shown != (visibility != 0))
        wrefresh(win);
    return plat_getkey();
}

/*
 * Read a line without echo, as wgetnstr does with noecho set; the cursor
 * is shown while it reads (curs_set).
 */
int
wgetnstr(WINDOW *win, char *str, int n)
{
    int c, len = 0, was = curs_set(1);

    for (;;)
    {
        c = wgetch(win);
        if (c == '\r' || c == '\n')
            break;
        if (c == erasechar())
        {
            if (len > 0)
                len--;
        }
        else if (c == killchar())
            len = 0;
        else if (c < KEY_CODE_YES && len < n)
            str[len++] = (char) c;
    }
    str[len] = '\0';
    curs_set(was);
    return OK;
}

int
mvcur(int oldrow, int oldcol, int newrow, int newcol)
{
    (void) oldrow;
    (void) oldcol;
    if (started)
    {
        curscr->_cury = (short) newrow;
        curscr->_curx = (short) newcol;
    }
    plat_cursor(newrow, newcol);
    return OK;
}

/*
 * Whether the cursor is seen: 0 not, 1 or 2 (very visible, the same
 * here) seen; returns what it was.  initscr starts it as the
 * presentation says (src/present.c: seen in Unix's, not in DOS's).  The
 * next refresh shows the change.
 */
int
curs_set(int vis)
{
    int was = visibility;

    if (vis < 0 || vis > 2)
        return ERR;
    visibility = vis;
    return was;
}

int
flushinp(void)
{
    plat_flushkeys();
    return OK;
}

/*
 * A console is not a slow terminal (Rogue turns on terse at 1200 or
 * less).  9600, since 38400 is not an int on DOS.
 */
int
baudrate(void)
{
    return 9600;
}

char *
unctrl(chtype c)
{
    static char buf[3];

    c &= A_CHARTEXT;
    if (c < ' ' || c == 0x7f)
    {
        buf[0] = '^';
        buf[1] = (char) (c == 0x7f ? '?' : c + '@');
        buf[2] = '\0';
    }
    else
    {
        buf[0] = (char) c;
        buf[1] = '\0';
    }
    return buf;
}

/* The PC's backspace key, and the Unix default line kill, ^U. */
int
erasechar(void)
{
    return '\b';
}

int
killchar(void)
{
    return 'U' & 037;
}
