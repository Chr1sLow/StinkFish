#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "defs.h"

// Generate random 64 bit number
#define RAND_64 ((U64)rand() | \
                 (U64)rand() << 15 | \
                 (U64)rand() << 30 | \
                 (U64)rand() << 45 | \
                 ((U64)rand() & 0xf) << 60)

int Sq120ToSq64[BRD_SQ_NUM];
int Sq64ToSq120[64];

U64 SetMask[64];
U64 ClearMask[64];

U64 PieceKeys[13][120];
U64 SideKey;
U64 CastleKeys[16];

int FilesBrd[BRD_SQ_NUM];
int RanksBrd[BRD_SQ_NUM];

U64 FileBBMask[8];
U64 RankBBMask[8];

U64 BlackPassedMask[64];
U64 WhitePassedMask[64];
U64 IsolatedMask[64];
U64 WhiteBackwardsMask[64];
U64 BlackBackwardsMask[64];

U64 PceAttackTable[13][64];
U64 Rays[8][64];


S_OPTIONS EngineOptions[1];


U64 PotentialBlockersMask[2][64];
U64 SlidingAttackTable[2][64][4096];
U64 MagicNumbers[2][64];
int MagicShift[2][64];


void InitEvalMasks() {
    int sq, tsq, rank, file;

    for (sq = 0; sq < 8; ++sq) {
        FileBBMask[sq] = 0ULL;
        RankBBMask[sq] = 0ULL;
    }

    for (rank = RANK_8; rank >= RANK_1; rank--) {
        for (file = FILE_A; file <= FILE_H; file++) {
            sq = rank * 8 + file;
            FileBBMask[file] |= (1ULL << sq);
            RankBBMask[rank] |= (1ULL << sq);
        }
    }


    for (sq = 0; sq < 64; ++sq) {
        IsolatedMask[sq] = 0ULL;
        BlackPassedMask[sq] = 0ULL;
        WhitePassedMask[sq] = 0ULL;
        WhiteBackwardsMask[sq] = 0ULL;
        BlackBackwardsMask[sq] = 0ULL;
    }

    for (sq = 0; sq < 64; ++sq) {
        tsq = sq + 8;

        while (tsq < 64) {
            WhitePassedMask[sq] |= (1ULL << tsq);
            tsq += 8;
        }

        tsq = sq - 8;
        while (tsq >= 0) {
            BlackPassedMask[sq] |= (1ULL << tsq);
            tsq -= 8;
        }

        // Left side
        if (FilesBrd[SQ120(sq)] > FILE_A) {
            IsolatedMask[sq] |= FileBBMask[FilesBrd[SQ120(sq)] - 1];

            tsq = sq + 7;
            if (tsq < 64) {
                BlackBackwardsMask[sq] |= (1ULL << tsq);
            }

            while (tsq < 64) {
                WhitePassedMask[sq] |= (1ULL << tsq);
                tsq += 8;
            }

            tsq = sq - 9;
            if (tsq >= 0) {
                WhiteBackwardsMask[sq] |= (1ULL << tsq);
            }
            
            while (tsq >= 0) {
                BlackPassedMask[sq] |= (1ULL << tsq);
                tsq -= 8;
            }
        }

        // Right side
        if (FilesBrd[SQ120(sq)] < FILE_H) {
            IsolatedMask[sq] |= FileBBMask[FilesBrd[SQ120(sq)] + 1];

            tsq = sq + 9;
            if (tsq < 64) {
                BlackBackwardsMask[sq] |= (1ULL << tsq);
            }
            
            while (tsq < 64) {
                WhitePassedMask[sq] |= (1ULL << tsq);
                tsq += 8;
            }

            tsq = sq - 7;
            if (tsq >= 0) {
                WhiteBackwardsMask[sq] |= (1ULL << tsq);
            }
            
            while (tsq >= 0) {
                BlackPassedMask[sq] |= (1ULL << tsq);
                tsq -= 8;
            }
        }
    }
}

