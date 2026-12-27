#ifndef DEFS_H
#define DEFS_H

#include <stdlib.h>

// #define DEBUG

#ifndef DEBUG
#define ASSERT(n)
#else
#define ASSERT(n)  \
if(!(n)) {  \
    printf("%s - FAILED\n", #n);  \
    printf("On %s ", __DATE__);  \
    printf("At %s ", __TIME__);  \
    printf("In File %s ", __FILE__);  \
    printf("At Line %d\n", __LINE__);  \
    exit(1);  \
}
#endif

typedef unsigned long long U64;

#define NAME "StinkFish"
#define BRD_SQ_NUM 120

#define MAXGAMEMOVES 2048
#define MAXPOSITIONMOVES 256
#define MAXDEPTH 64
#define ENDGAME_MAT (1 * PieceVal[wR] + 2 * PieceVal[wN] + 2 * PieceVal[wP] + PieceVal[wK])

#define START_FEN "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"

#define INFINITE 30000
#define MATE (INFINITE - MAXDEPTH)

enum { EMPTY, wP, wN, wB, wR, wQ, wK, bP, bN, bB, bR, bQ, bK };
enum { ROOK, BISHOP };
enum { FILE_A, FILE_B, FILE_C, FILE_D, FILE_E, FILE_F, FILE_G, FILE_H, FILE_NONE };
enum { RANK_1, RANK_2, RANK_3, RANK_4, RANK_5, RANK_6, RANK_7, RANK_8, RANK_NONE };

enum { WHITE, BLACK, BOTH };  // Piece color

enum { UCIMODE, XBOARDMODE, CONSOLEMODE };

enum { HFNONE, HFALPHA, HFBETA, HFEXACT };

enum { NORTH, SOUTH, EAST, WEST, NORTHEAST, NORTHWEST, SOUTHEAST, SOUTHWEST };  // Directions for sliding pieces

enum {
    A1 = 21, B1, C1, D1, E1, F1, G1, H1,
    A2 = 31, B2, C2, D2, E2, F2, G2, H2,
    A3 = 41, B3, C3, D3, E3, F3, G3, H3,
    A4 = 51, B4, C4, D4, E4, F4, G4, H4,
    A5 = 61, B5, C5, D5, E5, F5, G5, H5,
    A6 = 71, B6, C6, D6, E6, F6, G6, H6,
    A7 = 81, B7, C7, D7, E7, F7, G7, H7,
    A8 = 91, B8, C8, D8, E8, F8, G8, H8, NO_SQ, OFFBOARD
};  // Board

enum { FALSE, TRUE };

enum { WKCA = 1, WQCA = 2, BKCA = 4, BQCA = 8 };  // Castling


typedef struct {
    int move;
    int score;      // Priority of searching that move
} S_MOVE;


typedef struct {
    S_MOVE moves[MAXPOSITIONMOVES];
    int count;
 } S_MOVELIST;


typedef struct {
    U64 posKey;
    int move;
    int score;
    int depth;
    int flags;
} S_HASHENTRY;


typedef struct {
    S_HASHENTRY *pTable;
    int numEntries;
    int newWrite;       // Number ot new entries added
	int overWrite;      // Number of overwritten entries
	int hit;            // Number of successful lookups
	int cut;
} S_HASHTABLE;


typedef struct {
    int move;           // Move that was made
    int castlePerm;     // Castle permission before move was made    
    int enPas;          // En-passant permission before move was made
    int fiftyMove;      // Fifty move rule before move was made
    U64 attackedSqs[3]; // Attack table before move was made
    U64 posKey;         // Position key before move was made
} S_UNDO;


typedef struct {
    U64 pawns[3];                       // Store pawns on 64 bit-map
    U64 knights[3];                     // Store knights on 64 bit-map
    U64 bishops[3];                     // Store bisthops on 64 bit-map
    U64 rooks[3];                       // Store rooks on 64 bit-map
    U64 queens[3];                      // Store queens on 64 bit-map
    U64 piecesMap[3];                   // Store all pieces on 64 bit-map
    U64 attackedSqs[3];                 // Store all attacked squares on 64 bit-map
} S_PCETABLE;

typedef struct {
    int pieces[BRD_SQ_NUM];             // Board represenation
    S_PCETABLE PceTable;
    int KingSq[2];                      // Keep track of square kings are in. Only White and Black. Not Both
    int side;                           // Keep track of which side to move next
    int enPas;                          // Keep track of en-passant square if exists (SQ120)
    int fiftyMove;                      // Fifty move rule counter
    int ply;                            // Store half-moves for the current search
    int hisPly;                         // History half-moves have been played throughout the game
    int castlePerm;                     // Check if castling is possible
    U64 posKey;                         // Unique key generated for each position
    int pceNum[13];                     // Number of pieces on board for each piece type
    int bigPce[2];                      // Non-pawns
    int majPce[2];                      // Queens and Rooks
    int minPce[2];                      // Bishops and Knights
    int material[2];                    // Material count
    S_UNDO history[MAXGAMEMOVES];       // History of moves
    int pList[13][10];                  // Piece list of which square each piece of that type is
    S_HASHTABLE HashTable[1];           // Store Pv moves into hashmap
    int PvArray[MAXDEPTH];
    int searchHistory[13][BRD_SQ_NUM];  // If move improves on alpha, that piece type will increment by 1 (non-captues)
    int searchKillers[2][MAXDEPTH];     // Stores two moves that caused beta cutoff (non-captures)
} S_BOARD;


typedef struct {
    int starttime;
    int stoptime;
    int depth;
    int depthset;
    int timeset;
    int movestogo;
    int infinite;
    long nodes;
    int quit;
    int stopped;
    float fh;       // Fail High
    float fhf;      // Fail High First
    int nullCut;
    int GAME_MODE;
	int POST_THINKING;
} S_SEARCHINFO;


typedef struct {
    int UseBook;
} S_OPTIONS;

// Moves

#define FROMSQ(m) (m & 0x7F)
#define TOSQ(m) ((m >> 7) & 0x7F)
#define CAPTURED(m) ((m >> 14) & 0xF)
#define PROMOTED(m) ((m >> 20) & 0xF)
#define MFLAGEP 0x40000             // En-Passant bit
#define MFLAGPS 0x80000             // Pawn start bit
#define MFLAGCA 0x1000000           // Castle bit
#define MFLAGCAP 0x7C000            // Captured piece bit
#define MFLAGPROM 0xF00000          // Promoted bit
#define NOMOVE 0

// Macros

#define FR2SQ(f, r) ((21 + (f)) + ((r) * 10))  // Convert file and rank into SQ120 number
#define SQ64(sq120) Sq120ToSq64[sq120]
#define SQ120(sq64) Sq64ToSq120[sq64]
#define POP(b) PopBit(b)
#define CNT(b) CountBits(b)
#define CLRBIT(bb, sq) (bb &= ClearMask[sq])   // Clear bit on board on specific square
#define SETBIT(bb, sq) (bb |= SetMask[sq])     // Set a bit on board on specific square
#define IsBQ(p) (PieceBishopQueen[p])
#define IsRQ(p) (PieceRookQueen[p])
#define IsKn(p) (PieceKnight[p])
#define IsKi(p) (PieceKing[p])
#define MIRROR64(sq) (Mirror[sq])
#define MIDGAME(pos) ((pos->hisPly > 15) && (pos->material[pos->side ^ 1] > ENDGAME_MAT))

// Globals

extern int Sq120ToSq64[BRD_SQ_NUM];
extern int Sq64ToSq120[64];
extern U64 SetMask[64];
extern U64 ClearMask[64];
extern U64 PieceKeys[13][120];
extern U64 SideKey;
extern U64 CastleKeys[16];
extern char PceChar[];
extern char SideChar[];
extern char RankChar[];
extern char FileChar[];
extern int PieceBig[13];
extern int PieceMaj[13];
extern int PieceMin[13];
extern int PieceVal[13];
extern int PieceCol[13];
extern int PiecePawn[13];
extern int FilesBrd[BRD_SQ_NUM];
extern int RanksBrd[BRD_SQ_NUM];
extern int PieceKnight[13];
extern int PieceKing[13];
extern int PieceRookQueen[13];
extern int PieceBishopQueen[13];
extern int PieceSlides[13];
extern int AttackWeight[13];
extern U64 FileBBMask[8];
extern U64 RankBBMask[8];
extern U64 BlackPassedMask[64];
extern U64 WhitePassedMask[64];
extern U64 IsolatedMask[64];
extern U64 WhiteBackwardsMask[64];
extern U64 BlackBackwardsMask[64];
extern U64 PceAttackTable[13][64];
extern U64 Rays[8][64];
extern U64 PotentialBlockersMask[2][64];
extern U64 SlidingAttackTable[2][64][4096];
extern U64 MagicNumbers[2][64];
extern int MagicShift[2][64];
extern int Mirror[64];
extern const int PawnTable[64];
extern const int KnightTable[64];
extern const int BishopTable[64];
extern const int RookTable[64];
extern const int KingE[64];
extern const int KingO[64];
extern S_OPTIONS EngineOptions[1];

// Functions

// main.c
extern void AllInit();

// bitboard.c
extern void PrintBitBoard(U64 bb);
extern int PopBit(U64 *bb);
extern int CountBits(U64 b);

// hashkeys.c
extern U64 GeneratePosKey(const S_BOARD *pos);

// board.c
extern void ResetBoard(S_BOARD *pos);
extern int ParseFen(char *fen, S_BOARD *pos);
extern void PrintBoard(const S_BOARD *pos);
extern void UpdateListMaterial(S_BOARD *pos);
extern int CheckBoard(const S_BOARD *pos);
extern void MirrorBoard(S_BOARD *pos);

// attack.c
extern int SqAttacked(const S_BOARD *pos, const int sq, const int side);        // Check is sq is attacked by specified side
extern int SqAttackedScore(const S_BOARD *pos, const int sq, const int side);   // Check what pieces are attacking that square by specified side
extern void GenerateAttackTable(S_BOARD *pos);
extern void HashSlide(S_BOARD *pos, const int pce);
extern void HashNonSlide(S_BOARD *pos, const int pce);

// io.c
extern char *PrSq(const int sq);
extern char *PrMove(const int move);
extern void PrintMoveList(const S_MOVELIST *list);
extern int ParseMove(char *ptrChar, S_BOARD *pos);

// validate.c
extern int SqOnBoard(const int sq);
extern int SideValid(const int side);
extern int FileRankValid(const int fr);
extern int PieceValidEmpty(const int pce);
extern int PieceValid(const int pce);

// movegen.c
extern void GenerateAllMoves(const S_BOARD *pos, S_MOVELIST *list);
extern void GenerateAllCaps(const S_BOARD *pos, S_MOVELIST *list);
extern int MoveExists(S_BOARD *pos, const int move);
extern void InitMvvLva();

// makemove.c
extern int MakeMove(S_BOARD *pos, int move);
extern void TakeMove(S_BOARD *pos);
extern void MakeNullMove(S_BOARD *pos);
extern void TakeNullMove(S_BOARD *pos);

// perft.c
void PerftTest(int depth, S_BOARD *pos);

// search.c
extern void SearchPosition(S_BOARD *pos, S_SEARCHINFO *info);

// misc.c
extern int GetTimeMs();
extern void ReadInput(S_SEARCHINFO *info);

// pvtable.c
extern void ClearHashTable(S_HASHTABLE *table);
extern void InitHashTable(S_HASHTABLE *table);
extern void StoreHashEntry(S_BOARD *pos, const int move, const int score, const int depth, const int flags);
extern int ProbePvMove(const S_BOARD *pos);
extern int GetPvLine(const int depth, S_BOARD *pos);
extern int ProbeHashTable(S_BOARD *pos, int *move, int *score, int alpha, int beta, int depth);

// evaluate.c
extern int EvalPosition(const S_BOARD *pos);

// xboard.c
extern void XBoard_Loop(S_BOARD *pos, S_SEARCHINFO *info);
extern void Console_Loop(S_BOARD *pos, S_SEARCHINFO *info);

// uci.c
extern void UCI_Loop(S_BOARD *pos, S_SEARCHINFO *info);

// complexity.c
extern int ComplexPos(S_BOARD *pos);

// polybooks.c
extern U64 PolyKeysFromBoard(const S_BOARD *pos);
extern int PolyMoveToInternalMove(S_BOARD *pos, unsigned short polyMove);
extern void InitPolyBook();
extern void CleanPolyBook();
extern int GetBookMove(S_BOARD *pos);

#endif