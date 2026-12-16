/*
 * curstest.c - a unit test of src/curses.c, on its own: the screen is a
 * stub (the cells written to it are kept, to be looked at) and nothing
 * else of Rogue is linked; and of src/savedir.c, GRSAVE's directory. Built for DOS (CURSTEST.EXE, with the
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
#include "present.h"
#include "savedir.h"

static int screen[PLAT_LINES][PLAT_COLS], attrs[PLAT_LINES][PLAT_COLS];
static int colour = 1;
static int shown = 1;                   /* plat_cursor_show's last */
static const char *keys = "";           /* plat_getkey's, then 'q' */
static int shown_at_key = -1;           /* shown, when a key was read */
static int passed, failed;

void plat_scr_init(void) { }
void plat_scr_end(void) { }
void plat_put(int y, int x, int ch, int attr) { screen[y][x] = ch; attrs[y][x] = attr; }
void plat_cursor(int y, int x) { (void) y; (void) x; }
int  plat_colour(void) { return colour; }
void plat_cursor_show(int on) { shown = on; }
int  plat_getkey(void)
{
    shown_at_key = shown;
    return *keys != '\0' ? (unsigned char) *keys++ : 'q';
}
void plat_flushkeys(void) { }

static void check(int ok, const char *what);

/*
 * savedir(GRSAVE, PROGDIR) gives WANT, with a GRSAVE part of N
 * characters; or, with N 0 or less, leaves the directory as it was.
 */
static int
sd(const char *grsave, const char *progdir, const char *want, int n)
{
    char dir[SAVEDIR_MAX] = "(as it was)";

    return savedir(grsave, progdir, dir) == n &&
           strcmp(dir, n > 0 ? want : "(as it was)") == 0;
}

static void
savedirs(void)
{
    char *g = "C:\\GAMES\\ROGUE16\\";

    check(sd("D:\\SAVES", g, "D:\\SAVES\\ROGUE16\\", 9), "GRSAVE: D:\\SAVES\\ROGUE16\\");
    check(sd("D:\\SAVES\\", g, "D:\\SAVES\\ROGUE16\\", 9), "GRSAVE: a trailing backslash");
    check(sd("  D:\\SAVES  ", g, "D:\\SAVES\\ROGUE16\\", 9), "GRSAVE: spaces around it");
    check(sd("B:", g, "B:ROGUE16\\", 2), "GRSAVE: a drive");
    check(sd("B:\\", g, "B:\\ROGUE16\\", 3), "GRSAVE: a drive's root");
    check(sd("D:\\SAVES", "E:\\OLD\\RG\\", "D:\\SAVES\\RG\\", 9),
          "GRSAVE: named after the program's directory");
    check(sd(NULL, g, "", 0) && sd("", g, "", 0) && sd("   ", g, "", 0),
          "GRSAVE unset, empty or spaces: not used");
    check(sd("D:\\SAVES", "C:\\", "", SAVEDIR_ROOT) &&
          sd("D:\\SAVES", "", "", SAVEDIR_ROOT) && sd("", "C:\\", "", 0),
          "GRSAVE set, but a root or no directory: an error");
    check(sd("D:\\SAVES\\ABCDEFGHIJKLMNOPQRSTUVWXYZ\\ABCDEFGHIJKLMNOPQRSTUV", g,
             "D:\\SAVES\\ABCDEFGHIJKLMNOPQRSTUVWXYZ\\ABCDEFGHIJKLMNOPQRSTUV\\ROGUE16\\", 59),
          "GRSAVE: the longest that fits, 79 with an 8.3 name");
    check(sd("D:\\SAVES\\ABCDEFGHIJKLMNOPQRSTUVWXYZ\\ABCDEFGHIJKLMNOPQRSTUVW", g, "", SAVEDIR_LONG),
          "GRSAVE: one more is too long, an error");
    check(savedir_bare("MINE.SAV") && !savedir_bare("A:MINE.SAV") &&
          !savedir_bare("\\MINE.SAV") && !savedir_bare(".\\MINE.SAV") &&
          !savedir_bare("SAVES/MINE.SAV") && !savedir_bare(""),
          "a bare name, or not (nor an empty one)");
}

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