void InitDirectionMask() {
    int dir = 0;
    int sq = 0;
    int t_sq = 0;

    for (dir = NORTH; dir <= SOUTHWEST; ++dir) {
        for (sq = 0; sq < 64; ++sq) {
            Rays[dir][sq] = 0Ull;
        }
    }

    // Do not hash edge squares as they are always going to be attacked when there are pieces or not on the edge
    for (sq = 0; sq < 64; ++sq) {
        // NORTH
        t_sq = sq + 8;
        while (t_sq < 64 && RanksBrd[SQ120(t_sq)] != RANK_8) {
            Rays[NORTH][sq] |= (1Ull << t_sq);
            t_sq += 8;
        }

        // South
        t_sq = sq - 8;
        while (t_sq >= 0 && RanksBrd[SQ120(t_sq)] != RANK_1) {
            Rays[SOUTH][sq] |= (1Ull << t_sq);
            t_sq -= 8;
        }

        // EAST
        if (FilesBrd[SQ120(sq)] != FILE_H) {
            t_sq = sq + 1;
            while (t_sq < 64 && FilesBrd[SQ120(t_sq)] > FilesBrd[SQ120(sq)] && FilesBrd[SQ120(t_sq)] < FILE_H) {
                Rays[EAST][sq] |= (1Ull << t_sq);
                t_sq++;
            }

            // NORTH-EAST
            // Do not let the file equal FILE A to prevent bits from wrapping around
            t_sq = sq + 9;
            while (t_sq < 64 && FilesBrd[SQ120(t_sq)] < FILE_H && RanksBrd[SQ120(t_sq)] != RANK_8 && FilesBrd[SQ120(t_sq)] != FILE_A) {
                Rays[NORTHEAST][sq] |= (1Ull << t_sq);
                t_sq += 9;
            }

            // SOUTH-EAST
            // Do not let the file equal FILE A to prevent bits from wrapping around
            t_sq = sq - 7;
            while (t_sq >= 0 && FilesBrd[SQ120(t_sq)] < FILE_H  && RanksBrd[SQ120(t_sq)] != RANK_1 && FilesBrd[SQ120(t_sq)] != FILE_A) {
                Rays[SOUTHEAST][sq] |= (1Ull << t_sq);
                t_sq -= 7;
            }
        }

        // WEST
        if (FilesBrd[SQ120(sq)] != FILE_A) {
            t_sq = sq - 1;
            while (t_sq >= 0 && FilesBrd[SQ120(t_sq)] < FilesBrd[SQ120(sq)] && FilesBrd[SQ120(t_sq)] > FILE_A) {
                Rays[WEST][sq] |= (1Ull << t_sq);
                t_sq--;
            }

            // NORTH-WEST
            // Do not let the file equal FILE H to prevent bits from wrapping around
            t_sq = sq + 7;
            while (t_sq < 64 && FilesBrd[SQ120(t_sq)] > FILE_A && RanksBrd[SQ120(t_sq)] != RANK_8 && FilesBrd[SQ120(t_sq)] != FILE_H) {
                Rays[NORTHWEST][sq] |= (1Ull << t_sq);
                t_sq += 7;
            }

            // SOUTH-WEST
            // Do not let the file equal FILE H to prevent bits from wrapping around
            t_sq = sq - 9;
            while (t_sq >= 0 && FilesBrd[SQ120(t_sq)] > FILE_A && RanksBrd[SQ120(t_sq)] != RANK_1 && FilesBrd[SQ120(t_sq)] != FILE_H) {
                Rays[SOUTHWEST][sq] |= (1Ull << t_sq);
                t_sq -= 9;
            }
        }
    }
}

void InitPawnMask(int const sq) {
    int t_sq = 0;
    // Left side
    if (FilesBrd[SQ120(sq)] > FILE_A) {
        t_sq = sq + 7;
        if (t_sq < 64) {
            PceAttackTable[wP][sq] |= (1Ull << t_sq); 
        }
        
        t_sq = sq - 9;
        if (t_sq >= 0) {
            PceAttackTable[bP][sq] |= (1Ull << t_sq); 
        }
    }

    // Right side
    if (FilesBrd[SQ120(sq)] < FILE_H) {
        t_sq = sq + 9;
        if (t_sq < 64) {
            PceAttackTable[wP][sq] |= (1Ull << t_sq); 
        }
        

        t_sq = sq - 7;
        if (t_sq >= 0) {
            PceAttackTable[bP][sq] |= (1Ull << t_sq); 
        }
    }
}

