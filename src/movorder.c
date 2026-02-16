#include "movorder.h"

void search_data_init(SearchData *sd) {
    memset(sd, 0, sizeof(SearchData));
}

void search_data_age_history(SearchData *sd) {
    for (int c = 0; c < 2; c++)
        for (int f = 0; f < 64; f++)
            for (int t = 0; t < 64; t++)
                sd->history[c][f][t] /= 2;
}

void score_moves(const Board *b, MoveList *ml, Move tt_move, const SearchData *sd, int ply, Move prev_move) {
    for (int i = 0; i < ml->count; i++) {
        Move m = ml->moves[i];

        if (m == tt_move) {
            ml->scores[i] = 2000000;
            continue;
        }

        if (move_is_capture(m) || move_is_ep(m)) {
            int see_val = see(b, m);
            if (see_val >= 0) {
                /* Winning/equal captures: above killers */
                ml->scores[i] = 1000000 + see_val;
            } else {
                /* Losing captures: below history */
                ml->scores[i] = -1000000 + see_val;
            }
        } else if (move_is_promotion(m)) {
            ml->scores[i] = 1000000 + (move_promo_piece_type(m) == QUEEN ? 100 : -100);
        } else {
            /* Killer moves */
            if (ply < MAX_PLY && m == sd->killers[ply][0]) {
                ml->scores[i] = 900000;
            } else if (ply < MAX_PLY && m == sd->killers[ply][1]) {
                ml->scores[i] = 800000;
            } else if (prev_move != MOVE_NONE) {
                /* Counter-move heuristic */
                int prev_to = move_to(prev_move);
                int prev_piece = b->mailbox[prev_to];
                if (prev_piece != NO_PIECE && prev_piece < 12 &&
                    sd->counter_moves[prev_piece][prev_to] == m) {
                    ml->scores[i] = 700000;
                } else {
                    ml->scores[i] = sd->history[b->side][move_from(m)][move_to(m)];
                }
            } else {
                /* History heuristic */
                ml->scores[i] = sd->history[b->side][move_from(m)][move_to(m)];
            }
        }
    }
}

void pick_move(MoveList *ml, int index) {
    int best_idx = index;
    int best_score = ml->scores[index];
    for (int i = index + 1; i < ml->count; i++) {
        if (ml->scores[i] > best_score) {
            best_score = ml->scores[i];
            best_idx = i;
        }
    }
    if (best_idx != index) {
        /* Swap */
        Move tmp_m = ml->moves[index];
        ml->moves[index] = ml->moves[best_idx];
        ml->moves[best_idx] = tmp_m;
        int tmp_s = ml->scores[index];
        ml->scores[index] = ml->scores[best_idx];
        ml->scores[best_idx] = tmp_s;
    }
}

void update_killers(SearchData *sd, Move m, int ply) {
    if (ply >= MAX_PLY) return;
    if (sd->killers[ply][0] != m) {
        sd->killers[ply][1] = sd->killers[ply][0];
        sd->killers[ply][0] = m;
    }
}

void update_history(SearchData *sd, int color, Move m, int depth) {
    int bonus = depth * depth;
    int *h = &sd->history[color][move_from(m)][move_to(m)];
    *h += bonus - *h * bonus / HISTORY_MAX;
}

void history_penalty(SearchData *sd, int color, Move m, int depth) {
    int bonus = depth * depth;
    int *h = &sd->history[color][move_from(m)][move_to(m)];
    *h -= bonus + *h * bonus / HISTORY_MAX;
}
