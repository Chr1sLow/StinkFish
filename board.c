#include <stdio.h>
#include <string.h>
#include "defs.h"

int CheckBoard(const S_BOARD *pos) {
    int t_pceNum[13] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    int t_bigPce[2] = {0, 0};
    int t_majPce[2] = {0, 0};
    int t_minPce[2] = {0, 0};
    int t_material[2] = {0, 0};
    U64 seen = 0Ull;

    int index, sq64, t_piece, t_pce_num, sq120, color, pcount, numBits;
    U64 occupancy = 0Ull;
    U64 t_attackTable = 0Ull;

    U64 t_pawns[3] = {pos->PceTable.pawns[WHITE], pos->PceTable.pawns[BLACK], pos->PceTable.pawns[BOTH]};
    U64 t_knights[3] = {pos->PceTable.knights[WHITE], pos->PceTable.knights[BLACK], pos->PceTable.knights[BOTH]};
    U64 t_bishops[3] = {pos->PceTable.bishops[WHITE], pos->PceTable.bishops[BLACK], pos->PceTable.bishops[BOTH]};
    U64 t_rooks[3] = {pos->PceTable.rooks[WHITE], pos->PceTable.rooks[BLACK], pos->PceTable.rooks[BOTH]};
    U64 t_queens[3] = {pos->PceTable.queens[WHITE], pos->PceTable.queens[BLACK], pos->PceTable.queens[BOTH]};
    U64 t_piecesMap[3] = {pos->PceTable.piecesMap[WHITE], pos->PceTable.piecesMap[BLACK], pos->PceTable.piecesMap[BOTH]};
    U64 t_attackedSqs[3] = {0Ull, 0Ull, 0Ull};

    U64* pieceBoards[] = {t_pawns, t_knights, t_bishops, t_rooks, t_queens};
    int whitePieces[] = {wP, wN, wB, wR, wQ};
    int blackPieces[] = {bP, bN, bB, bR, bQ};

    // Check if pieces are placed correctly
    for (t_piece = wP; t_piece <= bK; ++t_piece) {
        for (t_pce_num = 0; t_pce_num < pos->pceNum[t_piece]; ++t_pce_num) {
            sq120 = pos->pList[t_piece][t_pce_num];
            ASSERT(!(seen & (1Ull << SQ64(sq120))));
            seen |= 1Ull << SQ64(sq120);
            ASSERT(pos->pieces[sq120] == t_piece);
        }

        // Check if pieces are attacking the correct squares
        if (PiecePawn[t_piece] || PieceKnight[t_piece] || PieceKing[t_piece]) {
            for (t_pce_num = 0; t_pce_num < pos->pceNum[t_piece]; ++t_pce_num) {
                sq120 = pos->pList[t_piece][t_pce_num];
                ASSERT(SqOnBoard(sq120));
                sq64 = SQ64(sq120);

                t_attackedSqs[PieceCol[t_piece]] |= PceAttackTable[t_piece][sq64];
            }
        } else if (PieceBishopQueen[t_piece] || PieceRookQueen[t_piece]) {
            U64 t_PceAttackTable = 0Ull;
            int NBlocker = 0, SBlocker = 0, EBlocker = 0, WBlocker = 0, NEBlocker = 0, NWBlocker = 0, SEBlocker = 0, SWBlocker = 0;

            for (t_pce_num = 0; t_pce_num < pos->pceNum[t_piece]; ++t_pce_num) {
                sq120 = pos->pList[t_piece][t_pce_num];
                ASSERT(SqOnBoard(sq120));
                sq64 = SQ64(sq120);

                t_PceAttackTable = PceAttackTable[t_piece][sq64];

                // Check for blockers
                if (IsBQ(t_piece)) {
                    numBits = CountBits(PotentialBlockersMask[BISHOP][sq64]);

                    occupancy = PotentialBlockersMask[BISHOP][sq64] & pos->PceTable.piecesMap[BOTH];
                    index = (occupancy * MagicNumbers[BISHOP][sq64]) >> (64 - numBits);

                    t_attackedSqs[PieceCol[t_piece]] |= SlidingAttackTable[BISHOP][sq64][index];
                }

                if (IsRQ(t_piece)) {
                    numBits = CountBits(PotentialBlockersMask[ROOK][sq64]);

                    occupancy = PotentialBlockersMask[ROOK][sq64] & pos->PceTable.piecesMap[BOTH];
                    index = (occupancy * MagicNumbers[ROOK][sq64]) >> (64 - numBits);

                    t_attackedSqs[PieceCol[t_piece]] |= SlidingAttackTable[ROOK][sq64][index];
                }
            }
        }
    }
    t_attackedSqs[BOTH] |= t_attackedSqs[WHITE] | t_attackedSqs[BLACK];

    ASSERT(t_attackedSqs[WHITE] == pos->PceTable.attackedSqs[WHITE]);
    ASSERT(t_attackedSqs[BLACK] == pos->PceTable.attackedSqs[BLACK]);
    ASSERT(t_attackedSqs[BOTH] == pos->PceTable.attackedSqs[BOTH]);

    // Check counter and material
    for (sq64 = 0; sq64 < 64; ++sq64) {
        sq120 = SQ120(sq64);
        t_piece = pos->pieces[sq120];
        t_pceNum[t_piece]++;

        if (t_piece == EMPTY) {
            continue;
        }

        color = PieceCol[t_piece];

        if (PieceBig[t_piece] == TRUE) {
            t_bigPce[color]++;
        }
        if (PieceMaj[t_piece] == TRUE) {
            t_majPce[color]++;
        }
        if (PieceMin[t_piece] == TRUE) {
            t_minPce[color]++;
        }

        t_material[color] += PieceVal[t_piece];
    }

    for (t_piece = wP; t_piece <= bK; ++t_piece) {
        ASSERT(t_pceNum[t_piece] == pos->pceNum[t_piece]);
    }


    ASSERT(pos->PceTable.piecesMap[WHITE] == (t_pawns[WHITE] | t_knights[WHITE] | t_bishops[WHITE] | t_rooks[WHITE] | t_queens[WHITE] | (1Ull << SQ64(pos->KingSq[WHITE]))));
    ASSERT(pos->PceTable.piecesMap[BLACK] == (t_pawns[BLACK] | t_knights[BLACK] | t_bishops[BLACK] | t_rooks[BLACK] | t_queens[BLACK] | (1Ull << SQ64(pos->KingSq[BLACK]))));
    ASSERT(pos->PceTable.piecesMap[BOTH] == (t_pawns[BOTH] | t_knights[BOTH] | t_bishops[BOTH] | t_rooks[BOTH] | t_queens[BOTH] | (1Ull << SQ64(pos->KingSq[WHITE])) | (1Ull << SQ64(pos->KingSq[BLACK]))));

    for (index = 0; index < 5; ++index) {
        // Check piece count
        pcount = CNT(pieceBoards[index][WHITE]);
        ASSERT(pcount == pos->pceNum[whitePieces[index]]);
        pcount = CNT(pieceBoards[index][BLACK]);
        ASSERT(pcount == pos->pceNum[blackPieces[index]]);
        pcount = CNT(pieceBoards[index][BOTH]);
        ASSERT(pcount == (pos->pceNum[blackPieces[index]] + pos->pceNum[whitePieces[index]]));

        // Check squares for pieces
        while (pieceBoards[index][WHITE]) {
            sq64 = POP(&pieceBoards[index][WHITE]);
            ASSERT(pos->pieces[SQ120(sq64)] == whitePieces[index])
        }
        while (pieceBoards[index][BLACK]) {
            sq64 = POP(&pieceBoards[index][BLACK]);
            ASSERT(pos->pieces[SQ120(sq64)] == blackPieces[index])
        }
        while (pieceBoards[index][BOTH]) {
            sq64 = POP(&pieceBoards[index][BOTH]);
            ASSERT(pos->pieces[SQ120(sq64)] == whitePieces[index] || pos->pieces[SQ120(sq64)] == blackPieces[index])
        }
    }

    ASSERT(t_material[WHITE] == pos->material[WHITE] && t_material[BLACK] == pos->material[BLACK]);
    ASSERT(t_minPce[WHITE] == pos->minPce[WHITE] && t_minPce[BLACK] == pos->minPce[BLACK]);
    ASSERT(t_majPce[WHITE] == pos->majPce[WHITE] && t_majPce[BLACK] == pos->majPce[BLACK]);
    ASSERT(t_bigPce[WHITE] == pos->bigPce[WHITE] && t_bigPce[BLACK] == pos->bigPce[BLACK]);

    ASSERT(pos->side == WHITE || pos->side == BLACK);

    ASSERT(GeneratePosKey(pos) == pos->posKey);

    // Check en passant
    ASSERT(pos->enPas == NO_SQ || (RanksBrd[pos->enPas] == RANK_6 && pos->side == WHITE) || (RanksBrd[pos->enPas] == RANK_3 && pos->side == BLACK));
    
    ASSERT(pos->pieces[pos->KingSq[WHITE]] == wK);
    ASSERT(pos->pieces[pos->KingSq[BLACK]] == bK);

    return TRUE;
}