void InitNonSlideMask(int const sq) {
    int t_sq = 0;
    int sq120 = SQ120(sq);
    int index = 0;

    int KnightDir[8] = {-8, -19, -21, -12, 8, 19, 21, 12};
    int KingDir[8] = {-1, -10, 1, 10, -9, -11, 11, 9};

    for (index = 0; index < 8; ++index) {
        t_sq = sq120 + KnightDir[index];
        if (RanksBrd[t_sq] != OFFBOARD) {
            PceAttackTable[wN][sq] |= (1Ull << SQ64(t_sq));
            PceAttackTable[bN][sq] |= (1Ull << SQ64(t_sq));
        }

        t_sq = sq120 + KingDir[index];
        if (RanksBrd[t_sq] != OFFBOARD) {
            PceAttackTable[wK][sq] |= (1Ull << SQ64(t_sq));
            PceAttackTable[bK][sq] |= (1Ull << SQ64(t_sq));
        }
    }
}

void InitSlideMask(int const sq) {
    PceAttackTable[wB][sq] |= Rays[NORTHEAST][sq] | Rays[NORTHWEST][sq] | Rays[SOUTHEAST][sq] | Rays[SOUTHWEST][sq];
    PceAttackTable[bB][sq] |= Rays[NORTHEAST][sq] | Rays[NORTHWEST][sq] | Rays[SOUTHEAST][sq] | Rays[SOUTHWEST][sq];

    PceAttackTable[wR][sq] |= Rays[NORTH][sq] | Rays[SOUTH][sq] | Rays[EAST][sq] | Rays[WEST][sq];
    PceAttackTable[bR][sq] |= Rays[NORTH][sq] | Rays[SOUTH][sq] | Rays[EAST][sq] | Rays[WEST][sq];

    PceAttackTable[wQ][sq] |= PceAttackTable[wB][sq] | PceAttackTable[wR][sq];
    PceAttackTable[bQ][sq] |= PceAttackTable[bB][sq] | PceAttackTable[bR][sq];
}

void InitAttackMask() {
    int dir = NORTH;
    int pce = EMPTY;
    int sq = 0;
    int t_sq = 0;

    for (pce = EMPTY; pce < bK; ++pce) {
        for (sq = 0; sq < 64; ++sq) {
            PceAttackTable[pce][sq] = 0Ull;
        }
    }

    for (sq = 0; sq < 64; ++sq) {
        InitPawnMask(sq);
        InitNonSlideMask(sq);
        InitSlideMask(sq);
    }
}

void InitFilesRanksBrd() {
    int index = 0;
    int file = FILE_A;
    int rank = RANK_8;
    int sq = A1;
    int sq64 = 0;

    for (index = 0; index < BRD_SQ_NUM; ++index) {
        FilesBrd[index] = OFFBOARD;
        RanksBrd[index] = OFFBOARD;
    }

    for (rank = RANK_1; rank <= RANK_8; ++rank) {
        for (file = FILE_A; file <= FILE_H; ++file) {
            sq = FR2SQ(file, rank);
            FilesBrd[sq] = file;
            RanksBrd[sq] = rank;
        }
    }
}

void InitHashKeys() {
    int index = 0;
    int index_2 = 0;

    for (index = 0; index < 13; ++index) {
        for (index_2 = 0; index_2 < 120; ++index_2) {
            PieceKeys[index][index_2] = RAND_64;
        }
    }
    SideKey = RAND_64;
    for (index = 0; index < 16; ++index) {
        CastleKeys[index] = RAND_64;
    }
}

void InitBitMasks() {
    int index = 0;

    for (index = 0; index < 64; index++) {
        SetMask[index] = 0ULL;
        ClearMask[index] = 0ULL;
    }

    for (index = 0; index < 64; index++) {
        SetMask[index] |= (1ULL << index);
        ClearMask[index] = ~SetMask[index];
    }
}

// Convert 120 Sq board positions to 64 Sq board position
void InitSq120To64() {
    int index = 0;
    int file = FILE_A;
    int rank = RANK_1;
    int sq = A1;
    int sq64 = 0;

    for (index = 0; index < BRD_SQ_NUM; ++index) {
        Sq120ToSq64[index] = 65;
    }

    for (index = 0; index < 64; ++index) {
        Sq64ToSq120[index] = 120;
    }

    // Loop through each Sq
    for (rank = RANK_1; rank <= RANK_8; ++rank) {
        for (file = FILE_A; file <= FILE_H; ++file) {
            sq = FR2SQ(file, rank);
            Sq64ToSq120[sq64] = sq;
            Sq120ToSq64[sq] = sq64;
            sq64++;
        }
    }
}

