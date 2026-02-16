#include "evaluate.h"

/*
 * PeSTO evaluation tables (Texel-tuned values)
 * Tables are from white's perspective, A1=index 0, H8=index 63
 */

/* Piece base values [midgame, endgame] */
static const int PieceValueMG[6] = { 82, 337, 365, 477, 1025, 0 };
static const int PieceValueEG[6] = { 94, 281, 297, 512, 936, 0 };

/* PeSTO piece-square tables (midgame) */
static const int mg_pawn_table[64] = {
      0,   0,   0,   0,   0,   0,  0,   0,
     98, 134,  61,  95,  68, 126, 34, -11,
     -6,   7,  26,  31,  65,  56, 25, -20,
    -14,  13,   6,  21,  23,  12, 17, -23,
    -27,  -2,  -5,  12,  17,   6, 10, -25,
    -26,  -4,  -4, -10,   3,   3, 33, -12,
    -35,  -1, -20, -23, -15,  24, 38, -22,
      0,   0,   0,   0,   0,   0,  0,   0,
};

static const int eg_pawn_table[64] = {
      0,   0,   0,   0,   0,   0,   0,   0,
    178, 173, 158, 134, 147, 132, 165, 187,
     94, 100,  85,  67,  56,  53,  82,  84,
     32,  24,  13,   5,  -2,   4,  17,  17,
     13,   9,  -3,  -7,  -7,  -8,   3,  -1,
      4,   7,  -6,   1,   0,  -5,  -1,  -8,
     13,   8,   8,  10,  13,   0,   2,  -7,
      0,   0,   0,   0,   0,   0,   0,   0,
};

static const int mg_knight_table[64] = {
    -167, -89, -34, -49,  61, -97, -15, -107,
     -73, -41,  72,  36,  23,  62,   7,  -17,
     -47,  60,  37,  65,  84, 129,  73,   44,
      -9,  17,  19,  53,  37,  69,  18,   22,
     -13,   4,  16,  13,  28,  19,  21,   -8,
     -23,  -9,  12,  10,  19,  17,  25,  -16,
     -29, -53, -12,  -3,  -1,  18, -14,  -19,
    -105, -21, -58, -33, -17, -28, -19,  -23,
};

static const int eg_knight_table[64] = {
    -58, -38, -13, -28, -31, -27, -63, -99,
    -25,  -8, -25,  -2,  -9, -25, -24, -52,
    -24, -20,  10,   9,  -1,  -9, -19, -41,
    -17,   3,  22,  22,  22,  11,   8, -18,
    -18,  -6,  16,  25,  16,  17,   4, -18,
    -23,  -3,  -1,  15,  10,  -3, -20, -22,
    -42, -20, -10,  -5,  -2, -20, -23, -44,
    -29, -51, -23, -15, -22, -18, -50, -64,
};

static const int mg_bishop_table[64] = {
    -29,   4, -82, -37, -25, -42,   7,  -8,
    -26,  16, -18, -13,  30,  59,  18, -47,
    -16,  37,  43,  40,  35,  50,  37,  -2,
     -4,   5,  19,  50,  37,  37,   7,  -2,
     -6,  13,  13,  26,  34,  12,  10,   4,
      0,  15,  15,  15,  14,  27,  18,  10,
      4,  15,  16,   0,   7,  21,  33,   1,
    -33,  -3, -14, -21, -13, -12, -39, -21,
};

static const int eg_bishop_table[64] = {
    -14, -21, -11,  -8, -7,  -9, -17, -24,
     -8,  -4,   7, -12, -3, -13,  -4, -14,
      2,  -8,   0,  -1, -2,   6,   0,   4,
     -3,   9,  12,   9, 14,  10,   3,   2,
     -6,   3,  13,  19,  7,  10,  -3,  -9,
    -12,  -3,   8,  10, 13,   3,  -7, -15,
    -14, -18,  -7,  -1,  4,  -9, -15, -27,
    -23,  -9, -23,  -5, -9, -16,  -5, -17,
};