void UpdateListMaterial(S_BOARD *pos) {
    int piece, sq, index, color, pceNum;

    for (index = 0; index < BRD_SQ_NUM; ++index) {
        sq = index;
        piece = pos->pieces[index];
        if (piece != OFFBOARD && piece != EMPTY) {
            color = PieceCol[piece];
            if (PieceBig[piece] == TRUE) {
                pos->bigPce[color]++;
            }
            if (PieceMin[piece] == TRUE) {
                pos->minPce[color]++;
            }
            if (PieceMaj[piece] == TRUE) {
                pos->majPce[color]++;
            }
            pos->material[color] += PieceVal[piece];

            // piece list
            pos->pList[piece][pos->pceNum[piece]] = sq;
            pos->pceNum[piece]++;

            if (piece == wK) {
                pos->KingSq[WHITE] = sq;
            }
            if (piece == bK) {
                pos->KingSq[BLACK] = sq;
            }

            switch (piece) {
                case wP:
                    SETBIT(pos->PceTable.pawns[WHITE], SQ64(sq));
                    SETBIT(pos->PceTable.pawns[BOTH], SQ64(sq));
                    break;
                case bP:
                    SETBIT(pos->PceTable.pawns[BLACK], SQ64(sq));
                    SETBIT(pos->PceTable.pawns[BOTH], SQ64(sq));
                    break;
                case wN:
                    SETBIT(pos->PceTable.knights[WHITE], SQ64(sq));
                    SETBIT(pos->PceTable.knights[BOTH], SQ64(sq));
                    break;
                case bN:
                    SETBIT(pos->PceTable.knights[BLACK], SQ64(sq));
                    SETBIT(pos->PceTable.knights[BOTH], SQ64(sq));
                    break;
                case wB:
                    SETBIT(pos->PceTable.bishops[WHITE], SQ64(sq));
                    SETBIT(pos->PceTable.bishops[BOTH], SQ64(sq));
                    break;
                case bB:
                    SETBIT(pos->PceTable.bishops[BLACK], SQ64(sq));
                    SETBIT(pos->PceTable.bishops[BOTH], SQ64(sq));
                    break;
                case wR:
                    SETBIT(pos->PceTable.rooks[WHITE], SQ64(sq));
                    SETBIT(pos->PceTable.rooks[BOTH], SQ64(sq));
                    break;
                case bR:
                    SETBIT(pos->PceTable.rooks[BLACK], SQ64(sq));
                    SETBIT(pos->PceTable.rooks[BOTH], SQ64(sq));
                    break;
                case wQ:
                    SETBIT(pos->PceTable.queens[WHITE], SQ64(sq));
                    SETBIT(pos->PceTable.queens[BOTH], SQ64(sq));
                    break;
                case bQ:
                    SETBIT(pos->PceTable.queens[BLACK], SQ64(sq));
                    SETBIT(pos->PceTable.queens[BOTH], SQ64(sq));
                    break;
            }
        }
    }

    for (color = WHITE; color <= BLACK; ++color) {
        pos->PceTable.piecesMap[color] |= pos->PceTable.pawns[color] | pos->PceTable.knights[color] | pos->PceTable.bishops[color] | pos->PceTable.rooks[color] | pos->PceTable.queens[color] | (1Ull << SQ64(pos->KingSq[color]));
    }
    pos->PceTable.piecesMap[BOTH] |= pos->PceTable.piecesMap[WHITE] | pos->PceTable.piecesMap[BLACK];

    // for (piece = wP; piece <= bK; ++piece) {
    //     for (pceNum = 0; pceNum < pos->pceNum[piece]; ++pceNum) {
    //         if (PiecePawn[piece] || PieceKnight[piece] || PieceKing[piece]) {
    //             HashNonSlide(pos, piece, pceNum);
    //         } else if (PieceBishopQueen[piece] || PieceRookQueen[piece]) {
    //             HashSlide(pos, piece, pceNum);
    //         }
    //     }
    // }
}