/* Whether screen cell y,x shows byte ch with attribute attr. */
static int
shows(int y, int x, int ch, int attr)
{
    if (screen[y][x] == ch && attrs[y][x] == attr)
        return 1;
    printf("# %d,%d shows %02X %02X, not %02X %02X\n", y, x,
           screen[y][x], attrs[y][x], ch, attr);
    return 0;
}

/*
 * The DOS presentation (src/present.c): a room on stdscr's map lines,
 *
 *      x 10    14
 *   y 2  -----
 *     3  |.@.|  standout in 3,12 when lit
 *     4  +.!.|
 *     5  --+--  then 6: #
 *
 * text on the message and status lines and in an overlay window, and
 * the same on a monochrome screen and in the Unix presentation.
 */
static void
present(void)
{
    WINDOW *over;
    int y, x;

    present_mode = PRESENT_DOS;
    colour = 1;
    clear();
    refresh();
    mvaddstr(2, 10, "-----");   /* text, not map symbols */
    mvaddstr(0, 0, "@ ate a ration of food: !?-|");
    refresh();
    check(shows(2, 10, '-', 0x07) && shows(0, 0, '@', 0x07)
          && shows(0, 24, '!', 0x07) && shows(0, 27, '|', 0x07),
          "dos: text is not remapped");

    move(2, 10);
    for (x = 0; x < 5; x++)
        addch('-');
    refresh();
    check(shows(2, 10, 0xcd, 0x06) && shows(2, 14, 0xcd, 0x06),
          "dos: a wall alone has no corners");
    mvaddch(3, 10, '|'); addch('.'); addch('@'); addch('.'); addch('|');
    mvaddch(4, 10, '+'); addch('.'); addch('!'); addch('.'); addch('|');
    move(5, 10);
    for (x = 0; x < 5; x++)
        addch(x == 2 ? '+' : '-');
    mvaddch(6, 12, '#');
    mvprintw(23, 0, "Level: %d  Gold: %d", 1, 0);
    refresh();
    check(shows(2, 10, 0xc9, 0x06) && shows(2, 14, 0xbb, 0x06)
          && shows(5, 10, 0xc8, 0x06) && shows(5, 14, 0xbc, 0x06),
          "dos: corners, once the sides are there");
    check(shows(2, 11, 0xcd, 0x06) && shows(3, 10, 0xba, 0x06)
          && shows(4, 10, 0xce, 0x06) && shows(5, 12, 0xce, 0x06),
          "dos: walls and doors");
    check(shows(3, 12, 0x01, 0x0e) && shows(3, 11, 0xfa, 0x0a)
          && shows(4, 12, 0xad, 0x09) && shows(6, 12, 0xb1, 0x07),
          "dos: hero, floor, potion, passage");
    check(shows(23, 0, 'L', 0x0e) && shows(23, 7, '1', 0x0e),
          "dos: the status line is yellow text");

    mvaddch(3, 14, 'K');        /* a monster in a doorway: still a side */
    refresh();
    check(shows(2, 14, 0xbb, 0x06) && shows(3, 14, 'K', 0x07),
          "dos: a monster beside a corner keeps it");
    mvaddch(3, 14, ' ');        /* nothing there: not a corner */
    refresh();
    check(shows(2, 14, 0xcd, 0x06),
          "dos: a corner follows what is beside it");
    mvaddch(3, 14, '|');
    standout();
    mvaddch(3, 12, '@');
    standend();
    refresh();
    check(shows(2, 14, 0xbb, 0x06) && shows(3, 12, 0x01, 0x70),
          "dos: standout is reverse video");

    mvaddch(7, 1, '%'); addch('^'); addch('*'); addch(':'); addch(')');
    addch(']'); addch('?'); addch('='); addch('/'); addch(',');
    addch('$'); addch('A');
    refresh();
    check(shows(7, 1, 0xf0, 0xa0) && shows(7, 2, 0x04, 0x05)
          && shows(7, 3, 0x0f, 0x0e) && shows(7, 4, 0x05, 0x04)
          && shows(7, 5, 0x18, 0x09) && shows(7, 6, 0x08, 0x09)
          && shows(7, 7, 0x0d, 0x09) && shows(7, 8, 0x09, 0x09)
          && shows(7, 9, 0xe7, 0x09) && shows(7, 10, 0x0c, 0x09)
          && shows(7, 11, '$', 0x07) && shows(7, 12, 'A', 0x07),
          "dos: stairs, trap, gold, food, weapon, armour, scroll, ring, "
          "stick, amulet, magic, monster");

    over = newwin(3, 20, 2, 9);
    mvwaddstr(over, 0, 0, "a) some food");
    mvwaddch(over, 1, 0, '@');
    mvwaddch(over, 1, 1, '-');
    wrefresh(over);
    check(shows(2, 9, 'a', 0x07) && shows(2, 12, 's', 0x07)
          && shows(3, 9, '@', 0x07) && shows(3, 10, '-', 0x07),
          "dos: an overlay window is text");
    delwin(over);
    touchwin(stdscr);
    refresh();
    check(shows(2, 10, 0xc9, 0x06) && shows(3, 10, 0xba, 0x06),
          "dos: the map again after the overlay");

    for (y = 0; y < LINES; y++)
        for (x = 0; x < COLS; x++)
            screen[y][x] = attrs[y][x] = 0;
    clearok(curscr, TRUE);
    refresh();
    check(shows(2, 10, 0xc9, 0x06) && shows(3, 12, 0x01, 0x70)
          && shows(23, 0, 'L', 0x0e) && shows(0, 0, '@', 0x07),
          "dos: a redraw paints the same");

    colour = 0;
    clearok(curscr, TRUE);
    refresh();
    check(shows(2, 10, 0xc9, 0x07) && shows(3, 11, 0xfa, 0x07)
          && shows(7, 1, 0xf0, 0x07) && shows(3, 12, 0x01, 0x70)
          && shows(23, 0, 'L', 0x07),
          "dos, monochrome: the symbols, 07h, standout 70h");

    colour = 1;
    present_mono = 1;
    clearok(curscr, TRUE);
    refresh();
    check(shows(2, 10, 0xc9, 0x07) && shows(3, 11, 0xfa, 0x07)
          && shows(3, 12, 0x01, 0x70) && shows(23, 0, 'L', 0x07),
          "dos, --monochrome on a colour screen: 07h, standout 70h");
    present_mono = 0;

    present_mode = PRESENT_UNIX;
    clearok(curscr, TRUE);
    refresh();
    check(shows(2, 10, '-', 0x07) && shows(3, 11, '.', 0x07)
          && shows(3, 12, '@', 0x70) && shows(7, 1, '%', 0x07)
          && shows(23, 0, 'L', 0x07),
          "unix: the characters, 07h, standout 70h");
    present_mode = PRESENT_DOS;
    clear();
    refresh();
}

