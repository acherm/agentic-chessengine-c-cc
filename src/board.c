#include "board.h"
#include <time.h>

uint64_t ZobristPieces[12][64];
uint64_t ZobristCastling[16];
uint64_t ZobristEP[64];
uint64_t ZobristSide;
int CastlingRightsMask[64];

/* Simple PRNG for Zobrist key generation */
static uint64_t rand_state = 1070372ull;

static uint64_t rand64(void) {
    rand_state ^= rand_state >> 12;
    rand_state ^= rand_state << 25;
    rand_state ^= rand_state >> 27;
    return rand_state * 2685821657736338717ULL;
}

void zobrist_init(void) {
    rand_state = 1070372ull;
    for (int p = 0; p < 12; p++)
        for (int sq = 0; sq < 64; sq++)
            ZobristPieces[p][sq] = rand64();
    for (int i = 0; i < 16; i++)
        ZobristCastling[i] = rand64();
    for (int sq = 0; sq < 64; sq++)
        ZobristEP[sq] = rand64();
    ZobristSide = rand64();

    /* Castling rights mask: when a piece moves from/to a square, AND rights with this */
    for (int sq = 0; sq < 64; sq++)
        CastlingRightsMask[sq] = ALL_CASTLING;
    CastlingRightsMask[A1] &= ~WHITE_OOO;
    CastlingRightsMask[H1] &= ~WHITE_OO;
    CastlingRightsMask[E1] &= ~(WHITE_OO | WHITE_OOO);
    CastlingRightsMask[A8] &= ~BLACK_OOO;
    CastlingRightsMask[H8] &= ~BLACK_OO;
    CastlingRightsMask[E8] &= ~(BLACK_OO | BLACK_OOO);
}

uint64_t board_compute_hash(const Board *b) {
    uint64_t h = 0;
    for (int p = 0; p < 12; p++) {
        Bitboard bb = b->pieces[p];
        while (bb) {
            int sq = pop_lsb(&bb);
            h ^= ZobristPieces[p][sq];
        }
    }
    h ^= ZobristCastling[b->castling];
    if (b->ep_square != NO_SQUARE) {
        /* Only hash EP if the side to move has a pawn that can actually capture */
        int ep = b->ep_square;
        Bitboard stm_pawns = b->pieces[make_piece(b->side, PAWN)];
        if (PawnAttacks[b->side ^ 1][ep] & stm_pawns)
            h ^= ZobristEP[ep];
    }
    if (b->side == BLACK) h ^= ZobristSide;
    return h;
}

void board_set_fen(Board *b, const char *fen) {
    memset(b, 0, sizeof(Board));
    for (int i = 0; i < 64; i++) b->mailbox[i] = NO_PIECE;
    b->ep_square = NO_SQUARE;

    const char *p = fen;
    int sq = 56; /* Start from a8 */

    /* 1. Piece placement */
    while (*p && *p != ' ') {
        if (*p == '/') {
            sq -= 16; /* Go to next rank down */
        } else if (*p >= '1' && *p <= '8') {
            sq += (*p - '0');
        } else {
            int piece = NO_PIECE;
            switch (*p) {
                case 'P': piece = W_PAWN; break;
                case 'N': piece = W_KNIGHT; break;
                case 'B': piece = W_BISHOP; break;
                case 'R': piece = W_ROOK; break;
                case 'Q': piece = W_QUEEN; break;
                case 'K': piece = W_KING; break;
                case 'p': piece = B_PAWN; break;
                case 'n': piece = B_KNIGHT; break;
                case 'b': piece = B_BISHOP; break;
                case 'r': piece = B_ROOK; break;
                case 'q': piece = B_QUEEN; break;
                case 'k': piece = B_KING; break;
            }
            if (piece != NO_PIECE) {
                b->pieces[piece] |= square_bb(sq);
                b->colors[color_of_piece(piece)] |= square_bb(sq);
                b->mailbox[sq] = piece;
                sq++;
            }
        }
        p++;
    }

    b->occupied = b->colors[WHITE] | b->colors[BLACK];

    /* 2. Side to move */
    if (*p) p++;
    b->side = (*p == 'b') ? BLACK : WHITE;
    if (*p) p++;

    /* 3. Castling */
    if (*p) p++;
    b->castling = NO_CASTLING;
    while (*p && *p != ' ') {
        switch (*p) {
            case 'K': b->castling |= WHITE_OO; break;
            case 'Q': b->castling |= WHITE_OOO; break;
            case 'k': b->castling |= BLACK_OO; break;
            case 'q': b->castling |= BLACK_OOO; break;
        }
        p++;
    }

    /* 4. En passant */
    if (*p) p++;
    if (*p && *p != '-') {
        int file = p[0] - 'a';
        int rank = p[1] - '1';
        b->ep_square = square_of(rank, file);
        p += 2;
    } else {
        if (*p) p++;
    }

    /* 5. Halfmove clock */
    if (*p) p++;
    b->halfmove = 0;
    while (*p && *p != ' ') {
        b->halfmove = b->halfmove * 10 + (*p - '0');
        p++;
    }

    /* 6. Fullmove number */
    if (*p) p++;
    b->fullmove = 0;
    while (*p && *p >= '0' && *p <= '9') {
        b->fullmove = b->fullmove * 10 + (*p - '0');
        p++;
    }
    if (b->fullmove == 0) b->fullmove = 1;

    b->ply = 0;
    b->game_ply = 0;
    b->hash = board_compute_hash(b);
}

