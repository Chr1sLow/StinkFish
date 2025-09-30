#include <stdio.h>
#include "defs.h"


#define HASH_PCE(pce, sq) (pos->posKey ^= (PieceKeys[pce][sq]))
#define HASH_CA (pos->posKey ^= (CastleKeys[pos->castlePerm]))
#define HASH_SIDE (pos->posKey ^= SideKey)
#define HASH_EP (pos->posKey ^= (PieceKeys[EMPTY][pos->enPas]))

const int CastlePerm[120] = {
    15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
    15, 13, 15, 15, 15, 12, 15, 15, 14, 15,
    15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
    15,  7, 15, 15, 15,  3, 15, 15, 11, 15,
    15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15, 15, 15
};


static void ClearPiece(const int sq, S_BOARD *pos) {
    ASSERT(SqOnBoard(sq));

    int pce = pos->pieces[sq];

    ASSERT(PieceValid(pce));

    int col = PieceCol[pce];
    int index = 0;
    int t_pceNum = -1;

    ASSERT(SideValid(col));

    HASH_PCE(pce, sq);
    pos->pieces[sq] = EMPTY;
    pos->material[col] -= PieceVal[pce];

    switch (pce) {
        case wP:
            CLRBIT(pos->PceTable.pawns[WHITE], SQ64(sq));
            CLRBIT(pos->PceTable.pawns[BOTH], SQ64(sq));
            CLRBIT(pos->PceTable.piecesMap[WHITE], SQ64(sq));
            CLRBIT(pos->PceTable.piecesMap[BOTH], SQ64(sq));
            break;
        case bP:
            CLRBIT(pos->PceTable.pawns[BLACK], SQ64(sq));
            CLRBIT(pos->PceTable.pawns[BOTH], SQ64(sq));
            CLRBIT(pos->PceTable.piecesMap[BLACK], SQ64(sq));
            CLRBIT(pos->PceTable.piecesMap[BOTH], SQ64(sq));
            break;
        case wN:
            CLRBIT(pos->PceTable.knights[WHITE], SQ64(sq));
            CLRBIT(pos->PceTable.knights[BOTH], SQ64(sq));
            CLRBIT(pos->PceTable.piecesMap[WHITE], SQ64(sq));
            CLRBIT(pos->PceTable.piecesMap[BOTH], SQ64(sq));
            break;
        case bN:
            CLRBIT(pos->PceTable.knights[BLACK], SQ64(sq));
            CLRBIT(pos->PceTable.knights[BOTH], SQ64(sq));
            CLRBIT(pos->PceTable.piecesMap[BLACK], SQ64(sq));
            CLRBIT(pos->PceTable.piecesMap[BOTH], SQ64(sq));
            break;
        case wB:
            CLRBIT(pos->PceTable.bishops[WHITE], SQ64(sq));
            CLRBIT(pos->PceTable.bishops[BOTH], SQ64(sq));
            CLRBIT(pos->PceTable.piecesMap[WHITE], SQ64(sq));
            CLRBIT(pos->PceTable.piecesMap[BOTH], SQ64(sq));
            break;
        case bB:
            CLRBIT(pos->PceTable.bishops[BLACK], SQ64(sq));
            CLRBIT(pos->PceTable.bishops[BOTH], SQ64(sq));
            CLRBIT(pos->PceTable.piecesMap[BLACK], SQ64(sq));
            CLRBIT(pos->PceTable.piecesMap[BOTH], SQ64(sq));
            break;
        case wR:
            CLRBIT(pos->PceTable.rooks[WHITE], SQ64(sq));
            CLRBIT(pos->PceTable.rooks[BOTH], SQ64(sq));
            CLRBIT(pos->PceTable.piecesMap[WHITE], SQ64(sq));
            CLRBIT(pos->PceTable.piecesMap[BOTH], SQ64(sq));
            break;
        case bR:
            CLRBIT(pos->PceTable.rooks[BLACK], SQ64(sq));
            CLRBIT(pos->PceTable.rooks[BOTH], SQ64(sq));
            CLRBIT(pos->PceTable.piecesMap[BLACK], SQ64(sq));
            CLRBIT(pos->PceTable.piecesMap[BOTH], SQ64(sq));
            break;
        case wQ:
            CLRBIT(pos->PceTable.queens[WHITE], SQ64(sq));
            CLRBIT(pos->PceTable.queens[BOTH], SQ64(sq));
            CLRBIT(pos->PceTable.piecesMap[WHITE], SQ64(sq));
            CLRBIT(pos->PceTable.piecesMap[BOTH], SQ64(sq));
            break;
        case bQ:
            CLRBIT(pos->PceTable.queens[BLACK], SQ64(sq));
            CLRBIT(pos->PceTable.queens[BOTH], SQ64(sq));
            CLRBIT(pos->PceTable.piecesMap[BLACK], SQ64(sq));
            CLRBIT(pos->PceTable.piecesMap[BOTH], SQ64(sq));
            break;
    }

    if (PieceBig[pce] == TRUE) {
        pos->bigPce[col]--;
        if (PieceMaj[pce] == TRUE) {
            pos->majPce[col]--;
        }
        if (PieceMin[pce] == TRUE) {
            pos->minPce[col]--;
        }
    }
    
    for (index = 0; index < pos->pceNum[pce]; ++index) {
        if (pos->pList[pce][index] == sq) {
            t_pceNum = index;
            break;
        }
    }

    ASSERT(t_pceNum != -1);
    pos->pceNum[pce]--;
    // Replace removed piece in pList with the last indexed piece
    pos->pList[pce][t_pceNum] = pos->pList[pce][pos->pceNum[pce]];
}

