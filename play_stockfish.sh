#!/bin/bash
#
# play_stockfish.sh — Play PureC against Stockfish at various Elo levels
#
# Usage:
#   ./play_stockfish.sh                  # Run full gauntlet (1320-2200 in steps of 100)
#   ./play_stockfish.sh 1500             # Run only at Elo 1500
#   ./play_stockfish.sh 1400 1600 1800   # Run at specific Elo levels
#
# Requirements: cutechess-cli, stockfish, ./purec (built)

set -e

PUREC="./purec"
STOCKFISH="$(which stockfish)"
CUTECHESS="$(which cutechess-cli)"
RESULTS_DIR="./elo_results"
TC="10+0.1"            # 10 seconds + 0.1s increment
ROUNDS=200             # games per Elo level (each played from both sides)
CONCURRENCY=4          # parallel games
HASH_PUREC=64          # MB for PureC hash table
HASH_SF=16             # MB for Stockfish (small = weaker at low levels)

# Default Elo levels: sweep from 1320 to 2200
DEFAULT_ELOS=(1320 1400 1500 1600 1700 1800 1900 2000 2100 2200)

# ---- Sanity checks ----

if [ ! -x "$PUREC" ]; then
    echo "Error: PureC binary not found. Run 'make' first."
    exit 1
fi

if [ -z "$STOCKFISH" ]; then
    echo "Error: stockfish not found in PATH."
    exit 1
fi

if [ -z "$CUTECHESS" ]; then
    echo "Error: cutechess-cli not found in PATH."
    exit 1
fi

# ---- Parse arguments ----

