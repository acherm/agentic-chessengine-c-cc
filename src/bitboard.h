#ifndef BITBOARD_H
#define BITBOARD_H

#include "types.h"

/* Bitboard constants */
#define BB_EMPTY      0ULL
#define BB_ALL        0xFFFFFFFFFFFFFFFFULL
#define BB_FILE_A     0x0101010101010101ULL
#define BB_FILE_B     0x0202020202020202ULL
#define BB_FILE_G     0x4040404040404040ULL
#define BB_FILE_H     0x8080808080808080ULL
#define BB_NOT_FILE_A 0xFEFEFEFEFEFEFEFEULL
#define BB_NOT_FILE_H 0x7F7F7F7F7F7F7F7FULL
#define BB_RANK_1     0x00000000000000FFULL
#define BB_RANK_2     0x000000000000FF00ULL
#define BB_RANK_3     0x0000000000FF0000ULL
#define BB_RANK_4     0x00000000FF000000ULL
#define BB_RANK_5     0x000000FF00000000ULL
#define BB_RANK_6     0x0000FF0000000000ULL
#define BB_RANK_7     0x00FF000000000000ULL
#define BB_RANK_8     0xFF00000000000000ULL

extern Bitboard RankBB[8];
extern Bitboard FileBB[8];

/* Attack tables */
extern Bitboard PawnAttacks[2][64];
extern Bitboard KnightAttacks[64];
extern Bitboard KingAttacks[64];
extern Bitboard BetweenBB[64][64];
extern Bitboard LineBB[64][64];

/* Bit manipulation */
static inline int popcount(Bitboard b) { return __builtin_popcountll(b); }
static inline int lsb(Bitboard b) { return __builtin_ctzll(b); }
static inline int msb(Bitboard b) { return 63 - __builtin_clzll(b); }
static inline int pop_lsb(Bitboard *b) {
    int sq = lsb(*b);
    *b &= *b - 1;
    return sq;
}
static inline Bitboard square_bb(int sq) { return 1ULL << sq; }

/* Sliding piece attacks (magic bitboards) */
Bitboard bishop_attacks(int sq, Bitboard occ);
Bitboard rook_attacks(int sq, Bitboard occ);
static inline Bitboard queen_attacks(int sq, Bitboard occ) {
    return bishop_attacks(sq, occ) | rook_attacks(sq, occ);
}

/* Init */
void bitboard_init(void);
void print_bitboard(Bitboard b);

#endif
