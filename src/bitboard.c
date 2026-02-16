#include "bitboard.h"

Bitboard RankBB[8];
Bitboard FileBB[8];
Bitboard PawnAttacks[2][64];
Bitboard KnightAttacks[64];
Bitboard KingAttacks[64];
Bitboard BetweenBB[64][64];
Bitboard LineBB[64][64];

/* Magic bitboard structures */
typedef struct {
    Bitboard mask;
    Bitboard magic;
    Bitboard *attacks;
    int shift;
} Magic;

static Magic BishopMagics[64];
static Magic RookMagics[64];

/* Attack tables — bishop max 512 per sq, rook max 4096 per sq */
static Bitboard BishopTable[64 * 512];
static Bitboard RookTable[64 * 4096];

/* PRNG for magic number search */
static uint64_t magic_rand_state = 1804289383ULL;

static uint64_t magic_rand64(void) {
    magic_rand_state ^= magic_rand_state >> 12;
    magic_rand_state ^= magic_rand_state << 25;
    magic_rand_state ^= magic_rand_state >> 27;
    return magic_rand_state * 2685821657736338717ULL;
}

static uint64_t sparse_rand64(void) {
    return magic_rand64() & magic_rand64() & magic_rand64();
}

/* Compute rook mask (excluding edges) */
static Bitboard rook_mask(int sq) {
    Bitboard mask = 0;
    int r = rank_of(sq), f = file_of(sq);
    for (int i = r + 1; i < 7; i++) mask |= square_bb(square_of(i, f));
    for (int i = r - 1; i > 0; i--) mask |= square_bb(square_of(i, f));
    for (int i = f + 1; i < 7; i++) mask |= square_bb(square_of(r, i));
    for (int i = f - 1; i > 0; i--) mask |= square_bb(square_of(r, i));
    return mask;
}

/* Compute bishop mask (excluding edges) */
static Bitboard bishop_mask(int sq) {
    Bitboard mask = 0;
    int r = rank_of(sq), f = file_of(sq);
    for (int i = 1; r + i < 7 && f + i < 7; i++) mask |= square_bb(square_of(r + i, f + i));
    for (int i = 1; r + i < 7 && f - i > 0; i++) mask |= square_bb(square_of(r + i, f - i));
    for (int i = 1; r - i > 0 && f + i < 7; i++) mask |= square_bb(square_of(r - i, f + i));
    for (int i = 1; r - i > 0 && f - i > 0; i++) mask |= square_bb(square_of(r - i, f - i));
    return mask;
}

/* Compute rook attacks with blockers */
static Bitboard rook_attacks_slow(int sq, Bitboard block) {
    Bitboard attacks = 0;
    int r = rank_of(sq), f = file_of(sq);
    for (int i = r + 1; i <= 7; i++) { attacks |= square_bb(square_of(i, f)); if (block & square_bb(square_of(i, f))) break; }
    for (int i = r - 1; i >= 0; i--) { attacks |= square_bb(square_of(i, f)); if (block & square_bb(square_of(i, f))) break; }
    for (int i = f + 1; i <= 7; i++) { attacks |= square_bb(square_of(r, i)); if (block & square_bb(square_of(r, i))) break; }
    for (int i = f - 1; i >= 0; i--) { attacks |= square_bb(square_of(r, i)); if (block & square_bb(square_of(r, i))) break; }
    return attacks;
}

/* Compute bishop attacks with blockers */
static Bitboard bishop_attacks_slow(int sq, Bitboard block) {
    Bitboard attacks = 0;
    int r = rank_of(sq), f = file_of(sq);
    for (int i = 1; r + i <= 7 && f + i <= 7; i++) { attacks |= square_bb(square_of(r + i, f + i)); if (block & square_bb(square_of(r + i, f + i))) break; }
    for (int i = 1; r + i <= 7 && f - i >= 0; i++) { attacks |= square_bb(square_of(r + i, f - i)); if (block & square_bb(square_of(r + i, f - i))) break; }
    for (int i = 1; r - i >= 0 && f + i <= 7; i++) { attacks |= square_bb(square_of(r - i, f + i)); if (block & square_bb(square_of(r - i, f + i))) break; }
    for (int i = 1; r - i >= 0 && f - i >= 0; i++) { attacks |= square_bb(square_of(r - i, f - i)); if (block & square_bb(square_of(r - i, f - i))) break; }
    return attacks;
}

/* Find a valid magic number for a square by brute-force search */
static void init_magic(int sq, Magic *m, Bitboard *table, bool is_bishop) {
    m->mask = is_bishop ? bishop_mask(sq) : rook_mask(sq);
    m->attacks = table;
    int bits = popcount(m->mask);
    m->shift = 64 - bits;

    /* Enumerate all occupancy subsets and their correct attack sets */
    Bitboard occupancies[4096];
    Bitboard attacks[4096];
    int n = 0;
    Bitboard occ = 0;
    do {
        occupancies[n] = occ;
        attacks[n] = is_bishop ? bishop_attacks_slow(sq, occ) : rook_attacks_slow(sq, occ);
        n++;
        occ = (occ - m->mask) & m->mask;
    } while (occ);

    /* Search for a collision-free magic number using a generation counter
     * to avoid expensive memset on each attempt */
    static Bitboard used[4096];
    static int generation[4096];
    static int gen = 0;
    gen++;
    if (gen == 1) {
        memset(generation, 0, sizeof(generation));
    }

    for (;;) {
        Bitboard magic = sparse_rand64();
        /* Quick check: the magic should map enough bits high */
        if (popcount((m->mask * magic) & 0xFF00000000000000ULL) < 6) continue;

        m->magic = magic;
        gen++;
        bool fail = false;

        for (int i = 0; i < n; i++) {
            int idx = (int)((occupancies[i] * magic) >> m->shift);
            if (generation[idx] != gen) {
                generation[idx] = gen;
                used[idx] = attacks[i];
                m->attacks[idx] = attacks[i];
            } else if (used[idx] != attacks[i]) {
                fail = true;
                break;
            }
        }

        if (!fail) return; /* Found valid magic */
    }
}

