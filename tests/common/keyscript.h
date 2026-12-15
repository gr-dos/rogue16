/*
 * keyscript.h - the key scripts the test builds play (tests/README.md,
 * "Key scripts"), and the screen log they write.
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#ifndef ROGUE16_KEYSCRIPT_H
#define ROGUE16_KEYSCRIPT_H

#include <stdio.h>

/*
 * The next key of the script f, as plat_getkey returns it, or -1 at its
 * end; label gets a printable name of the key.
 */
int ks_next(FILE *f, char *label, int labelsize);

/*
 * Write a screen to the log: a header with the number of the key about
 * to be read, its label and the cursor, then the 25 lines of 80 cells
 * (character in the low byte, 1 in the high byte for standout),
 * trailing blanks dropped, then a line for each line with standout
 * cells, marking them with ^.
 */
void ks_dump(FILE *log, long n, const char *label, const unsigned short *cells,
             int cury, int curx);

/* The key script and the log, from ROGUE16_KEYS and ROGUE16_LOG. */
FILE *ks_open_keys(void);
FILE *ks_open_log(void);

/* tests/common/setstate.c: the game state the test sets, at the first key. */
void ks_setstate(void);

#endif