static void AddPiece(const int sq, S_BOARD *pos, const int pce) {
    ASSERT(SqOnBoard(sq));
    ASSERT(PieceValid(pce));

    int col = PieceCol[pce];
    ASSERT(SideValid(col));

    HASH_PCE(pce, sq);
    pos->pieces[sq] = pce;
    pos->material[col] += PieceVal[pce];

    switch (pce) {
        case wP:
            SETBIT(pos->PceTable.pawns[WHITE], SQ64(sq));
            SETBIT(pos->PceTable.pawns[BOTH], SQ64(sq));
            SETBIT(pos->PceTable.piecesMap[WHITE], SQ64(sq));
            SETBIT(pos->PceTable.piecesMap[BOTH], SQ64(sq));
            break;
        case bP:
            SETBIT(pos->PceTable.pawns[BLACK], SQ64(sq));
            SETBIT(pos->PceTable.pawns[BOTH], SQ64(sq));
            SETBIT(pos->PceTable.piecesMap[BLACK], SQ64(sq));
            SETBIT(pos->PceTable.piecesMap[BOTH], SQ64(sq));
            break;
        case wN:
            SETBIT(pos->PceTable.knights[WHITE], SQ64(sq));
            SETBIT(pos->PceTable.knights[BOTH], SQ64(sq));
            SETBIT(pos->PceTable.piecesMap[WHITE], SQ64(sq));
            SETBIT(pos->PceTable.piecesMap[BOTH], SQ64(sq));
            break;
        case bN:
            SETBIT(pos->PceTable.knights[BLACK], SQ64(sq));
            SETBIT(pos->PceTable.knights[BOTH], SQ64(sq));
            SETBIT(pos->PceTable.piecesMap[BLACK], SQ64(sq));
            SETBIT(pos->PceTable.piecesMap[BOTH], SQ64(sq));
            break;
        case wB:
            SETBIT(pos->PceTable.bishops[WHITE], SQ64(sq));
            SETBIT(pos->PceTable.bishops[BOTH], SQ64(sq));
            SETBIT(pos->PceTable.piecesMap[WHITE], SQ64(sq));
            SETBIT(pos->PceTable.piecesMap[BOTH], SQ64(sq));
            break;
        case bB:
            SETBIT(pos->PceTable.bishops[BLACK], SQ64(sq));
            SETBIT(pos->PceTable.bishops[BOTH], SQ64(sq));
            SETBIT(pos->PceTable.piecesMap[BLACK], SQ64(sq));
            SETBIT(pos->PceTable.piecesMap[BOTH], SQ64(sq));
            break;
        case wR:
            SETBIT(pos->PceTable.rooks[WHITE], SQ64(sq));
            SETBIT(pos->PceTable.rooks[BOTH], SQ64(sq));
            SETBIT(pos->PceTable.piecesMap[WHITE], SQ64(sq));
            SETBIT(pos->PceTable.piecesMap[BOTH], SQ64(sq));
            break;
        case bR:
            SETBIT(pos->PceTable.rooks[BLACK], SQ64(sq));
            SETBIT(pos->PceTable.rooks[BOTH], SQ64(sq));
            SETBIT(pos->PceTable.piecesMap[BLACK], SQ64(sq));
            SETBIT(pos->PceTable.piecesMap[BOTH], SQ64(sq));
            break;
        case wQ:
            SETBIT(pos->PceTable.queens[WHITE], SQ64(sq));
            SETBIT(pos->PceTable.queens[BOTH], SQ64(sq));
            SETBIT(pos->PceTable.piecesMap[WHITE], SQ64(sq));
            SETBIT(pos->PceTable.piecesMap[BOTH], SQ64(sq));
            break;
        case bQ:
            SETBIT(pos->PceTable.queens[BLACK], SQ64(sq));
            SETBIT(pos->PceTable.queens[BOTH], SQ64(sq));
            SETBIT(pos->PceTable.piecesMap[BLACK], SQ64(sq));
            SETBIT(pos->PceTable.piecesMap[BOTH], SQ64(sq));
            break;
    }

    if (PieceBig[pce] == TRUE) {
        pos->bigPce[col]++;
        if (PieceMaj[pce] == TRUE) {
            pos->majPce[col]++;
        }
        if (PieceMin[pce] == TRUE) {
            pos->minPce[col]++;
        }
    }

    pos->pList[pce][pos->pceNum[pce]] = sq;
    pos->pceNum[pce]++;
}

