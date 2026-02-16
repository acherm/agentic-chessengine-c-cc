#include "search.h"
#include "evaluate.h"
#include "movegen.h"
#include "see.h"
#include <math.h>

static const int ASPIRATION_WINDOW = 25;

/* Check time every 2048 nodes */
#define CHECK_NODES 2048

static void check_time(SearchInfo *si) {
    if ((si->nodes & (CHECK_NODES - 1)) == 0) {
        if (timeman_should_stop(&si->tm)) {
            si->stopped = true;
        }
    }
}

/* Is position a draw? */
static bool is_draw(const Board *b) {
    /* 50-move rule */
    if (b->halfmove >= 100) return true;

    /* Repetition */
    if (board_is_repetition(b)) return true;

    /* Insufficient material */
    int total = popcount(b->occupied);
    if (total == 2) return true; /* KvK */
    if (total == 3) {
        if (b->pieces[W_KNIGHT] || b->pieces[B_KNIGHT] ||
            b->pieces[W_BISHOP] || b->pieces[B_BISHOP])
            return true;
    }
    if (total == 4) {
        /* KBvKB same color bishops */
        if (popcount(b->pieces[W_BISHOP]) == 1 && popcount(b->pieces[B_BISHOP]) == 1) {
            int wsq = lsb(b->pieces[W_BISHOP]);
            int bsq = lsb(b->pieces[B_BISHOP]);
            if (((rank_of(wsq) + file_of(wsq)) & 1) == ((rank_of(bsq) + file_of(bsq)) & 1))
                return true;
        }
    }

    return false;
}

bool is_move_legal(Board *b, Move m) {
    int us = b->side;
    board_make_move(b, m);
    int king_sq = lsb(b->pieces[make_piece(us, KING)]);
    bool legal = !is_square_attacked(b, king_sq, us ^ 1);
    board_unmake_move(b);
    return legal;
}

/* Has non-pawn material */
static bool has_non_pawn_material(const Board *b, int color) {
    return b->pieces[make_piece(color, KNIGHT)] |
           b->pieces[make_piece(color, BISHOP)] |
           b->pieces[make_piece(color, ROOK)] |
           b->pieces[make_piece(color, QUEEN)];
}

/* Quiescence search */
static int qsearch(SearchInfo *si, int alpha, int beta) {
    Board *b = si->board;
    si->nodes++;

    if (si->stopped) return 0;
    check_time(si);
    if (si->stopped) return 0;

    if (b->ply > si->sel_depth) si->sel_depth = b->ply;

    /* Init PV length for this ply (must be before any early return) */
    si->pv_length[b->ply] = b->ply;

    if (b->ply >= MAX_PLY) return evaluate(b);

    /* Stand pat */
    int stand_pat = evaluate(b);
    if (stand_pat >= beta) return beta;
    if (stand_pat > alpha) alpha = stand_pat;

    MoveList ml;
    generate_captures(b, &ml);
    score_moves(b, &ml, MOVE_NONE, &si->sd, b->ply, MOVE_NONE);

    for (int i = 0; i < ml.count; i++) {
        pick_move(&ml, i);
        Move m = ml.moves[i];

        if (!is_move_legal(b, m)) continue;

        /* SEE pruning: skip captures with SEE < 0 */
        if (!move_is_promotion(m) && !see_ge(b, m, 0)) continue;

        /* Delta pruning: skip if capture can't raise alpha */
        if (!move_is_promotion(m)) {
            int captured = b->mailbox[move_to(m)];
            if (captured != NO_PIECE) {
                static const int piece_vals[] = { 100, 320, 330, 500, 900, 0 };
                int cap_val = piece_vals[piece_type_of(captured)];
                if (stand_pat + cap_val + 200 < alpha) continue;
            }
        }

        board_make_move(b, m);
        int score = -qsearch(si, -beta, -alpha);
        board_unmake_move(b);

        if (si->stopped) return 0;

        if (score > alpha) {
            alpha = score;
            if (score >= beta) return beta;
        }
    }

    return alpha;
}

/* Logarithm-based LMR reduction table */
static int lmr_table[MAX_PLY][MAX_MOVES];
static bool lmr_initialized = false;

