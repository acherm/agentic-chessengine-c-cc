#ifndef MOVE_H
#define MOVE_H

#include "types.h"

/*
 * Move encoding (16-bit):
 * bits  0-5:  from square
 * bits  6-11: to square
 * bits 12-15: flags
 */

#define MOVE_NONE 0

static inline Move move_encode(int from, int to, int flags) {
    return (Move)((flags << 12) | (to << 6) | from);
}

static inline int move_from(Move m) { return m & 0x3F; }
static inline int move_to(Move m) { return (m >> 6) & 0x3F; }
static inline int move_flags(Move m) { return (m >> 12) & 0xF; }
static inline bool move_is_capture(Move m) { return (m >> 12) & 4; }
static inline bool move_is_promotion(Move m) { return (m >> 12) & 8; }
static inline bool move_is_ep(Move m) { return move_flags(m) == MOVE_EP_CAPTURE; }
static inline bool move_is_castle(Move m) { return move_flags(m) == MOVE_KING_CASTLE || move_flags(m) == MOVE_QUEEN_CASTLE; }

static inline int move_promo_piece_type(Move m) {
    /* flags & 3 gives: 0=knight, 1=bishop, 2=rook, 3=queen */
    return KNIGHT + (move_flags(m) & 3);
}

static inline void move_to_str(Move m, char *buf) {
    if (m == MOVE_NONE) {
        buf[0] = '0'; buf[1] = '0'; buf[2] = '0'; buf[3] = '0'; buf[4] = '\0';
        return;
    }
    int from = move_from(m);
    int to = move_to(m);
    buf[0] = 'a' + file_of(from);
    buf[1] = '1' + rank_of(from);
    buf[2] = 'a' + file_of(to);
    buf[3] = '1' + rank_of(to);
    if (move_is_promotion(m)) {
        const char promo[] = "nbrq";
        buf[4] = promo[move_flags(m) & 3];
        buf[5] = '\0';
    } else {
        buf[4] = '\0';
    }
}

static inline Move move_from_str(const char *str) {
    int from = (str[0] - 'a') + (str[1] - '1') * 8;
    int to   = (str[2] - 'a') + (str[3] - '1') * 8;
    int flags = MOVE_QUIET;
    if (str[4]) {
        switch (str[4]) {
            case 'n': flags = MOVE_PROMO_N; break;
            case 'b': flags = MOVE_PROMO_B; break;
            case 'r': flags = MOVE_PROMO_R; break;
            case 'q': flags = MOVE_PROMO_Q; break;
        }
    }
    return move_encode(from, to, flags);
}

/* Move list */
typedef struct {
    Move moves[MAX_MOVES];
    int scores[MAX_MOVES];
    int count;
} MoveList;

static inline void movelist_init(MoveList *ml) { ml->count = 0; }
static inline void movelist_add(MoveList *ml, Move m) { ml->moves[ml->count++] = m; }

#endif