static void MovePiece(const int from, const int to, S_BOARD *pos) {
    ASSERT(SqOnBoard(from));
    ASSERT(SqOnBoard(to));

    int index = 0;
    int pce = pos->pieces[from];
    int col = PieceCol[pce];

    ASSERT(SideValid(col));
    ASSERT(PieceValid(pce));

#ifdef DEBUG
    int t_PieceNum = FALSE;
#endif

    HASH_PCE(pce, from);
    pos->pieces[from] = EMPTY;

    HASH_PCE(pce, to);
    pos->pieces[to] = pce;

    switch (pce) {
        case wP:
            CLRBIT(pos->PceTable.pawns[WHITE], SQ64(from));
            SETBIT(pos->PceTable.pawns[WHITE], SQ64(to));
            CLRBIT(pos->PceTable.pawns[BOTH], SQ64(from));
            SETBIT(pos->PceTable.pawns[BOTH], SQ64(to));
            CLRBIT(pos->PceTable.piecesMap[WHITE], SQ64(from));
            SETBIT(pos->PceTable.piecesMap[WHITE], SQ64(to));
            CLRBIT(pos->PceTable.piecesMap[BOTH], SQ64(from));
            SETBIT(pos->PceTable.piecesMap[BOTH], SQ64(to));
            break;
        case bP:
            CLRBIT(pos->PceTable.pawns[BLACK], SQ64(from));
            SETBIT(pos->PceTable.pawns[BLACK], SQ64(to));
            CLRBIT(pos->PceTable.pawns[BOTH], SQ64(from));
            SETBIT(pos->PceTable.pawns[BOTH], SQ64(to));
            CLRBIT(pos->PceTable.piecesMap[BLACK], SQ64(from));
            SETBIT(pos->PceTable.piecesMap[BLACK], SQ64(to));
            CLRBIT(pos->PceTable.piecesMap[BOTH], SQ64(from));
            SETBIT(pos->PceTable.piecesMap[BOTH], SQ64(to));
            break;
        case wN:
            CLRBIT(pos->PceTable.knights[WHITE], SQ64(from));
            SETBIT(pos->PceTable.knights[WHITE], SQ64(to));
            CLRBIT(pos->PceTable.knights[BOTH], SQ64(from));
            SETBIT(pos->PceTable.knights[BOTH], SQ64(to));
            CLRBIT(pos->PceTable.piecesMap[WHITE], SQ64(from));
            SETBIT(pos->PceTable.piecesMap[WHITE], SQ64(to));
            CLRBIT(pos->PceTable.piecesMap[BOTH], SQ64(from));
            SETBIT(pos->PceTable.piecesMap[BOTH], SQ64(to));
            break;
        case bN:
            CLRBIT(pos->PceTable.knights[BLACK], SQ64(from));
            SETBIT(pos->PceTable.knights[BLACK], SQ64(to));
            CLRBIT(pos->PceTable.knights[BOTH], SQ64(from));
            SETBIT(pos->PceTable.knights[BOTH], SQ64(to));
            CLRBIT(pos->PceTable.piecesMap[BLACK], SQ64(from));
            SETBIT(pos->PceTable.piecesMap[BLACK], SQ64(to));
            CLRBIT(pos->PceTable.piecesMap[BOTH], SQ64(from));
            SETBIT(pos->PceTable.piecesMap[BOTH], SQ64(to));
            break;
        case wB:
            CLRBIT(pos->PceTable.bishops[WHITE], SQ64(from));
            SETBIT(pos->PceTable.bishops[WHITE], SQ64(to));
            CLRBIT(pos->PceTable.bishops[BOTH], SQ64(from));
            SETBIT(pos->PceTable.bishops[BOTH], SQ64(to));
            CLRBIT(pos->PceTable.piecesMap[WHITE], SQ64(from));
            SETBIT(pos->PceTable.piecesMap[WHITE], SQ64(to));
            CLRBIT(pos->PceTable.piecesMap[BOTH], SQ64(from));
            SETBIT(pos->PceTable.piecesMap[BOTH], SQ64(to));
            break;
        case bB:
            CLRBIT(pos->PceTable.bishops[BLACK], SQ64(from));
            SETBIT(pos->PceTable.bishops[BLACK], SQ64(to));
            CLRBIT(pos->PceTable.bishops[BOTH], SQ64(from));
            SETBIT(pos->PceTable.bishops[BOTH], SQ64(to));
            CLRBIT(pos->PceTable.piecesMap[BLACK], SQ64(from));
            SETBIT(pos->PceTable.piecesMap[BLACK], SQ64(to));
            CLRBIT(pos->PceTable.piecesMap[BOTH], SQ64(from));
            SETBIT(pos->PceTable.piecesMap[BOTH], SQ64(to));
            break;
        case wR:
            CLRBIT(pos->PceTable.rooks[WHITE], SQ64(from));
            SETBIT(pos->PceTable.rooks[WHITE], SQ64(to));
            CLRBIT(pos->PceTable.rooks[BOTH], SQ64(from));
            SETBIT(pos->PceTable.rooks[BOTH], SQ64(to));
            CLRBIT(pos->PceTable.piecesMap[WHITE], SQ64(from));
            SETBIT(pos->PceTable.piecesMap[WHITE], SQ64(to));
            CLRBIT(pos->PceTable.piecesMap[BOTH], SQ64(from));
            SETBIT(pos->PceTable.piecesMap[BOTH], SQ64(to));
            break;
        case bR:
            CLRBIT(pos->PceTable.rooks[BLACK], SQ64(from));
            SETBIT(pos->PceTable.rooks[BLACK], SQ64(to));
            CLRBIT(pos->PceTable.rooks[BOTH], SQ64(from));
            SETBIT(pos->PceTable.rooks[BOTH], SQ64(to));
            CLRBIT(pos->PceTable.piecesMap[BLACK], SQ64(from));
            SETBIT(pos->PceTable.piecesMap[BLACK], SQ64(to));
            CLRBIT(pos->PceTable.piecesMap[BOTH], SQ64(from));
            SETBIT(pos->PceTable.piecesMap[BOTH], SQ64(to));
            break;
        case wQ:
            CLRBIT(pos->PceTable.queens[WHITE], SQ64(from));
            SETBIT(pos->PceTable.queens[WHITE], SQ64(to));
            CLRBIT(pos->PceTable.queens[BOTH], SQ64(from));
            SETBIT(pos->PceTable.queens[BOTH], SQ64(to));
            CLRBIT(pos->PceTable.piecesMap[WHITE], SQ64(from));
            SETBIT(pos->PceTable.piecesMap[WHITE], SQ64(to));
            CLRBIT(pos->PceTable.piecesMap[BOTH], SQ64(from));
            SETBIT(pos->PceTable.piecesMap[BOTH], SQ64(to));
            break;
        case bQ:
            CLRBIT(pos->PceTable.queens[BLACK], SQ64(from));
            SETBIT(pos->PceTable.queens[BLACK], SQ64(to));
            CLRBIT(pos->PceTable.queens[BOTH], SQ64(from));
            SETBIT(pos->PceTable.queens[BOTH], SQ64(to));
            CLRBIT(pos->PceTable.piecesMap[BLACK], SQ64(from));
            SETBIT(pos->PceTable.piecesMap[BLACK], SQ64(to));
            CLRBIT(pos->PceTable.piecesMap[BOTH], SQ64(from));
            SETBIT(pos->PceTable.piecesMap[BOTH], SQ64(to));
            break;
        case wK:
            CLRBIT(pos->PceTable.piecesMap[WHITE], SQ64(from));
            SETBIT(pos->PceTable.piecesMap[WHITE], SQ64(to));
            CLRBIT(pos->PceTable.piecesMap[BOTH], SQ64(from));
            SETBIT(pos->PceTable.piecesMap[BOTH], SQ64(to));
            break;
        case bK:
            CLRBIT(pos->PceTable.piecesMap[BLACK], SQ64(from));
            SETBIT(pos->PceTable.piecesMap[BLACK], SQ64(to));
            CLRBIT(pos->PceTable.piecesMap[BOTH], SQ64(from));
            SETBIT(pos->PceTable.piecesMap[BOTH], SQ64(to));
            break;
    }

    for (index = 0; index < pos->pceNum[pce]; ++index) {
        if (pos->pList[pce][index] == from) {
            pos->pList[pce][index] = to;
#ifdef DEBUG
            t_PieceNum = TRUE;
#endif
            // UpdateAttackMask(pce, index, pos);
            // UpdateBlockedSlidingPce(from, pos);
            // UpdateBlockedSlidingPce(to, pos);
        }
    }
    ASSERT(t_PieceNum);

}

