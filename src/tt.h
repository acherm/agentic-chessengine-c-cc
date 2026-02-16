#ifndef TT_H
#define TT_H

#include "types.h"
#include "move.h"

enum TTFlag { TT_NONE, TT_EXACT, TT_ALPHA, TT_BETA };

typedef struct {
    uint64_t key;
    int16_t score;
    int16_t static_eval;
    Move best_move;
    uint8_t depth;
    uint8_t flag;
    uint8_t age;
} TTEntry;

typedef struct {
    TTEntry *entries;
    uint64_t count;
    uint64_t mask;
    uint8_t current_age;
} TTable;

void tt_init(TTable *tt, int mb);
void tt_free(TTable *tt);
void tt_clear(TTable *tt);
void tt_new_search(TTable *tt);
TTEntry *tt_probe(TTable *tt, uint64_t key, bool *found);
void tt_store(TTable *tt, uint64_t key, int score, int static_eval, Move best_move, int depth, int flag, int ply);
int tt_score_from_tt(int score, int ply);
int tt_score_to_tt(int score, int ply);

#endif
