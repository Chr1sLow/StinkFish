#include <stdio.h>
#include <stdlib.h>
#include "defs.h"
#include "polykeys.h"


int numEntries = 0;
S_POLY_BOOK_ENTRY *entries;

void InitPolyBook() {
    EngineOptions->UseBook = FALSE;
    FILE *file = fopen("performance.bin", "rb");

    if (file == NULL) {
        printf("Error opening file");
        return;
    }

    fseek(file, 0, SEEK_END);
    long position = ftell(file);

    if (position < sizeof(S_POLY_BOOK_ENTRY)) {
        printf("No Entries Found\n");
        return;
    }

    numEntries = position / sizeof(S_POLY_BOOK_ENTRY);
    printf("%ld Entries Found In File\n", numEntries);

    entries = (S_POLY_BOOK_ENTRY *) malloc(numEntries * sizeof(S_POLY_BOOK_ENTRY));
    rewind(file);

    size_t returnValue = fread(entries, sizeof(S_POLY_BOOK_ENTRY), numEntries, file);
    printf("%d Entries Successfully Read\n", returnValue);

    if (numEntries > 0) {
        EngineOptions->UseBook = TRUE;
    }
}

void CleanPolyBook() {
    free(entries);
}


int EnPasPossible(const S_BOARD *pos) {
    int sqWithPawn = 0;
    int targetPce = (pos->side == WHITE) ? wP: bP;

    if (pos->enPas != NO_SQ) {
        if (pos->side == WHITE) {
            sqWithPawn = pos->enPas - 10;
        } else {
            sqWithPawn = pos->enPas + 10;
        }
    }

    if (pos->pieces[sqWithPawn + 1] == targetPce) {
        return TRUE;
    } else if (pos->pieces[sqWithPawn - 1] == targetPce) {
        return TRUE;
    }

    return FALSE;
}


U64 PolyKeysFromBoard(const S_BOARD *pos) {
    int rank = RANK_1;
    int file = FILE_A;
    int sq = 0;
    int piece = EMPTY;
    int kind_of_piece = 0;
    int offset_piece = 0;
    int offset = 0;
    U64 key = 0ULL;

    for (sq = 0; sq < BRD_SQ_NUM; ++sq) {
        piece = pos->pieces[sq];
        if (piece != NO_SQ && piece != EMPTY && piece != OFFBOARD) {
            ASSERT(piece >= wP && piece <= bK);

            switch(piece) {
                case wP: kind_of_piece = polywP; break;
                case wN: kind_of_piece = polywN; break;
                case wB: kind_of_piece = polywB; break;
                case wR: kind_of_piece = polywR; break;
                case wQ: kind_of_piece = polywQ; break;
                case wK: kind_of_piece = polywK; break;
                case bP: kind_of_piece = polybP; break;
                case bN: kind_of_piece = polybN; break;
                case bB: kind_of_piece = polybB; break;
                case bR: kind_of_piece = polybR; break;
                case bQ: kind_of_piece = polybQ; break;
                case bK: kind_of_piece = polybK; break;
                default: continue;
            }

            rank = RanksBrd[sq];
            file = FilesBrd[sq];
            offset_piece = 64 * kind_of_piece + 8 * rank + file;
            key ^= Random64[offset_piece];
        }
    }

    offset = 768;
    if (pos->castlePerm & WKCA) {
        key ^= Random64[offset + 0];
    }
    if (pos->castlePerm & WQCA) {
        key ^= Random64[offset + 1];
    }
    if (pos->castlePerm & BKCA) {
        key ^= Random64[offset + 2];
    }
    if (pos->castlePerm & BQCA) {
        key ^= Random64[offset + 3];
    }

    offset = 772;
    if (EnPasPossible(pos)) {
        key ^= Random64[offset + FilesBrd[pos->enPas]];
    }

    if (pos->side == WHITE) {
        key ^= Random64[780];
    }

    return key;
}