int MakeMove(S_BOARD *pos, int move) {
    ASSERT(CheckBoard(pos));
    int from = FROMSQ(move);
    int to = TOSQ(move);
    int captured = CAPTURED(move);
    int prom = PROMOTED(move);
    
    int pce = pos->pieces[from];
    int side = pos->side;
    
    ASSERT(SqOnBoard(from));
    ASSERT(SqOnBoard(to));
    ASSERT(SideValid(side));
    ASSERT(PieceValid(pce));

    pos->history[pos->hisPly].attackedSqs[WHITE] = pos->PceTable.attackedSqs[WHITE];
    pos->history[pos->hisPly].attackedSqs[BLACK] = pos->PceTable.attackedSqs[BLACK];
    pos->history[pos->hisPly].attackedSqs[BOTH] = pos->PceTable.attackedSqs[BOTH];
    pos->history[pos->hisPly].posKey = pos->posKey;
    
    if (move & MFLAGEP) {
        if (side == WHITE) {
            ClearPiece(to - 10, pos);
        } else {
            ClearPiece(to + 10, pos);
        }
    } else if (move & MFLAGCA) {
        switch (to) {
            case C1:
                MovePiece(A1, D1, pos);
                break;
            case C8:
                MovePiece(A8, D8, pos);
                break;
            case G1:
                MovePiece(H1, F1, pos);
                break;
            case G8:
                MovePiece(H8, F8, pos);
                break;
            default:
                ASSERT(FALSE);
                break;
        }
    }

    // Hash en-passant into poskey
    if (pos->enPas != NO_SQ) {
        HASH_EP;
    }
    // Reset castling hash
    HASH_CA;

    pos->history[pos->hisPly].move = move;
    pos->history[pos->hisPly].castlePerm = pos->castlePerm;
    pos->history[pos->hisPly].enPas = pos->enPas;
    pos->history[pos->hisPly].fiftyMove = pos->fiftyMove;

    pos->castlePerm &= CastlePerm[from];
    pos->castlePerm &= CastlePerm[to];
    pos->enPas = NO_SQ;

    HASH_CA;

    pos->fiftyMove++;

    if (captured != EMPTY) {
        pos->fiftyMove = 0;
        ClearPiece(to, pos);
    }

    pos->ply++;
    pos->hisPly++;

    if (PiecePawn[pce]) {
        pos->fiftyMove = 0;
        if (move & MFLAGPS) {
            int rank = RanksBrd[to];
            if (side == WHITE) {
                pos->enPas = from + 10;
                ASSERT(RanksBrd[pos->enPas] == RANK_3);
            } else if (side == BLACK) {
                pos->enPas = from - 10;
                ASSERT(RanksBrd[pos->enPas] == RANK_6);
            }
            HASH_EP;
        }
    }
    
    MovePiece(from, to, pos);

    if (prom != EMPTY) {
        ASSERT(PieceValid(prom) && !PiecePawn[prom]);
        ClearPiece(to, pos);
        AddPiece(to, pos, prom);
    }

    if (PieceKing[pce]) {
        pos->KingSq[side] = to;
    }

    pos->side ^= 1;
    HASH_SIDE;

    GenerateAttackTable(pos);
    ASSERT(CheckBoard(pos));

    if (SqAttacked(pos, pos->KingSq[side], pos->side)) {
        TakeMove(pos);
        return FALSE;
    }

    return TRUE;
}

