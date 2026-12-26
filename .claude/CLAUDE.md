# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

StinkFish is a UCI/XBoard chess engine in plain C with no dependencies, derived from the VICE engine tutorial (hence leftover "vice" strings). The owner's goal is to improve it.

## Commands

Run these from PowerShell. In Git Bash, gcc fails silently unless you first run `export PATH="/c/msys64/ucrt64/bin:$PATH"`.

```powershell
make          # builds stinkfish.exe (-O2)
make clean    # uses cmd syntax (del)
gcc -O2 -DDEBUG (Get-ChildItem *.c).Name -o stinkfish_debug.exe   # build with ASSERTs enabled
```

- The makefile lists every source file explicitly: add new `.c` files there, and their prototypes to `defs.h`.
- `-DDEBUG` has the same effect as uncommenting `#define DEBUG` in `defs.h`. It enables `ASSERT`, including a full `CheckBoard` consistency check in nearly every board function.
- Only Windows builds currently work; the non-Windows branches in `misc.c` do not compile.

### Testing

There is no test suite or linter. Use perft to verify any change to move generation, make/unmake or attack tables. `PerftTest(depth, pos)` exists in `perft.c`, but no engine command calls it, so build a small driver outside the repo:

```c
// $env:TEMP\perft_main.c  -  usage: perft.exe <depth> "<fen>"
#include "defs.h"
int main(int argc, char **argv) {
    static S_BOARD pos[1];
    AllInit();
    ParseFen(argv[2], pos);
    PerftTest(atoi(argv[1]), pos);
    return 0;
}
```

```powershell
gcc -O2 -I. "$env:TEMP\perft_main.c" (Get-ChildItem *.c -Exclude main.c).Name -o perft.exe
```

The current code gives these (correct) counts:

| Position | Depth | Nodes |
|---|---|---|
| `rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1` | 5 | 4865609 |
| `r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1` | 4 | 4085603 |
| `8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1` | 5 | 674624 |

For search changes, compare node counts and scores from `go depth N` with the book off. For evaluation changes, `EvalPosition` should return the same score before and after `MirrorBoard`; the console `eval` command prints both (and leaves the board mirrored). This currently fails for some positions because Black's backward-pawn check in `evaluate.c` tests `sq + 10` instead of `sq - 10`; remove this note once that is fixed.

### Driving the engine from a script

`main.c` waits for a mode: `uci`, `xboard` or `vice` (console mode; the banner wrongly says to type `StinkFish`). Piping a whole command list in at once does not work:

- Wait for the welcome banner (startup takes about 2s) and send `uci` on its own, then wait for `uciok`. Entering a mode calls `setbuf(stdin, NULL)`, which drops anything already buffered.
- Send nothing after `go` until `bestmove` appears. `ReadInput` treats any pending input as "stop" and swallows it, and a search stopped before depth 1 completes prints a garbage move.
- Always finish with `quit`; at EOF the input loops spin forever.
- Send `position` before the first `go`; UCI mode does not set up a board on its own.
- Send `setoption name Book value false` to make the engine search instead of playing a book move.

## Architecture

`defs.h` is the only shared header: all types, enums, macros, global tables and prototypes. `AllInit()` in `init.c` must run before anything else, and the order of its calls matters because later tables use earlier ones.

**Two board representations are kept in sync.** `S_BOARD.pieces` is a 120-square mailbox with `OFFBOARD` borders; `S_BOARD.PceTable` holds 64-bit bitboards. Convert indices with `SQ64()` and `SQ120()`. Moves, piece lists, king squares and en passant use 120-indexing; bitboards, masks and piece-square tables use 64-indexing. Move generation walks the mailbox and `pList`, not the bitboards. The bitboards serve attack detection and pawn/file evaluation.

**Incremental state.** `ClearPiece`, `AddPiece` and `MovePiece` in `makemove.c` update the mailbox, bitboards, piece lists, material counts and `posKey` together. A new incremental field must be updated there, reset in `ResetBoard`, computed in `UpdateListMaterial`, and ideally checked in `CheckBoard`.

**Attack detection.** `SqAttacked` is just a bit test on `PceTable.attackedSqs`, which `GenerateAttackTable` rebuilds in full on every `MakeMove` using magic bitboards. `TakeMove` restores it from `S_UNDO`. Anything that changes pieces outside make/unmake must call `GenerateAttackTable`. Magic numbers are searched for at startup with an unseeded `rand()`.

**Legality.** `GenerateAllMoves` and `GenerateAllCaps` return pseudo-legal moves. `MakeMove` returns `FALSE` and has already undone the move if it leaves the king in check, so call `TakeMove` only after it returns `TRUE`.

**Moves** are packed into an `int`: from (bits 0-6), to (7-13), captured (14-17), en passant (18), pawn start (19), promotion (20-23), castle (24). `MFLAGCAP` also covers the en passant bit.

**Search** (`search.c`): `SearchPosition` tries the opening book, then does iterative deepening over a fail-hard `AlphaBeta` with check extension, null move and `Quiescence`. Move ordering scores are assigned in `movegen.c` (MVV-LVA captures, then killers, then history), except the hash move, which `AlphaBeta` raises to the top; `PickNextMove` then selects lazily. `pvtable.c` is a single always-replace transposition table that also supplies the PV line. Mate scores are adjusted by `ply` on store and probe.

**Evaluation** (`evaluate.c`) is written from White's point of view and negated at the end for Black. Each term is written out separately per colour, so changes must be made twice, with `MIRROR64` for Black's tables.

**Time management** differs by protocol: UCI (`ParseGo`) scales the allotted time using `MIDGAME` and `ComplexPos` (`complexity.c`); XBoard mode does its own simpler calculation in `xboard.c`.

**Opening book** (`polybook.c`): `performance.bin` is a Polyglot book opened relative to the working directory. If it is missing, the book is disabled. Polyglot keys (`polykeys.c`) are separate from the engine's own `posKey`.