static int snap[2][PLAT_LINES][PLAT_COLS], snapattr[2][PLAT_LINES][PLAT_COLS];

/* Repaint the whole screen in a presentation, and keep what it shows. */
static void
paint_as(int mode, int keep)
{
    present_mode = mode;
    clearok(curscr, TRUE);
    refresh();
    memcpy(snap[keep], screen, sizeof screen);
    memcpy(snapattr[keep], attrs, sizeof attrs);
}

/* Whether the screen shows what snapshot keep held; says where not. */
static int
same_as(int keep)
{
    int y, x;

    for (y = 0; y < LINES; y++)
        for (x = 0; x < COLS; x++)
            if (screen[y][x] != snap[keep][y][x]
                || attrs[y][x] != snapattr[keep][y][x])
            {
                printf("# %d,%d shows %02X %02X, not %02X %02X\n", y, x,
                       screen[y][x], attrs[y][x], snap[keep][y][x],
                       snapattr[keep][y][x]);
                return 0;
            }
    return 1;
}

/*
 * A save and restore of stdscr as Rogue's state.c makes them: each cell
 * written as winch gives it, and read back with mvwaddch.  The screen
 * after must be the one before, byte and attribute, in each
 * presentation, saved in one and restored in the other: the map's
 * symbols, the corners, standout, and text with map punctuation in it.
 */
