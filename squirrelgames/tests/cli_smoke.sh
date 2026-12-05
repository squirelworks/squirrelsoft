#!/bin/sh
# squirrelgames command line: deals, play, text, errors and exit codes. Usage: cli_smoke.sh BUILD_DIR
set -u
B=${1:-build}
P=$B/squirrelgames
fail() { echo "FAIL: $*" >&2; exit 1; }

$P --help | grep -q -- "--freecell" || fail "--help"
$P --bogus >/dev/null 2>&1; [ $? -eq 2 ] || fail "unknown option should exit 2"
$P --seed x --show >/dev/null 2>&1; [ $? -eq 2 ] || fail "a bad seed should exit 2"
for seed in -1 4294967296; do
    $P --seed "$seed" --show >/dev/null 2>&1
    [ $? -eq 2 ] || fail "out-of-range seed $seed should exit 2"
done
for seed in 0 4294967295; do
    out=$($P --mines small --seed "$seed" --show) || fail "boundary seed $seed"
    echo "$out" | grep -q " field $seed " || fail "boundary seed $seed was changed"
done

# a deal is its seed: the same twice, another for another
a=$($P --seed 42 --show) || fail "show"
b=$($P --seed 42 --show) || fail "show again"
c=$($P --seed 43 --show) || fail "show another"
[ "$a" = "$b" ] || fail "the same seed gave another deal"
[ "$a" != "$c" ] || fail "another seed gave the same deal"
echo "$a" | grep -q "^Klondike, draw 1  seed 42" || fail "the heading: $a"
[ "$(echo "$a" | grep -c '^T[1-7]:')" -eq 7 ] || fail "seven columns"

# play from a script: the ace home, a draw, undo; FreeCell from a command
printf '# seed 42\nmove t5 f1\ndraw\nundo\n' > "$B/play.txt"
out=$($P --seed 42 --script "$B/play.txt" --show) || fail "a script"
echo "$out" | grep -q "F: AH -- -- --" || fail "the ace went home: $out"
echo "$out" | grep -q "score 15  moves 1" || fail "score and moves: $out"
out=$($P --freecell --seed 7 --do "move t8 c1" --do "move t7 c2" --show) || fail "FreeCell"
echo "$out" | grep -q "C: 7D JD -- --" || fail "the cells: $out"

# Every game selector overrides the previous one.
out=$($P --mines small --freecell --seed 7 --do "move t8 c1" --show) || fail "FreeCell after Mines"
echo "$out" | grep -q "^FreeCell  seed 7" || fail "last selector was FreeCell: $out"
echo "$out" | grep -q "C: 7D -- -- --" || fail "mixed selectors sent the move to the wrong game: $out"
out=$($P --hearts --klondike3 --show) || fail "Klondike draw 3 after Hearts"
echo "$out" | grep -q "^Klondike, draw 3" || fail "last selector was Klondike draw 3: $out"
out=$($P --tiles cross --klondike --show) || fail "Klondike after Tiles"
echo "$out" | grep -q "^Klondike, draw 1" || fail "last selector was Klondike: $out"
out=$($P --freecell --mines small --show) || fail "Mines after FreeCell"
echo "$out" | grep -q "^Mines " || fail "last selector was Mines: $out"

# errors: exit 1 with why, and where in a script
err=$($P --seed 42 --do "move t1 f1" 2>&1); [ $? -eq 1 ] || fail "a move the rules refuse should exit 1"
echo "$err" | grep -q "move t1 f1: the rules do not allow that move" || fail "refused move message: $err"
printf 'draw\njump\n' > "$B/bad.txt"
err=$($P --script "$B/bad.txt" 2>&1); [ $? -eq 1 ] || fail "a bad script should exit 1"
echo "$err" | grep -q "bad.txt:2: jump: unknown" || fail "bad script line: $err"
$P --script "$B/no-such.txt" >/dev/null 2>&1; [ $? -eq 1 ] || fail "a missing script should exit 1"
printf '%511sdraw\n' '' > "$B/long-script.txt"
err=$($P --script "$B/long-script.txt" 2>&1); [ $? -eq 1 ] || fail "oversized line should exit 1"
echo "$err" | grep -q "long-script.txt:1: script line too long" || fail "oversized line diagnostic"
printf '#%600sjump\r\ndraw' '' > "$B/long-comment.txt"
$P --script "$B/long-comment.txt" --show >/dev/null || fail "long comment and final command without newline"
printf '%600s# comment\000\n%600s\ndraw\n' '' '' > "$B/indented-comment.txt"
out=$($P --script "$B/indented-comment.txt" --show) || fail "indented comment and blank line"
echo "$out" | grep -q "moves 1" || fail "comment consumed the following command"
printf 'draw\000jump\n' > "$B/nul-script.txt"
err=$($P --script "$B/nul-script.txt" 2>&1); [ $? -eq 1 ] || fail "NUL in command should exit 1"
echo "$err" | grep -q "nul-script.txt:1: NUL byte in script command" || fail "NUL diagnostic"

