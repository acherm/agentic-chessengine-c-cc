#include "movegen.h"

/* Generate all pseudo-legal moves */
void generate_moves(const Board *b, MoveList *ml) {
    movelist_init(ml);
    int us = b->side;
    int them = us ^ 1;
    Bitboard our = b->colors[us];
    Bitboard their = b->colors[them];
    Bitboard empty = ~b->occupied;

    /* Pawns */
    {
        Bitboard pawns = b->pieces[make_piece(us, PAWN)];
        int push_dir = us == WHITE ? 8 : -8;
        Bitboard rank7 = us == WHITE ? BB_RANK_7 : BB_RANK_2;
        Bitboard rank3 = us == WHITE ? BB_RANK_3 : BB_RANK_6;

        /* Non-promoting pushes */
        Bitboard non_promo = pawns & ~rank7;
        Bitboard single = us == WHITE ? (non_promo << 8) & empty : (non_promo >> 8) & empty;
        Bitboard dbl = us == WHITE ? ((single & rank3) << 8) & empty : ((single & rank3) >> 8) & empty;

        while (single) {
            int to = pop_lsb(&single);
            movelist_add(ml, move_encode(to - push_dir, to, MOVE_QUIET));
        }
        while (dbl) {
            int to = pop_lsb(&dbl);
            movelist_add(ml, move_encode(to - 2 * push_dir, to, MOVE_DOUBLE_PUSH));
        }

        /* Non-promoting captures */
        Bitboard left_cap, right_cap;
        if (us == WHITE) {
            left_cap = (non_promo << 7) & BB_NOT_FILE_H & their;
            right_cap = (non_promo << 9) & BB_NOT_FILE_A & their;
        } else {
            left_cap = (non_promo >> 9) & BB_NOT_FILE_H & their;
            right_cap = (non_promo >> 7) & BB_NOT_FILE_A & their;
        }
        while (left_cap) {
            int to = pop_lsb(&left_cap);
            int from = us == WHITE ? to - 7 : to + 9;
            movelist_add(ml, move_encode(from, to, MOVE_CAPTURE));
        }
        while (right_cap) {
            int to = pop_lsb(&right_cap);
            int from = us == WHITE ? to - 9 : to + 7;
            movelist_add(ml, move_encode(from, to, MOVE_CAPTURE));
        }

        /* Promotions */
        Bitboard promo_pawns = pawns & rank7;
        if (promo_pawns) {
            Bitboard promo_push = us == WHITE ? (promo_pawns << 8) & empty : (promo_pawns >> 8) & empty;
            while (promo_push) {
                int to = pop_lsb(&promo_push);
                int from = to - push_dir;
                movelist_add(ml, move_encode(from, to, MOVE_PROMO_Q));
                movelist_add(ml, move_encode(from, to, MOVE_PROMO_N));
                movelist_add(ml, move_encode(from, to, MOVE_PROMO_R));
                movelist_add(ml, move_encode(from, to, MOVE_PROMO_B));
            }
            Bitboard promo_lcap, promo_rcap;
            if (us == WHITE) {
                promo_lcap = (promo_pawns << 7) & BB_NOT_FILE_H & their;
                promo_rcap = (promo_pawns << 9) & BB_NOT_FILE_A & their;
            } else {
                promo_lcap = (promo_pawns >> 9) & BB_NOT_FILE_H & their;
                promo_rcap = (promo_pawns >> 7) & BB_NOT_FILE_A & their;
            }
            while (promo_lcap) {
                int to = pop_lsb(&promo_lcap);
                int from = us == WHITE ? to - 7 : to + 9;
                movelist_add(ml, move_encode(from, to, MOVE_PROMO_CAPTURE_Q));
                movelist_add(ml, move_encode(from, to, MOVE_PROMO_CAPTURE_N));
                movelist_add(ml, move_encode(from, to, MOVE_PROMO_CAPTURE_R));
                movelist_add(ml, move_encode(from, to, MOVE_PROMO_CAPTURE_B));
            }
            while (promo_rcap) {
                int to = pop_lsb(&promo_rcap);
                int from = us == WHITE ? to - 9 : to + 7;
                movelist_add(ml, move_encode(from, to, MOVE_PROMO_CAPTURE_Q));
                movelist_add(ml, move_encode(from, to, MOVE_PROMO_CAPTURE_N));
                movelist_add(ml, move_encode(from, to, MOVE_PROMO_CAPTURE_R));
                movelist_add(ml, move_encode(from, to, MOVE_PROMO_CAPTURE_B));
            }
        }

        /* En passant */
        if (b->ep_square != NO_SQUARE) {
            Bitboard ep_pawns = PawnAttacks[them][b->ep_square] & pawns;
            while (ep_pawns) {
                int from = pop_lsb(&ep_pawns);
                movelist_add(ml, move_encode(from, b->ep_square, MOVE_EP_CAPTURE));
            }
        }
    }

    /* Knights */
    {
        Bitboard knights = b->pieces[make_piece(us, KNIGHT)];
        while (knights) {
            int from = pop_lsb(&knights);
            Bitboard attacks = KnightAttacks[from] & ~our;
            while (attacks) {
                int to = pop_lsb(&attacks);
                int flag = (square_bb(to) & their) ? MOVE_CAPTURE : MOVE_QUIET;
                movelist_add(ml, move_encode(from, to, flag));
            }
        }
    }

    /* Bishops */
    {
        Bitboard bishops = b->pieces[make_piece(us, BISHOP)];
        while (bishops) {
            int from = pop_lsb(&bishops);
            Bitboard attacks = bishop_attacks(from, b->occupied) & ~our;
            while (attacks) {
                int to = pop_lsb(&attacks);
                int flag = (square_bb(to) & their) ? MOVE_CAPTURE : MOVE_QUIET;
                movelist_add(ml, move_encode(from, to, flag));
            }
        }
    }

    /* Rooks */
    {
        Bitboard rooks = b->pieces[make_piece(us, ROOK)];
        while (rooks) {
            int from = pop_lsb(&rooks);
            Bitboard attacks = rook_attacks(from, b->occupied) & ~our;
            while (attacks) {
                int to = pop_lsb(&attacks);
                int flag = (square_bb(to) & their) ? MOVE_CAPTURE : MOVE_QUIET;
                movelist_add(ml, move_encode(from, to, flag));
            }
        }
    }

    /* Queens */
    {
        Bitboard queens = b->pieces[make_piece(us, QUEEN)];
        while (queens) {
            int from = pop_lsb(&queens);
            Bitboard attacks = queen_attacks(from, b->occupied) & ~our;
            while (attacks) {
                int to = pop_lsb(&attacks);
                int flag = (square_bb(to) & their) ? MOVE_CAPTURE : MOVE_QUIET;
                movelist_add(ml, move_encode(from, to, flag));
            }
        }
    }

    /* King */
    {
        int king_sq = lsb(b->pieces[make_piece(us, KING)]);
        Bitboard attacks = KingAttacks[king_sq] & ~our;
        while (attacks) {
            int to = pop_lsb(&attacks);
            int flag = (square_bb(to) & their) ? MOVE_CAPTURE : MOVE_QUIET;
            movelist_add(ml, move_encode(king_sq, to, flag));
        }

        /* Castling */
        if (us == WHITE) {
            if ((b->castling & WHITE_OO) &&
                !(b->occupied & (square_bb(F1) | square_bb(G1))) &&
                !is_square_attacked(b, E1, BLACK) &&
                !is_square_attacked(b, F1, BLACK) &&
                !is_square_attacked(b, G1, BLACK)) {
                movelist_add(ml, move_encode(E1, G1, MOVE_KING_CASTLE));
            }
            if ((b->castling & WHITE_OOO) &&
                !(b->occupied & (square_bb(D1) | square_bb(C1) | square_bb(B1))) &&
                !is_square_attacked(b, E1, BLACK) &&
                !is_square_attacked(b, D1, BLACK) &&
                !is_square_attacked(b, C1, BLACK)) {
                movelist_add(ml, move_encode(E1, C1, MOVE_QUEEN_CASTLE));
            }
        } else {
            if ((b->castling & BLACK_OO) &&
                !(b->occupied & (square_bb(F8) | square_bb(G8))) &&
                !is_square_attacked(b, E8, WHITE) &&
                !is_square_attacked(b, F8, WHITE) &&
                !is_square_attacked(b, G8, WHITE)) {
                movelist_add(ml, move_encode(E8, G8, MOVE_KING_CASTLE));
            }
            if ((b->castling & BLACK_OOO) &&
                !(b->occupied & (square_bb(D8) | square_bb(C8) | square_bb(B8))) &&
                !is_square_attacked(b, E8, WHITE) &&
                !is_square_attacked(b, D8, WHITE) &&
                !is_square_attacked(b, C8, WHITE)) {
                movelist_add(ml, move_encode(E8, C8, MOVE_QUEEN_CASTLE));
            }
        }
    }
}

