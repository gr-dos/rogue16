/*
 * curstest.c - a unit test of src/curses.c, on its own: the screen is a
 * stub (the cells written to it are kept, to be looked at) and nothing
 * else of Rogue is linked. Built for DOS (CURSTEST.EXE, with the
 * pinned libkitchen16's vsnprintf) and for the host (tests/unit.sh).
 * Prints a line for each check and "curstest: N passed, M failed";
 * the exit status is 1 if any failed.
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "curses.h"
#include "plat.h"

static int screen[PLAT_LINES][PLAT_COLS];
static int passed, failed;

void plat_scr_init(void) { }
void plat_scr_end(void) { }
void plat_put(int y, int x, int ch, int attr) { (void) attr; screen[y][x] = ch; }
void plat_cursor(int y, int x) { (void) y; (void) x; }
int  plat_getkey(void) { return 'q'; }
void plat_flushkeys(void) { }

static void
check(int ok, const char *what)
{
    printf("%s - %s\n", ok ? "ok" : "not ok", what);
    if (ok)
        passed++;
    else
        failed++;
}

/* Whether the window's cells from (0,0) on hold s, then a blank. */
static int
holds(WINDOW *w, const char *s)
{
    int i, n = (int) strlen(s);

    for (i = 0; i < n; i++)
        if ((char) (w->_y[i / COLS][i % COLS] & 0xff) != s[i])
            break;
    if (i == n && (char) (w->_y[n / COLS][n % COLS] & 0xff) == ' ')
        return 1;
    printf("# differs at %d; the first line holds: ", i);
    for (i = 0; i < COLS; i++)
        putchar((char) (w->_y[0][i] & 0xff));
    putchar('\n');
    return 0;
}

static char *
repeat(int n, int c)
{
    static char buf[1024];

    memset(buf, c, (size_t) n);
    buf[n] = '\0';
    return buf;
}

/* What wrote each cell (A_GLYPH, A_SCREEN), which winch leaves out. */
static void
kinds(void)
{
    WINDOW *full, *small;
    chtype c;

    full = newwin(LINES, COLS, 0, 0);       /* as Rogue's hw */
    small = newwin(3, 10, 2, 2);            /* as an inventory window */

    mvaddch(5, 5, '@');
    check(stdscr->_y[5][5] == ('@' | A_GLYPH), "waddch to stdscr: a glyph");
    check(mvinch(5, 5) == '@', "winch leaves the kind out");
    standout();
    mvaddch(5, 6, '-');
    standend();
    check(stdscr->_y[5][6] == ('-' | A_STANDOUT | A_GLYPH),
          "a standout glyph");
    check(mvinch(5, 6) == ('-' | A_STANDOUT), "winch keeps standout");
    mvaddstr(0, 0, "Hello");
    check(stdscr->_y[0][1] == ('e' | A_SCREEN), "waddstr to stdscr: text");
    mvprintw(23, 0, "Level: %d", 1);
    check(stdscr->_y[23][7] == ('1' | A_SCREEN), "printw to stdscr: text");
    mvwaddch(full, 3, 3, ':');
    check(full->_y[3][3] == (':' | A_GLYPH), "waddch to a full window: a glyph");
    mvwaddstr(full, 0, 0, "a) food");
    check(full->_y[0][3] == ('f' & A_CHARTEXT), "waddstr to it: no kind");
    mvwaddch(small, 0, 0, mvwinch(full, 0, 3));
    check(small->_y[0][0] == 'f', "waddch to a small window: no kind");
    c = mvinch(5, 6);
    mvaddch(5, 5, c);
    check(stdscr->_y[5][5] == ('-' | A_STANDOUT | A_GLYPH),
          "waddch of what winch gave: a glyph again");
    delwin(small);
    delwin(full);
    werase(stdscr);
}

int
main(void)
{
    WINDOW *w;
    char want[1024];
    int r;

    initscr();
    w = newwin(LINES, COLS, 0, 0);
    check(w != NULL, "newwin");

    r = mvwprintw(w, 0, 0, "%s %d %ld %c", "gold", (int) -32768, 70000L, 'x');
    check(r == OK && holds(w, "gold -32768 70000 x"), "printw formats");

    werase(w);
    r = mvwprintw(w, 0, 0, "%s", repeat(PRINTW_MAX, 'a'));
    check(r == OK && holds(w, repeat(PRINTW_MAX, 'a')),
          "printw of PRINTW_MAX (511) characters: all of them, OK");

    werase(w);
    r = mvwprintw(w, 0, 0, "%s", repeat(PRINTW_MAX + 1, 'b'));
    check(r == ERR && holds(w, repeat(PRINTW_MAX, 'b')),
          "printw of 512: the first 511, then ERR");

    werase(w);
    r = mvwprintw(w, 0, 0, "%s%s", repeat(600, 'c'), "and more");
    strcpy(want, repeat(PRINTW_MAX, 'c'));
    check(r == ERR && holds(w, want), "printw of 608: the first 511, then ERR");

    werase(w);
    r = mvwprintw(w, 0, 0, "%d%s", 12345, repeat(800, 'd'));
    strcpy(want, "12345");
    strcat(want, repeat(PRINTW_MAX - 5, 'd'));
    check(r == ERR && holds(w, want), "printw of 805 from a number on: 511, then ERR");

    /* what is after the cut is not written past the buffer: a second
       printw is whole */
    werase(w);
    r = mvwprintw(w, 0, 0, "%s", "after");
    check(r == OK && holds(w, "after"), "printw after a cut one");

    r = mvwprintw(w, LINES - 1, COLS - 3, "%s", "toolong");
    check(r == ERR, "printw off the end of the window: ERR");

    wrefresh(w);
    check(screen[0][0] == 'a' && screen[0][4] == 'r', "refresh shows the window");
    delwin(w);

    kinds();
    endwin();
    printf("curstest: %d passed, %d failed\n", passed, failed);
    return failed ? 1 : 0;
}
