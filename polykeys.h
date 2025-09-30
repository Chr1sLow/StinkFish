#ifndef POLYKEYS_H
#define POLYKEYS_H

#ifdef _MSC_VER
#  define U64_POLY(u) (u##ui64)
#else
#  define U64_POLY(u) (u##ULL)
#endif

enum { polybP, polywP, polybN, polywN, polybB, polywB, polybR, polywR, polybQ, polywQ, polybK, polywK };

typedef struct {
    U64 key;
    unsigned short move;
    unsigned short weight;
    unsigned int learn;
} S_POLY_BOOK_ENTRY;


#define POLY_FROMSQ(m) (m & 0x7)
#define POLY_TOSQ(m) ((m >> 3) & 0x7)
#define POLY_FROMFILE(m) ((m >> 6) & 0x7)
#define POLY_FROMRANK(m) ((m >> 9) & 0x7)
#define POLY_PROM(m) ((m >> 12) & 0x7)


// polykeys.c
extern const U64 Random64[781];

#endif