static void init_lmr(void) {
    if (lmr_initialized) return;
    for (int d = 0; d < MAX_PLY; d++) {
        for (int m = 0; m < MAX_MOVES; m++) {
            if (d == 0 || m == 0)
                lmr_table[d][m] = 0;
            else
                lmr_table[d][m] = (int)(0.75 + log(d) * log(m) / 2.25);
        }
    }
    lmr_initialized = true;
}

/* PVS search */
static int search(SearchInfo *si, int alpha, int beta, int depth, bool do_null, Move skip_move) {
    Board *b = si->board;
    bool pv_node = (beta - alpha > 1);
    bool in_check = board_in_check(b);
    bool root = (b->ply == 0);

    /* Check extension */
    if (in_check) depth++;

    /* Depth <= 0: go to quiescence */
    if (depth <= 0) return qsearch(si, alpha, beta);

    si->nodes++;
    if (si->stopped) return 0;
    check_time(si);
    if (si->stopped) return 0;

    if (b->ply > si->sel_depth) si->sel_depth = b->ply;

    /* Init PV (must be before any early return so parent never copies stale data) */
    si->pv_length[b->ply] = b->ply;

    if (b->ply >= MAX_PLY) return evaluate(b);

    /* Draw detection */
    if (!root && is_draw(b)) return 0;

    /* TT probe */
    bool tt_hit = false;
    TTEntry *tte = tt_probe(si->tt, b->hash, &tt_hit);
    Move tt_move = MOVE_NONE;
    int tt_score = VALUE_NONE;
    int tt_depth = 0;

    if (tt_hit && skip_move == MOVE_NONE) {
        tt_move = tte->best_move;
        tt_score = tt_score_from_tt(tte->score, b->ply);
        tt_depth = tte->depth;
        if (!pv_node && tte->depth >= depth) {
            if (tte->flag == TT_EXACT) return tt_score;
            if (tte->flag == TT_ALPHA && tt_score <= alpha) return alpha;
            if (tte->flag == TT_BETA && tt_score >= beta) return beta;
        }
    } else if (tt_hit) {
        /* During singular search, still get the TT data for eval */
        tt_depth = tte->depth;
    }

    int static_eval = tt_hit ? tte->static_eval : evaluate(b);

    /* IIR (Internal Iterative Reductions) */
    if (depth >= 4 && tt_move == MOVE_NONE && skip_move == MOVE_NONE) {
        depth--;
    }

    /* Null-move pruning */
    if (do_null && !pv_node && !in_check && depth >= 3 && skip_move == MOVE_NONE &&
        has_non_pawn_material(b, b->side) && static_eval >= beta) {
        int R = 3 + depth / 6;
        board_make_null_move(b);
        int score = -search(si, -beta, -beta + 1, depth - R - 1, false, MOVE_NONE);
        board_unmake_null_move(b);
        if (si->stopped) return 0;
        if (score >= beta) {
            if (score >= VALUE_MATE_IN_MAX_PLY) score = beta;
            return score;
        }
    }

    /* Reverse futility pruning */
    if (!pv_node && !in_check && depth <= 6 && skip_move == MOVE_NONE &&
        static_eval - 80 * depth >= beta) {
        return static_eval;
    }

    /* Razoring */
    if (!pv_node && !in_check && depth <= 3 && skip_move == MOVE_NONE &&
        static_eval + 300 + 200 * depth <= alpha) {
        int razor_score = qsearch(si, alpha, beta);
        if (razor_score <= alpha) return razor_score;
    }

    /* Get previous move for counter-move heuristic */
    Move prev_move = MOVE_NONE;
    if (b->game_ply > 0) {
        prev_move = b->history[b->game_ply - 1].move;
    }

    MoveList ml;
    generate_moves(b, &ml);
    score_moves(b, &ml, tt_move, &si->sd, b->ply, prev_move);

    Move best_move = MOVE_NONE;
    int best_score = -VALUE_INFINITE;
    int moves_searched = 0;
    Move quiets_tried[MAX_MOVES];
    int quiets_count = 0;

    for (int i = 0; i < ml.count; i++) {
        pick_move(&ml, i);
        Move m = ml.moves[i];

        /* Skip the excluded move (for singular extension search) */
        if (m == skip_move) continue;

        if (!is_move_legal(b, m)) continue;

        bool is_capture = move_is_capture(m) || move_is_ep(m);
        bool is_promo = move_is_promotion(m);
        bool is_quiet = !is_capture && !is_promo;

        /* Late move pruning */
        if (!pv_node && !in_check && depth <= 3 && moves_searched >= depth * 8 && is_quiet) {
            continue;
        }

        /* Forward futility pruning for quiet moves */
        if (!pv_node && !in_check && depth <= 8 && is_quiet && moves_searched > 0 &&
            static_eval + 100 * depth <= alpha) {
            continue;
        }

        /* SEE pruning for captures at low depth in non-PV nodes */
        if (!pv_node && !in_check && depth <= 6 && is_capture && moves_searched > 0 &&
            !see_ge(b, m, -20 * depth * depth)) {
            continue;
        }

        /* Singular extensions */
        int extension = 0;
        if (depth >= 8 && m == tt_move && skip_move == MOVE_NONE &&
            !root && tt_depth >= depth - 3 &&
            tt_score != VALUE_NONE && (tte->flag == TT_BETA || tte->flag == TT_EXACT)) {
            int s_beta = tt_score - 2 * depth;
            int s_score = search(si, s_beta - 1, s_beta, depth / 2, false, m);
            if (s_score < s_beta) {
                extension = 1;
            }
        }

        board_make_move(b, m);
        int score;

        if (moves_searched == 0) {
            /* First move: full window search */
            score = -search(si, -beta, -alpha, depth - 1 + extension, true, MOVE_NONE);
        } else {
            int reduction = 0;

            /* Late Move Reductions */
            if (depth >= 3 && moves_searched >= 3 && is_quiet) {
                reduction = lmr_table[depth < MAX_PLY ? depth : MAX_PLY - 1]
                                     [moves_searched < MAX_MOVES ? moves_searched : MAX_MOVES - 1];
                if (pv_node) reduction--;
                if (reduction < 0) reduction = 0;
                if (reduction > depth - 2) reduction = depth - 2;
            }

            /* Reduce losing captures by 1 */
            if (depth >= 3 && is_capture && moves_searched >= 3) {
                board_unmake_move(b);
                bool losing = !see_ge(b, m, 0);
                board_make_move(b, m);
                if (losing) {
                    reduction += 1;
                    if (reduction > depth - 2) reduction = depth - 2;
                }
            }

            /* PVS: null window search */
            score = -search(si, -alpha - 1, -alpha, depth - 1 - reduction + extension, true, MOVE_NONE);

            /* Re-search if reduced search failed high */
            if (reduction > 0 && score > alpha) {
                score = -search(si, -alpha - 1, -alpha, depth - 1 + extension, true, MOVE_NONE);
            }

            /* Full re-search for PV nodes */
            if (score > alpha && score < beta) {
                score = -search(si, -beta, -alpha, depth - 1 + extension, true, MOVE_NONE);
            }
        }

        board_unmake_move(b);

        if (si->stopped) return 0;

        if (is_quiet && quiets_count < MAX_MOVES) {
            quiets_tried[quiets_count++] = m;
        }

        if (score > best_score) {
            best_score = score;
            best_move = m;

            if (score > alpha) {
                alpha = score;

                /* Update PV */
                si->pv[b->ply][b->ply] = m;
                for (int j = b->ply + 1; j < si->pv_length[b->ply + 1]; j++) {
                    si->pv[b->ply][j] = si->pv[b->ply + 1][j];
                }
                si->pv_length[b->ply] = si->pv_length[b->ply + 1];

                if (score >= beta) {
                    /* Update killers and history for quiet beta cutoffs */
                    if (!is_capture && !is_promo) {
                        update_killers(&si->sd, m, b->ply);
                        update_history(&si->sd, b->side, m, depth);

                        /* Penalize quiets that didn't cause cutoff */
                        for (int q = 0; q < quiets_count - 1; q++) {
                            history_penalty(&si->sd, b->side, quiets_tried[q], depth);
                        }

                        /* Update counter-move table */
                        if (prev_move != MOVE_NONE) {
                            int prev_to = move_to(prev_move);
                            int prev_piece = b->mailbox[prev_to];
                            if (prev_piece != NO_PIECE && prev_piece < 12) {
                                si->sd.counter_moves[prev_piece][prev_to] = m;
                            }
                        }
                    }

                    tt_store(si->tt, b->hash, best_score, static_eval, best_move, depth, TT_BETA, b->ply);
                    return beta;
                }
            }
        }

        moves_searched++;
    }

    /* No legal moves: checkmate or stalemate */
    if (moves_searched == 0) {
        if (skip_move != MOVE_NONE) return alpha; /* singular search: no other moves */
        return in_check ? -VALUE_MATE + b->ply : 0;
    }

    /* Store in TT */
    int tt_flag;
    if (pv_node && best_move != MOVE_NONE && best_score > alpha - (beta - alpha)) {
        tt_flag = TT_EXACT;
    } else {
        tt_flag = TT_ALPHA;
    }
    if (skip_move == MOVE_NONE) {
        tt_store(si->tt, b->hash, best_score, static_eval, best_move, depth, tt_flag, b->ply);
    }

    return best_score;
}

