#ifndef MOVEGEN_H
#define MOVEGEN_H

#include "board.h"

void generate_moves(const Board *b, MoveList *ml);
void generate_captures(const Board *b, MoveList *ml);
uint64_t perft(Board *b, int depth);
void perft_divide(Board *b, int depth);

#endif
