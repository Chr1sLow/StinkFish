#include <stdio.h>
#include <string.h>
#include "defs.h"

#define INPUTBUFFER 400 * 6

static void TimeAllocation(S_SEARCHINFO *info, S_BOARD *pos, int *time) {
    if (MIDGAME(pos)) {
        (*time) *= 1.3;
    }
    
    if (ComplexPos(pos)) {
        (*time) *= 1.5; 
    }
}

void ParseGo(char *line, S_SEARCHINFO *info, S_BOARD *pos) {
    int depth = -1;
    int movestogo = 30;
    int movetime = -1;
    int time = -1;
    int inc = 0;
    char *ptrChar = NULL;
    info->timeset = FALSE;

    // "go infinite" needs no handling: with no time or depth given, we search until "stop".

    if ((ptrChar = strstr(line, "binc")) && pos->side == BLACK) {
        inc = atoi(ptrChar + 5);
    }

    if ((ptrChar = strstr(line, "winc")) && pos->side == WHITE) {
        inc = atoi(ptrChar + 5);
    }

    if ((ptrChar = strstr(line, "wtime")) && pos->side == WHITE) {
        time = atoi(ptrChar + 6);
    }

    if ((ptrChar = strstr(line, "btime")) && pos->side == BLACK) {
        time = atoi(ptrChar + 6);
    }

    if (ptrChar = strstr(line, "movestogo")) {
        movestogo = atoi(ptrChar + 10);
    }

    if (ptrChar = strstr(line, "movetime")) {
        movetime = atoi(ptrChar + 9);
    }

    if (ptrChar = strstr(line, "depth")) {
        depth = atoi(ptrChar + 6);
    }

    if (movetime != -1) {
        time = movetime;
        movestogo = 1;
    }

    info->starttime = GetTimeMs();
    info->depth = depth;

    if (time != -1) {
        info->timeset = TRUE;
        time /= movestogo;
        time -= 50;
        if (movetime == -1) {
            TimeAllocation(info, pos, &time);
        }
        info->stoptime = info->starttime + time + inc;
    }

    // Depth was not set
    if (depth == -1) {
        info->depth = MAXDEPTH;
    }

    printf("time: %d start: %d stop %d depth %d timeset: %d\n", time, info->starttime, info->stoptime, info->depth, info->timeset);
    SearchPosition(pos, info);
}

void ParsePosition(char *lineIn, S_BOARD *pos) {
    lineIn += 9;
    char *ptrChar = lineIn;

    if (!strncmp(lineIn, "startpos", 8)) {
        ParseFen(START_FEN, pos);
    } else {
        ptrChar = strstr(lineIn, "fen");

        if (ptrChar == NULL) {
            ParseFen(START_FEN, pos);
        } else {
            ptrChar += 4;
            ParseFen(ptrChar, pos);
        }
    }

    ptrChar = strstr(lineIn, "moves");
    int move = 0;

    if (ptrChar != NULL) {
        ptrChar += 6;

        while (*ptrChar) {
            move = ParseMove(ptrChar, pos);
            if (move == NOMOVE) {
                break;
            }
            MakeMove(pos, move);
            pos->ply = 0;
            while ((*ptrChar) && (*ptrChar != ' ')) {
                ptrChar++;
            }
            ptrChar++;
        }
    }

    PrintBoard(pos);
}

void UCI_Loop(S_BOARD *pos, S_SEARCHINFO *info) {
    info->GAME_MODE = UCIMODE;

    setbuf(stdin, NULL);
    setbuf(stdout, NULL);

    char line[INPUTBUFFER];
    printf("id name %s\n", NAME);
    printf("id author Chris\n");
    printf("option name Hash type spin default 64 min 4 max 64\n");
    printf("option name Book type check default true\n");
    printf("uciok\n");

    while (TRUE) {
        memset(&line[0], 0, sizeof(line));
        fflush(stdout);
        if (!fgets(line, INPUTBUFFER, stdin)) {
            continue;
        }

        if (line[0] == '\n') {
            continue;
        }

        if (!strncmp(line, "isready", 7)) {
            printf("readyok\n");
            continue;
        } else if (!strncmp(line, "position", 8)) {
            ParsePosition(line, pos);
        } else if (!strncmp(line, "ucinewgame", 10)) {
            ParsePosition("position startpos\n", pos);
        } else if (!strncmp(line, "go", 2)) {
            ParseGo(line, info, pos);
        } else if (!strncmp(line, "quit", 4)) {
            info->quit = TRUE;
            break;
        } else if (!strncmp(line, "uci", 3)) {
            printf("id name %s\n", NAME);
            printf("id author Chris\n");
            printf("uciok\n");
        } else if (!strncmp(line, "setoption name Book value ", 26)) {
            char *ptrTrue = NULL;
            ptrTrue = strstr(line, "true");

            if (ptrTrue != NULL) {
                EngineOptions->UseBook = TRUE;
            } else {
                EngineOptions->UseBook = FALSE;
            }
        }

        if (info->quit) {
            break;
        }
    }
}