int ParseFen(char *fen, S_BOARD *pos) {
    ASSERT(fen != NULL);
    ASSERT(pos != NULL);

    int rank = RANK_8;
    int file = FILE_A;
    int piece = 0;
    int count = 0;
    int i = 0;
    int sq64 = 0;
    int sq120 = 0;

    ResetBoard(pos);

    while ((rank >= RANK_1) && *fen) {
        count = 1;
        switch(*fen) {
            case 'p': piece = bP; break;
            case 'r': piece = bR; break;
            case 'n': piece = bN; break;
            case 'b': piece = bB; break;
            case 'k': piece = bK; break;
            case 'q': piece = bQ; break;
            case 'P': piece = wP; break;
            case 'R': piece = wR; break;
            case 'N': piece = wN; break;
            case 'B': piece = wB; break;
            case 'K': piece = wK; break;
            case 'Q': piece = wQ; break;

            case '1':
            case '2':
            case '3':
            case '4':
            case '5':
            case '6':
            case '7':
            case '8':
                piece = EMPTY;
                count = *fen - '0';
                break;

            case '/':
            case ' ':
                rank--;
                file = FILE_A;
                fen++;
                continue;
            
            default:
                printf("FEN error\n");
                return -1;
        }

        for (i = 0; i < count; i++) {
            sq64 = rank * 8 + file;
            sq120 = SQ120(sq64);
            if (piece != EMPTY) {
                pos->pieces[sq120] = piece;
            }
            file++;
        }
        fen++;
    }

    ASSERT(*fen == 'w' || *fen == 'b');

    pos->side = (*fen == 'w') ? WHITE : BLACK;
    fen += 2;

    for (i = 0; i < 4; i++) {
        if (*fen == ' ') {
            break;
        }
        switch(*fen) {
            case 'K': pos->castlePerm |= WKCA; break;
            case 'Q': pos->castlePerm |= WQCA; break;
            case 'k': pos->castlePerm |= BKCA; break;
            case 'q': pos->castlePerm |= BQCA; break;

            default: break;
        }
        fen++;
    }
    fen++;

    ASSERT(pos->castlePerm >= 0 && pos->castlePerm <= 15);

    if (*fen != '-') {
        file = fen[0] - 'a';
        rank = fen[1] - '1';

        ASSERT(file >= FILE_A && file <= FILE_H);
        ASSERT(rank >= RANK_1 && rank <= RANK_8);

        pos->enPas = FR2SQ(file, rank);
    }

    pos->posKey = GeneratePosKey(pos);
    UpdateListMaterial(pos);

    GenerateAttackTable(pos);

    return 0;
}