void board_startpos(Board *b) {
    board_set_fen(b, START_FEN);
}

void board_print(const Board *b) {
    const char piece_chars[] = "PNBRQKpnbrqk";
    printf("\n");
    for (int r = 7; r >= 0; r--) {
        printf("  %d  ", r + 1);
        for (int f = 0; f < 8; f++) {
            int pc = b->mailbox[square_of(r, f)];
            printf("%c ", pc == NO_PIECE ? '.' : piece_chars[pc]);
        }
        printf("\n");
    }
    printf("     a b c d e f g h\n\n");
    printf("  Side: %s  Castling: %c%c%c%c  EP: %s  Halfmove: %d\n",
           b->side == WHITE ? "white" : "black",
           (b->castling & WHITE_OO) ? 'K' : '-',
           (b->castling & WHITE_OOO) ? 'Q' : '-',
           (b->castling & BLACK_OO) ? 'k' : '-',
           (b->castling & BLACK_OOO) ? 'q' : '-',
           b->ep_square == NO_SQUARE ? "-" : square_to_str(b->ep_square),
           b->halfmove);
    printf("  Hash: %016llx\n\n", (unsigned long long)b->hash);
}

/* Helper: add/remove piece */
static inline void put_piece(Board *b, int piece, int sq) {
    b->pieces[piece] |= square_bb(sq);
    b->colors[color_of_piece(piece)] |= square_bb(sq);
    b->occupied |= square_bb(sq);
    b->mailbox[sq] = piece;
    b->hash ^= ZobristPieces[piece][sq];
}

static inline void remove_piece(Board *b, int piece, int sq) {
    b->pieces[piece] &= ~square_bb(sq);
    b->colors[color_of_piece(piece)] &= ~square_bb(sq);
    b->occupied &= ~square_bb(sq);
    b->mailbox[sq] = NO_PIECE;
    b->hash ^= ZobristPieces[piece][sq];
}

static inline void move_piece(Board *b, int piece, int from, int to) {
    Bitboard fromto = square_bb(from) | square_bb(to);
    b->pieces[piece] ^= fromto;
    b->colors[color_of_piece(piece)] ^= fromto;
    b->occupied ^= fromto;
    b->mailbox[from] = NO_PIECE;
    b->mailbox[to] = piece;
    b->hash ^= ZobristPieces[piece][from] ^ ZobristPieces[piece][to];
}

void board_make_move(Board *b, Move m) {
    /* Save undo info */
    UndoInfo *u = &b->history[b->game_ply];
    u->move = m;
    u->castling = b->castling;
    u->ep_square = b->ep_square;
    u->halfmove = b->halfmove;
    u->hash = b->hash;

    int from = move_from(m);
    int to = move_to(m);
    int flags = move_flags(m);
    int piece = b->mailbox[from];
    int captured = b->mailbox[to];
    int us = b->side;
    int them = us ^ 1;

    u->captured_piece = captured;

    /* Remove EP hash if set */
    if (b->ep_square != NO_SQUARE) {
        /* Check if EP was hashed: the side to move (us) must have pawns that can capture */
        Bitboard our_pawns = b->pieces[make_piece(us, PAWN)];
        if (PawnAttacks[them][b->ep_square] & our_pawns)
            b->hash ^= ZobristEP[b->ep_square];
    }

    b->halfmove++;
    if (piece_type_of(piece) == PAWN) b->halfmove = 0;

    /* Handle captures */
    if (flags == MOVE_EP_CAPTURE) {
        int cap_sq = us == WHITE ? to - 8 : to + 8;
        int cap_piece = make_piece(them, PAWN);
        remove_piece(b, cap_piece, cap_sq);
        move_piece(b, piece, from, to);
        u->captured_piece = cap_piece;
    } else {
        if (captured != NO_PIECE) {
            remove_piece(b, captured, to);
            b->halfmove = 0;
        }
        if (move_is_promotion(m)) {
            int promo_piece = make_piece(us, move_promo_piece_type(m));
            remove_piece(b, piece, from);
            put_piece(b, promo_piece, to);
        } else {
            move_piece(b, piece, from, to);
        }
    }

    /* Castling: move the rook */
    if (flags == MOVE_KING_CASTLE) {
        int rook = make_piece(us, ROOK);
        if (us == WHITE) move_piece(b, rook, H1, F1);
        else move_piece(b, rook, H8, F8);
    } else if (flags == MOVE_QUEEN_CASTLE) {
        int rook = make_piece(us, ROOK);
        if (us == WHITE) move_piece(b, rook, A1, D1);
        else move_piece(b, rook, A8, D8);
    }

    /* Update castling rights */
    b->hash ^= ZobristCastling[b->castling];
    b->castling &= CastlingRightsMask[from] & CastlingRightsMask[to];
    b->hash ^= ZobristCastling[b->castling];

    /* Update en passant */
    b->ep_square = NO_SQUARE;
    if (flags == MOVE_DOUBLE_PUSH) {
        int ep = us == WHITE ? from + 8 : from - 8;
        /* Only set EP if enemy pawn can capture */
        Bitboard enemy_pawns = b->pieces[make_piece(them, PAWN)];
        if (PawnAttacks[us][ep] & enemy_pawns) {
            b->ep_square = ep;
            b->hash ^= ZobristEP[ep];
        }
    }

    /* Switch side */
    b->side ^= 1;
    b->hash ^= ZobristSide;

    if (us == BLACK) b->fullmove++;

    b->game_ply++;
    b->ply++;
}