void TakeMove(S_BOARD *pos) {
    ASSERT(CheckBoard(pos));
    pos->hisPly--;
    pos->ply--;
    int move = pos->history[pos->hisPly].move;
    
    int from = FROMSQ(move);
    int to = TOSQ(move);
    int captured = CAPTURED(move);
    int prom = PROMOTED(move);

    // Reset hash for en-pas and castling
    if(pos->enPas != NO_SQ) {
        HASH_EP;
    }
    HASH_CA;

    pos->PceTable.attackedSqs[WHITE] =pos->history[pos->hisPly].attackedSqs[WHITE];
    pos->PceTable.attackedSqs[BLACK] = pos->history[pos->hisPly].attackedSqs[BLACK];
    pos->PceTable.attackedSqs[BOTH] = pos->history[pos->hisPly].attackedSqs[BOTH];
    pos->enPas = pos->history[pos->hisPly].enPas;
    pos->castlePerm = pos->history[pos->hisPly].castlePerm;
    pos->fiftyMove = pos->history[pos->hisPly].fiftyMove;

    if(pos->enPas != NO_SQ) {
        HASH_EP;
    }
    HASH_CA;

    pos->side ^= 1;
    HASH_SIDE;
    int pce = pos->pieces[to];

    ASSERT(SqOnBoard(from));
    ASSERT(SqOnBoard(to));
    ASSERT(SideValid(pos->side));
    ASSERT(PieceValid(pce));

    if (move & MFLAGEP) {
        if (pos->side == WHITE) {
            AddPiece(to - 10, pos, bP);
        } else {
            AddPiece(to + 10, pos, wP);
        }
    } else if (move & MFLAGCA) {
        switch (to) {
            case C1:
                MovePiece(D1, A1, pos);
                break;
            case C8:
                MovePiece(D8, A8, pos);
                break;
            case G1:
                MovePiece(F1, H1, pos);
                break;
            case G8:
                MovePiece(F8, H8, pos);
                break;
            default:
                ASSERT(FALSE);
                break;
        }
    }

    MovePiece(to, from, pos);

    if (prom != EMPTY) {
        ClearPiece(from, pos);
        AddPiece(from, pos, (PieceCol[PROMOTED(move)] == WHITE ? wP : bP));
    }

    if (captured != EMPTY) {
        ASSERT(PieceValid(captured));
        AddPiece(to, pos, captured);
    }

    if (IsKi(pce)) {
        pos->KingSq[pos->side] = from;
    }

    ASSERT(CheckBoard(pos));
}