void ResetBoard(S_BOARD *pos) {
    int index = 0;

    for (index = 0; index < BRD_SQ_NUM; ++index) {
        pos->pieces[index] = OFFBOARD;
    }

    for (index = 0; index < 64; ++index) {
        pos->pieces[SQ120(index)] = EMPTY;
    }

    for (index = 0; index < 2; ++index) {
        pos->bigPce[index] = 0;
        pos->majPce[index] = 0;
        pos->minPce[index] = 0;
        pos->PceTable.pawns[index] = 0ULL;
        pos->PceTable.knights[index] = 0Ull;
        pos->PceTable.bishops[index] = 0Ull;
        pos->PceTable.rooks[index] = 0Ull;
        pos->PceTable.queens[index] = 0Ull;
        pos->PceTable.piecesMap[index] = 0Ull;
        pos->PceTable.attackedSqs[index] = 0Ull;
        pos->material[index] = 0;
    }
    pos->PceTable.pawns[2] = 0ULL;
    pos->PceTable.knights[2] = 0Ull;
    pos->PceTable.bishops[2] = 0Ull;
    pos->PceTable.rooks[2] = 0Ull;
    pos->PceTable.queens[2] = 0Ull;
    pos->PceTable.piecesMap[2] = 0Ull;
    pos->PceTable.attackedSqs[2] = 0Ull;

    for (index = 0; index < 13; ++index) {
        pos->pceNum[index] = 0;
    }

    pos->KingSq[WHITE] = pos->KingSq[BLACK] = NO_SQ;

    pos->side = BOTH;
    pos->enPas = NO_SQ;
    pos->fiftyMove = 0;

    pos->ply = 0;
    pos->hisPly = 0;

    pos->castlePerm = 0;

    pos->posKey = 0Ull;
}


