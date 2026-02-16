#include "see.h"

/* Get all attackers of a square for both sides */
static Bitboard attackers_to(const Board *b, int sq, Bitboard occ) {
    return (PawnAttacks[BLACK][sq] & b->pieces[W_PAWN])
         | (PawnAttacks[WHITE][sq] & b->pieces[B_PAWN])
         | (KnightAttacks[sq] & (b->pieces[W_KNIGHT] | b->pieces[B_KNIGHT]))
         | (bishop_attacks(sq, occ) & (b->pieces[W_BISHOP] | b->pieces[B_BISHOP]
                                     | b->pieces[W_QUEEN]  | b->pieces[B_QUEEN]))
         | (rook_attacks(sq, occ) & (b->pieces[W_ROOK] | b->pieces[B_ROOK]
                                   | b->pieces[W_QUEEN] | b->pieces[B_QUEEN]))
         | (KingAttacks[sq] & (b->pieces[W_KING] | b->pieces[B_KING]));
}

/* Find the least valuable attacker of sq belonging to color, return its piece type */
static int lva(const Board *b, Bitboard attackers, int color, Bitboard *from_bb) {
    for (int pt = PAWN; pt <= KING; pt++) {
        Bitboard candidates = attackers & b->pieces[make_piece(color, pt)];
        if (candidates) {
            *from_bb = candidates & (-candidates); /* isolate LSB */
            return pt;
        }
    }
    return NO_PIECE_TYPE; /* no attacker */
}

int see(const Board *b, Move m) {
    int from = move_from(m);
    int to = move_to(m);
    int flags = move_flags(m);

    /* Determine initial attacker piece type */
    int attacker_pt = piece_type_of(b->mailbox[from]);

    /* Determine initial captured piece value */
    int captured_val;
    if (flags == MOVE_EP_CAPTURE) {
        captured_val = SEE_VALUE[PAWN];
    } else if (move_is_capture(m)) {
        captured_val = SEE_VALUE[piece_type_of(b->mailbox[to])];
    } else {
        captured_val = 0;
    }

    /* Handle promotions: the moving pawn becomes the promoted piece */
    if (move_is_promotion(m)) {
        int promo_pt = move_promo_piece_type(m);
        captured_val += SEE_VALUE[promo_pt] - SEE_VALUE[PAWN];
        attacker_pt = promo_pt;
    }

    /* Swap list */
    int gain[32];
    int d = 0;
    gain[0] = captured_val;

    Bitboard occ = b->occupied;
    /* Remove initial attacker from occupancy */
    occ ^= square_bb(from);
    /* For EP, also remove the captured pawn */
    if (flags == MOVE_EP_CAPTURE) {
        int ep_victim_sq = to + (b->side == WHITE ? -8 : 8);
        occ ^= square_bb(ep_victim_sq);
    }

    /* Recompute attackers with updated occupancy (x-ray through removed piece) */
    Bitboard all_attackers = attackers_to(b, to, occ) & occ;
    int side = b->side ^ 1; /* opponent moves next */

    while (1) {
        d++;
        gain[d] = SEE_VALUE[attacker_pt] - gain[d - 1]; /* negamax */

        /* Pruning: if even capturing this piece can't improve, break */
        if (-gain[d] < 0 && -gain[d - 1] < 0) break;

        Bitboard from_bb;
        attacker_pt = lva(b, all_attackers, side, &from_bb);
        if (attacker_pt == NO_PIECE_TYPE) break;

        /* Remove this attacker from occupancy (enables x-ray) */
        occ ^= from_bb;
        all_attackers = attackers_to(b, to, occ) & occ;

        side ^= 1;
    }

    /* Propagate back through the swap list */
    while (--d > 0) {
        if (-gain[d] < gain[d - 1])
            gain[d - 1] = -gain[d];
    }

    return gain[0];
}

bool see_ge(const Board *b, Move m, int threshold) {
    int from = move_from(m);
    int to = move_to(m);
    int flags = move_flags(m);

    int attacker_pt = piece_type_of(b->mailbox[from]);

    /* Initial balance: value of captured piece */
    int balance;
    if (flags == MOVE_EP_CAPTURE) {
        balance = SEE_VALUE[PAWN];
    } else if (move_is_capture(m)) {
        balance = SEE_VALUE[piece_type_of(b->mailbox[to])];
    } else {
        balance = 0;
    }

    if (move_is_promotion(m)) {
        int promo_pt = move_promo_piece_type(m);
        balance += SEE_VALUE[promo_pt] - SEE_VALUE[PAWN];
        attacker_pt = promo_pt;
    }

    /* If even capturing for free doesn't meet threshold */
    if (balance < threshold) return false;

    /* Now opponent can recapture our piece */
    balance -= SEE_VALUE[attacker_pt];
    /* If even losing our piece still meets threshold */
    if (balance >= threshold) return true;

    Bitboard occ = b->occupied ^ square_bb(from);
    if (flags == MOVE_EP_CAPTURE) {
        int ep_victim_sq = to + (b->side == WHITE ? -8 : 8);
        occ ^= square_bb(ep_victim_sq);
    }

    Bitboard all_attackers = attackers_to(b, to, occ) & occ;
    int side = b->side ^ 1;

    while (1) {
        Bitboard from_bb;
        int pt = lva(b, all_attackers, side, &from_bb);
        if (pt == NO_PIECE_TYPE) break;

        occ ^= from_bb;
        all_attackers = attackers_to(b, to, occ) & occ;

        side ^= 1;
        balance = -balance - 1 - SEE_VALUE[pt];

        if (balance >= 0) {
            /* King can't be recaptured - if we just captured with king and
               opponent still has attackers, the capture was illegal */
            if (pt == KING && (all_attackers & b->colors[side])) {
                side ^= 1; /* flip back */
            }
            break;
        }
    }

    /* If it's our turn (side == b->side), we ran out of attackers = bad
       If it's opponent's turn (side != b->side), they ran out = good */
    return b->side != side;
}