/* Generate only captures and queen promotions (for quiescence) */
void generate_captures(const Board *b, MoveList *ml) {
    movelist_init(ml);
    int us = b->side;
    int them = us ^ 1;
    Bitboard their = b->colors[them];

    /* Pawns */
    {
        Bitboard pawns = b->pieces[make_piece(us, PAWN)];
        Bitboard rank7 = us == WHITE ? BB_RANK_7 : BB_RANK_2;

        /* Non-promoting captures */
        Bitboard non_promo = pawns & ~rank7;
        Bitboard left_cap, right_cap;
        if (us == WHITE) {
            left_cap = (non_promo << 7) & BB_NOT_FILE_H & their;
            right_cap = (non_promo << 9) & BB_NOT_FILE_A & their;
        } else {
            left_cap = (non_promo >> 9) & BB_NOT_FILE_H & their;
            right_cap = (non_promo >> 7) & BB_NOT_FILE_A & their;
        }
        while (left_cap) {
            int to = pop_lsb(&left_cap);
            int from = us == WHITE ? to - 7 : to + 9;
            movelist_add(ml, move_encode(from, to, MOVE_CAPTURE));
        }
        while (right_cap) {
            int to = pop_lsb(&right_cap);
            int from = us == WHITE ? to - 9 : to + 7;
            movelist_add(ml, move_encode(from, to, MOVE_CAPTURE));
        }

        /* Promotion captures + promotion pushes (queen only for qsearch) */
        Bitboard promo_pawns = pawns & rank7;
        if (promo_pawns) {
            int push_dir = us == WHITE ? 8 : -8;
            Bitboard empty = ~b->occupied;
            Bitboard promo_push = us == WHITE ? (promo_pawns << 8) & empty : (promo_pawns >> 8) & empty;
            while (promo_push) {
                int to = pop_lsb(&promo_push);
                movelist_add(ml, move_encode(to - push_dir, to, MOVE_PROMO_Q));
            }
            Bitboard promo_lcap, promo_rcap;
            if (us == WHITE) {
                promo_lcap = (promo_pawns << 7) & BB_NOT_FILE_H & their;
                promo_rcap = (promo_pawns << 9) & BB_NOT_FILE_A & their;
            } else {
                promo_lcap = (promo_pawns >> 9) & BB_NOT_FILE_H & their;
                promo_rcap = (promo_pawns >> 7) & BB_NOT_FILE_A & their;
            }
            while (promo_lcap) {
                int to = pop_lsb(&promo_lcap);
                int from = us == WHITE ? to - 7 : to + 9;
                movelist_add(ml, move_encode(from, to, MOVE_PROMO_CAPTURE_Q));
            }
            while (promo_rcap) {
                int to = pop_lsb(&promo_rcap);
                int from = us == WHITE ? to - 9 : to + 7;
                movelist_add(ml, move_encode(from, to, MOVE_PROMO_CAPTURE_Q));
            }
        }

        /* En passant */
        if (b->ep_square != NO_SQUARE) {
            Bitboard ep_pawns = PawnAttacks[them][b->ep_square] & pawns;
            while (ep_pawns) {
                int from = pop_lsb(&ep_pawns);
                movelist_add(ml, move_encode(from, b->ep_square, MOVE_EP_CAPTURE));
            }
        }
    }

    /* Knights */
    {
        Bitboard knights = b->pieces[make_piece(us, KNIGHT)];
        while (knights) {
            int from = pop_lsb(&knights);
            Bitboard attacks = KnightAttacks[from] & their;
            while (attacks) {
                int to = pop_lsb(&attacks);
                movelist_add(ml, move_encode(from, to, MOVE_CAPTURE));
            }
        }
    }

    /* Bishops */
    {
        Bitboard bishops = b->pieces[make_piece(us, BISHOP)];
        while (bishops) {
            int from = pop_lsb(&bishops);
            Bitboard attacks = bishop_attacks(from, b->occupied) & their;
            while (attacks) {
                int to = pop_lsb(&attacks);
                movelist_add(ml, move_encode(from, to, MOVE_CAPTURE));
            }
        }
    }

    /* Rooks */
    {
        Bitboard rooks = b->pieces[make_piece(us, ROOK)];
        while (rooks) {
            int from = pop_lsb(&rooks);
            Bitboard attacks = rook_attacks(from, b->occupied) & their;
            while (attacks) {
                int to = pop_lsb(&attacks);
                movelist_add(ml, move_encode(from, to, MOVE_CAPTURE));
            }
        }
    }

    /* Queens */
    {
        Bitboard queens = b->pieces[make_piece(us, QUEEN)];
        while (queens) {
            int from = pop_lsb(&queens);
            Bitboard attacks = queen_attacks(from, b->occupied) & their;
            while (attacks) {
                int to = pop_lsb(&attacks);
                movelist_add(ml, move_encode(from, to, MOVE_CAPTURE));
            }
        }
    }

    /* King */
    {
        int king_sq = lsb(b->pieces[make_piece(us, KING)]);
        Bitboard attacks = KingAttacks[king_sq] & their;
        while (attacks) {
            int to = pop_lsb(&attacks);
            movelist_add(ml, move_encode(king_sq, to, MOVE_CAPTURE));
        }
    }
}

