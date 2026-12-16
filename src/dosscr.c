/*
 * dosscr.c - the screen of src/plat.h on a PC: an 80x25 text mode on
 * MDA, Hercules, CGA, EGA or VGA, written directly in video memory.
 *
 * plat_scr_init keeps the current mode if it is an 80-column, 25-line
 * text mode (2 or 3 at B800h, or 7, monochrome, at B000h), and its
 * active page.  Otherwise it sets mode 7 if the equipment word says the
 * display is monochrome, else mode 3.  Mode 2 or 3 with a monochrome
 * display in the equipment word is not kept: an MDA or Hercules card has
 * no B800h (DOSBox-X's start that way), so it gets mode 7 too.  Each
 * cell gets the character and attribute plat_put is given; plat_colour
 * says whether the screen shows colours: mode 3, unless a VGA or MCGA
 * BIOS says its monitor is monochrome.
 * plat_cursor_show hides the cursor and shows it, with the shape it
 * had or, if it was hidden at the start, the mode's usual one; and
 * plat_scr_end sets back the shape it found, hidden or not.
 *
 * When it sets a mode, plat_scr_end sets back the screen it found: the
 * mode; its lines (43 or 50 on an EGA or VGA, 28 on a VGA), from the
 * BIOS's own font of the height it had (8, 14 or 16) and, on a VGA, the
 * scan lines that height needs (350 or 400); the active page; and the
 * cursor's shape and place.  What the screen showed is not set back, nor
 * a font or palette a program loaded (docs/DESIGN.md, "Display").
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#include <dos.h>
#include "plat.h"

static unsigned short __far *video;  /* the page's first cell */
static unsigned char page;           /* the active display page */
static int colour;                   /* the mode is 3: 16 colours */
static unsigned shape;               /* the cursor's shape plat_scr_init found */
static unsigned seen;                /* a shape that is seen: shape, or not */
static int hidden = -1;              /* the cursor is not seen; -1: unknown */
static int changed;                  /* plat_cursor_show set a shape */

/*
 * Whether a cursor shape (start line in the high byte, end line in the
 * low) may show no cursor: bit 5 of the start line, as BIOSes and
 * programs hide it, or a start line past the end line, which an EGA or
 * VGA does not show (an MDA or CGA shows it in two parts).  Either way
 * the cursor is shown with the mode's own shape instead, and hidden
 * with 2000h.
 */
static int
invisible(unsigned s)
{
    return (s & 0x2000) != 0 || ((s >> 8) & 0x1f) > (s & 0x1f);
}

/* The screen plat_scr_init found, to set back; mode -1: nothing to. */
static struct {
    int mode;
    int rows;                   /* its text lines */
    int height;                 /* its character height in scan lines */
    int page;
    unsigned shape;             /* the cursor's start and end lines */
    unsigned place;             /* the cursor's row and column */
} old = { -1 };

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

/* Whether the adapter has an EGA BIOS or later (else MDA, Hercules, CGA). */
static int
is_ega(void)
{
    union REGS r;

    r.h.ah = 0x12;          /* EGA: alternate select, get information */
    r.h.bl = 0x10;
    int86(0x10, &r, &r);
    return r.h.bl != 0x10;
}

/* Whether it has a VGA BIOS. */
static int
is_vga(void)
{
    union REGS r;

    r.x.ax = 0x1a00;        /* VGA: get the display combination */
    int86(0x10, &r, &r);
    return r.h.al == 0x1a;
}

/*
 * Whether a VGA or MCGA BIOS says its display is monochrome: its active
 * display code (INT 10h AX=1A00h) is an MDA (01h), an EGA on a
 * monochrome monitor (05h), a VGA on a monochrome analog monitor (07h),
 * or an MCGA on one (0Bh).  Without such a BIOS (MDA, Hercules, CGA,
 * EGA) the mode says it: 7 is monochrome, and an EGA on its monochrome
 * monitor has no other text mode.
 */
static int
mono_display(void)
{
    union REGS r;

    r.x.ax = 0x1a00;
    int86(0x10, &r, &r);
    if (r.h.al != 0x1a)
        return 0;
    return r.h.bl == 0x01 || r.h.bl == 0x05 || r.h.bl == 0x07
           || r.h.bl == 0x0b;
}

/* The number of text lines, from the BIOS of an EGA or later, else 25. */
static int
rows(void)
{
    return is_ega() ? bios_byte(0x84) + 1 : 25;
}

