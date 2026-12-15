/*
 * alloc.c - malloc and calloc for Rogue's sources (src/config.h): the
 * library's, but out of memory they end the game with a message instead
 * of returning a null pointer.  Upstream uses what they return without
 * a check; in DOS's large model a write through that null pointer lands
 * on the interrupt vectors at 0000:0000 and hangs the machine.  Rogue
 * needs about 200 KB (docs/MEMORY.md), so on a small machine this can
 * happen, as the score list is read at the end of a game, for example.
 * src/curses.c's windows come from here too.
 *
 * The test builds (tests/README.md, "Out of memory") compile this with
 * ROGUE16_ALLOC_TEST: then ROGUE16_FAILALLOC=N in the environment makes
 * the Nth allocation fail, as if memory had run out there.
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#include <stdio.h>
#include <stdlib.h>
#include "alloc.h"
#include "curses.h"

#ifdef ROGUE16_ALLOC_TEST
/* Whether this allocation is the one ROGUE16_FAILALLOC names. */
static int
fail_now(void)
{
    static long left = -1;      /* allocations to the failure; 0: none */
    char *e;

    if (left < 0)
    {
        e = getenv("ROGUE16_FAILALLOC");
        left = e != NULL ? atol(e) : 0;
    }
    return left > 0 && --left == 0;
}
#else
#define fail_now() 0
#endif

static void
out_of_memory(void)
{
    if (!isendwin())
        endwin();
    fputs("rogue: out of memory\n", stderr);
    exit(1);
}

void *
rogue16_malloc(size_t n)
{
    void *p = fail_now() ? NULL : malloc(n);

    if (p == NULL)
        out_of_memory();
    return p;
}

void *
rogue16_calloc(size_t n, size_t size)
{
    void *p = fail_now() ? NULL : calloc(n, size);

    if (p == NULL)
        out_of_memory();
    return p;
}
