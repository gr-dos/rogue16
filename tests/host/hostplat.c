/*
 * hostplat.c - src/plat.h for the host builds of the tests
 * (tests/README.md): a screen held in memory, and the keys of the key
 * script ROGUE16_KEYS names; before each key the screen goes to the log
 * ROGUE16_LOG names, as tests/dos/feedkey.c writes the DOS screen.  Also
 * time and getpid, from ROGUE16_TIME and ROGUE16_PID, as
 * tests/dos/fixtime.c gives them on DOS.
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include "plat.h"
#include "keyscript.h"

static unsigned short cells[PLAT_LINES * PLAT_COLS];
static int cury, curx, hidden;
static FILE *keys = NULL, *logf = NULL;
static long nkeys = 0;

void
plat_scr_init(void)
{
}

void
plat_scr_end(void)
{
    hidden = 0;
}

void
plat_put(int y, int x, int ch, int attr)
{
    cells[y * PLAT_COLS + x] = (unsigned short) ((ch & 0xff)
        | ((attr & 0xff) << 8));
}

/* As a monochrome screen when ROGUE16_MONO is set (tests/README.md). */
int
plat_colour(void)
{
    return getenv("ROGUE16_MONO") == NULL;
}

void
plat_cursor_show(int on)
{
    hidden = !on;
}

void
plat_cursor(int y, int x)
{
    cury = y;
    curx = x;
}

int
plat_getkey(void)
{
    char label[32];
    int key;

    if (keys == NULL)
    {
        keys = ks_open_keys();
        logf = ks_open_log();
        ks_setstate();
    }
    key = ks_next(keys, label, sizeof label);
    if (key < 0)
    {
        ks_dump(logf, nkeys, "end of keys", cells, cury, curx, hidden);
        fclose(logf);
        exit(98);
    }
    ks_dump(logf, nkeys, label, cells, cury, curx, hidden);
    fflush(logf);
    nkeys++;
    return key;
}

void
plat_flushkeys(void)
{
}

time_t
time(time_t *t)
{
    char *e = getenv("ROGUE16_TIME");
    time_t v = e != NULL ? atol(e) : 0;

    if (t != NULL)
        *t = v;
    return v;
}

pid_t
getpid(void)
{
    char *e = getenv("ROGUE16_PID");

    return e != NULL ? atoi(e) : 0;
}
