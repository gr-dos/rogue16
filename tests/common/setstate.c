/*
 * setstate.c - for the test builds only: at the first key, set the
 * player's gold and experience from ROGUE16_PURSE and ROGUE16_EXP, if
 * they are set, so that a game can reach numbers past 16 bits (32,767
 * and 65,535) that play would take hours to (tests/games/bignum.game).
 * Built with each build's own rogue.h: gold and experience are long in
 * rogue16's (patches/0003-int16.patch), int in upstream's.
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#include <stdlib.h>
#include <curses.h>
#include "rogue.h"
#include "keyscript.h"

void
ks_setstate(void)
{
    char *e;

    if ((e = getenv("ROGUE16_PURSE")) != NULL && *e != '\0')
        purse = atol(e);
    if ((e = getenv("ROGUE16_EXP")) != NULL && *e != '\0')
        pstats.s_exp = atol(e);
}
