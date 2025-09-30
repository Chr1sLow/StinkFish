#include <stdio.h>
#include "defs.h"

int CountLegalMoves(S_BOARD *pos, S_MOVELIST *list) {
    int moveNum = 0;
    int move = NOMOVE;
    int legalMoves = 0;

    for (moveNum = 0; moveNum < list->count; ++moveNum) {
        if (!MakeMove(pos, list->moves[moveNum].move)) {
            continue;
        }
        legalMoves++;
        TakeMove(pos);
    }

    return legalMoves;
}

int CountChecks(S_BOARD *pos, S_MOVELIST *list) {
    int moveNum = 0;
    int move = NOMOVE;
    int numChecks = 0;

    for (moveNum = 0; moveNum < list->count; ++moveNum) {
        if (!MakeMove(pos, list->moves[moveNum].move)) {
            continue;
        }

        if (SqAttacked(pos, pos->KingSq[pos->side ^ 1], pos->side)) {
            numChecks++;
        }
        TakeMove(pos);
    }

    return numChecks;
}

int Mobility(S_BOARD *pos, S_MOVELIST *list) {
    int moveNum = 0;
    int move = NOMOVE;
    int pce = EMPTY;
    int mobilityScore = 0;

    for (moveNum = 0; moveNum < list->count; ++moveNum) {
        pce = pos->pieces[FROMSQ(list->moves[moveNum].move)];
        ASSERT(pce != EMPTY);

        if (!MakeMove(pos, list->moves[moveNum].move)) {
            continue;
        }

        if (!SqAttacked(pos, TOSQ(list->moves[moveNum].move), pos->side)) {
            mobilityScore++;
        }
        TakeMove(pos);
    }

    return mobilityScore;
}

int AttackersNearKing(S_BOARD *pos, int radius) {
    ASSERT(radius <= 2);

    int sq = NO_SQ;
    int rank = RANK_1;
    int file = FILE_A;
    int startFile = FilesBrd[pos->KingSq[pos->side] - radius];
    int startRank = RanksBrd[pos->KingSq[pos->side] - (radius * 10)];
    int endFile = FilesBrd[pos->KingSq[pos->side] + radius];
    int endRank = RanksBrd[pos->KingSq[pos->side] + (radius * 10)];
    int score = 0;

    if (startFile == OFFBOARD) {
        startFile = FILE_A;
    }

    if (startRank == OFFBOARD) {
        startRank = RANK_1;
    }

    if (endFile == OFFBOARD) {
        endFile = FILE_H;
    }
    
    if (endRank == OFFBOARD) {
        endRank = RANK_8;
    }

    for (rank = startRank; rank <= endRank; ++rank) {
        for (file = startFile; file <= endFile; ++file) {
            sq = FR2SQ(file, rank);
            ASSERT(SqOnBoard(sq));
            if (SqAttacked(pos, sq, pos->side ^ 1)) {
                score += SqAttackedScore(pos, sq, pos->side ^ 1);
            }
        }
    }

    return score;
}

int ComplexPos(S_BOARD *pos) {
    int complexityScore = 0;
    int moveNum = 0;
    int move = NOMOVE;

    S_MOVELIST list[2];
    GenerateAllMoves(pos, &list[0]);
    GenerateAllCaps(pos, &list[1]);
    
    int legalMoves = CountLegalMoves(pos, &list[0]);
    int legalCaptures = CountLegalMoves(pos, &list[1]);
    int numChecks = CountChecks(pos, &list[0]);
    int mobilityScore = Mobility(pos,&list[0]);
    int attackersNearKing = AttackersNearKing(pos, 2);
    printf("Legal Moves: %d\nLegal Captures: %d\nLegal Checks: %d\nMobility Score: %d\nAttackers Near King: %d\n", legalMoves, legalCaptures, numChecks, mobilityScore, attackersNearKing);

    // Legal moves
    if (legalMoves > 35) {
        complexityScore += 25;
    }

    // Captures available
    if (legalCaptures > 8) {
        complexityScore += 20;
    }

    // Checks available
    if (numChecks >= 3) {
        complexityScore += 15;
    }

    // Check mobility
    if (mobilityScore > 45) {
        complexityScore += 10;
    }

    // Check attackers near king
    if (attackersNearKing >= 1200) {
        complexityScore += 15;
    }

    if (complexityScore >= 55) {
        return TRUE;
    } else {
        return FALSE;
    }
}