/*
 * scores - print the entries of a Rogue 5.4.4 score file that hold a
 * game, decoded, one per line (tests/compare.sh).
 *
 *   scores FILE
 *
 * Rogue fills the entries no game has reached with random values, which
 * on DOS (16-bit int) and on the host (32-bit int) are written
 * differently: sc_level is an int set from RN, negative on DOS when RN
 * is 32768 or more. So the comparison of DOS's score file with the
 * host's looks at the used entries only, through this; the host builds'
 * files are compared byte for byte. Built with vers.c, for the keys.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXSTR 1024
#define LINE 100

extern char encstr[], statlist[];

static void
decode(char *start, size_t size)
{
    char *e1 = encstr, *e2 = statlist, fb = 0;
    int temp;

    while (size--) {
        *start++ ^= *e1 ^ *e2 ^ fb;
        temp = *e1++;
        fb = fb + (char) (temp * *e2++);
        if (*e1 == '\0')
            e1 = encstr;
        if (*e2 == '\0')
            e2 = statlist;
    }
}

int
main(int argc, char **argv)
{
    static char name[MAXSTR + 1], line[LINE + 1];
    unsigned uid, flags, mon, tm;
    long score;
    int level, n = 0;
    FILE *f;

    if (argc != 2 || (f = fopen(argv[1], "rb")) == NULL) {
        fprintf(stderr, "usage: scores FILE\n");
        return 2;
    }
    while (fread(name, 1, MAXSTR, f) == MAXSTR &&
           fread(line, 1, LINE, f) == LINE) {
        decode(name, MAXSTR);
        decode(line, LINE);
        n++;
        if (sscanf(line, " %u %ld %u %u %d %x", &uid, &score, &flags, &mon,
                   &level, &tm) != 6) {
            printf("%d: bad line\n", n);
            continue;
        }
        if (score == 0)
            continue;
        printf("%d: %ld %s, uid %u, flags %u, monster %u, level %d, time %x\n",
               n, score, name, uid, flags, mon, level, tm);
    }
    printf("%d entries\n", n);
    return 0;
}