U64 GenerateOccupancy(U64 mask, int index) {
    int numBits = CountBits(mask);
    int bit = 0;
    int sq = 0;
    U64 t_occupancy = 0Ull;

    for (bit = 0; bit < numBits; ++bit) {
        sq = PopBit(&mask);

        // Check if the square has a piece by checking if that bit in index is 1
        if ((index & (1Ull << bit)) != 0) {
            t_occupancy |= (1Ull << sq);
        }
    }

    return t_occupancy;
}

int DirectionBlockers(const int sq, const int dir, U64 occupancy) {
    U64 blockedSqs = 0Ull;
    U64 t_blockedSq = 0Ull;

    blockedSqs = Rays[dir][sq] & occupancy;
    if (blockedSqs) {
        if (dir == NORTH || dir == EAST || dir == NORTHEAST || dir == NORTHWEST) {
            // Find least significant bit
            blockedSqs &= -blockedSqs;
            return PopBit(&blockedSqs);
        } else {
            // Find most significant bit
            int shiftCount = 0;

            while (blockedSqs > 1) {
                blockedSqs = blockedSqs >> 1;
                shiftCount++;
            }
            return shiftCount;
        }
    }

    return NO_SQ;
}

U64 SlidingAttacks(const int sq, const int pce, U64 mask, U64 occupancy) {
    U64 finalMask = mask;
    int NBlocker = 0, SBlocker = 0, EBlocker = 0, WBlocker = 0, NEBlocker = 0, NWBlocker = 0, SEBlocker = 0, SWBlocker = 0;
    int file = FILE_A;
    int rank = RANK_1;
    int t_sq = 0;

    if (pce == ROOK) {
        NBlocker = DirectionBlockers(sq, NORTH, occupancy);
        EBlocker = DirectionBlockers(sq, EAST, occupancy);
        SBlocker = DirectionBlockers(sq, SOUTH, occupancy);
        WBlocker = DirectionBlockers(sq, WEST, occupancy);

        if (NBlocker != NO_SQ) {
            finalMask ^= Rays[NORTH][NBlocker];
        } else if (RanksBrd[SQ120(sq)] != RANK_8) {
            file = FilesBrd[SQ120(sq)];
            finalMask |= (1Ull << SQ64(FR2SQ(file, RANK_8)));
        }

        if (EBlocker != NO_SQ) {
            finalMask ^= Rays[EAST][EBlocker];
        } else if (FilesBrd[SQ120(sq)] != FILE_H) {
            rank = RanksBrd[SQ120(sq)];
            finalMask |= (1Ull << SQ64(FR2SQ(FILE_H, rank)));
        }

        if (SBlocker != NO_SQ) {
            finalMask ^= Rays[SOUTH][SBlocker];
        } else if (RanksBrd[SQ120(sq)] != RANK_1) {
            file = FilesBrd[SQ120(sq)];
            finalMask |= (1Ull << SQ64(FR2SQ(file, RANK_1)));
        }

        if (WBlocker != NO_SQ) {
            finalMask ^= Rays[WEST][WBlocker];
        } else if (FilesBrd[SQ120(sq)] != FILE_A) {
            rank = RanksBrd[SQ120(sq)];
            finalMask |= (1Ull << SQ64(FR2SQ(FILE_A, rank)));
        }
    }

    if (pce == BISHOP) {
        NEBlocker = DirectionBlockers(sq, NORTHEAST, occupancy);
        NWBlocker = DirectionBlockers(sq, NORTHWEST, occupancy);
        SEBlocker = DirectionBlockers(sq, SOUTHEAST, occupancy);
        SWBlocker = DirectionBlockers(sq, SOUTHWEST, occupancy);

        if (NEBlocker != NO_SQ) {
            finalMask ^= Rays[NORTHEAST][NEBlocker];
        } else {
            t_sq = sq + 9;
            while (t_sq < 64 && FilesBrd[SQ120(t_sq)] != FILE_A) {
                if (FilesBrd[SQ120(t_sq)] == FILE_H || RanksBrd[SQ120(t_sq)] == RANK_8) {
                    finalMask |= (1Ull << t_sq);
                    break;
                }
                t_sq += 9;
            }
        }

        if (NWBlocker != NO_SQ) {
            finalMask ^= Rays[NORTHWEST][NWBlocker];
        } else {
            t_sq = sq + 7;
            while (t_sq < 64 && FilesBrd[SQ120(t_sq)] != FILE_H) {
                if (FilesBrd[SQ120(t_sq)] == FILE_A || RanksBrd[SQ120(t_sq)] == RANK_8) {
                    finalMask |= (1Ull << t_sq);
                    break;
                }
                t_sq += 7;
            }
        }

        if (SEBlocker != NO_SQ) {
            finalMask ^= Rays[SOUTHEAST][SEBlocker];
        } else {
            t_sq = sq - 7;
            while (t_sq >= 0 && FilesBrd[SQ120(t_sq)] != FILE_A) {
                if (FilesBrd[SQ120(t_sq)] == FILE_H || RanksBrd[SQ120(t_sq)] == RANK_1) {
                    finalMask |= (1Ull << t_sq);
                    break;
                }
                t_sq -= 7;
            }
        }

        if (SWBlocker != NO_SQ) {
            finalMask ^= Rays[SOUTHWEST][SWBlocker];
        } else {
            t_sq = sq - 9;
            while (t_sq >= 0 && FilesBrd[SQ120(t_sq)] != FILE_H) {
                if (FilesBrd[SQ120(t_sq)] == FILE_A || RanksBrd[SQ120(t_sq)] == RANK_1) {
                    finalMask |= (1Ull << t_sq);
                    break;
                }
                t_sq -= 9;
            }
        }
    }
    
    return finalMask;
}

