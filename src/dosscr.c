/*
 * dosscr.c - the screen of src/plat.h on a PC: an 80x25 text mode on
 * MDA, Hercules, CGA, EGA or VGA, written directly in video memory.
 *
 * plat_scr_init keeps the current mode if it is an 80-column, 25-line
 * text mode (2 or 3 at B800h, or 7, monochrome, at B000h), and its
 * active page.  Otherwise it sets mode 7 if the equipment word says the
 * display is monochrome, else mode 3, and plat_scr_end sets the old mode
 * back.  Mode 2 or 3 with a monochrome display in the equipment word is
 * not kept: an MDA or Hercules card has no B800h (DOSBox-X's start that
 * way), so it gets mode 7 too.  Normal cells have attribute 07h and standout ones 70h (reverse
 * video), which every adapter shows, in colour or not.
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#include <dos.h>
#include "plat.h"

#define ATTR_NORMAL   0x07
#define ATTR_STANDOUT 0x70

static unsigned short __far *video;  /* the page's first cell */
static unsigned char page;           /* the active display page */
static int oldmode = -1;             /* the mode to restore, or -1 */

static unsigned char
bios_byte(unsigned off)
{
    return *(unsigned char __far *) MK_FP(0x40, off);
}

static unsigned
bios_word(unsigned off)
{
    return *(unsigned __far *) MK_FP(0x40, off);
}

/* The number of text lines, from the BIOS of an EGA or later, else 25. */
static int
rows(void)
{
    union REGS r;

    r.h.ah = 0x12;          /* EGA: alternate select, get information */
    r.h.bl = 0x10;
    int86(0x10, &r, &r);
    if (r.h.bl == 0x10)     /* no EGA BIOS: MDA, Hercules or CGA */
        return 25;
    return bios_byte(0x84) + 1;
}

void
plat_scr_init(void)
{
    union REGS r;
    int mode, cols, mono;

    r.h.ah = 0x0f;          /* get the video mode */
    int86(0x10, &r, &r);
    mode = r.h.al & 0x7f;
    cols = r.h.ah;
    page = r.h.bh;
    /* equipment word bits 4-5: 11 is a monochrome display */
    mono = (bios_word(0x10) & 0x30) == 0x30;
    if (!((mode == 7 || (!mono && (mode == 2 || mode == 3)))
          && cols == 80 && rows() == 25))
    {
        if (oldmode < 0)
            oldmode = mode;
        mode = mono ? 7 : 3;
        r.h.ah = 0x00;
        r.h.al = (unsigned char) mode;
        int86(0x10, &r, &r);
        page = 0;
    }
    video = (unsigned short __far *)
        MK_FP(mode == 7 ? 0xb000 : 0xb800, bios_word(0x4e));
}

void
plat_scr_end(void)
{
    union REGS r;

    if (oldmode >= 0)
    {
        r.h.ah = 0x00;
        r.h.al = (unsigned char) oldmode;
        int86(0x10, &r, &r);
        oldmode = -1;
    }
}

void
plat_put(int y, int x, int ch, int attr)
{
    video[y * PLAT_COLS + x] = (unsigned short)
        (((attr == PLAT_STANDOUT ? ATTR_STANDOUT : ATTR_NORMAL) << 8)
         | (ch & 0xff));
}

void
plat_cursor(int y, int x)
{
    union REGS r;

    r.h.ah = 0x02;          /* set the cursor position */
    r.h.bh = page;
    r.h.dh = (unsigned char) y;
    r.h.dl = (unsigned char) x;
    int86(0x10, &r, &r);
}