Bitboard bishop_attacks(int sq, Bitboard occ) {
    Magic *m = &BishopMagics[sq];
    return m->attacks[(int)(((occ & m->mask) * m->magic) >> m->shift)];
}

Bitboard rook_attacks(int sq, Bitboard occ) {
    Magic *m = &RookMagics[sq];
    return m->attacks[(int)(((occ & m->mask) * m->magic) >> m->shift)];
}

static void init_knight_attacks(void) {
    for (int sq = 0; sq < 64; sq++) {
        Bitboard b = square_bb(sq);
        KnightAttacks[sq] =
            ((b << 17) & BB_NOT_FILE_A) | ((b << 15) & BB_NOT_FILE_H) |
            ((b << 10) & ~(BB_FILE_A | BB_FILE_B)) | ((b << 6) & ~(BB_FILE_G | BB_FILE_H)) |
            ((b >> 17) & BB_NOT_FILE_H) | ((b >> 15) & BB_NOT_FILE_A) |
            ((b >> 10) & ~(BB_FILE_G | BB_FILE_H)) | ((b >> 6) & ~(BB_FILE_A | BB_FILE_B));
    }
}

static void init_king_attacks(void) {
    for (int sq = 0; sq < 64; sq++) {
        Bitboard b = square_bb(sq);
        KingAttacks[sq] =
            ((b << 1) & BB_NOT_FILE_A) | ((b >> 1) & BB_NOT_FILE_H) |
            ((b << 8)) | ((b >> 8)) |
            ((b << 9) & BB_NOT_FILE_A) | ((b << 7) & BB_NOT_FILE_H) |
            ((b >> 9) & BB_NOT_FILE_H) | ((b >> 7) & BB_NOT_FILE_A);
    }
}

static void init_pawn_attacks(void) {
    for (int sq = 0; sq < 64; sq++) {
        Bitboard b = square_bb(sq);
        PawnAttacks[WHITE][sq] = ((b << 7) & BB_NOT_FILE_H) | ((b << 9) & BB_NOT_FILE_A);
        PawnAttacks[BLACK][sq] = ((b >> 7) & BB_NOT_FILE_A) | ((b >> 9) & BB_NOT_FILE_H);
    }
}

static void init_between_line(void) {
    for (int s1 = 0; s1 < 64; s1++) {
        for (int s2 = 0; s2 < 64; s2++) {
            BetweenBB[s1][s2] = 0;
            LineBB[s1][s2] = 0;

            if (s1 == s2) continue;

            /* Check if they are on the same line (rook or bishop) */
            Bitboard rattks = rook_attacks_slow(s1, 0);
            Bitboard battks = bishop_attacks_slow(s1, 0);

            if (rattks & square_bb(s2)) {
                /* On same rank or file */
                LineBB[s1][s2] = (rattks & rook_attacks_slow(s2, 0)) | square_bb(s1) | square_bb(s2);
                BetweenBB[s1][s2] = rook_attacks_slow(s1, square_bb(s2)) & rook_attacks_slow(s2, square_bb(s1));
            } else if (battks & square_bb(s2)) {
                /* On same diagonal */
                LineBB[s1][s2] = (battks & bishop_attacks_slow(s2, 0)) | square_bb(s1) | square_bb(s2);
                BetweenBB[s1][s2] = bishop_attacks_slow(s1, square_bb(s2)) & bishop_attacks_slow(s2, square_bb(s1));
            }
        }
    }
}

void bitboard_init(void) {
    for (int i = 0; i < 8; i++) {
        RankBB[i] = BB_RANK_1 << (i * 8);
        FileBB[i] = BB_FILE_A << i;
    }

    init_pawn_attacks();
    init_knight_attacks();
    init_king_attacks();

    /* Init magic bitboards */
    for (int sq = 0; sq < 64; sq++) {
        init_magic(sq, &BishopMagics[sq], &BishopTable[sq * 512], true);
        init_magic(sq, &RookMagics[sq], &RookTable[sq * 4096], false);
    }

    init_between_line();
}

void print_bitboard(Bitboard b) {
    printf("\n");
    for (int r = 7; r >= 0; r--) {
        printf("  %d  ", r + 1);
        for (int f = 0; f < 8; f++) {
            printf("%c ", (b & square_bb(square_of(r, f))) ? '1' : '.');
        }
        printf("\n");
    }
    printf("     a b c d e f g h\n\n");
}
