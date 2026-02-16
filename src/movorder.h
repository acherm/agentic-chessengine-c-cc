#ifndef MOVORDER_H
#define MOVORDER_H

#include "board.h"
#include "tt.h"
#include "see.h"

#define HISTORY_MAX 16384

typedef struct {
    Move killers[MAX_PLY][2];
    int history[2][64][64]; /* [color][from][to] */
    Move counter_moves[12][64]; /* [prev_piece][prev_to] */
} SearchData;

void search_data_init(SearchData *sd);
void search_data_age_history(SearchData *sd);
void score_moves(const Board *b, MoveList *ml, Move tt_move, const SearchData *sd, int ply, Move prev_move);
void pick_move(MoveList *ml, int index);
void update_killers(SearchData *sd, Move m, int ply);
void update_history(SearchData *sd, int color, Move m, int depth);
void history_penalty(SearchData *sd, int color, Move m, int depth);

/* MVV-LVA values (kept as fallback reference) */
static const int MVV_LVA[6][6] = {
    /* victim: P  N  B  R  Q  K  x attacker */
    { 15, 14, 13, 12, 11, 10 }, /* P captures */
    { 25, 24, 23, 22, 21, 20 }, /* N captures */
    { 35, 34, 33, 32, 31, 30 }, /* B captures */
    { 45, 44, 43, 42, 41, 40 }, /* R captures */
    { 55, 54, 53, 52, 51, 50 }, /* Q captures */
    {  0,  0,  0,  0,  0,  0 }, /* K captures (shouldn't happen) */
};

#endif