static const int mg_rook_table[64] = {
     32,  42,  32,  51, 63,  9,  31,  43,
     27,  32,  58,  62, 80, 67,  26,  44,
     -5,  19,  26,  36, 17, 45,  61,  16,
    -24, -11,   7,  26, 24, 35,  -8, -20,
    -36, -26, -12,  -1,  9, -7,   6, -23,
    -45, -25, -16, -17,  3,  0,  -5, -33,
    -44, -16, -20,  -9, -1, 11,  -6, -71,
    -19, -13,   1,  17, 16,  7, -37, -26,
};

static const int eg_rook_table[64] = {
    13, 10, 18, 15, 12,  12,   8,   5,
    11, 13, 13, 11, -3,   3,   8,   3,
     7,  7,  7,  5,  4,  -3,  -5,  -3,
     4,  3, 13,  1,  2,   1,  -1,   2,
     3,  5,  8,  4, -5,  -6,  -8, -11,
    -4,  0, -5, -1, -7, -12,  -8, -16,
    -6, -6,  0,  2, -9,  -9, -11,  -3,
    -9,  2,  3, -1, -5, -13,   4, -20,
};

static const int mg_queen_table[64] = {
    -28,   0,  29,  12,  59,  44,  43,  45,
    -24, -39,  -5,   1, -16,  57,  28,  54,
    -13, -17,   7,   8,  29,  56,  47,  57,
    -27, -27, -16, -16,  -1,  17,  -2,   1,
     -9, -26,  -9, -10,  -2,  -4,   3,  -3,
    -14,   2, -11,  -2,  -5,   2,  14,   5,
    -35,  -8,  11,   2,   8,  15,  -3,   1,
     -1, -18,  -9,  11, -25, -31, -50, -27,
};

static const int eg_queen_table[64] = {
     -9,  22,  22,  27,  27,  19,  10,  20,
    -17,  20,  32,  41,  58,  25,  30,   0,
    -20,   6,   9,  49,  47,  35,  19,   9,
      3,  22,  24,  45,  57,  40,  57,  36,
    -18,  28,  19,  47,  31,  34,  39,  23,
    -16, -27,  15,   6,   9,  17,  10,   5,
    -22, -23, -30, -16, -16, -23, -36, -32,
    -33, -28, -22, -43,  -5, -32, -20, -41,
};

static const int mg_king_table[64] = {
    -65,  23,  16, -15, -56, -34,   2,  13,
     29,  -1, -20,  -7,  -8,  -4, -38, -29,
     -9,  24,   2, -16, -20,   6,  22, -22,
    -17, -20, -12, -27, -30, -25, -14, -36,
    -49,  -1, -27, -39, -46, -44, -33, -51,
    -14, -14, -22, -46, -44, -30, -15, -27,
      1,   7,  -8, -64, -43, -16,   9,   8,
    -15,  36,  12, -54,   8, -28,  24,  14,
};

static const int eg_king_table[64] = {
    -74, -35, -18, -18, -11,  15,   4, -17,
    -12,  17,  14,  17,  17,  38,  23,  11,
     10,  17,  23,  15,  20,  45,  44,  13,
     -8,  22,  24,  27,  26,  33,  26,   3,
    -18,  -4,  21,  24,  27,  23,   9, -11,
    -19,  -3,  11,  21,  23,  16,   7,  -9,
    -27, -11,   4,  13,  14,   4,  -5, -17,
    -53, -34, -21, -11, -28, -14, -24, -43,
};

/* Pointers for easy indexing: [piece_type][square] */
static const int *mg_pesto[6] = {
    mg_pawn_table, mg_knight_table, mg_bishop_table,
    mg_rook_table, mg_queen_table, mg_king_table
};
static const int *eg_pesto[6] = {
    eg_pawn_table, eg_knight_table, eg_bishop_table,
    eg_rook_table, eg_queen_table, eg_king_table
};