U64 GenerateMagicNum(const int sq, const int pce, const int numBits, U64* occupancies, U64* attacks) {
    int i = 0, index = 0, attempts = 0, occupancy = 0;
    U64 candidateNum = 0Ull;
    int numValid;
    int size = 1 << numBits;

    U64* t_table = malloc(size * sizeof(U64));

    for (attempts = 0; attempts < 1000000; ++attempts) {
        candidateNum = RAND_64 & RAND_64 & RAND_64;
        numValid = TRUE;
        memset(t_table, 0, size * sizeof(U64));
    
        for (i = 0; i < size; ++i) {
            index = (occupancies[i] * candidateNum) >> (64 - numBits);

            if (t_table[index] == 0) {
                t_table[index] = attacks[i];
            } else if (t_table[index] != attacks[i]) {
                numValid = FALSE;
                break;
            }
        }

        if (numValid == TRUE) {
            free(t_table);
            return candidateNum;
        }
    }

    free(t_table);
    return 0;
}


// Init Magic BitBoard
void InitMagicAttacks() {
    int i, index, pce, sq;
    U64 t_mask = 0Ull;
    U64 occupancy = 0Ull;
    int numBits;
    int size;

    for (sq = 0; sq < 64; ++sq) {
        PotentialBlockersMask[ROOK][sq] |= Rays[NORTH][sq] | Rays[SOUTH][sq] | Rays[EAST][sq] | Rays[WEST][sq];
        PotentialBlockersMask[BISHOP][sq] |= Rays[NORTHEAST][sq] | Rays[NORTHWEST][sq] | Rays[SOUTHEAST][sq] | Rays[SOUTHWEST][sq];
    }

    for (pce = ROOK; pce <= BISHOP; ++pce) {
        for (sq = 0; sq < 64; ++sq) {
            t_mask = PotentialBlockersMask[pce][sq];
            numBits = CountBits(t_mask);
            MagicShift[pce][sq] = 64 - numBits;
            size = 1 << numBits;

            U64* occupancy = malloc(size * sizeof(U64));
            U64* attack = malloc(size * sizeof(U64));

            for (index = 0; index < size; ++index) {
                occupancy[index] = GenerateOccupancy(t_mask, index);
                attack[index] = SlidingAttacks(sq, pce, PotentialBlockersMask[pce][sq], occupancy[index]);
            }
            
            // Generate magic number for that square
            MagicNumbers[pce][sq] = GenerateMagicNum(sq, pce, numBits, occupancy, attack);
            ASSERT(MagicNumbers[pce][sq] != 0);


            for (i = 0; i < size; ++i) {
                index = (occupancy[i] * MagicNumbers[pce][sq]) >> (64 - numBits);
                ASSERT(index >= 0 && index < 4096);        
                SlidingAttackTable[pce][sq][index] = attack[i];
            }

            free(occupancy);
            free(attack);
        }
    }
}

void AllInit() {
    InitSq120To64();
    InitBitMasks();
    InitHashKeys();
    InitFilesRanksBrd();
    InitEvalMasks();
    InitDirectionMask();
    InitAttackMask();
    InitMagicAttacks();
    InitMvvLva();
}