static void
restore(void)
{
    static chtype saved[PLAT_LINES][PLAT_COLS];
    int y, x, mode, m;

    present_mode = PRESENT_DOS;
    colour = 1;
    clear();
    mvaddstr(0, 0, "You hit it: @ - | + # ] ) ! ? = / ,--More--");
    move(2, 10);
    for (x = 0; x < 5; x++)
        addch('-');
    mvaddch(3, 10, '|'); addch('.'); addch('@'); addch(':'); addch('|');
    move(4, 10);
    for (x = 0; x < 5; x++)
        addch(x == 2 ? '+' : '-');
    mvaddch(5, 12, '#');
    standout();
    mvaddch(3, 13, 'K');
    standend();
    mvprintw(LINES - 2, 0, "Level: 1  Gold: 0    Hp: 12(12)  Str: 16(16)");
    for (mode = PRESENT_UNIX; mode <= PRESENT_DOS; mode++)
        for (colour = 1; colour >= 0; colour--)
        {
            paint_as(PRESENT_UNIX, 0);
            paint_as(PRESENT_DOS, 1);
            present_mode = mode;        /* saved in this presentation */
            for (y = 0; y < LINES; y++)
                for (x = 0; x < COLS; x++)
                    saved[y][x] = mvwinch(stdscr, y, x);
            clear();
            refresh();
            for (y = 0; y < LINES; y++)
                for (x = 0; x < COLS; x++)
                    mvwaddch(stdscr, y, x, saved[y][x]);
            clearok(stdscr, TRUE);
            for (m = PRESENT_UNIX; m <= PRESENT_DOS; m++)
            {
                char what[96];

                present_mode = m;       /* restored in this one */
                clearok(curscr, TRUE);
                refresh();
                sprintf(what, "saved in %s, restored in %s%s: the same screen",
                        mode == PRESENT_DOS ? "dos" : "unix",
                        m == PRESENT_DOS ? "dos" : "unix",
                        colour ? "" : ", monochrome");
                check(same_as(m == PRESENT_DOS), what);
            }
        }
    check(stdscr->_y[0][12] == ('@' | A_SCREEN)
          && stdscr->_y[LINES - 2][27] == ('(' | A_SCREEN)
          && stdscr->_y[3][12] == ('@' | A_GLYPH)
          && stdscr->_y[3][13] == ('K' | A_STANDOUT | A_GLYPH),
          "restored: text is text and the map is symbols, as before");
    present_mode = PRESENT_DOS;
    colour = 1;
    clear();
    refresh();
}

/* The cursor: hidden in the DOS presentation but while text is typed. */
static void
cursor(void)
{
    char buf[16];
    int was;

    refresh();
    check(!shown, "dos: the cursor is hidden");
    was = curs_set(1);
    refresh();
    check(was == 0 && shown, "dos: curs_set(1) shows it");
    curs_set(was);
    refresh();
    check(!shown, "dos: curs_set(0) hides it again");
    keys = "ab\r";
    wgetnstr(stdscr, buf, 10);
    refresh();
    check(shown_at_key == 1 && !shown && strcmp(buf, "ab") == 0,
          "dos: wgetnstr shows it while it reads, then hides it");
    check(curs_set(-1) == ERR && curs_set(3) == ERR, "curs_set of no visibility: ERR");
    present_mode = PRESENT_UNIX;
    check(present_cursor() == 1, "unix: the cursor starts shown");
    present_mode = PRESENT_DOS;
    check(present_cursor() == 0, "dos: the cursor starts hidden");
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

    savedirs();
    kinds();
    present();
    restore();
    cursor();
    endwin();
    printf("curstest: %d passed, %d failed\n", passed, failed);
    return failed ? 1 : 0;
}
