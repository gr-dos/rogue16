/*
 * video.c - VIDEO.EXE, for tests/video.sh: set the screen to a state a
 * user might start Rogue in, and say what the screen's state is, to see
 * that Rogue sets it back.
 *
 *   VIDEO set MODE ROWS PAGE   set the BIOS mode, its text lines (25;
 *                              28, 43 or 50 on a VGA, 43 on an EGA, with
 *                              the BIOS's 8x14 or 8x8 font) and the
 *                              active page, and a cursor of shape 0-7
 *                              (a block) at row 3, column 5
 *   VIDEO info                 print the mode, columns, lines, active
 *                              page, and the cursor's shape and place
 *   VIDEO cursor HEX           set the cursor's shape: start line in
 *                              the high byte, end in the low (2000:
 *                              hidden)
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#include <dos.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned char
bios_byte(unsigned off)
{
    return *(unsigned char __far *) MK_FP(0x40, off);
}

static int
is_ega(void)
{
    union REGS r;

    r.h.ah = 0x12;
    r.h.bl = 0x10;
    int86(0x10, &r, &r);
    return r.h.bl != 0x10;
}

static void
set(int mode, int rows, int page)
{
    union REGS r;

    if (rows == 43 || rows == 28 || rows == 50)
    {
        r.x.ax = 0x1a00;                    /* a VGA: the scan lines */
        int86(0x10, &r, &r);
        if (r.h.al == 0x1a)
        {
            r.h.ah = 0x12;
            r.h.bl = 0x30;
            r.h.al = (unsigned char) (rows == 43 ? 1 : 2);
            int86(0x10, &r, &r);
        }
    }
    r.h.ah = 0x00;
    r.h.al = (unsigned char) mode;
    int86(0x10, &r, &r);
    if (rows != 25)
    {
        r.h.ah = 0x11;
        r.h.al = (unsigned char) (rows == 28 ? 0x11 : 0x12);
        r.h.bl = 0;
        int86(0x10, &r, &r);
    }
    r.h.ah = 0x05;
    r.h.al = (unsigned char) page;
    int86(0x10, &r, &r);
    r.h.ah = 0x01;
    r.x.cx = 0x0007;
    int86(0x10, &r, &r);
    r.h.ah = 0x02;
    r.h.bh = (unsigned char) page;
    r.x.dx = 0x0305;
    int86(0x10, &r, &r);
}

static void
info(void)
{
    union REGS r;
    int mode, cols, page;

    r.h.ah = 0x0f;
    int86(0x10, &r, &r);
    mode = r.h.al & 0x7f;
    cols = r.h.ah;
    page = r.h.bh;
    r.h.ah = 0x03;
    r.h.bh = (unsigned char) page;
    int86(0x10, &r, &r);
    printf("mode %d cols %d rows %d page %d cursor %d-%d at %d,%d\n",
           mode, cols, is_ega() ? bios_byte(0x84) + 1 : 25, page,
           r.h.ch, r.h.cl, r.h.dh, r.h.dl);
}

int
main(int argc, char **argv)
{
    if (argc == 5 && strcmp(argv[1], "set") == 0)
        set(atoi(argv[2]), atoi(argv[3]), atoi(argv[4]));
    else if (argc == 2 && strcmp(argv[1], "info") == 0)
        info();
    else if (argc == 3 && strcmp(argv[1], "cursor") == 0)
    {
        union REGS r;

        r.h.ah = 0x01;
        r.x.cx = (unsigned) strtol(argv[2], NULL, 16);
        int86(0x10, &r, &r);
    }
    else
    {
        fputs("usage: VIDEO set MODE ROWS PAGE | VIDEO info | VIDEO cursor HEX\n",
              stderr);
        return 2;
    }
    return 0;
}
