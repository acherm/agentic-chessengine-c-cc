#ifndef BOARD_H
#define BOARD_H

#include "types.h"
#include "bitboard.h"
#include "move.h"

/* Zobrist keys */
extern uint64_t ZobristPieces[12][64];
extern uint64_t ZobristCastling[16];
extern uint64_t ZobristEP[64];
extern uint64_t ZobristSide;

typedef struct {
    Move move;
    int captured_piece;
    int castling;
    int ep_square;
    int halfmove;
    uint64_t hash;
} UndoInfo;

typedef struct {
    Bitboard pieces[12];       /* Per-piece bitboards */
    Bitboard colors[2];        /* Per-color bitboards */
    Bitboard occupied;
    int mailbox[64];           /* Piece at each square (NO_PIECE if empty) */
    int side;                  /* Side to move */
    int castling;              /* Castling rights */
    int ep_square;             /* En passant target square (NO_SQUARE if none) */
    int halfmove;              /* Halfmove clock for 50-move rule */
    int fullmove;
    int ply;                   /* Search ply */
    int game_ply;              /* Total game ply (for history) */
    uint64_t hash;             /* Zobrist hash */
    UndoInfo history[MAX_GAME_PLY];
} Board;

void zobrist_init(void);
void board_set_fen(Board *b, const char *fen);
void board_startpos(Board *b);
void board_print(const Board *b);
uint64_t board_compute_hash(const Board *b);
bool board_is_repetition(const Board *b);

void board_make_move(Board *b, Move m);
void board_unmake_move(Board *b);
void board_make_null_move(Board *b);
void board_unmake_null_move(Board *b);

bool is_square_attacked(const Board *b, int sq, int by_color);
bool board_in_check(const Board *b);

/* Castling rights update table */
extern int CastlingRightsMask[64];

#define START_FEN "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"

#endif
