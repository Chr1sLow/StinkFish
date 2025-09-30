#include <stdio.h>
#include "defs.h"

const int HashSize = 0x100000 * 64;

int GetPvLine(const int depth, S_BOARD *pos) {
    ASSERT(depth >= 1 && depth < MAXDEPTH);

    int move = ProbePvMove(pos);
    int count = 0;

    while (move != NOMOVE && count < depth) {
        ASSERT(count < MAXDEPTH);

        if (MoveExists(pos, move)) {
            MakeMove(pos, move);
            pos->PvArray[count++] = move;
        } else {
            break;
        }
        move = ProbePvMove(pos);
    }
    while (pos->ply > 0) {
        TakeMove(pos);
    }

    return count;
}

void ClearHashTable(S_HASHTABLE *table) {
    S_HASHENTRY *pvEntry;

    for (pvEntry = table->pTable; pvEntry < table->pTable + table->numEntries; pvEntry++) {
        pvEntry->posKey = 0ULL;
        pvEntry->move = NOMOVE;
        pvEntry->depth = 0;
        pvEntry->flags = 0;
        pvEntry->score = 0;
    }

    table->newWrite = 0;
}

void InitHashTable(S_HASHTABLE *table) {
    table->numEntries = HashSize / sizeof(S_HASHENTRY);
    table->numEntries -= 2;
    if (table->pTable != NULL) {
        free(table->pTable);
    }
    table->pTable = (S_HASHENTRY *) malloc(table->numEntries * sizeof(S_HASHENTRY));
    ClearHashTable(table);
    printf("PvTable init complete with %d entries\n", table->numEntries);
}

void StoreHashEntry(S_BOARD *pos, const int move, int score, const int depth, const int flags) {
    int index = pos->posKey % pos->HashTable->numEntries;
    ASSERT(index >= 0 && index <= pos->HashTable->numEntries - 1);

    if (pos->HashTable->pTable[index].posKey == 0) {
        pos->HashTable->newWrite++;
    } else {
        pos->HashTable->overWrite++;
    }

    // Reset score to Infinite
    if (score > MATE) {
        score += pos->ply;
    } else if (score < -MATE) {
        score -= pos->ply;
    }

    pos->HashTable->pTable[index].move = move;
    pos->HashTable->pTable[index].posKey = pos->posKey;
    pos->HashTable->pTable[index].flags = flags;
	pos->HashTable->pTable[index].score = score;
	pos->HashTable->pTable[index].depth = depth;
}

int ProbePvMove(const S_BOARD *pos) {
    int index = pos->posKey % pos->HashTable->numEntries;
    ASSERT(index >= 0 && index <= pos->HashTable->numEntries - 1);

    if (pos->HashTable->pTable[index].posKey == pos->posKey) {
        return pos->HashTable->pTable[index].move;
    }

    return NOMOVE;
}

int ProbeHashTable(S_BOARD *pos, int *move, int *score, int alpha, int beta, int depth) {
    int index = pos->posKey % pos->HashTable->numEntries;
    ASSERT(index >= 0 && index <= pos->HashTable->numEntries - 1);
    ASSERT(depth >= 1 && depth < MAXDEPTH);
    ASSERT(alpha < beta);
    ASSERT(alpha >= -INFINITE && alpha <= INFINITE);
    ASSERT(beta >= -INFINITE && beta <= INFINITE);
    ASSERT(pos->ply >= 0 && pos->ply < MAXDEPTH);

    if (pos->HashTable->pTable[index].posKey == pos->posKey) {
        *move = pos->HashTable->pTable[index].move;
        if (pos->HashTable->pTable[index].depth >= depth) {
            pos->HashTable->hit++;

            ASSERT(pos->HashTable->pTable[index].depth >= 1 && pos->HashTable->pTable[index].depth < MAXDEPTH);
            ASSERT(pos->HashTable->pTable[index].flags >= HFALPHA && pos->HashTable->pTable[index].flags <= HFEXACT);

            *score = pos->HashTable->pTable[index].score;

            // Denormalize mate scores from TT
            if (*score > MATE) {
                *score -= pos->ply;
            } else if (*score < -MATE) {
                *score += pos->ply;
            }

            ASSERT(*score >= -INFINITE && *score <= INFINITE);

            switch (pos->HashTable->pTable[index].flags) {
                case HFALPHA:
                    if(*score <= alpha) {
                        *score = alpha;
                        return TRUE;
                    }
                    break;
                case HFBETA:
                    if(*score >= beta) {
                        *score = beta;
                        return TRUE;
                    }
                    break;
                case HFEXACT:
                    return TRUE;
                    break;
                default: ASSERT(FALSE); break;
            }
        }
    }

    return FALSE;
}