/* Phase weights per piece type */
static const int PhaseWeight[6] = { 0, 1, 1, 2, 4, 0 };
#define TOTAL_PHASE 24

/* Mirror table for black pieces */
static const int Mirror[64] = {
    56, 57, 58, 59, 60, 61, 62, 63,
    48, 49, 50, 51, 52, 53, 54, 55,
    40, 41, 42, 43, 44, 45, 46, 47,
    32, 33, 34, 35, 36, 37, 38, 39,
    24, 25, 26, 27, 28, 29, 30, 31,
    16, 17, 18, 19, 20, 21, 22, 23,
     8,  9, 10, 11, 12, 13, 14, 15,
     0,  1,  2,  3,  4,  5,  6,  7,
};

int evaluate(const Board *b) {
    int mg[2] = {0, 0};
    int eg[2] = {0, 0};
    int phase = 0;

    for (int p = 0; p < 12; p++) {
        int pt = piece_type_of(p);
        int color = color_of_piece(p);
        Bitboard bb = b->pieces[p];
        while (bb) {
            int sq = pop_lsb(&bb);
            int idx = color == WHITE ? sq : Mirror[sq];
            mg[color] += PieceValueMG[pt] + mg_pesto[pt][idx];
            eg[color] += PieceValueEG[pt] + eg_pesto[pt][idx];
            phase += PhaseWeight[pt];
        }
    }

    /* Pawn structure evaluation */
    for (int color = 0; color < 2; color++) {
        Bitboard pawns = b->pieces[make_piece(color, PAWN)];
        Bitboard own_pawns = pawns;

        while (pawns) {
            int sq = pop_lsb(&pawns);
            int f = file_of(sq);
            int r = color == WHITE ? rank_of(sq) : 7 - rank_of(sq);

            /* Doubled pawns */
            Bitboard file_mask = FileBB[f] & own_pawns;
            if (popcount(file_mask) > 1) {
                /* Only penalize once per extra pawn */
                Bitboard ahead = color == WHITE ?
                    file_mask & ~((1ULL << (sq + 1)) - 1) :
                    file_mask & ((1ULL << sq) - 1);
                if (ahead) {
                    mg[color] -= 5;
                    eg[color] -= 10;
                }
            }

            /* Isolated pawns */
            Bitboard adjacent_files = 0;
            if (f > 0) adjacent_files |= FileBB[f - 1];
            if (f < 7) adjacent_files |= FileBB[f + 1];
            if (!(adjacent_files & own_pawns)) {
                mg[color] -= 10;
                eg[color] -= 15;
            }

            /* Passed pawns */
            Bitboard enemy_pawns = b->pieces[make_piece(color ^ 1, PAWN)];
            Bitboard front_span;
            if (color == WHITE) {
                front_span = BB_EMPTY;
                for (int rr = rank_of(sq) + 1; rr <= 7; rr++)
                    front_span |= RankBB[rr];
            } else {
                front_span = BB_EMPTY;
                for (int rr = rank_of(sq) - 1; rr >= 0; rr--)
                    front_span |= RankBB[rr];
            }
            Bitboard block_mask = front_span & (FileBB[f] | adjacent_files);
            if (!(block_mask & enemy_pawns)) {
                /* Passed pawn bonus by rank */
                static const int passed_bonus_mg[8] = {0, 5, 10, 20, 35, 60, 100, 0};
                static const int passed_bonus_eg[8] = {0, 10, 20, 40, 70, 120, 200, 0};
                int pp_mg = passed_bonus_mg[r];
                int pp_eg = passed_bonus_eg[r];

                /* Protected passed pawn: +50% bonus if supported by own pawn */
                if (PawnAttacks[color ^ 1][sq] & own_pawns) {
                    pp_mg += pp_mg / 2;
                    pp_eg += pp_eg / 2;
                }

                mg[color] += pp_mg;
                eg[color] += pp_eg;
            }
        }
    }

    /* Bishop pair bonus */
    for (int color = 0; color < 2; color++) {
        if (popcount(b->pieces[make_piece(color, BISHOP)]) >= 2) {
            mg[color] += 30;
            eg[color] += 50;
        }
    }

    /* King safety - pawn shield */
    for (int color = 0; color < 2; color++) {
        int king_sq = lsb(b->pieces[make_piece(color, KING)]);
        int kf = file_of(king_sq);
        int kr = rank_of(king_sq);
        Bitboard own_pawns = b->pieces[make_piece(color, PAWN)];

        /* Check pawn shield in front of king */
        for (int df = -1; df <= 1; df++) {
            int f = kf + df;
            if (f < 0 || f > 7) continue;
            Bitboard file_pawns = FileBB[f] & own_pawns;
            if (color == WHITE) {
                Bitboard shield = file_pawns & (RankBB[kr + 1] | (kr + 2 <= 7 ? RankBB[kr + 2] : 0));
                if (!shield) mg[color] -= 10;
            } else {
                Bitboard shield = file_pawns & (RankBB[kr - 1] | (kr - 2 >= 0 ? RankBB[kr - 2] : 0));
                if (!shield) mg[color] -= 10;
            }
        }

        /* Open file near king penalty */
        for (int df = -1; df <= 1; df++) {
            int f = kf + df;
            if (f < 0 || f > 7) continue;
            if (!(FileBB[f] & own_pawns)) {
                mg[color] -= 15;
            }
        }
    }

    /* Mobility + piece placement */
    for (int color = 0; color < 2; color++) {
        Bitboard occ = b->occupied;
        Bitboard friendly = b->colors[color];
        Bitboard own_pawns = b->pieces[make_piece(color, PAWN)];
        Bitboard enemy_pawns = b->pieces[make_piece(color ^ 1, PAWN)];

        /* Knight mobility + outposts */
        Bitboard knights = b->pieces[make_piece(color, KNIGHT)];
        while (knights) {
            int sq = pop_lsb(&knights);
            int mob = popcount(KnightAttacks[sq] & ~friendly);
            mg[color] += (mob - 4) * 4;
            eg[color] += (mob - 4) * 4;

            /* Knight outpost: on ranks 4-6 (relative), supported by own pawn,
               can't be attacked by enemy pawns */
            int rel_rank = color == WHITE ? rank_of(sq) : 7 - rank_of(sq);
            if (rel_rank >= 3 && rel_rank <= 5) {
                /* Supported by own pawn? */
                if (PawnAttacks[color ^ 1][sq] & own_pawns) {
                    /* Can enemy pawns attack this square? */
                    int f = file_of(sq);
                    Bitboard adjacent_files = 0;
                    if (f > 0) adjacent_files |= FileBB[f - 1];
                    if (f < 7) adjacent_files |= FileBB[f + 1];
                    Bitboard front_span;
                    if (color == WHITE) {
                        front_span = BB_EMPTY;
                        for (int rr = rank_of(sq); rr <= 7; rr++)
                            front_span |= RankBB[rr];
                    } else {
                        front_span = BB_EMPTY;
                        for (int rr = rank_of(sq); rr >= 0; rr--)
                            front_span |= RankBB[rr];
                    }
                    if (!(adjacent_files & front_span & enemy_pawns)) {
                        mg[color] += 25;
                        eg[color] += 15;
                    }
                }
            }
        }

        /* Bishop mobility */
        Bitboard bishops = b->pieces[make_piece(color, BISHOP)];
        while (bishops) {
            int sq = pop_lsb(&bishops);
            int mob = popcount(bishop_attacks(sq, occ) & ~friendly);
            mg[color] += (mob - 7) * 3;
            eg[color] += (mob - 7) * 3;
        }

        /* Rook mobility + open files + 7th rank */
        Bitboard rooks = b->pieces[make_piece(color, ROOK)];
        while (rooks) {
            int sq = pop_lsb(&rooks);
            int mob = popcount(rook_attacks(sq, occ) & ~friendly);
            mg[color] += (mob - 7) * 2;
            eg[color] += (mob - 7) * 3;

            int f = file_of(sq);
            /* Rook on open file (no pawns of either side) */
            if (!(FileBB[f] & own_pawns) && !(FileBB[f] & enemy_pawns)) {
                mg[color] += 25;
                eg[color] += 15;
            }
            /* Rook on semi-open file (no own pawns, enemy pawn present) */
            else if (!(FileBB[f] & own_pawns)) {
                mg[color] += 12;
                eg[color] += 8;
            }

            /* Rook on 7th rank (relative) */
            int rel_rank = color == WHITE ? rank_of(sq) : 7 - rank_of(sq);
            if (rel_rank == 6) {
                mg[color] += 20;
                eg[color] += 30;
            }
        }

        /* Queen mobility */
        Bitboard queens = b->pieces[make_piece(color, QUEEN)];
        while (queens) {
            int sq = pop_lsb(&queens);
            int mob = popcount(queen_attacks(sq, occ) & ~friendly);
            mg[color] += (mob - 14) * 1;
            eg[color] += (mob - 14) * 2;
        }
    }

    /* King safety - attack units */
    for (int color = 0; color < 2; color++) {
        int enemy = color ^ 1;
        int king_sq = lsb(b->pieces[make_piece(color, KING)]);
        Bitboard king_zone = KingAttacks[king_sq] | square_bb(king_sq);
        Bitboard occ = b->occupied;

        int attack_units = 0;
        int num_attackers = 0;

        /* Enemy knights attacking king zone */
        Bitboard knights = b->pieces[make_piece(enemy, KNIGHT)];
        while (knights) {
            int sq = pop_lsb(&knights);
            if (KnightAttacks[sq] & king_zone) {
                attack_units += 2;
                num_attackers++;
            }
        }

        /* Enemy bishops attacking king zone */
        Bitboard bishops = b->pieces[make_piece(enemy, BISHOP)];
        while (bishops) {
            int sq = pop_lsb(&bishops);
            if (bishop_attacks(sq, occ) & king_zone) {
                attack_units += 2;
                num_attackers++;
            }
        }

        /* Enemy rooks attacking king zone */
        Bitboard rooks = b->pieces[make_piece(enemy, ROOK)];
        while (rooks) {
            int sq = pop_lsb(&rooks);
            if (rook_attacks(sq, occ) & king_zone) {
                attack_units += 3;
                num_attackers++;
            }
        }

        /* Enemy queens attacking king zone */
        Bitboard queens = b->pieces[make_piece(enemy, QUEEN)];
        while (queens) {
            int sq = pop_lsb(&queens);
            if (queen_attacks(sq, occ) & king_zone) {
                attack_units += 5;
                num_attackers++;
            }
        }

        /* Apply quadratic penalty when 2+ attackers */
        if (num_attackers >= 2) {
            /* Quadratic penalty table (indexed by attack units, capped at 20) */
            static const int safety_table[21] = {
                0, 0, 1, 2, 4, 7, 11, 16, 22, 29,
                37, 46, 56, 67, 79, 92, 106, 121, 137, 154, 172
            };
            int idx = attack_units < 20 ? attack_units : 20;
            mg[color] -= safety_table[idx];
        }
    }

    /* Tapered eval */
    if (phase > TOTAL_PHASE) phase = TOTAL_PHASE;
    int mg_score = mg[b->side] - mg[b->side ^ 1];
    int eg_score = eg[b->side] - eg[b->side ^ 1];
    int score = (mg_score * phase + eg_score * (TOTAL_PHASE - phase)) / TOTAL_PHASE;

    return score;
}
