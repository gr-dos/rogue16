/*
 * stuff.c - STUFF.EXE: put keys in the BIOS keyboard buffer (INT 16h,
 * AH=05h) for the next program to read, so that tests/test-dist.sh can
 * play the release's ROGUE.EXE, unchanged, under DOSBox-X.
 *
 *   STUFF KEYS...      the keys of each argument, in order
 *   STUFF -c           empty the buffer first
 *
 * In KEYS, ^X is Ctrl-X (^M Enter, ^[ Escape) and _ a space. The buffer
 * holds 15 keys; more fail, with exit status 1. A test machine's BIOS
 * (DOSBox-X's, any AT's) has AH=05h; an XT's does not.
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#include <dos.h>
#include <stdio.h>
#include <string.h>

static int
stuff(unsigned char c)
{
    union REGS r;

    r.h.ah = 0x05;
    r.h.ch = 0;
    r.h.cl = c;
    int86(0x16, &r, &r);
    return r.h.al == 0;
}

int
main(int argc, char **argv)
{
    int i;
    const char *p;
    union REGS r;

    for (i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "-c") == 0)
        {
            /* the buffer's head and tail, at 0040:001A and 001C */
            unsigned __far *head = (unsigned __far *) MK_FP(0x40, 0x1a);
            unsigned __far *tail = (unsigned __far *) MK_FP(0x40, 0x1c);

            while (*head != *tail)
            {
                r.h.ah = 0x00;
                int86(0x16, &r, &r);
            }
            continue;
        }
        for (p = argv[i]; *p != '\0'; p++)
        {
            unsigned char c = (unsigned char) *p;

            if (c == '^' && p[1] != '\0')
                c = (unsigned char) (*++p == '?' ? 0x7f : (*p & 0x1f));
            else if (c == '_')
                c = ' ';
            if (!stuff(c))
            {
                fputs("STUFF: the keyboard buffer is full\n", stderr);
                return 1;
            }
        }
    }
    return 0;
}
