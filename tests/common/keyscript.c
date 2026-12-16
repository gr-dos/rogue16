/*
 * keyscript.c - the key scripts and screen logs of the test builds
 * (keyscript.h), compiled for DOS (tests/dos/feedkey.c) and for the host
 * (tests/host/hostplat.c) alike, so that their logs can be compared byte
 * for byte.
 *
 * A key script is text.  Each character is a key, except:
 *   spaces, tabs, newlines   ignored, to lay a script out
 *   # to the end of a line   a comment
 *   \s                       a space
 *   \r \e \t \b              Enter (13), Escape (27), Tab, Backspace
 *   \\ \^ \# \{              the character itself
 *   ^X                       Ctrl-X (^@ to ^_, and ^? for 127)
 *   {name}                   a key without a character: left right up
 *                            down home end pgup pgdn kp5, and with a c
 *                            before them (cleft ...) Ctrl and those keys
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#include <stdlib.h>
#include <string.h>
#include "keyscript.h"
#include "plat.h"

static const struct {
    const char *name;
    int scan;
} keys[] = {
    { "left", 0x4b }, { "right", 0x4d }, { "up", 0x48 }, { "down", 0x50 },
    { "home", 0x47 }, { "end", 0x4f }, { "pgup", 0x49 }, { "pgdn", 0x51 },
    { "kp5", 0x4c },
    { "cleft", 0x73 }, { "cright", 0x74 }, { "cup", 0x8d }, { "cdown", 0x91 },
    { "chome", 0x77 }, { "cend", 0x75 }, { "cpgup", 0x84 }, { "cpgdn", 0x76 },
    { NULL, 0 }
};

static void
charlabel(int c, char *label, int labelsize)
{
    char buf[16];

    if (c < ' ')
        sprintf(buf, "^%c", c + '@');
    else if (c == 0x7f)
        strcpy(buf, "^?");
    else if (c > 0x7f)
        sprintf(buf, "\\x%02x", c);
    else
        sprintf(buf, "'%c'", c);
    strncpy(label, buf, labelsize - 1);
    label[labelsize - 1] = '\0';
}

int
ks_next(FILE *f, char *label, int labelsize)
{
    int c, i;
    char name[16];

    for (;;)
    {
        c = getc(f);
        if (c == EOF)
            return -1;
        if (c == ' ' || c == '\n' || c == '\r' || c == '\t')
            continue;
        if (c == '#')
        {
            while ((c = getc(f)) != EOF && c != '\n')
                continue;
            continue;
        }
        break;
    }
    if (c == '\\')
    {
        switch (c = getc(f))
        {
        case 's': c = ' '; break;
        case 'r': c = '\r'; break;
        case 'e': c = 27; break;
        case 't': c = '\t'; break;
        case 'b': c = '\b'; break;
        case '\\': case '^': case '#': case '{': break;
        default:
            fprintf(stderr, "key script: bad escape \\%c\n", c);
            exit(97);
        }
    }
    else if (c == '^')
    {
        c = getc(f);
        if (c == '?')
            c = 0x7f;
        else if (c >= '@' && c <= '_')
            c -= '@';
        else if (c >= 'a' && c <= 'z')
            c -= 'a' - 1;
        else
        {
            fprintf(stderr, "key script: bad control key ^%c\n", c);
            exit(97);
        }
    }
    else if (c == '{')
    {
        for (i = 0; (c = getc(f)) != EOF && c != '}'; i++)
            if (i < (int) sizeof(name) - 1)
                name[i] = (char) c;
        name[i < (int) sizeof(name) ? i : (int) sizeof(name) - 1] = '\0';
        for (i = 0; keys[i].name != NULL; i++)
            if (strcmp(keys[i].name, name) == 0)
            {
                sprintf(label, "{%.10s}", name);
                return PLAT_KEY + keys[i].scan;
            }
        fprintf(stderr, "key script: unknown key {%s}\n", name);
        exit(97);
    }
    charlabel(c, label, labelsize);
    return c & 0xff;
}

void
ks_dump(FILE *log, long n, const char *label, const unsigned short *cells,
        int cury, int curx, int hidden)
{
    char line[PLAT_COLS + 1];
    int y, x, end, so;
    unsigned a;

    fprintf(log, "=== %ld %s at %d,%d%s\n", n, label, cury, curx,
            hidden ? " hidden" : "");
    for (y = 0; y < PLAT_LINES; y++)
    {
        for (end = x = 0; x < PLAT_COLS; x++)
        {
            line[x] = (char) (cells[y * PLAT_COLS + x] & 0xff);
            if (line[x] != ' ')
                end = x + 1;
        }
        line[end] = '\0';
        fprintf(log, "%s\n", line);
    }
    for (y = 0; y < PLAT_LINES; y++)
    {
        for (so = end = x = 0; x < PLAT_COLS; x++)
        {
            line[x] = ' ';
            if ((cells[y * PLAT_COLS + x] >> 8) == 0x70)
            {
                line[x] = '^';
                end = x + 1;
                so = 1;
            }
        }
        line[end] = '\0';
        if (so)
            fprintf(log, "standout %2d %s\n", y, line);
    }
    for (y = 0; y < PLAT_LINES; y++)
    {
        for (x = 0; x < PLAT_COLS; x++)
        {
            a = cells[y * PLAT_COLS + x] >> 8;
            if (a != 0x07 && a != 0x70)
                break;
        }
        if (x == PLAT_COLS)
            continue;
        fprintf(log, "attr %2d ", y);
        for (x = 0; x < PLAT_COLS; x++)
            fprintf(log, "%02X", cells[y * PLAT_COLS + x] >> 8);
        fprintf(log, "\n");
    }
    fflush(log);        /* all of it there, should the game hang */
}

static FILE *
open_env(const char *var, const char *mode)
{
    const char *path = getenv(var);
    FILE *f;

    if (path == NULL)
    {
        fprintf(stderr, "%s is not set\n", var);
        exit(97);
    }
    if ((f = fopen(path, mode)) == NULL)
    {
        fprintf(stderr, "cannot open %s\n", path);
        exit(97);
    }
    return f;
}

FILE *
ks_open_keys(void)
{
    return open_env("ROGUE16_KEYS", "rb");
}

FILE *
ks_open_log(void)
{
    return open_env("ROGUE16_LOG", "w");
}
