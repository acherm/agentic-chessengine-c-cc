#ifndef TYPES_H
#define TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef uint64_t Bitboard;
typedef uint16_t Move;

enum Color { WHITE, BLACK, COLOR_NB = 2 };
enum PieceType { PAWN, KNIGHT, BISHOP, ROOK, QUEEN, KING, PIECE_TYPE_NB = 6, NO_PIECE_TYPE = 6 };
enum Piece {
    W_PAWN, W_KNIGHT, W_BISHOP, W_ROOK, W_QUEEN, W_KING,
    B_PAWN, B_KNIGHT, B_BISHOP, B_ROOK, B_QUEEN, B_KING,
    PIECE_NB = 12, NO_PIECE = 12
};

enum Square {
    A1, B1, C1, D1, E1, F1, G1, H1,
    A2, B2, C2, D2, E2, F2, G2, H2,
    A3, B3, C3, D3, E3, F3, G3, H3,
    A4, B4, C4, D4, E4, F4, G4, H4,
    A5, B5, C5, D5, E5, F5, G5, H5,
    A6, B6, C6, D6, E6, F6, G6, H6,
    A7, B7, C7, D7, E7, F7, G7, H7,
    A8, B8, C8, D8, E8, F8, G8, H8,
    SQUARE_NB = 64, NO_SQUARE = 64
};

enum {
    RANK_1, RANK_2, RANK_3, RANK_4, RANK_5, RANK_6, RANK_7, RANK_8
};

enum {
    FILE_A, FILE_B, FILE_C, FILE_D, FILE_E, FILE_F, FILE_G, FILE_H
};

/* Move flags (4 bits) */
enum MoveFlag {
    MOVE_QUIET      = 0,
    MOVE_DOUBLE_PUSH = 1,
    MOVE_KING_CASTLE = 2,
    MOVE_QUEEN_CASTLE = 3,
    MOVE_CAPTURE    = 4,
    MOVE_EP_CAPTURE = 5,
    MOVE_PROMO_N    = 8,
    MOVE_PROMO_B    = 9,
    MOVE_PROMO_R    = 10,
    MOVE_PROMO_Q    = 11,
    MOVE_PROMO_CAPTURE_N = 12,
    MOVE_PROMO_CAPTURE_B = 13,
    MOVE_PROMO_CAPTURE_R = 14,
    MOVE_PROMO_CAPTURE_Q = 15
};

/* Castling rights bitmask */
enum CastlingRight {
    NO_CASTLING = 0,
    WHITE_OO    = 1,
    WHITE_OOO   = 2,
    BLACK_OO    = 4,
    BLACK_OOO   = 8,
    ALL_CASTLING = 15
};

/* Score definitions */
#define VALUE_INFINITE 32000
#define VALUE_MATE     31000
#define VALUE_MATE_IN_MAX_PLY (VALUE_MATE - 128)
#define VALUE_NONE     32001
#define MAX_PLY        128
#define MAX_MOVES      256
#define MAX_GAME_PLY   1024

static inline int square_of(int rank, int file) { return rank * 8 + file; }
static inline int rank_of(int sq) { return sq >> 3; }
static inline int file_of(int sq) { return sq & 7; }
static inline int make_piece(int color, int piece_type) { return color * 6 + piece_type; }
static inline int piece_type_of(int piece) { return piece % 6; }
static inline int color_of_piece(int piece) { return piece / 6; }

static inline const char* square_to_str(int sq) {
    static char buf[4];
    buf[0] = 'a' + file_of(sq);
    buf[1] = '1' + rank_of(sq);
    buf[2] = '\0';
    return buf;
}

#endif