# Mines: the first square is clear, the same field for the same number
out=$($P --mines small --seed 3 --do "open 4 4" --show) || fail "mines"
echo "$out" | grep -q "^Mines 9 x 9, 10 mines  field 3  left 10  playing" || fail "mines heading: $out"
[ "$(echo "$out" | sed 1d | wc -l)" -eq 9 ] || fail "nine rows: $out"
[ "$(echo "$out" | sed 1d | sed -n 5p | cut -c5)" = " " ] || fail "the first square opened clear: $out"
again=$($P --mines small --seed 3 --do "open 4 4" --show)
[ "$out" = "$again" ] || fail "the same field twice"
out=$($P --mines 20x12x40 --seed 9 --do "flag 0 0" --show) || fail "a field by size"
echo "$out" | grep -q "^Mines 20 x 12, 40 mines  field 9  left 39  playing" || fail "WxHxM: $out"
err=$($P --mines small --do "open 4 4" --do "open 4 4" 2>&1); [ $? -eq 1 ] || fail "opening twice should exit 1"
echo "$err" | grep -q "open 4 4: that square is open already" || fail "open twice message: $err"
$P --mines 50x10x3 >/dev/null 2>&1; [ $? -eq 2 ] || fail "too wide a field should exit 2"
$P --mines huge >/dev/null 2>&1; [ $? -eq 2 ] || fail "a bad size should exit 2"
$P --mines medium --seed 5 --snapshot "$B/mines.ppm" || fail "mines snapshot"

# Hearts: your hand, a pass, a card; the computer plays the rest of the trick
out=$($P --hearts --seed 7 --show) || fail "hearts"
echo "$out" | grep -q "^Hearts  game 7  hand 1  pass left  pass three cards" || fail "hearts heading: $out"
[ "$(echo "$out" | grep '^Hand ' | wc -w)" -eq 14 ] || fail "thirteen cards: $out"
out=$($P --hearts --seed 7 --do "pass AH KS KD" --do "play 4C" --show) || fail "hearts play"
echo "$out" | grep -q "^Passed AH KS KD to West; got" || fail "the pass: $out"
[ "$(echo "$out" | grep '^Hand ' | wc -w)" -eq 13 ] || fail "a card played: $out"
err=$($P --hearts --seed 7 --do "pass AH KS KD" --do "play 4D" 2>&1); [ $? -eq 1 ] || fail "not following suit should exit 1"
echo "$err" | grep -q "play 4D: follow suit" || fail "follow suit message: $err"
$P --hearts --seed 7 --do "pass AH KS KD" --do "play 4C" --snapshot "$B/hearts.ppm" || fail "hearts snapshot"

# Chess: your move, the computer's reply, the same game for the same seed
out=$($P --chess --seed 4 --do "move e4" --show) || fail "chess"
echo "$out" | grep -q "^Chess  game 4  level 3  you white  white to move" || fail "chess heading: $out"
echo "$out" | grep -q "^Moves 1. e4 [a-hNBRQKO]" || fail "the computer's reply: $out"
[ "$out" = "$($P --chess --seed 4 --do "move e4" --show)" ] || fail "the same game twice"
out=$($P --chess --do "new both" --do "move f3" --do "move e5" --do "move g4" --do "move Qh4" --show) || fail "fool's mate"
echo "$out" | grep -q "checkmate: black wins" || fail "checkmate: $out"
echo "$out" | grep -q "Moves 1. f3 e5 2. g4 Qh4#" || fail "the moves: $out"
err=$($P --chess --do "move e5" 2>&1); [ $? -eq 1 ] || fail "an illegal move should exit 1"
echo "$err" | grep -q "move e5: not a legal move here" || fail "illegal move message: $err"
$P --chess --level 5 >/dev/null 2>&1; [ $? -eq 2 ] || fail "level 5 should exit 2"
$P --chess --level 1 --do "move d4" --snapshot "$B/chess.ppm" || fail "chess snapshot"

# Tiles: the free tiles, a hint and the match it gives, errors
out=$($P --tiles cross --seed 2 --show) || fail "tiles"
echo "$out" | grep -q "^Tiles Cross  game 2  left 144  moves [0-9]*  playing" || fail "tiles heading: $out"
hint=$($P --tiles cross --seed 2 --do hint) || fail "a hint"
echo "$hint" | grep -q "^match [0-9]* [0-9]*$" || fail "the hint: $hint"
out=$($P --tiles cross --seed 2 --do "$hint" --show) || fail "the hint's match"
echo "$out" | grep -q "left 142" || fail "two tiles gone: $out"
err=$($P --tiles cross --seed 2 --do "$hint" --do "$hint" 2>&1); [ $? -eq 1 ] || fail "a match twice should exit 1"
echo "$err" | grep -q "gone already" || fail "match twice message: $err"
$P --tiles hexagon >/dev/null 2>&1; [ $? -eq 2 ] || fail "a bad layout should exit 2"
$P --tiles towers --seed 3 --snapshot "$B/tiles.ppm" || fail "tiles snapshot"

# Bridge: the auction to your call, a contract, a card refused, the board played out
out=$($P --bridge --seed 3 --show) || fail "bridge"
echo "$out" | grep -q "^Bridge  game 3  board 1  dealer North  vulnerable none  total 0" || fail "bridge heading: $out"
echo "$out" | grep -q "^Your call" || fail "your call: $out"
out=$($P --bridge --seed 3 --do "bid pass" --do "bid 3D" --show) || fail "bridge contract"
echo "$out" | grep -q "^Contract 3D by South" || fail "the contract: $out"
err=$($P --bridge --seed 3 --do "bid pass" --do "bid 1C" 2>&1); [ $? -eq 1 ] || fail "a bid too low should exit 1"
echo "$err" | grep -q "bid 1C: a bid must be higher than the last" || fail "low bid message: $err"
$P --bridge --seed 3 --do "bid pass" --do "bid 3D" --snapshot "$B/bridge.ppm" || fail "bridge snapshot"

# a picture of the window
$P --freecell --seed 7 --snapshot "$B/snap.ppm" || fail "snapshot"
[ "$(head -c 15 "$B/snap.ppm")" = "$(printf 'P6\n960 680\n255')" ] || fail "snapshot header"
echo "squirrelgames cli ok"