void board_unmake_move(Board *b) {
    b->game_ply--;
    b->ply--;

    UndoInfo *u = &b->history[b->game_ply];
    Move m = u->move;
    int from = move_from(m);
    int to = move_to(m);
    int flags = move_flags(m);
    int us = b->side ^ 1; /* Side that made the move */

    /* Switch side back */
    b->side ^= 1;

    if (flags == MOVE_EP_CAPTURE) {
        int moving = make_piece(us, PAWN);
        move_piece(b, moving, to, from);
        int cap_sq = us == WHITE ? to - 8 : to + 8;
        put_piece(b, u->captured_piece, cap_sq);
    } else if (move_is_promotion(m)) {
        int promo_piece = make_piece(us, move_promo_piece_type(m));
        remove_piece(b, promo_piece, to);
        put_piece(b, make_piece(us, PAWN), from);
        if (u->captured_piece != NO_PIECE)
            put_piece(b, u->captured_piece, to);
    } else {
        int moving = b->mailbox[to];
        move_piece(b, moving, to, from);
        if (u->captured_piece != NO_PIECE)
            put_piece(b, u->captured_piece, to);
    }

    /* Undo castling rook move */
    if (flags == MOVE_KING_CASTLE) {
        int rook = make_piece(us, ROOK);
        if (us == WHITE) move_piece(b, rook, F1, H1);
        else move_piece(b, rook, F8, H8);
    } else if (flags == MOVE_QUEEN_CASTLE) {
        int rook = make_piece(us, ROOK);
        if (us == WHITE) move_piece(b, rook, D1, A1);
        else move_piece(b, rook, D8, A8);
    }

    b->castling = u->castling;
    b->ep_square = u->ep_square;
    b->halfmove = u->halfmove;
    b->hash = u->hash;

    if (us == BLACK) b->fullmove--;
}

void board_make_null_move(Board *b) {
    UndoInfo *u = &b->history[b->game_ply];
    u->move = MOVE_NONE;
    u->castling = b->castling;
    u->ep_square = b->ep_square;
    u->halfmove = b->halfmove;
    u->hash = b->hash;
    u->captured_piece = NO_PIECE;

    if (b->ep_square != NO_SQUARE) {
        int us = b->side;
        int them = us ^ 1;
        /* The side to move (us) can capture EP; check our pawns */
        Bitboard our_pawns = b->pieces[make_piece(us, PAWN)];
        if (PawnAttacks[them][b->ep_square] & our_pawns)
            b->hash ^= ZobristEP[b->ep_square];
        b->ep_square = NO_SQUARE;
    }

    b->side ^= 1;
    b->hash ^= ZobristSide;
    b->game_ply++;
    b->ply++;
}

void board_unmake_null_move(Board *b) {
    b->game_ply--;
    b->ply--;
    UndoInfo *u = &b->history[b->game_ply];
    b->side ^= 1;
    b->castling = u->castling;
    b->ep_square = u->ep_square;
    b->halfmove = u->halfmove;
    b->hash = u->hash;
}

bool is_square_attacked(const Board *b, int sq, int by_color) {
    if (PawnAttacks[by_color ^ 1][sq] & b->pieces[make_piece(by_color, PAWN)]) return true;
    if (KnightAttacks[sq] & b->pieces[make_piece(by_color, KNIGHT)]) return true;
    if (KingAttacks[sq] & b->pieces[make_piece(by_color, KING)]) return true;
    if (bishop_attacks(sq, b->occupied) & (b->pieces[make_piece(by_color, BISHOP)] | b->pieces[make_piece(by_color, QUEEN)])) return true;
    if (rook_attacks(sq, b->occupied) & (b->pieces[make_piece(by_color, ROOK)] | b->pieces[make_piece(by_color, QUEEN)])) return true;
    return false;
}

bool board_in_check(const Board *b) {
    int king_sq = lsb(b->pieces[make_piece(b->side, KING)]);
    return is_square_attacked(b, king_sq, b->side ^ 1);
}

bool board_is_repetition(const Board *b) {
    /* Check for repetition going back through the history */
    int start = b->game_ply - 2;
    int limit = b->game_ply - b->halfmove;
    if (limit < 0) limit = 0;
    for (int i = start; i >= limit; i -= 2) {
        if (b->history[i].hash == b->hash)
            return true;
    }
    return false;
}
