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

void score_moves(const Board *b, MoveList *ml, Move tt_move, const SearchData *sd, int ply) {
    for (int i = 0; i < ml->count; i++) {
        Move m = ml->moves[i];

        if (m == tt_move) {
            ml->scores[i] = 2000000;
            continue;
        }

        if (move_is_capture(m) || move_is_ep(m)) {
            int victim, attacker;
            if (move_is_ep(m)) {
                victim = PAWN;
                attacker = PAWN;
            } else {
                victim = piece_type_of(b->mailbox[move_to(m)]);
                attacker = piece_type_of(b->mailbox[move_from(m)]);
            }
            ml->scores[i] = 1000000 + MVV_LVA[victim][attacker];
        } else if (move_is_promotion(m)) {
            ml->scores[i] = 1000000 + (move_promo_piece_type(m) == QUEEN ? 100 : -100);
        } else {
            /* Killer moves */
            if (ply < MAX_PLY && m == sd->killers[ply][0]) {
                ml->scores[i] = 900000;
            } else if (ply < MAX_PLY && m == sd->killers[ply][1]) {
                ml->scores[i] = 800000;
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
