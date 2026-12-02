#!/bin/bash
# Usage: test/level5/check_level5.sh <executable> [mode] [max_seconds_per_move]
#
# Modes (default: all):
#   strength  50 games in total against the level 1, 2 and 3 bots (16, 16 and 18, half as
#             White, half as Black). Against each level, level 5 must score MORE points.
#   speed     10 games of level 5 against level 5. Fails if the average time per bot move is
#             above max_seconds_per_move (default 2).
#   legal     whole games against level 1 and level 5: exit status 0, no bot move rejected
#             (a rejected move prints the same board twice in a row), no error messages.
#   cases     the small positions in cases/. Each case is run RUNS times (default 5) and must
#             meet the success rate in its .check file (see below).
#   leak      valgrind on a short game, if valgrind is installed. Fails on any leak.
#   info      20 games against level 4 in each colour. Prints the scores, never fails.
#   all       strength, speed, legal, cases, leak (info is not part of all).
#
# Case files in cases/: NAME.in and NAME.check. NAME.check is one line KIND|ARGUMENT|MIN[|RUNS]:
#   contains|TEXT|MIN   a whole output line equals TEXT      (e.g. contains|Checkmate! White wins!|100)
#   absent|TEXT|MIN     no output line equals TEXT
#   equals|FILE|MIN     the whole output equals cases/FILE
#   has|X|MIN           the last board printed has the piece letter X
#   nothas|X|MIN        the last board printed does not have the piece letter X
# MIN is the percentage of runs that must meet the condition. RUNS overrides the default.
# A run also fails if the program exits with a non-zero status or takes more than
# RUN_SECONDS (default 300) seconds.
#
# Bot moves are random, so scores change from run to run and there is no .out for whole games.
# This folder is not run by run.sh (run.sh does not look in subfolders).
# The program is started with $FLAGS (default -extras, needed for levels 4 and 5).
# Use FLAGS= to run without it.

set -uo pipefail

dir=$(cd "$(dirname "$0")" && pwd)
exe="${1:-}"
mode="${2:-all}"
limit="${3:-2}"
RUNS="${RUNS:-5}"
FLAGS="${FLAGS--extras}"   # levels 4 and 5 and the extra draw rules need -extras
RUN_SECONDS="${RUN_SECONDS:-300}"
# games per file (one file per colour) for each opponent level
games_per_file_1=8
games_per_file_2=8
games_per_file_3=9

if [ -z "$exe" ] || [ ! -x "$exe" ]; then
    echo "Usage: $0 <executable> [strength|speed|legal|cases|leak|info|all] [max_seconds_per_move]" >&2
    exit 1
fi

fail=0
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

# The program prints "Final Score:", "White: x" and "Black: y" when it terminates.
final_scores() {  # prints "<white> <black>" from the final score of $1
    awk '/^Final Score:$/ { getline w; getline b; split(w, a, " "); split(b, c, " "); s = a[2] " " c[2] }
         END { print s }' "$1"
}

strength() {
    for k in 1 2 3; do
        eval "n=\$games_per_file_$k"
        l5=0; opp=0; summaries=0
        for colour in white black; do
            f="$dir/strength_l${k}_${colour}.in"
            out="$tmp/l${k}_${colour}.out"
            "$exe" $FLAGS < "$f" > "$out" 2>&1
            read -r w b < <(final_scores "$out")
            if [ -z "${w:-}" ]; then
                echo "FAIL  level 5 vs level $k ($colour): no final score (did the program crash?)"
                fail=1; continue 2
            fi
            if [ "$colour" = white ]; then
                l5=$(awk -v a="$l5" -v w="$w" 'BEGIN{print a+w}')
                opp=$(awk -v a="$opp" -v b="$b" 'BEGIN{print a+b}')
            else
                l5=$(awk -v a="$l5" -v b="$b" 'BEGIN{print a+b}')
                opp=$(awk -v a="$opp" -v w="$w" 'BEGIN{print a+w}')
            fi
            summaries=$((summaries + $(grep -cE '^Checkmate! (White|Black) wins!$|^Stalemate!$' "$out")))
        done
        total=$(awk -v a="$l5" -v b="$opp" 'BEGIN{print a+b}')
        unfinished=$((2 * n - summaries))
        line="level 5 vs level $k: level 5 = $l5, level $k = $opp ($((2 * n)) games, $unfinished ended by resign)"
        if [ "$total" != "$((2 * n))" ]; then
            echo "FAIL  $line: points add up to $total, not $((2 * n))"
            fail=1
        elif awk -v a="$l5" -v b="$opp" 'BEGIN{exit !(a>b)}'; then
            echo "PASS  $line"
        else
            echo "FAIL  $line: level 5 did not score more"
            fail=1
        fi
    done
}

speed() {
    out="$tmp/speed.out"
    TIMEFORMAT=%R
    secs=$( { time "$exe" $FLAGS < "$dir/speed.in" > "$out" 2>&1; } 2>&1 )
    boards=$(grep -c '^  abcdefgh$' "$out")
    games=$(grep -c '^game computer' "$dir/speed.in")
    moves=$((boards - games))          # one board at each game start, one per bot move
    if [ "$moves" -le 0 ]; then
        echo "FAIL  speed: no bot moves were played (is level 5 implemented?)"
        fail=1; return
    fi
    avg=$(awk -v t="$secs" -v m="$moves" 'BEGIN{printf "%.3f", t/m}')
    line="speed: $moves bot moves in ${secs}s = ${avg}s per move (limit ${limit}s)"
    if awk -v a="$avg" -v l="$limit" 'BEGIN{exit !(a<=l)}'; then
        echo "PASS  $line"
    else
        echo "FAIL  $line"
        fail=1
    fi
}

