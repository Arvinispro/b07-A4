#!/bin/bash
# Usage: test/level5/check_level5.sh <executable> [strength|speed|all] [max_seconds_per_move]
#
# strength: the level 5 bot plays 50 games in total: 16 against level 1, 16 against level 2 and
#           18 against level 3 (half as White, half as Black). Against each opponent level,
#           level 5 must score MORE points than the opponent.
# speed:    10 games of level 5 against level 5. Fails if the average time per bot move
#           is above max_seconds_per_move (default 2).
#
# Bot moves are random, so the scores change from run to run and there is no .out file.
# This folder is not run by run.sh (run.sh does not look in subfolders).

set -uo pipefail

dir=$(cd "$(dirname "$0")" && pwd)
exe="${1:-}"
mode="${2:-all}"
limit="${3:-2}"
# games per file (one file per colour) for each opponent level
games_per_file_1=8
games_per_file_2=8
games_per_file_3=9

if [ -z "$exe" ] || [ ! -x "$exe" ]; then
    echo "Usage: $0 <executable> [strength|speed|all] [max_seconds_per_move]" >&2
    exit 1
fi

fail=0
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

# Each strength file ends with a Fool's mate between two humans: it prints a final
# Summary that includes every earlier result, and it adds exactly 1 point to Black.
final_scores() {  # prints "<white> <black>" from the last Summary line of $1
    grep '^White: ' "$1" | tail -1 | awk '{print $2, $4}'
}

strength() {
    for k in 1 2 3; do
        eval "n=\$games_per_file_$k"
        l5=0; opp=0; summaries=0
        for colour in white black; do
            f="$dir/strength_l${k}_${colour}.in"
            out="$tmp/l${k}_${colour}.out"
            "$exe" < "$f" > "$out" 2>&1
            read -r w b < <(final_scores "$out")
            if [ -z "${w:-}" ]; then
                echo "level 5 vs level $k ($colour): no Summary line (is level 5 implemented?)"
                fail=1; continue 2
            fi
            b=$(awk -v b="$b" 'BEGIN{print b-1}')   # remove the Fool's mate point
            if [ "$colour" = white ]; then
                l5=$(awk -v a="$l5" -v w="$w" 'BEGIN{print a+w}')
                opp=$(awk -v a="$opp" -v b="$b" 'BEGIN{print a+b}')
            else
                l5=$(awk -v a="$l5" -v b="$b" 'BEGIN{print a+b}')
                opp=$(awk -v a="$opp" -v w="$w" 'BEGIN{print a+w}')
            fi
            summaries=$((summaries + $(grep -c '^Summary$' "$out") - 1))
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
    secs=$( { time "$exe" < "$dir/speed.in" > "$out" 2>&1; } 2>&1 )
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

case "$mode" in
    strength) strength ;;
    speed) speed ;;
    all) strength; speed ;;
    *) echo "mode must be strength, speed or all" >&2; exit 1 ;;
esac
exit $fail