int PolyMove(S_BOARD *pos, int move) {
    ASSERT(MoveExists(pos, move));

    int from = FROMSQ(move);
    int to = TOSQ(move);
    int fromFile = FilesBrd[from];
    int fromRank = RanksBrd[from];
    int toFile = FilesBrd[to];
    int toRank = RanksBrd[to];
    int prom = PROMOTED(move);
    int polyMove = 0;

    int promotion_poly = 0;
    if (prom != EMPTY) {
        ASSERT(PieceValid(prom) && !PiecePawn[prom]);
        switch(prom) {
            case wN:
            case bN:
                promotion_poly = 1;
                break;
            case wB:
            case bB:
                promotion_poly = 2;
                break;
            case wR:
            case bR:
                promotion_poly = 3;
                break;
            case wQ:
            case bQ:
                promotion_poly = 4;
                break;
            default:
                promotion_poly = 0;
        }
    }

    polyMove = toFile | (toRank << 3) | (fromFile << 6) | (fromRank << 9) | (promotion_poly << 12);

    return polyMove;
}

int PolyMoveToInternalMove(S_BOARD *pos, unsigned short polyMove) {
    static char MvStr[6];

    int ft = POLY_FROMSQ(polyMove);
    int rt = POLY_TOSQ(polyMove);
    int ff = POLY_FROMFILE(polyMove);
    int rf = POLY_FROMRANK(polyMove);
    int promoted = POLY_PROM(polyMove);

    if (promoted != EMPTY) {
        char pchar = 'q';
        switch (promoted) {
            case 1: pchar = 'n'; break;
            case 2: pchar = 'b'; break;
            case 3: pchar = 'r'; break;
            case 4: break;
        }

        sprintf(MvStr, "%c%c%c%c\n", FileChar[ff], RankChar[rf], FileChar[ft], RankChar[rt], pchar);
    } else {
        sprintf(MvStr, "%c%c%c%c", FileChar[ff], RankChar[rf], FileChar[ft], RankChar[rt]);
    }

    return ParseMove(MvStr, pos);
}
unsigned short endian_swap_u16(unsigned short x) 
{ 
    x = (x>>8) | 
        (x<<8); 
    return x;
} 

unsigned int endian_swap_u32(unsigned int x) 
{ 
    x = (x>>24) | 
        ((x<<8) & 0x00FF0000) | 
        ((x>>8) & 0x0000FF00) | 
        (x<<24); 
    return x;
} 

U64 endian_swap_u64(U64 x) 
{ 
    x = (x>>56) | 
        ((x<<40) & 0x00FF000000000000) | 
        ((x<<24) & 0x0000FF0000000000) | 
        ((x<<8)  & 0x000000FF00000000) | 
        ((x>>8)  & 0x00000000FF000000) | 
        ((x>>24) & 0x0000000000FF0000) | 
        ((x>>40) & 0x000000000000FF00) | 
        (x<<56); 
    return x;
}

int ListBookMove(S_BOARD *pos, U64 polyKey) {
    S_POLY_BOOK_ENTRY *entry;
    unsigned short move;
    const int MAXBOOKMOVES = 32;
    int bookMoves[MAXBOOKMOVES];
    int tempMove;
    int moveCount = 0;

    for (entry = entries; entry < entries + numEntries; entry++) {
        if (polyKey == endian_swap_u64(entry->key)) {
            move = endian_swap_u16(entry->move);
            tempMove = PolyMoveToInternalMove(pos, move);

            if (tempMove != NOMOVE) {
                bookMoves[moveCount] =  tempMove;
                moveCount++;
                if (moveCount > MAXBOOKMOVES) {
                    break;
                }
            }
        }
    }

    if (moveCount > 0) {
        int randMove = rand() % moveCount;
		return bookMoves[randMove];
    } else {
        return NOMOVE;
    }
}

int GetBookMove(S_BOARD *pos) {
    U64 polyKey = PolyKeysFromBoard(pos);
    printf("polyKey: %llX\n", polyKey);
    return ListBookMove(pos, polyKey);
}