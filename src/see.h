#ifndef SEE_H
#define SEE_H

#include "board.h"

/* Piece values for SEE */
static const int SEE_VALUE[7] = { 100, 320, 330, 500, 900, 20000, 0 };

/* Static Exchange Evaluation - returns material gain/loss of capture sequence */
int see(const Board *b, Move m);

/* Returns true if SEE value >= threshold (early exit optimization) */
bool see_ge(const Board *b, Move m, int threshold);

#endif
