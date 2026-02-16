#ifndef SEARCH_H
#define SEARCH_H

#include "board.h"
#include "tt.h"
#include "movorder.h"
#include "timeman.h"

typedef struct {
    Board *board;
    TTable *tt;
    SearchData sd;
    TimeMan tm;
    Move pv[MAX_PLY][MAX_PLY];
    int pv_length[MAX_PLY];
    uint64_t nodes;
    int sel_depth;
    bool stopped;
} SearchInfo;

void search_position(SearchInfo *si);
bool is_move_legal(Board *b, Move m);

#endif
