#ifndef BOT_H
#define BOT_H

#include "board.h"

#define ENDGAME_LIMIT 18

void botChooseMove(const Board *b, int *r1, int *c1, int *r2, int *c2);

#endif