void PrintBoard(const S_BOARD *pos) {
    int sq, file, rank, piece;

    printf("\n===CHESS BOARD===\n\n");

    printf("Black Material: %d\n", pos->material[BLACK] / 100);
    for (rank = RANK_8; rank >= RANK_1; rank--) {
        printf("%d  ", rank + 1);
        for (file = FILE_A; file <= FILE_H; file++) {
            sq = FR2SQ(file, rank);
            piece = pos->pieces[sq];
            printf("%3c", PceChar[piece]);
        }
        printf("\n");
    }
    printf("\n   ");

    for (file = FILE_A; file <= FILE_H; file++) {
        printf("%3c", 'a' + file);
    }
    printf("\n");
    printf("White Material: %d\n\n", pos->material[WHITE] / 100);

    printf("Next Side: %c\n", SideChar[pos->side]);
    printf("En Passant: %d\n", pos->enPas);
    printf("Castle Perms: %c%c%c%c\n", 
            pos->castlePerm & WKCA ? 'K' : '-',
            pos->castlePerm & WQCA ? 'Q' : '-',
            pos->castlePerm & BKCA ? 'k' : '-',
            pos->castlePerm & BQCA ? 'q' : '-'
    );

    printf("Position Key: %llX\n", pos->posKey);
    printf("Poly Key: %llX\n", PolyKeysFromBoard(pos));
}

void MirrorBoard(S_BOARD *pos) {
    int tempPiecesArray[64];
    int tempSide = pos->side ^ 1;
    int SwapPiece[13] = { EMPTY, bP, bN, bB, bR, bQ, bK, wP, wN, wB, wR, wQ, wK };
    int tempCastePerm = 0;
    int tempEnPas = NO_SQ;

    int sq;
    int tp;

    if (pos->castlePerm & WKCA) {
        tempCastePerm |= BKCA;
    }
    if (pos->castlePerm & WQCA) {
        tempCastePerm |= BQCA;
    }

    if (pos->castlePerm & BKCA) {
        tempCastePerm |= WKCA;
    }
    if (pos->castlePerm & BQCA) {
        tempCastePerm |= WQCA;
    }

    if (pos->enPas != NO_SQ) {
        tempEnPas = SQ120(MIRROR64(SQ64(pos->enPas)));
    }

    for (sq = 0; sq < 64; sq++) {
        tempPiecesArray[sq] = pos->pieces[SQ120(MIRROR64(sq))];
    }

    ResetBoard(pos);

    for (sq = 0; sq < 64; sq++) {
        tp = SwapPiece[tempPiecesArray[sq]];
        pos->pieces[SQ120(sq)] = tp;
    }

    pos->side = tempSide;
    pos->castlePerm = tempCastePerm;
    pos->enPas = tempEnPas;

    pos->posKey = GeneratePosKey(pos);

    UpdateListMaterial(pos);
    GenerateAttackTable(pos);

    ASSERT(CheckBoard(pos));
}