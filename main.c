#include <stdio.h>
#include <string.h>
#include "defs.h"


int main() {
    AllInit();

    S_BOARD pos[1];
    S_SEARCHINFO info[1];
	info->quit = FALSE;
    pos->HashTable->pTable = NULL;
    InitHashTable(pos->HashTable);
	InitPolyBook();

    printf("Welcome to %s! Type '%s' for console mode...\n", NAME, NAME);
	
	char line[256];
	while (TRUE) {
		memset(&line[0], 0, sizeof(line));

		fflush(stdout);
		if (!fgets(line, 256, stdin))
			continue;
		if (line[0] == '\n')
			continue;
		if (!strncmp(line, "uci",3)) {
			UCI_Loop(pos, info);
			if (info->quit == TRUE) break;
			continue;
		} else if (!strncmp(line, "xboard", 6))	{
			XBoard_Loop(pos, info);
			if(info->quit == TRUE) break;
			continue;
		} else if (!strncmp(line, "vice",4))	{
			Console_Loop(pos, info);
			if (info->quit == TRUE) break;
			continue;
		} else if (!strncmp(line, "quit",4))	{
			break;
		}
	}

	free(pos->HashTable->pTable);
	CleanPolyBook();

    return 0;
}