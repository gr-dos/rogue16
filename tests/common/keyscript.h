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
 * to be read, its label and the cursor ("at Y,X", and " hidden" if it
 * is not shown), then the 25 lines of 80 cells
 * (as video memory holds them: the character in the low byte, the
 * attribute in the high one), trailing blanks dropped; then a line for
 * each line with standout cells (attribute 70h), marking them with ^;
 * then, for each line with a cell of another attribute than 07h or 70h,
 * a line of its 80 attributes in hex.  A screen of only 07h and 70h, as
 * Rogue's Unix presentation has, has no such lines.
 */
void ks_dump(FILE *log, long n, const char *label, const unsigned short *cells,
             int cury, int curx, int hidden);

/* The key script and the log, from ROGUE16_KEYS and ROGUE16_LOG. */
FILE *ks_open_keys(void);
FILE *ks_open_log(void);

/* tests/common/setstate.c: the game state the test sets, at the first key. */
void ks_setstate(void);

#endif