void MakeNullMove(S_BOARD *pos) {
    ASSERT(CheckBoard(pos));
    ASSERT(!SqAttacked(pos, pos->KingSq[pos->side], pos->side ^ 1));

    pos->ply++;
    pos->history[pos->hisPly].attackedSqs[WHITE] = pos->PceTable.attackedSqs[WHITE];
    pos->history[pos->hisPly].attackedSqs[BLACK] = pos->PceTable.attackedSqs[BLACK];
    pos->history[pos->hisPly].attackedSqs[BOTH] = pos->PceTable.attackedSqs[BOTH];
    pos->history[pos->hisPly].posKey = pos->posKey;

    if (pos->enPas != NO_SQ) {
        HASH_EP;
    }

    pos->history[pos->hisPly].move = NOMOVE;
    pos->history[pos->hisPly].castlePerm = pos->castlePerm;
    pos->history[pos->hisPly].enPas = pos->enPas;
    pos->history[pos->hisPly].fiftyMove = pos->fiftyMove;
    pos->enPas = NO_SQ;

    pos->side ^= 1;
    pos->hisPly++;
    HASH_SIDE;

    ASSERT(CheckBoard(pos));
    
    return;
}

void TakeNullMove(S_BOARD *pos) {
    ASSERT(CheckBoard(pos));

    pos->hisPly--;
    pos->ply--;

    if(pos->enPas != NO_SQ) {
        HASH_EP;
    }

    pos->enPas = pos->history[pos->hisPly].enPas;
    pos->castlePerm = pos->history[pos->hisPly].castlePerm;
    pos->fiftyMove = pos->history[pos->hisPly].fiftyMove;
    pos->PceTable.attackedSqs[WHITE] = pos->history[pos->hisPly].attackedSqs[WHITE];
    pos->PceTable.attackedSqs[BLACK] = pos->history[pos->hisPly].attackedSqs[BLACK];
    pos->PceTable.attackedSqs[BOTH] = pos->history[pos->hisPly].attackedSqs[BOTH];

    if(pos->enPas != NO_SQ) {
        HASH_EP;
    }

    pos->side ^= 1;
    HASH_SIDE;
    
    ASSERT(CheckBoard(pos));
}