if [ $# -gt 0 ]; then
    ELOS=("$@")
else
    ELOS=("${DEFAULT_ELOS[@]}")
fi

mkdir -p "$RESULTS_DIR"

# ---- Generate a small opening book from starting moves ----

OPENINGS="$RESULTS_DIR/openings.epd"
if [ ! -f "$OPENINGS" ]; then
    echo "Generating opening positions..."
    cat > "$OPENINGS" << 'EPDFILE'
rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq -
rnbqkbnr/pppppppp/8/8/3P4/8/PPP1PPPP/RNBQKBNR b KQkq -
rnbqkbnr/pppppppp/8/8/2P5/8/PP1PPPPP/RNBQKBNR b KQkq -
rnbqkbnr/pppppppp/8/8/8/5N2/PPPPPPPP/RNBQKB1R b KQkq -
rnbqkbnr/pppppppp/8/8/8/2N5/PPPPPPPP/R1BQKBNR b KQkq -
rnbqkbnr/pppppppp/8/8/1P6/8/P1PPPPPP/RNBQKBNR b KQkq -
rnbqkbnr/pppppppp/8/8/8/4P3/PPPP1PPP/RNBQKBNR b KQkq -
rnbqkbnr/pppppppp/8/8/8/6P1/PPPPPP1P/RNBQKBNR b KQkq -
rnbqkbnr/pppppppp/8/8/8/3P4/PPP1PPPP/RNBQKBNR b KQkq -
rnbqkbnr/pppppppp/8/8/8/1P6/P1PPPPPP/RNBQKBNR b KQkq -
rnbqkb1r/pppppppp/5n2/8/4P3/8/PPPP1PPP/RNBQKBNR w KQkq -
rnbqkbnr/pppp1ppp/4p3/8/4P3/8/PPPP1PPP/RNBQKBNR w KQkq -
rnbqkbnr/pppp1ppp/4p3/8/3P4/8/PPP1PPPP/RNBQKBNR w KQkq -
rnbqkbnr/pp1ppppp/2p5/8/4P3/8/PPPP1PPP/RNBQKBNR w KQkq -
rnbqkbnr/pppppp1p/6p1/8/3P4/8/PPP1PPPP/RNBQKBNR w KQkq -
rnbqkbnr/ppp1pppp/3p4/8/3P4/8/PPP1PPPP/RNBQKBNR w KQkq -
rnbqkbnr/ppp1pppp/3p4/8/4P3/8/PPPP1PPP/RNBQKBNR w KQkq -
rnbqkbnr/pppppppp/8/8/3PP3/8/PPP2PPP/RNBQKBNR b KQkq -
r1bqkbnr/pppppppp/2n5/8/4P3/8/PPPP1PPP/RNBQKBNR w KQkq -
rnbqkbnr/pppppp1p/6p1/8/2P5/8/PP1PPPPP/RNBQKBNR w KQkq -
EPDFILE
fi

# ---- Summary header ----

SUMMARY="$RESULTS_DIR/summary.txt"
echo "=============================================" | tee "$SUMMARY"
echo " PureC vs Stockfish Elo Gauntlet"               | tee -a "$SUMMARY"
echo " TC: $TC | Rounds: $ROUNDS | $(date)"           | tee -a "$SUMMARY"
echo "=============================================" | tee -a "$SUMMARY"
echo ""                                                | tee -a "$SUMMARY"
printf "%-10s  %5s  %5s  %5s  %5s  %-8s\n" \
    "SF_Elo" "Win" "Loss" "Draw" "Total" "Score%" | tee -a "$SUMMARY"
echo "---------------------------------------------" | tee -a "$SUMMARY"

# ---- Run matches ----

for ELO in "${ELOS[@]}"; do
    PGN="$RESULTS_DIR/purec_vs_sf${ELO}.pgn"
    LOG="$RESULTS_DIR/purec_vs_sf${ELO}.log"

    echo ""
    echo ">>> Playing $ROUNDS games vs Stockfish Elo $ELO ..."

    $CUTECHESS \
        -engine name=PureC cmd="$PUREC" proto=uci option.Hash="$HASH_PUREC" \
        -engine name="SF_${ELO}" cmd="$STOCKFISH" proto=uci \
            option.UCI_LimitStrength=true \
            option.UCI_Elo="$ELO" \
            option.Hash="$HASH_SF" \
            option.Threads=1 \
        -each tc="$TC" timemargin=500 \
        -rounds "$ROUNDS" \
        -concurrency "$CONCURRENCY" \
        -pgnout "$PGN" \
        -openings file="$OPENINGS" format=epd order=random policy=round \
        -repeat \
        -recover \
        -ratinginterval 50 \
        2>&1 | tee "$LOG"

    # Parse results from the last line of cutechess output
    # Format: "Score of PureC vs SF_XXXX: 190 - 8 - 2  [0.955] 200"
    #          $1    $2 $3     $4 $5        $6  $7 $8 $9 $10
    RESULT_LINE=$(grep "^Score of" "$LOG" | tail -1)
    if [ -n "$RESULT_LINE" ]; then
        W=$(echo "$RESULT_LINE" | awk '{print $6}')
        L=$(echo "$RESULT_LINE" | awk '{print $8}')
        D=$(echo "$RESULT_LINE" | awk '{print $10}')
        TOTAL=$((W + L + D))
        if [ "$TOTAL" -gt 0 ]; then
            # Score percentage (wins + draws/2) / total * 100
            SCORE_PCT=$(echo "scale=1; ($W * 100 + $D * 50) / $TOTAL" | bc)
        else
            SCORE_PCT="N/A"
        fi
        printf "%-10s  %5s  %5s  %5s  %5s  %5s%%\n" \
            "$ELO" "$W" "$L" "$D" "$TOTAL" "$SCORE_PCT" | tee -a "$SUMMARY"
    fi
done

echo ""                                                 | tee -a "$SUMMARY"
echo "============================================="  | tee -a "$SUMMARY"
echo " Results saved in $RESULTS_DIR/"                  | tee -a "$SUMMARY"
echo " PGN files: $RESULTS_DIR/purec_vs_sf*.pgn"       | tee -a "$SUMMARY"
echo ""                                                 | tee -a "$SUMMARY"
echo " To estimate Elo with ordo:"                      | tee -a "$SUMMARY"
echo "   cat $RESULTS_DIR/purec_vs_sf*.pgn > all.pgn"   | tee -a "$SUMMARY"
echo "   ordo -p all.pgn -a 2000 -A 'SF_2000=2000'"    | tee -a "$SUMMARY"
echo "============================================="  | tee -a "$SUMMARY"
