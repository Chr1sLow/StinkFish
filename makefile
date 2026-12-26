.PHONY: clean

all:
	gcc main.c board.c bitboard.c data.c init.c hashkeys.c attack.c io.c movegen.c validate.c makemove.c perft.c search.c misc.c pvtable.c evaluate.c uci.c polybook.c polykeys.c complexity.c xboard.c -o stinkfish -O2

clean:
	del /Q /F *.exe *.o stinkfish 2>nul || exit 0