/*
 * alloc.c - malloc and calloc for Rogue's sources (src/config.h): the
 * library's, but out of memory they end the game with a message instead
 * of returning a null pointer.  Upstream uses what they return without
 * a check; in DOS's large model a write through that null pointer lands
 * on the interrupt vectors at 0000:0000 and hangs the machine.  Rogue
 * needs about 200 KB (docs/MEMORY.md), so on a small machine this can
 * happen, as the score list is read at the end of a game, for example.
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#include <stdio.h>
#include <stdlib.h>
#include "curses.h"

void *rogue16_malloc(size_t n);
void *rogue16_calloc(size_t n, size_t size);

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
    void *p = malloc(n);

    if (p == NULL)
        out_of_memory();
    return p;
}

void *
rogue16_calloc(size_t n, size_t size)
{
    void *p = calloc(n, size);

    if (p == NULL)
        out_of_memory();
    return p;
}