void search_position(SearchInfo *si) {
    init_lmr();

    Board *b = si->board;
    si->nodes = 0;
    si->stopped = false;
    si->sel_depth = 0;

    search_data_age_history(&si->sd);
    tt_new_search(si->tt);

    Move best_move = MOVE_NONE;
    int best_score = -VALUE_INFINITE;

    /* Iterative deepening */
    for (int depth = 1; depth <= si->tm.depth_limit; depth++) {
        si->sel_depth = 0;
        int alpha, beta;
        int score;

        /* Aspiration windows from depth 5 */
        if (depth >= 5) {
            alpha = best_score - ASPIRATION_WINDOW;
            beta = best_score + ASPIRATION_WINDOW;
        } else {
            alpha = -VALUE_INFINITE;
            beta = VALUE_INFINITE;
        }

        /* Aspiration window loop with widening */
        int delta = ASPIRATION_WINDOW;
        while (true) {
            score = search(si, alpha, beta, depth, true, MOVE_NONE);

            if (si->stopped) break;

            if (score <= alpha) {
                beta = (alpha + beta) / 2;
                alpha -= delta;
                delta += delta / 2;
            } else if (score >= beta) {
                beta += delta;
                delta += delta / 2;
            } else {
                break;
            }
        }

        if (si->stopped) break;

        best_score = score;
        best_move = si->pv[0][0];

        /* Print UCI info */
        int64_t elapsed = timeman_elapsed(&si->tm);
        if (elapsed == 0) elapsed = 1;

        printf("info depth %d seldepth %d score ", depth, si->sel_depth);
        if (best_score >= VALUE_MATE_IN_MAX_PLY) {
            printf("mate %d", (VALUE_MATE - best_score + 1) / 2);
        } else if (best_score <= -VALUE_MATE_IN_MAX_PLY) {
            printf("mate %d", -(VALUE_MATE + best_score + 1) / 2);
        } else {
            printf("cp %d", best_score);
        }
        printf(" nodes %llu nps %llu time %lld",
               (unsigned long long)si->nodes,
               (unsigned long long)(si->nodes * 1000 / elapsed),
               (long long)elapsed);

        /* Print PV */
        printf(" pv");
        for (int i = 0; i < si->pv_length[0]; i++) {
            char buf[8];
            move_to_str(si->pv[0][i], buf);
            printf(" %s", buf);
        }
        printf("\n");
        fflush(stdout);

        /* Check soft limit */
        if (elapsed >= si->tm.soft_limit) break;
    }

    /* Print best move */
    char buf[8];
    if (best_move != MOVE_NONE) {
        move_to_str(best_move, buf);
    } else {
        /* Emergency: pick any legal move */
        MoveList ml;
        generate_moves(b, &ml);
        for (int i = 0; i < ml.count; i++) {
            if (is_move_legal(b, ml.moves[i])) {
                move_to_str(ml.moves[i], buf);
                break;
            }
        }
    }
    printf("bestmove %s\n", buf);
    fflush(stdout);
}
