#include <stdio.h>
#include "defs.h"

static void CheckUp(S_SEARCHINFO *info) {
    if ((info->timeset == TRUE) && (GetTimeMs() > info->stoptime)) {
        info->stopped = TRUE;
    }

    ReadInput(info);
}

static void PickNextMove(int moveNum, S_MOVELIST *list) {
    S_MOVE temp;
    int index = 0;
    int bestScore = 0;
    int bestNum = moveNum;

    for (index = moveNum; index < list->count; ++index) {
        if (list->moves[index].score > bestScore) {
            bestScore = list->moves[index].score;
            bestNum = index;
        }
    }

    ASSERT(moveNum >= 0 && moveNum < list->count);
	ASSERT(bestNum >= 0 && bestNum < list->count);
	ASSERT(bestNum >= moveNum);

    temp = list->moves[moveNum];
    list->moves[moveNum] = list->moves[bestNum];
    list->moves[bestNum] = temp;
}

static int IsRepitition(const S_BOARD *pos) {
    int index = 0;

    for (index = pos->hisPly - pos->fiftyMove; index < pos->hisPly - 1; ++index) {
        ASSERT(index >= 0 && index < MAXGAMEMOVES);
        if (pos->posKey == pos->history[index].posKey) {
            return TRUE;
        }
    }

    return FALSE;
}

static int CheckOnePossibleMove(S_BOARD *pos) {
    S_MOVELIST list[1];
    GenerateAllMoves(pos, list);
    int moveNum = 0;
    int legal = 0;
    int tempMove = NOMOVE;
    int legalMove = NOMOVE;

    for (moveNum = 0; moveNum < list->count; ++moveNum) {
        if (!MakeMove(pos, list->moves[moveNum].move)) {
            continue;
        }
        legal++;
        tempMove = list->moves[moveNum].move;
        TakeMove(pos);
    }

    if (legal == 1) {
        legalMove = tempMove;
    }

    return legalMove;
}

static void ClearForSearch(S_BOARD *pos, S_SEARCHINFO *info) {
    int index = 0;
    int index2 = 0;

    for (index = 0; index < 13; ++index) {
        for (index2 = 0; index2 < BRD_SQ_NUM; ++index2) {
            pos->searchHistory[index][index2] = 0;
        }
    }
    
    for (index = 0; index < 2; ++index) {
        for (index2 = 0; index2 < MAXDEPTH; ++index2) {
            pos->searchKillers[index][index2] = 0;
        }
    }

    pos->HashTable->overWrite = 0;
    pos->HashTable->hit = 0;
    pos->HashTable->cut = 0;

    pos->ply = 0;

    info->stopped = 0;
    info->nodes = 0;
    
    info->fh = 0;
    info->fhf = 0;
}

static int Quiescence(int alpha, int beta, S_BOARD *pos, S_SEARCHINFO *info) {
    ASSERT(CheckBoard(pos));
    ASSERT(beta > alpha);

    if ((info->nodes & 2047) == 0) {
        CheckUp(info);
    }
    
    info->nodes++;

    if (IsRepitition(pos) || pos->fiftyMove >= 100) {
        return 0;
    }

    if (pos->ply > MAXDEPTH - 1) {
        return (EvalPosition(pos));
    }

    int score = EvalPosition(pos);

    if (score >= beta) {
        return beta;
    }

    if (score > alpha) {
        alpha = score;
    }

    S_MOVELIST list[1];
    GenerateAllCaps(pos, list);

    int moveNum = 0;
    int legal = 0;
    int oldAlpha = alpha;
    int bestMove = NOMOVE;
    score = -INFINITE;

    for (moveNum = 0; moveNum < list->count; ++moveNum) {
        PickNextMove(moveNum, list);
        if (!MakeMove(pos, list->moves[moveNum].move)) {
            continue;
        }

        legal++;

        score = -Quiescence(-beta, -alpha, pos, info);
        TakeMove(pos);

        if (info->stopped == TRUE) {
            return 0;
        }

        if (score > alpha) {
            if (score >= beta) {
                if (legal == 1) {
                    info->fhf++;
                }
                info->fh++;

                return beta;
            }
            alpha = score;
            bestMove = list->moves[moveNum].move;
        }
    }

    // if (alpha != oldAlpha) {
    //     StorePvMove(pos, bestMove);
    // }

    ASSERT(alpha >= oldAlpha);
    
    return alpha;
}

