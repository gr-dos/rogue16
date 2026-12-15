/*
 * doskey.c - the keyboard of src/plat.h on a PC: the BIOS keyboard
 * services (INT 16h functions 00h and 01h), which every PC BIOS has.
 *
 * The tests link tests/dos/feedkey.c in its place (tests/README.md).
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#include <dos.h>
#include "plat.h"

int
plat_getkey(void)
{
    union REGS r;

    r.h.ah = 0x00;          /* wait for a key */
    int86(0x16, &r, &r);
    if (r.h.al != 0)
        return r.h.al;
    return PLAT_KEY + r.h.ah;
}

/* Is a key waiting?  INT 16h 01h reports it in ZF, which int86 does not
 * return, so look at the BIOS's buffer instead: it is empty when its
 * head and tail (0040:001A and 0040:001C) are equal. */
static int
haskey(void)
{
    unsigned __far *head = (unsigned __far *) MK_FP(0x40, 0x1a);
    unsigned __far *tail = (unsigned __far *) MK_FP(0x40, 0x1c);

    return *head != *tail;
}

void
plat_flushkeys(void)
{
    while (haskey())
        (void) plat_getkey();
}