/* Check if move is legal (after making it, our king must not be attacked) */
static bool move_is_legal(Board *b, Move m) {
    int us = b->side;
    board_make_move(b, m);
    int king_sq = lsb(b->pieces[make_piece(us, KING)]);
    bool legal = !is_square_attacked(b, king_sq, us ^ 1);
    board_unmake_move(b);
    return legal;
}

uint64_t perft(Board *b, int depth) {
    if (depth == 0) return 1;

    MoveList ml;
    generate_moves(b, &ml);
    uint64_t nodes = 0;

    for (int i = 0; i < ml.count; i++) {
        if (!move_is_legal(b, ml.moves[i])) continue;
        board_make_move(b, ml.moves[i]);
        nodes += perft(b, depth - 1);
        board_unmake_move(b);
    }
    return nodes;
}

void perft_divide(Board *b, int depth) {
    MoveList ml;
    generate_moves(b, &ml);
    uint64_t total = 0;

    for (int i = 0; i < ml.count; i++) {
        if (!move_is_legal(b, ml.moves[i])) continue;
        board_make_move(b, ml.moves[i]);
        uint64_t nodes = perft(b, depth - 1);
        board_unmake_move(b);
        char buf[8];
        move_to_str(ml.moves[i], buf);
        printf("%s: %llu\n", buf, (unsigned long long)nodes);
        total += nodes;
    }
    printf("\nTotal: %llu\n", (unsigned long long)total);
}