# run one input with a time limit; sets rc and leaves the output in $2
run_once() {
    if command -v perl > /dev/null 2>&1; then
        perl -e 'alarm shift; exec @ARGV' "$RUN_SECONDS" "$exe" $FLAGS < "$1" > "$2" 2>&1
    else
        "$exe" $FLAGS < "$1" > "$2" 2>&1
    fi
    rc=$?
}

legal() {
    out="$tmp/legal.out"
    run_once "$dir/legal.in" "$out"
    problems=""
    if [ "$rc" -ne 0 ]; then problems="$problems exit status $rc;"; fi
    repeats=$(awk '
        /^[1-8] / { b = b $0 "\n"; n++
                    if (n == 8) {
                        start = (b ~ /rnbqkbnr/ && b ~ /RNBQKBNR/)
                        if (b == prev && !start) bad++
                        prev = b; b = ""; n = 0
                    }
                    next }
        END { print bad + 0 }' "$out")
    if [ "$repeats" -ne 0 ]; then problems="$problems $repeats board(s) printed twice in a row (a rejected bot move?);"; fi
    errors=$(grep -ciE 'no legal moves|please input|must be|terminate|segmentation' "$out")
    if [ "$errors" -ne 0 ]; then problems="$problems $errors error line(s);"; fi
    if [ -z "$problems" ]; then
        echo "PASS  legal: 8 whole games, no rejected bot move, no error message"
    else
        echo "FAIL  legal:$problems"
        fail=1
    fi
}

leak() {
    if ! command -v valgrind > /dev/null 2>&1; then
        echo "SKIP  leak: valgrind is not installed"
        return
    fi
    if valgrind --leak-check=full --error-exitcode=3 -q "$exe" $FLAGS < "$dir/leak.in" > /dev/null 2> "$tmp/leak.err"; then
        echo "PASS  leak: no leak or memory error in 2 short games"
    else
        echo "FAIL  leak: valgrind reported a problem (see: valgrind --leak-check=full $exe < $dir/leak.in)"
        fail=1
    fi
}

info() {
    for k in 4; do
        l5=0; opp=0
        for colour in white black; do
            out="$tmp/info_$colour.out"
            run_once "$dir/info_vs_l${k}_${colour}.in" "$out"
            read -r w b < <(final_scores "$out")
            if [ -z "${w:-}" ]; then echo "INFO  level 5 vs level $k ($colour): no final score"; continue 2; fi
            if [ "$colour" = white ]; then
                l5=$(awk -v a="$l5" -v w="$w" 'BEGIN{print a+w}'); opp=$(awk -v a="$opp" -v b="$b" 'BEGIN{print a+b}')
            else
                l5=$(awk -v a="$l5" -v b="$b" 'BEGIN{print a+b}'); opp=$(awk -v a="$opp" -v w="$w" 'BEGIN{print a+w}')
            fi
        done
        echo "INFO  level 5 vs level $k: level 5 = $l5, level $k = $opp (20 games)"
    done
}

# does the output $1 meet condition KIND $2 with ARGUMENT $3?
meets() {
    case "$2" in
        contains) grep -qxF -- "$3" "$1" ;;
        absent) ! grep -qxF -- "$3" "$1" ;;
        equals) cmp -s "$1" "$dir/cases/$3" ;;
        has) grep -E '^[1-8] ' "$1" | tail -8 | cut -c3- | grep -qF -- "$3" ;;
        nothas) ! grep -E '^[1-8] ' "$1" | tail -8 | cut -c3- | grep -qF -- "$3" ;;
        *) return 1 ;;
    esac
}

cases() {
    cats=""
    for f in "$dir"/cases/*.in; do
        name=$(basename "$f" .in)
        chk="$dir/cases/$name.check"
        [ -f "$chk" ] || { echo "FAIL  $name: no .check file"; fail=1; continue; }
        IFS='|' read -r kind arg min runs < "$chk"
        runs="${runs:-$RUNS}"
        ok=0
        for ((i = 0; i < runs; i++)); do
            run_once "$f" "$tmp/case.out"
            if [ "$rc" -eq 0 ] && meets "$tmp/case.out" "$kind" "$arg"; then ok=$((ok + 1)); fi
        done
        pct=$((100 * ok / runs))
        cat="${name%%_*}"
        case " $cats " in *" $cat "*) ;; *) cats="$cats $cat" ;; esac
        eval "total_$cat=\$(( \${total_$cat:-0} + 1 ))"
        if [ "$pct" -ge "$min" ]; then
            eval "passed_$cat=\$(( \${passed_$cat:-0} + 1 ))"
        else
            echo "FAIL  case $name: $ok of $runs runs met '$kind|$arg' (needs $min%)"
            fail=1
        fi
    done
    for cat in $cats; do
        eval "t=\$total_$cat; p=\${passed_$cat:-0}"
        if [ "$p" -eq "$t" ]; then echo "PASS  cases $cat: $p of $t"; else echo "FAIL  cases $cat: $p of $t"; fi
    done
}

case "$mode" in
    strength) strength ;;
    speed) speed ;;
    legal) legal ;;
    cases) cases ;;
    leak) leak ;;
    info) info ;;
    all) strength; speed; legal; cases; leak ;;
    *) echo "mode must be strength, speed, legal, cases, leak, info or all" >&2; exit 1 ;;
esac
exit $fail
