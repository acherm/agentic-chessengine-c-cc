#include "tt.h"

void tt_init(TTable *tt, int mb) {
    uint64_t bytes = (uint64_t)mb * 1024 * 1024;
    tt->count = bytes / sizeof(TTEntry);
    /* Round down to power of 2 for masking */
    uint64_t n = 1;
    while (n * 2 <= tt->count) n *= 2;
    tt->count = n;
    tt->mask = tt->count - 1;
    tt->entries = (TTEntry *)calloc(tt->count, sizeof(TTEntry));
    tt->current_age = 0;
}

void tt_free(TTable *tt) {
    if (tt->entries) {
        free(tt->entries);
        tt->entries = NULL;
    }
}

void tt_clear(TTable *tt) {
    memset(tt->entries, 0, tt->count * sizeof(TTEntry));
    tt->current_age = 0;
}

void tt_new_search(TTable *tt) {
    tt->current_age++;
}

int tt_score_to_tt(int score, int ply) {
    if (score >= VALUE_MATE_IN_MAX_PLY) return score + ply;
    if (score <= -VALUE_MATE_IN_MAX_PLY) return score - ply;
    return score;
}

int tt_score_from_tt(int score, int ply) {
    if (score >= VALUE_MATE_IN_MAX_PLY) return score - ply;
    if (score <= -VALUE_MATE_IN_MAX_PLY) return score + ply;
    return score;
}

TTEntry *tt_probe(TTable *tt, uint64_t key, bool *found) {
    TTEntry *e = &tt->entries[key & tt->mask];
    *found = (e->key == key && e->flag != TT_NONE);
    return e;
}

void tt_store(TTable *tt, uint64_t key, int score, int static_eval, Move best_move, int depth, int flag, int ply) {
    TTEntry *e = &tt->entries[key & tt->mask];

    /* Always-replace with age preference: replace if
       - different position, or
       - same position with deeper/same depth, or
       - entry is from older search */
    if (e->key != key || e->age != tt->current_age || depth >= e->depth - 3 || flag == TT_EXACT) {
        e->key = key;
        e->score = (int16_t)tt_score_to_tt(score, ply);
        e->static_eval = (int16_t)static_eval;
        if (best_move != MOVE_NONE) e->best_move = best_move;
        e->depth = (uint8_t)depth;
        e->flag = (uint8_t)flag;
        e->age = tt->current_age;
    }
}
