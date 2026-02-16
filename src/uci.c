#include "uci.h"
#include "movegen.h"
#include "evaluate.h"

#define ENGINE_NAME "PureC"
#define ENGINE_AUTHOR "Claude"

static Board board;
static TTable tt;
static SearchInfo si;
static int hash_mb = 64;

/* Parse a move string and find the matching legal move (to set correct flags) */
static Move parse_move(Board *b, const char *str) {
    int from = (str[0] - 'a') + (str[1] - '1') * 8;
    int to = (str[2] - 'a') + (str[3] - '1') * 8;
    int promo = 0;
    if (str[4]) {
        switch (str[4]) {
            case 'n': promo = KNIGHT; break;
            case 'b': promo = BISHOP; break;
            case 'r': promo = ROOK; break;
            case 'q': promo = QUEEN; break;
        }
    }

    MoveList ml;
    generate_moves(b, &ml);
    for (int i = 0; i < ml.count; i++) {
        Move m = ml.moves[i];
        if (move_from(m) == from && move_to(m) == to) {
            if (move_is_promotion(m)) {
                if (move_promo_piece_type(m) == promo)
                    return m;
            } else {
                return m;
            }
        }
    }
    return MOVE_NONE;
}

static void uci_position(const char *line) {
    const char *p = line;

    if (strncmp(p, "startpos", 8) == 0) {
        board_startpos(&board);
        p += 8;
    } else if (strncmp(p, "fen ", 4) == 0) {
        p += 4;
        board_set_fen(&board, p);
        /* Skip past the FEN string (6 space-separated fields) */
        int spaces = 0;
        while (*p && spaces < 6) {
            if (*p == ' ') spaces++;
            if (spaces < 6) p++;
        }
    }

    /* Apply moves */
    const char *moves = strstr(p, "moves ");
    if (moves) {
        moves += 6;
        while (*moves) {
            while (*moves == ' ') moves++;
            if (!*moves) break;

            Move m = parse_move(&board, moves);
            if (m != MOVE_NONE) {
                board_make_move(&board, m);
                board.ply = 0; /* Reset search ply, keep game_ply */
            }

            while (*moves && *moves != ' ') moves++;
        }
    }
}

static void uci_go(const char *line) {
    int wtime = 0, btime = 0, winc = 0, binc = 0;
    int movestogo = 0, movetime = 0, depth = 0;
    bool infinite = false;

    const char *p = line;
    while (*p) {
        while (*p == ' ') p++;
        if (strncmp(p, "wtime ", 6) == 0) { p += 6; wtime = atoi(p); }
        else if (strncmp(p, "btime ", 6) == 0) { p += 6; btime = atoi(p); }
        else if (strncmp(p, "winc ", 5) == 0) { p += 5; winc = atoi(p); }
        else if (strncmp(p, "binc ", 5) == 0) { p += 5; binc = atoi(p); }
        else if (strncmp(p, "movestogo ", 10) == 0) { p += 10; movestogo = atoi(p); }
        else if (strncmp(p, "movetime ", 9) == 0) { p += 9; movetime = atoi(p); }
        else if (strncmp(p, "depth ", 6) == 0) { p += 6; depth = atoi(p); }
        else if (strncmp(p, "infinite", 8) == 0) { infinite = true; p += 8; }
        else if (strncmp(p, "perft ", 6) == 0) {
            p += 6;
            int d = atoi(p);
            perft_divide(&board, d);
            return;
        }
        /* Skip to next token */
        while (*p && *p != ' ') p++;
    }

    int time_ms = board.side == WHITE ? wtime : btime;
    int inc_ms = board.side == WHITE ? winc : binc;

    si.board = &board;
    si.tt = &tt;
    timeman_init(&si.tm, time_ms, inc_ms, movestogo, movetime, depth, infinite);
    search_position(&si);
}

void uci_loop(void) {
    setbuf(stdin, NULL);
    setbuf(stdout, NULL);

    bitboard_init();
    zobrist_init();
    tt_init(&tt, hash_mb);
    board_startpos(&board);
    search_data_init(&si.sd);

    char line[8192];

    while (fgets(line, sizeof(line), stdin)) {
        /* Remove trailing newline */
        int len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
            line[--len] = '\0';

        if (strcmp(line, "uci") == 0) {
            printf("id name %s\n", ENGINE_NAME);
            printf("id author %s\n", ENGINE_AUTHOR);
            printf("option name Hash type spin default 64 min 1 max 4096\n");
            printf("uciok\n");
            fflush(stdout);
        } else if (strcmp(line, "isready") == 0) {
            printf("readyok\n");
            fflush(stdout);
        } else if (strncmp(line, "setoption ", 10) == 0) {
            if (strstr(line, "name Hash ")) {
                const char *val = strstr(line, "value ");
                if (val) {
                    val += 6;
                    int mb = atoi(val);
                    if (mb >= 1 && mb <= 4096) {
                        hash_mb = mb;
                        tt_free(&tt);
                        tt_init(&tt, hash_mb);
                    }
                }
            }
        } else if (strcmp(line, "ucinewgame") == 0) {
            tt_clear(&tt);
            search_data_init(&si.sd);
            board_startpos(&board);
        } else if (strncmp(line, "position ", 9) == 0) {
            uci_position(line + 9);
        } else if (strncmp(line, "go", 2) == 0) {
            uci_go(line + 2);
        } else if (strcmp(line, "stop") == 0) {
            si.stopped = true;
        } else if (strcmp(line, "quit") == 0) {
            break;
        }
        /* Debug commands */
        else if (strcmp(line, "d") == 0) {
            board_print(&board);
        } else if (strcmp(line, "eval") == 0) {
            printf("eval: %d\n", evaluate(&board));
            fflush(stdout);
        }
    }

    tt_free(&tt);
}
