/*
 * feedkey.c - the keyboard of the test build, ROGUET.EXE, in place of
 * src/doskey.c (tests/README.md).  plat_getkey takes its keys from the
 * key script ROGUE16_KEYS names, and before each one writes the screen,
 * as video memory holds it, to the log ROGUE16_LOG names.  At the end
 * of the script it writes the screen once more and ends the program with
 * exit status 98.  plat_flushkeys does nothing: a script's keys are
 * typed one at a time, when the game asks for one.
 *
 * At exit the log gets the most memory the program had (its DOS memory
 * block, which the heap grows), and how much of its stack it used after
 * the first key.
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#include <stdio.h>
#include <stdlib.h>
#include <dos.h>
#include "plat.h"
#include "keyscript.h"

#define STACK_FILL 0x5aa5

/* The stack's size, which the Makefile links with (STACK). */
#ifndef ROGUE16_STACK
#error ROGUE16_STACK is not defined
#endif

extern char __libc16_stack_top[];       /* libc16: the top of the stack */

/* The stack: its segment (DGROUP), and the offsets of its bottom and top. */
static unsigned stackseg, stackbottom, stacktop;

static void
findstack(void)
{
    char __far *t = __libc16_stack_top;

    stackseg = FP_SEG(t);
    stacktop = FP_OFF(t);
    stackbottom = stacktop - ROGUE16_STACK;
}

static FILE *keys = NULL, *logf = NULL;
static long nkeys = 0;
static unsigned maxparas = 0;

/* The paragraphs of the program's DOS memory block, from its MCB. */
static unsigned
blocksize(void)
{
    return *(unsigned __far *) MK_FP(_psp - 1, 3);
}

static void
dump(const char *label)
{
    static unsigned short cells[PLAT_LINES * PLAT_COLS];
    unsigned short __far *video;
    unsigned char mode, page;
    union REGS r;
    int i;

    mode = *(unsigned char __far *) MK_FP(0x40, 0x49);
    page = *(unsigned char __far *) MK_FP(0x40, 0x62);
    video = (unsigned short __far *) MK_FP(mode == 7 ? 0xb000 : 0xb800,
        *(unsigned __far *) MK_FP(0x40, 0x4e));
    for (i = 0; i < PLAT_LINES * PLAT_COLS; i++)
        cells[i] = video[i];
    r.h.ah = 0x03;                      /* the cursor */
    r.h.bh = page;
    int86(0x10, &r, &r);
    /* hidden: the start line's bit 5, as src/dosscr.c sets it */
    ks_dump(logf, nkeys, label, cells, r.h.dh, r.h.dl, (r.h.ch & 0x20) != 0);
    if (blocksize() > maxparas)
        maxparas = blocksize();
}

static void __cdecl
report(void)
{
    unsigned __far *p;

    if (logf == NULL)
        return;
    if (blocksize() > maxparas)
        maxparas = blocksize();
    /* the lowest stack word written since the fill */
    for (p = (unsigned __far *) MK_FP(stackseg, stackbottom);
         FP_OFF(p) < stacktop && *p == STACK_FILL; p++)
        continue;
    fprintf(logf, "=== memory %lu bytes, stack %u of %u bytes\n",
        (unsigned long) maxparas * 16, stacktop - FP_OFF(p),
        stacktop - stackbottom);
    fclose(logf);
    logf = NULL;
}

/* Fill the stack below the current frame, less a margin for calls. */
static void
fillstack(void)
{
    unsigned __far *p;
    char here;
    char __far *h = &here;
    unsigned sp = FP_OFF(h) - 256;

    for (p = (unsigned __far *) MK_FP(stackseg, stackbottom);
         FP_OFF(p) < sp; p++)
        *p = STACK_FILL;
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
        findstack();
        fillstack();
        atexit(report);
        ks_setstate();
    }
    key = ks_next(keys, label, sizeof label);
    if (key < 0)
    {
        dump("end of keys");
        exit(98);
    }
    dump(label);
    nkeys++;
    return key;
}

void
plat_flushkeys(void)
{
}