/* Set back the screen in old (see the top of the file). */
static void
restore(void)
{
    union REGS r;
    int text = old.mode <= 3 || old.mode == 7;

    if (text && old.rows != 25 && is_vga())
    {
        r.h.ah = 0x12;      /* the scan lines the next mode set has */
        r.h.bl = 0x30;
        r.h.al = (unsigned char) (old.rows * old.height > 350 ? 2 : 1);
        int86(0x10, &r, &r);
    }
    r.h.ah = 0x00;
    r.h.al = (unsigned char) old.mode;
    int86(0x10, &r, &r);
    if (text && old.rows != 25 && is_ega())
    {
        r.h.ah = 0x11;      /* load a ROM font, and set the lines from it */
        r.h.al = (unsigned char) (old.height == 8 ? 0x12
                                  : old.height == 14 ? 0x11 : 0x14);
        r.h.bl = 0;
        int86(0x10, &r, &r);
    }
    r.h.ah = 0x05;          /* select the active page */
    r.h.al = (unsigned char) old.page;
    int86(0x10, &r, &r);
    r.h.ah = 0x01;          /* set the cursor's shape */
    r.x.cx = old.shape;
    int86(0x10, &r, &r);
    r.h.ah = 0x02;          /* set the cursor's place */
    r.h.bh = (unsigned char) old.page;
    r.x.dx = old.place;
    int86(0x10, &r, &r);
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
        if (old.mode < 0)
        {
            old.mode = mode;
            old.rows = rows();
            old.height = is_ega() ? bios_word(0x85) : 8;
            old.page = page;
            r.h.ah = 0x03;  /* get the cursor's shape and place */
            r.h.bh = page;
            int86(0x10, &r, &r);
            old.shape = r.x.cx;
            old.place = r.x.dx;
        }
        mode = mono ? 7 : 3;
        r.h.ah = 0x00;
        r.h.al = (unsigned char) mode;
        int86(0x10, &r, &r);
        page = 0;
    }
    video = (unsigned short __far *)
        MK_FP(mode == 7 ? 0xb000 : 0xb800, bios_word(0x4e));
    colour = mode == 3 && !mono_display();
    r.h.ah = 0x03;          /* the cursor's shape, to set back */
    r.h.bh = page;
    int86(0x10, &r, &r);
    shape = r.x.cx;
    hidden = -1;            /* so the first plat_cursor_show sets a shape */
    /* the BIOS's own underline: an MDA's 14-line cells, a CGA's 8 (an
       EGA's and VGA's BIOS scale it to their cells) */
    seen = invisible(shape) ? (mode == 7 ? 0x0b0c : 0x0607) : shape;
    changed = 0;
}

/*
 * Colour is mode 3 on a display not known to be monochrome: mode 7 (MDA,
 * Hercules, an EGA or VGA on a monochrome monitor) and mode 2 (black and
 * white) are not, nor mode 3 where a VGA or MCGA BIOS says the monitor is
 * monochrome (mono_display).  A CGA or EGA cannot say what monitor it
 * drives: on a monochrome one in mode 3, --monochrome (src/cmdline.c).
 */
int
plat_colour(void)
{
    return colour;
}

void
plat_scr_end(void)
{
    union REGS r;

    if (changed)            /* the shape it found, seen or not */
    {
        r.h.ah = 0x01;
        r.x.cx = shape;
        int86(0x10, &r, &r);
        changed = 0;
        hidden = -1;
    }
    if (old.mode >= 0)
    {
        restore();
        old.mode = -1;
    }
}

void
plat_put(int y, int x, int ch, int attr)
{
    video[y * PLAT_COLS + x] = (unsigned short)
        (((attr & 0xff) << 8) | (ch & 0xff));
}

/*
 * Hide the cursor by its start line's bit 5 (2000h: no cursor on the
 * 6845 of an MDA, Hercules or CGA, and on an EGA's or VGA's BIOS), or
 * show it: with the shape plat_scr_init found, or, if that one was
 * hidden, the mode's usual underline (seen).
 */
void
plat_cursor_show(int on)
{
    union REGS r;

    if (hidden == !on)
        return;
    r.h.ah = 0x01;          /* set the cursor's shape */
    r.x.cx = on ? seen : 0x2000;
    int86(0x10, &r, &r);
    hidden = !on;
    changed = 1;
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