static int AlphaBeta(int alpha, int beta, int depth, S_BOARD *pos, S_SEARCHINFO *info, int DoNull) {
    ASSERT(CheckBoard(pos));
    ASSERT(beta > alpha);
    ASSERT(depth >= 0);

    if (depth <= 0) {
        return Quiescence(alpha, beta, pos, info);
        // return EvalPosition(pos);
    }

    if ((info->nodes & 2047) == 0) {
        CheckUp(info);
    }

    info->nodes++;

    // Stalemate by reptition or fifty-move rule
    if((IsRepitition(pos) || pos->fiftyMove >= 100) && pos->ply) {
        return 0;
    }

    // Max depth reached
    if (pos->ply > MAXDEPTH - 1) {
        return EvalPosition(pos);
    }

    int InCheck = SqAttacked(pos, pos->KingSq[pos->side], pos->side ^ 1);
    if (InCheck == TRUE) {
        depth++;
    }

    int score = -INFINITE;
    int PvMove = NOMOVE;

    if (ProbeHashTable(pos, &PvMove, &score, alpha, beta, depth) == TRUE) {
        pos->HashTable->cut++;
        return score;
    }

    if (DoNull && !InCheck && pos->ply && (pos->bigPce[pos->side] > 0) && depth >= 4) {
        MakeNullMove(pos);
        score = -AlphaBeta(-beta, -beta + 1, depth - 4, pos, info, FALSE);
        TakeNullMove(pos);

        if (info->stopped) {
            return 0;
        }

        if (score >= beta && abs(score) < MATE) {
            info->nullCut++;
            return beta;
        }
    }


    S_MOVELIST list[1];
    GenerateAllMoves(pos, list);

    int moveNum = 0;
    int legal = 0;
    int oldAlpha = alpha;
    int bestMove = NOMOVE;
    int bestScore = -INFINITE;
    score = -INFINITE;

    if (PvMove != NOMOVE) {
        for (moveNum = 0; moveNum < list->count; ++moveNum) {
            if (list->moves[moveNum].move == PvMove) {
                list->moves[moveNum].score = 2000000;
                break;
            }
        }
    }

    for (moveNum = 0; moveNum < list->count; ++moveNum) {
        PickNextMove(moveNum, list);
        if (!MakeMove(pos, list->moves[moveNum].move)) {
            continue;
        }

        legal++;

        score = -AlphaBeta(-beta, -alpha, depth - 1, pos, info, TRUE);
        TakeMove(pos);

        if (info->stopped == TRUE) {
            return 0;
        }

        if(score > bestScore) {
			bestScore = score;
			bestMove = list->moves[moveNum].move;
			if(score > alpha) {
				if(score >= beta) {
					if(legal == 1) {
						info->fhf++;
					}
					info->fh++;

					if (!(list->moves[moveNum].move & MFLAGCAP)) {
						pos->searchKillers[1][pos->ply] = pos->searchKillers[0][pos->ply];
						pos->searchKillers[0][pos->ply] = list->moves[moveNum].move;
					}

					StoreHashEntry(pos, bestMove, beta, depth, HFBETA);

					return beta;
				}
				alpha = score;

				if(!(list->moves[moveNum].move & MFLAGCAP)) {
					pos->searchHistory[pos->pieces[FROMSQ(bestMove)]][TOSQ(bestMove)] += depth;
				}
			}
		}
    }

    if (legal == 0) {
        if (InCheck) {
            return -INFINITE + pos->ply;
        } else {
            return 0;
        }
    }

    ASSERT(alpha >= oldAlpha);

    if (oldAlpha != alpha) {
        StoreHashEntry(pos, bestMove, bestScore, depth, HFEXACT);
    } else {
        StoreHashEntry(pos, bestMove, alpha, depth, HFALPHA);
    }

    return alpha;
}

void SearchPosition(S_BOARD *pos, S_SEARCHINFO *info) {
    int bestMove = NOMOVE;
    int bestScore = -INFINITE;
    int currentDepth = 0;
    int pvMoves = 0;
    int pvNum = 0;
    ClearForSearch(pos, info);

    bestMove = CheckOnePossibleMove(pos);

    if (EngineOptions->UseBook == TRUE) {
        bestMove = GetBookMove(pos);
    }

    // Iterative deepening
    if (bestMove == NOMOVE) {
        for (currentDepth = 1; currentDepth <= info->depth; ++currentDepth) {
            bestScore = AlphaBeta(-INFINITE, INFINITE, currentDepth, pos, info, TRUE);
            
            if (info->stopped == TRUE) {
                break;
            }

            pvMoves = GetPvLine(currentDepth, pos);
            bestMove = pos->PvArray[0];

            if (info->GAME_MODE == UCIMODE) {
				printf("info score cp %d depth %d nodes %ld time %d ",
					bestScore, currentDepth, info->nodes, GetTimeMs() - info->starttime);
			} else if(info->GAME_MODE == XBOARDMODE && info->POST_THINKING == TRUE) {
				printf("%d %d %d %ld ",
					currentDepth,bestScore,(GetTimeMs() - info->starttime) / 10, info->nodes);
			} else if(info->POST_THINKING == TRUE) {
				printf("score:%d depth:%d nodes:%ld time:%d(ms) ",
					bestScore,currentDepth,info->nodes,GetTimeMs()-info->starttime);
			}

			if(info->GAME_MODE == UCIMODE || info->POST_THINKING == TRUE) {
				pvMoves = GetPvLine(currentDepth, pos);
				if(!info->GAME_MODE == XBOARDMODE) {
					printf("pv");
				}
				for(pvNum = 0; pvNum < pvMoves; ++pvNum) {
					printf(" %s",PrMove(pos->PvArray[pvNum]));
				}
				printf("\n");
			}

            // printf("Hits:%d Overwrite:%d NewWrite:%d Cut:%d\nOrdering %.2f NullCut:%d\n", pos->HashTable->hit, pos->HashTable->overWrite, pos->HashTable->newWrite, pos->HashTable->cut, (info->fhf/info->fh)*100, info->nullCut);
        }
    }
    

    if (info->GAME_MODE == UCIMODE) {
		printf("bestmove %s\n", PrMove(bestMove));
	} else if (info->GAME_MODE == XBOARDMODE) {
		printf("move %s\n", PrMove(bestMove));
		MakeMove(pos, bestMove);
	} else {
		printf("\n\n***!! Vice makes move %s !!***\n\n",PrMove(bestMove));
		MakeMove(pos, bestMove);
		PrintBoard(pos);
	}
}
