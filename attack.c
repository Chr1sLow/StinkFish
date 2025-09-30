#include "defs.h"
#include <stdio.h>

const int KnDir[8] = {-8, -19, -21, -12, 8, 19, 21, 12};
const int RkDir[4] = {-1, -10, 1, 10};
const int BiDir[4] = {-9, -11, 11, 9};
const int KiDir[8] = {-1, -10, 1, 10, -9, -11, 11, 9};

int SqAttacked(const S_BOARD *pos, const int sq, const int side) {
    ASSERT(SqOnBoard(sq));
    ASSERT(SideValid(side));
    ASSERT(CheckBoard(pos));

    if (pos->PceTable.attackedSqs[side] & (1Ull << SQ64(sq))) {
        return TRUE;
    }

    return FALSE;
}

// void HashNonSlide(S_BOARD *pos, const int pce, const int pceNum)
void HashNonSlide(S_BOARD *pos, const int pce) {
    int pceNum = 0;
    int sq120 = NO_SQ;
    int sq64 = NO_SQ;

    for (pceNum = 0; pceNum < pos->pceNum[pce]; ++pceNum) {
        sq120 = pos->pList[pce][pceNum];
        ASSERT(SqOnBoard(sq120));
        sq64 = SQ64(sq120);

        pos->PceTable.attackedSqs[PieceCol[pce]] |= PceAttackTable[pce][sq64];
    }
}

void HashSlide(S_BOARD *pos, const int pce) {
    int pceNum = 0, sq120 = 0, sq64 = 0, index = 0, numBits = 0;
    U64 occupancy = 0Ull;
    U64 t_attackTable = 0Ull;

    for (pceNum = 0; pceNum < pos->pceNum[pce]; ++pceNum) {
        sq120 = pos->pList[pce][pceNum];
        sq64 = SQ64(sq120);
        t_attackTable = 0Ull;

        if (IsBQ(pce)) {
            numBits = CountBits(PotentialBlockersMask[BISHOP][sq64]);

            occupancy = PotentialBlockersMask[BISHOP][sq64] & pos->PceTable.piecesMap[BOTH];
            index = (occupancy * MagicNumbers[BISHOP][sq64]) >> (64 - numBits);

            t_attackTable |= SlidingAttackTable[BISHOP][sq64][index];
        }

        if (IsRQ(pce)) {
            numBits = CountBits(PotentialBlockersMask[ROOK][sq64]);

            occupancy = PotentialBlockersMask[ROOK][sq64] & pos->PceTable.piecesMap[BOTH];
            index = (occupancy * MagicNumbers[ROOK][sq64]) >> (64 - numBits);

            t_attackTable |= SlidingAttackTable[ROOK][sq64][index];
        }

        pos->PceTable.attackedSqs[PieceCol[pce]] |= t_attackTable;
    }
}

void GenerateAttackTable(S_BOARD *pos) {
    pos->PceTable.attackedSqs[WHITE] = 0Ull;
    pos->PceTable.attackedSqs[BLACK] = 0Ull;
    pos->PceTable.attackedSqs[BOTH] = 0Ull;

    U64 finalTable = 0Ull;
    int pceNum = 0;
    int pce = 0;

    for (pce = wP; pce <= bK; ++pce) {
        if (PiecePawn[pce] || PieceKnight[pce] || PieceKing[pce]) {
            HashNonSlide(pos, pce);
        } else if (PieceBishopQueen[pce] || PieceRookQueen[pce]) {
            HashSlide(pos, pce);
        }
    }

    pos->PceTable.attackedSqs[BOTH] |= pos->PceTable.attackedSqs[WHITE] | pos->PceTable.attackedSqs[BLACK];
}

int SqAttackedScore(const S_BOARD *pos, const int sq, const int side) {
    int index = 0;
    int pce = 0;
    int dir = 0;
    int t_sq = NO_SQ;
    int score = 0;

    ASSERT(SqOnBoard(sq));
    ASSERT(SideValid(side));
    ASSERT(CheckBoard(pos));

    // Check Pawns
    if (side == WHITE) {
        if (pos->pieces[sq - 9] == wP || pos->pieces[sq - 11] == wP) {
            score += AttackWeight[wP];
        }
    } else if (side == BLACK) {
        if (pos->pieces[sq + 9] == bP || pos->pieces[sq + 11] == bP) {
            score += AttackWeight[bP];
        }
    }
    // Check Knights
    for (index = 0; index < sizeof(KnDir) / sizeof(KnDir[0]); ++index) {
        pce = pos->pieces[sq + KnDir[index]];
        if (pce != OFFBOARD && IsKn(pce) && PieceCol[pce] == side) {
            score += AttackWeight[wK];
        }
    }

    // Check Rooks and Queens
    for (index = 0; index < sizeof(RkDir) / sizeof(RkDir[0]); ++index) {
        dir = RkDir[index];
        t_sq = sq + dir;
        ASSERT(t_sq >= 0 && t_sq < 120);
        pce = pos->pieces[t_sq];
        while (pce != OFFBOARD) {
            if (pce != EMPTY) {
                if (IsRQ(pce) && PieceCol[pce] == side) {
                    if (IsBQ(pce)) {
                        score += AttackWeight[wQ];
                    } else {
                        score += AttackWeight[wR];
                    }
                }
                break;
            }
            t_sq += dir;
            pce = pos->pieces[t_sq];
        }
    }
    
    // Check Bishops and Queens
    for (index = 0; index < sizeof(BiDir) / sizeof(BiDir[0]); index++) {
        dir = BiDir[index];
        t_sq = sq + dir;
        ASSERT(t_sq >= 0 && t_sq < 120);
        pce = pos->pieces[t_sq];
        while (pce != OFFBOARD) {
            if (pce != EMPTY) {
                if (IsBQ(pce) && PieceCol[pce] == side) {
                    if (IsRQ(pce)) {
                        score += AttackWeight[wQ];
                    } else {
                        score += AttackWeight[wB];
                    }
                }
                break;
            }
            t_sq += dir;
            pce = pos->pieces[t_sq];
        }  
    }
    // Check Kings
    for (index = 0; index < sizeof(KiDir) / sizeof(KiDir[0]); index++) {
        pce = pos->pieces[sq + KiDir[index]];
        if (pce != OFFBOARD && IsKi(pce) && PieceCol[pce] == side) {
            score += AttackWeight[wK];
        }
    }

    return score;
}


U64 SqAttackedBB(const S_BOARD *pos, const int side) {
    ASSERT(CheckBoard(pos));

    U64 attackMap = 0Ull;

    int sq = NO_SQ;
    
    for (sq = 0; sq < 64; ++sq) {
        if (SqAttacked(pos, SQ120(sq), side)) {
            attackMap |= (1Ull << sq);
        }
    }

    return attackMap;
}