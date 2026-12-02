# Test Suite

## Expected outputs (.out files)

The original suite contains 72 input files and 63 reference outputs. Test 4 adds 9 input files, each with a reference output. Test 5 adds 9 more input files for castling, each with a reference output. Test 6 adds 8 input files for the level 4 bot, each with a reference output. Test 7 adds 6 input files with malformed commands, each with a reference output. `run.sh` runs all 72 inputs. It compares combined standard output and error byte for byte when a reference exists and checks normal program exit for the other nine. Test 8 (level 5 strength and speed) is in `test/level5/` and is not run by `run.sh`.

The reference outputs were originally generated with castling and en passant state reset in `System::gameStart()`. That fix is present in this version. The original fixture author also reported checking 1,788 move attempts against python-chess.

What the outputs contain (from the current print statements):
- The prompts `game, move, setup, resign: ` and `select +, -, = or done: ` are printed (each with a newline) before every top-level command, and once more at the end of input. The `=` command also prints `white or black?:` followed by a newline.
- `from:` and `to:` (stderr) and `promote to(QRNB): ` appear only after an invalid or incomplete move; a normal `move e2 e4` reads both points directly. The `White(...)` and `Black(...)` prompts are no longer printed.
- The board is printed once per `move` command (also for a rejected move), once at game start, and after every `+` and `-` in setup.
- A checkmate prints `Checkmate! White wins!` or `Checkmate! Black wins!`. A stalemate, and every other automatic draw (fifty-move rule, threefold repetition, insufficient material), prints `Stalemate!`. The standard board follows, because `System::notify` resets it before `Board::notify` draws. No score is printed when a game ends.
- After an accepted move that puts the side to move in check (but does not end the game), `White is in check.` or `Black is in check.` is printed before the board. A rejected move prints no check message.
- `resign` during a game prints the winner: `White wins!` if Black resigned, `Black wins!` if White resigned. With no game running it prints nothing.
- When the program terminates (end of input, or `quit`), it prints `Final Score:`, then `White: x`, then `Black: y`, after the last prompt.
- A win (checkmate or resign) adds 1 to the winner. A draw adds 0.5 to both scores. The scores print without a trailing `.0` (`1`, `0.5`, `1.5`), so `whiteScore` and `blackScore` must be `double`.
- `done` does not check for stalemate: a board where a side has no legal move is accepted. `done` is only rejected with `Current setup is invalid`.
- `setup` is ignored while a game is running. It prints nothing but the next prompt, and the lines that follow (`+ K e1`, `= white`, `done`) are read as ordinary commands: each word prints `command not found`.
- **Extra features need `-extras`.** The fifty-move rule, threefold repetition, insufficient material and the level 4 bot are extra features: they are on only when the program is started as `./chess -extras` (the project specification only makes stalemate a draw). Without the flag, `computer [4]` is rejected with `please input 'computer [level]', level can be 1, 2, or 3`. The 20 tests whose expected output relies on an extra feature have a `.args` file containing `-extras`, which `run.sh` passes on the command line:
  - extra draw rules: test0_2, test0_3, test0_7, test0_16, test2_15, test4_2 to test4_6, and test7_3;
  - level 4: test6_1 to test6_8, and test7_4 (its expected error text lists levels 1 to 4).

  Every other expected output is the same with or without the flag.
- The draw rules are checked after every `move` command, also a rejected one. A game that starts with the side to move stalemated therefore ends in `Stalemate!` on the first `move` line, even though that move is rejected.

The nine bot fixtures have no stored reference output. A bot picks its move at random (level 1) or at random among its preferred moves (levels 2 to 4), so the board printed after a bot move cannot be fixed in advance. The exception is Test 6, where every bot turn has one best move. Any file that makes a bot move has no `.out`:

| File | What varies |
|---|---|
| test0_1 | every bot pairing and level, with bots moving |
| test0_9 | games from a setup with bots moving |
| test0_10 | session j starts a bot game after a repaired setup |
| test0_11 | the control games at the end start bots and move them |
| test2_7 | a bare `move` for a bot's turn |
| test2_16 | forced bot replies, but several blocks leave the bot a choice (promotion piece, two or three moves) |
| test2_17 | bot level 2 and 3 behaviour, with preferred sets of one or two moves |
| test3_8 | eight bot-vs-bot games run to the end |
| test3_9 | 61 games that include bot games |

Files that only create a bot and never move it (test0_12_7, test0_12_8, test0_12_9) are deterministic and do have a `.out`. The Test 1 outputs are `test1_1.out` to `test1_6.out`.

## Test 0: Game and setup commands

Checks starting games (`game`) and the setup commands (`setup`, `+`, `-`, `=`, `done`).

Rules shared by every test 0 file:
- Every setup is self-contained: pieces it relies on are placed with `+`, and unused standard squares are cleared with `-`. The files do not depend on whether `setup` starts from the standard or an empty board.
- A setup always ends with a valid `done`. A rejected `done` leaves the program in setup mode, so the file repairs the board and issues `done` again.
- After a valid `done`, `game human human` starts on the setup board. Each game ends with `resign //end game`.
- Bot games use a bare `move` for the bot's turn. Bot moves are random, so each game has at most 3 bot moves and the human moves stay legal against any bot reply.
- Level is written with brackets: `computer [1]`, `[2]` or `[3]`.

| Test | What it checks | File | Size | Expected output |
|---|---|---|---|---|
| 0.1 | Player/bot vs player/bot: every pairing and level | test0_1.in | 17 games | skipped: bot moves are random |
| 0.2 | Legal setups | test0_2.in | 10 setups | `test0_2.out` |
| 0.3 | Illegal setups: every rule and combinations, repaired one rule at a time | test0_3.in | 19 ladders, 76 `done` lines | `test0_3.out` |
| 0.4 | Correct `+` | test0_4.in | 4 sessions | `test0_4.out` |
| 0.5 | Incorrect `+` (must change nothing) | test0_5.in | 4 sessions | `test0_5.out` |
| 0.6 | Correct `-` | test0_6.in | 6 sessions | `test0_6.out` |
| 0.7 | Incorrect `-` (must change nothing) | test0_7.in | 4 sessions | `test0_7.out` |
| 0.8 | `=` sets the side to move first | test0_8.in | about 25 sessions | `test0_8.out` |
| 0.9 | Start a game after a legal setup | test0_9.in | 10 games | skipped: bot moves are random |
| 0.10 | Try to start a game after an illegal setup | test0_10.in | 10 sessions | skipped: bot moves are random |
| 0.11 | `game` with a missing or wrong bot level | test0_11.in | 34 `game` lines | skipped: bot moves are random |
| 0.12 | End of input (EOF) at every prompt | test0_12_1.in to test0_12_26.in | 26 tiny files | `test0_12_1.out` to `test0_12_26.out` |
| 0.13 | Odd whitespace and split tokens | test0_13.in | 88 lines | `test0_13.out` |
| 0.14 | Unknown commands, extra tokens, `quit`, commands at the wrong time | test0_14.in | 87 lines | `test0_14.out` |
| 0.15 | Board display | test0_15.in | 153 lines | `test0_15.out` |
| 0.16 | Automatic draw by insufficient material | test0_16.in | 21 setups, 21 games | `test0_16.out` |

### Test 0.1: Player / bot vs player / bot

| Pairing | Games |
|---|---|
| Human vs human | 2 |
| Human vs computer (levels 1, 2, 3) | 4 |
| Computer (levels 1, 2, 3) vs human | 3 |
| Computer vs computer (1/1, 2/2, 3/3, 2/3, 1/3, 3/1, 1/2, 3/2) | 8 |

A new game with different player types starts right after each `resign`.

### Test 0.2: Legal setup

| Setup | Position |
|---|---|
| 1 | Bare K vs k |
| 2 | K+Q vs k |
| 3 | K+R vs k+r |
| 4 | Pawns on rows 2 to 7 for both colours, with two promotions |
| 5 | Three white queens vs a lone king |
| 6 | Kings in corners plus a pawn |
| 7 | Standard position rebuilt with 32 `+` commands |
| 8 | Standard position plus an extra queen, with a `-` on an empty square |
| 9 | Empty `setup` then `done` (relies on the default board being valid) |
| 10 | Second setup after a game, with `+` replacing a piece |

Setup 1 (bare kings) ends its game with `Stalemate!` (insufficient material) after the first `move`; the later `move` lines find no game.

### Test 0.3: Illegal setup

Each `done` is rejected until the last one. The rules checked: exactly one white king, exactly one black king, no pawn on row 1 or 8, neither king in check.

| Ladder | Violation | Repair |
|---|---|---|
| 1 to 3 | No kings, one king missing, two or three kings per colour | one king at a time |
| 4, 5 | Pawns on row 1 or 8 (each colour, alone and all four at once) | one pawn at a time |
| 6, 9, 10, 11 | Check by queen, rook, bishop, knight, pawn; both kings in check | remove the checker |
| 7, 8 | A pawn on row 1 or 8 that also gives check | one `-` fixes both |
| 12 | Adjacent kings | move a king |
| 13 to 18 | A missing or extra king together with a row-1/8 pawn or a check | one rule at a time |
| 19 | All four rules violated at once | one rule at a time |

The game that follows each repaired ladder is played on bare kings (or too little material to mate), so it ends with `Stalemate!` after the first `move` in all 19 ladders.

### Test 0.4: Correct `+`

| Session | Case |
|---|---|
| 1 | All 12 piece letters on empty squares |
| 2 | Replace a different piece, same piece again (no change), replace an enemy piece, corners |
| 3 | Three queens of one colour, pawns on rows 2 to 7 |
| 4 | King relocated by `+` then `-`, edge squares |

Each session plays moves that prove the placed pieces behave as placed.

### Test 0.5: Incorrect `+` (no change)

| Session | Bad input |
|---|---|
| A | Bad piece letters (`X`, `a`, `Z`, `5`, `#`) on empty and occupied squares |
| B | Off-board squares (`i9`, `a0`, `h9`, `z1`, `a10`) and malformed (`6e`, `19`, `E2`, `e#`) |
| C | Both invalid, and swapped arguments (`+ e4 K`) |
| D | A bad `+` as the first command, with pawn and knight markers |

The later game only works if the board is unchanged (for example, `e2 e4` needs `e4` still empty).

### Test 0.6: Correct `-`

| Session | Case |
|---|---|
| 1 | One piece of each of the 12 kinds placed then removed |
| 2 | King removed and re-placed |
| 3 | Blocking pieces removed so a rook, bishop or queen can slide |
| 4 | Board wiped down to the kings |
| 5 | Remove and replace with a different piece, double removal |
| 6 | Removing a checking piece makes a rejected `done` valid |

### Test 0.7: Incorrect `-` (no change)

| Session | Bad input |
|---|---|
| 1 | Empty squares, off-board squares (`i9`, `a0`, `h9`, `z1`, `a10`) |
| 2 | Malformed (`6e`, `19`, `E2`, `e#`, `ee`, `22`) |
| 3 | Plus-style arguments (`- K e1`) |
| 4 | Squares just emptied, removed again |

The last game ends in a draw by insufficient material (K+N vs k) on `move b3 a1`; the remaining `move` lines print `command not found`. The draw point is checked against python-chess. The rest of the file records the current behaviour.

### Test 0.8: `=` sets the turn

| Cases |
|---|
| `= black` then `done`: black moves first, a white move first is rejected |
| `= white`, no `=` (default white first) |
| Last `=` wins (`= black` then `= white`, and the reverse) |
| Same colour twice, `=` at the start, middle or end of setup |
| `= Black` and `= White` (capitalised) |
| Invalid colours (`= green`, `= w`, `= 1`) change nothing |
| A normal game after a setup game starts with white to move |
| `= black` where black has exactly one legal move |

### Test 0.9: Game after a legal setup

| Session | Case |
|---|---|
| 1 | Custom board used (a piece that exists only there moves) |
| 2 | `= black`, black moves first |
| 3a, 3b | Human vs bot, bot vs human on a custom board |
| 4 | Bot vs bot on a custom board |
| 5 | After `resign`, the next game is on the standard board |
| 6 | Two setups before one game: the second one is used |
| 7 | Promotion on a custom board |
| 8 | A restricted king: rejected moves into attacked squares |

### Test 0.10: Game after an illegal setup

Each session builds an invalid board, `done` is rejected, then `game` and `move` are tried (both print `command not found` in setup mode), the board is repaired, and a real game starts.

| Session | Violation |
|---|---|
| a, b | No white king, no black king |
| c, d | Two white kings, two black kings |
| e, f | Pawns on row 1 or 8 (white, black) |
| g, h | White king in check, black king in check |
| i | Several violations repaired one at a time |
| j | Bot opponent, starting `game human computer [1]` |

### Test 0.11: Missing or wrong bot level

Each failed `game` line is followed by a valid `game` line that starts, to show no game was running.

| Kind | Cases |
|---|---|
| No level | `game computer` (then a throwaway `x` line), `game computer human`, `game human computer` (with `x`), `computer [1] computer` (with `x`) |
| Out of range | `[0]`, `[10]`, `[-1]`, and `[4]`, which is rejected without `-extras` (this file has no `.args`) |
| Missing brackets | `2`, `[1`, `3]` |
| Wrong content | `[a]`, `[]`, `high`, `one` |
| Level given to a human | `game human [1] human` |
| Both bots bad | `computer [x] computer [1]` |
| Controls | `[1]`, `[2]`, `[3]` for white and for black |

### Test 0.12: End of input (EOF)

A file can only end at one point, so this test is a set of 26 tiny files, each ending at a different prompt. In every case the program must terminate cleanly: no hang, no crash, no endless re-prompting. Files marked "no newline" end right after the last token, with no trailing newline, which sets EOF while that token is being read. In files 12 to 26 the comment line at the top is the only comment.

| File | Where the input ends |
|---|---|
| 1 | Empty file |
| 2 | A lone newline |
| 3 | After `game` (white player prompt) |
| 4 | After `game human` (black player prompt) |
| 5 | After `game computer` (white level) |
| 6 | After `game human computer` (black level) |
| 7 | After `game computer [1]` (black player prompt) |
| 8 | Same as 7, no newline |
| 9 | `game human computer [1]`, no newline |
| 10 | After a complete `game human human`, at the main prompt |
| 11 | `game human human`, no newline |
| 12 | After `move` (`from:` prompt) |
| 13 | After `move e2` (`to:` prompt) |
| 14 | A complete `move e2 e4` as the last line, no newline |
| 15 | After white has moved, at black's `from:` prompt |
| 16 | After an invalid point (`move e2 e9`), at the retry prompt |
| 17 | `resign` as the last line, no newline |
| 18 | At the promotion prompt (`move a7 a8` from a setup board, no letter) |
| 19 | After `setup` |
| 20 | After `+` inside setup |
| 21 | After `+ K` inside setup (square missing) |
| 22 | After `-` inside setup |
| 23 | After `=` inside setup |
| 24 | After `= white`, still inside setup |
| 25 | A rejected `done` (white king removed), then EOF still inside setup |
| 26 | Inside setup after an edit (`- e2`) |

Files 19 to 26 end inside setup mode. The setup loop in `main.cc` has no EOF check, so these are the ones most likely to hang.

### Test 0.13: Odd whitespace and split tokens

The program reads input as whitespace-separated tokens, so these must behave like the tidy forms. Line ranges refer to the file as written (no comments).

| Lines | What it tests |
|---|---|
| 1 to 8 | Many spaces between tokens, tab-separated lines, leading and trailing whitespace, whitespace-only lines, a capture |
| 9 to 33 | `game`, `human`, `human` and `move`, `e2`, `e4` each on three lines, runs of 3 and 10 blank lines |
| 34 to 45 | Split points (`move e 2 e4`, `move    d2          d` then three blank lines then `4`, a point split by tabs), several commands on one line (`move d8 d5 move b1 c3`) |
| 46 to 52 | A whole game with CRLF line endings |
| 53 to 58 | Invalid points with odd spacing (`move e   9`, `move 6    e`), each followed by its retry line |
| 59 to 85 | A setup with odd spacing (`+    K       e1`, `+ k` then two newlines then `e8`, `=` and `white` on separate lines), then a promotion letter on a later line (`move a7 a8`, blank lines, `Q`) |
| 86 to 88 | Blank lines, then `quit` |

### Test 0.14: Unknown commands, extra tokens, `quit`, wrong-time commands

| Lines | What it tests |
|---|---|
| 1 to 9 | No game: unknown words (`foo`, `help`, `exit`, `123`, `#`) and `+`, `-`, `=`, `done` at top level |
| 10 to 18 | Wrong-case commands: `GAME`, `Game`, `MOVE`, `Move`, `RESIGN`, `Resign`, `SETUP`, `QUIT`, `Quit` |
| 19 to 20 | `move e2 e4` and `resign` with no game running |
| 21 to 34 | A game with extra tokens (`move e2 e4 extra`, `move e7 e5 e5`), `game human human` while a game runs, `setup` mid-game then `done`, a wrong-case `MOVE`, a wrong-case `Resign` |
| 35 to 37 | `game human human extra tokens` |
| 38 to 73 | A setup that is given `game`, `move`, `resign`, `quit`, `foo`, `DONE`, `Done` and `+K e1` before a valid `done` (`quit` does not exit inside setup) |
| 74 to 79 | A game from that setup |
| 80 to 83 | A new game, two moves, then `quit` while it is running |
| 84 to 87 | Lines after `quit` that must never be read |

Unspecified: lines 19 to 20 (whether the arguments of `move` and `resign` are consumed) and 24 (`game` while a game is running). `setup` on line 26 is ignored while a game runs, and `done` on line 27 prints `command not found`; the black move on line 28 is then played.

### Test 0.15: Board display

| Lines | What is displayed |
|---|---|
| 1 to 11 | Standard board at game start, after normal moves, after a rejected move, after two captures, and again after `resign` and a new game |
| 12 to 45 | 32 `-` commands taking the board from standard to empty (one redraw each), plus a `-` on an empty square |
| 46 to 66 | All 12 piece letters on light and dark squares, corners and edges; `+ N e4` replacing `+ P e4`; a game from that sparse board |
| 67 to 105 | A kings-only board that shows the checkerboard pattern, with the kings swapped to the other square colours, then a game |
| 106 to 153 | White promotion to a queen, a black promotion to a knight, a capture of the promoted piece, one rejected king move |

### Test 0.16: Automatic draw by insufficient material

Each session is one setup and one game with a single move. The first 11 end with `Stalemate!` right after that move (no `resign`). The last 10 must not draw, so they end with `resign`. The expected output comes from an independent model, not from the program.

| Sessions | Position after the move | Result |
|---|---|---|
| 1 | K vs k | Draw |
| 2, 3 | K+N vs k, K vs k+n | Draw |
| 4, 5 | K+B vs k, K vs k+b | Draw |
| 6, 7 | K+B vs k+b, both bishops on light squares (6) or both on dark squares (7) | Draw |
| 8 | Black king captures the last white pawn, leaving K+B vs k | Draw |
| 9 | White king captures the last black knight, leaving K vs k | Draw |
| 10, 11 | Pawn promotes to a knight (10) or a bishop (11), leaving K+N vs k or K+B vs k | Draw |
| 12 | K+N+N vs k | Game continues |
| 13 | K+N vs k+n | Game continues |
| 14 | K+B vs k+n | Game continues |
| 15 | K+B vs k+b, bishops on opposite colours | Game continues |
| 16, 17, 18 | K+P, K+R or K+Q vs k | Game continues |
| 19 | Rook captures the last black knight, leaving K+R vs k | Game continues |
| 20, 21 | Pawn promotes to a queen (20) or a rook (21) | Game continues |

Not covered: several bishops of one colour (K+B+B vs k, or K+B+B vs k+b). FIDE counts these as draws, but the program may treat them as playable.

## Test 1: Internal validation

Checks each piece's own movement rules: legal moves are accepted, and moves with the wrong shape, a blocked path, or a landing on an own piece are rejected.

Rules shared by every test 1 file:
- Every game is `game human human`.
- After an illegal attempt, the same colour plays a legal move, so turns stay in order.
- No illegal attempt depends on check, pins, castling or en passant. Those belong to external validation.
- No king is ever in check and no game ends early.
- A promotion letter (`Q`/`R`/`N`/`B`) is given only when a pawn reaches the last row.


### Test 1.1: Pawn

| Case | Expected | Example (white) | Example (black) |
|---|---|---|---|
| Forward 1 | Legal | `e2 e3` | `d4 d3` |
| Forward 2 from start | Legal | `d2 d4` | `e7 e5` |
| Diagonal capture | Legal | `a6 b7` | `e5 d4` |
| Capture + promotion | Legal | `b7 a8 R`, `c7 d8 B` | `c2 b1 Q`, `e2 f1 N` |
| Forward 2 not from start | Illegal | `e3 e5` | `d4 d2` |
| Forward 2, piece in between | Illegal | `h2 h4` | `c7 c5` |
| Forward 1 into occupied square | Illegal | `h2 h3` | `c7 c6` |
| Diagonal to empty square | Illegal | `e3 f4` | `d4 c3` |
| Sideways | Illegal | `e3 d3` | `d4 c4` |
| Backward | Illegal | `e3 e2` | `d4 d5` |
| More than 2 forward | Illegal | `h2 h5` | `a7 a4` |
| Capture straight forward | Illegal | `a6 a7` | `h4 h3` |
| Irregular shape | Illegal | `g3 d4`, `f2 g5` | `a7 d6`, `f7 g4` |
| Knight-like | Illegal | `g3 h5` | `a7 b5` |
| Promoted queen moves like a queen (backward, sideways, diagonal) | Legal | `g8 g5`, `g5 a5` | `a1 f6`, `f6 f5` |
| Promoted queen breaks queen rules (knight-shape, blocked, own piece) | Illegal | `g5 e4`, `g5 c1` | `a1 c2`, `a1 h8` |
| Promoted rook moves like a rook | Legal | `a8 b8` | — |
| Promoted rook breaks rook rules (diagonal, blocked, own piece) | Illegal | `a8 b7`, `a8 a4` | — |
| Promoted knight moves like a knight | Legal | — | `f1 g3`, `g3 e4` |
| Promoted knight breaks knight rules (straight, diagonal, own piece) | Illegal | — | `f1 d1`, `f1 h3` |
| Promoted bishop moves like a bishop | Legal | `d8 c7`, `c7 e5` | — |
| Promoted bishop breaks bishop rules (straight, own piece, blocked) | Illegal | `d8 d7`, `c7 h2` | — |

### Test 1.2: Knight

| Case | Expected | Example (white) | Example (black) |
|---|---|---|---|
| L-shape (all 8 directions, for each colour) | Legal | `g1 f3`, `d4 b3` | `g8 h6`, `a2 c3` |
| Jump over pieces from start | Legal | `b1 c3` | `b8 c6` |
| Capture | Legal | `b7 d8` | `c6 e5` |
| Forward 1 | Illegal | `f3 f4` | `b4 b3` |
| Diagonal 1 | Illegal | `f3 g4` | `h6 g5` |
| Straight 2 | Illegal | `b1 b3` | `g8 g6` |
| Straight 3 | Illegal | `d8 d5` | `c6 c3` |
| 2x2 diagonal | Illegal | — | `c6 e4` |
| Near-L (3+1) | Illegal | `c3 f4` | `e5 h4` |
| Lands on own piece | Illegal | `b1 d2` | `b8 d7` |
| Irregular shape (3+2, 2+3, 1+3) | Illegal | `b3 e5`, `b3 d6`, `b3 a6` | `c3 f5`, `d8 b5`, `c3 b6` |

### Test 1.3: Bishop

| Case | Expected | Example (white) | Example (black) |
|---|---|---|---|
| Diagonal, short and long (all 4 directions, for each colour) | Legal | `f1 c4`, `c1 g5` | `f8 c5`, `c8 g4` |
| Capture | Legal | `g5 d8` | `g4 d1` |
| Jump over a piece | Illegal | `c1 e3` | `c8 e6` |
| Lands on own piece | Illegal | `f1 g2` | `c8 d7` |
| Straight along a rank | Illegal | `c4 a4` | `g4 e4` |
| Straight along a file | Illegal | `c4 c3` | `c5 c3` |
| Knight-like | Illegal | `c4 e3` | `c5 a6` |
| Irregular shape | Illegal | `d6 g7`, `d6 f3` | `b6 c3`, `d3 h5` |

### Test 1.4: Rook

| Case | Expected | Example (white) | Example (black) |
|---|---|---|---|
| Straight (all 4 directions, for each colour), short and long | Legal | `a1 a3`, `a3 h3` | `h8 h6`, `h6 a6`, `c1 c3` |
| Capture | Legal | `h3 h5` | `b6 b2` |
| Jump over own piece | Illegal | `a1 a5` | `h8 h4` |
| Jump over enemy piece | Illegal | `h3 h6` | `b6 b1` |
| Lands on own piece | Illegal | `h3 h2` | `a6 a7` |
| Diagonal | Illegal | `a3 c5` | `b2 c3` |
| Knight-like | Illegal | `h7 f8` | `h6 f5` |
| Irregular shape | Illegal | `g8 d7`, `g8 e5` | `c1 f2`, `c1 a4` |

### Test 1.5: Queen

| Case | Expected | Example (white) | Example (black) |
|---|---|---|---|
| Straight along file / rank | Legal | `d1 d3` | `h4 d4`, `a3 e3` |
| Diagonal, long | Legal | `d3 h7`, `f3 b7` | `d8 h4` |
| Capture | Legal | `d3 h7` | `h4 d4` |
| Jump over own piece | Illegal | `d1 d3` (pawn on d2) | `d8 d6` |
| Jump over enemy piece | Illegal | `h7 f7` | `h4 a4` |
| Lands on own piece | Illegal | `d1 e2` | `d4 e5` |
| Knight-like | Illegal | `d1 e3` | `d8 f7` |
| Irregular shape | Illegal | `d3 g4` | `h4 e6` |

### Test 1.6: King

| Case | Expected | Example (white) | Example (black) |
|---|---|---|---|
| One step (all 8 directions, for each colour) | Legal | `e1 e2`, `f3 g4`, `d3 e2` | `e8 e7`, `e7 d6` |
| Capture undefended piece | Legal | `f5 e5` | `d4 e4` |
| Lands on own piece | Illegal | `e1 e2` (pawn on e2) | `e8 d8` |
| 2 squares diagonal | Illegal | `e2 c4` | `e7 c5` |
| 2 squares straight (after king has moved) | Illegal | `f3 f5` | `c5 a5` |
| 3+ squares | Illegal | `e3 a3` | `c6 f6` |
| Knight-like | Illegal | `e2 g3` | `d6 e8` |
| Irregular shape | Illegal | `e2 h3`, `e2 a4` | `e7 b6`, `e7 c4` |

## Test 2: External validation

Checks the rules around the whole board: bad input, check, checkmate, stalemate, resign, bots and turn order.

Rules shared by every test 2 file:
- After a rejected move, the same colour moves again.
- When the program meets an invalid point it prints an error, throws away the rest of that line, and prompts again. So the line after every invalid-point line is a retry written as `<from> <to>` with no `move` prefix.
- No setup mode, no castling, no en passant.

| Test | What it checks | File | Size | Expected output |
|---|---|---|---|---|
| 2.1 | Out-of-bounds `from` and/or `to` | test2_1.in | 24 invalid lines | `test2_1.out` |
| 2.2 | Malformed points (`6e`, `19`) | test2_2.in | 26 invalid lines | `test2_2.out` |
| 2.3 | In check: the next move must escape | test2_3.in | 62 moves (34 legal, 28 illegal) | `test2_3.out` |
| 2.4 | Checkmate | test2_4.in | 11 blocks, each built with `setup` | `test2_4.out` |
| 2.5 | Draw by stalemate | test2_5.in | 4 games | `test2_5.out` |
| 2.6 | Resign | test2_6.in | 8 games | `test2_6.out` |
| 2.7 | `move` for a player vs a bot | test2_7.in | 7 games | skipped: bot moves are random |
| 2.8 | Controlling the other colour's pieces | test2_8.in | 42 moves (17 legal, 25 rejected) | `test2_8.out` |
| 2.9 | Castling | test2_9.in | 18 blocks, 656 lines | `test2_9.out` |
| 2.10 | En passant | test2_10.in | 22 blocks, 861 lines | `test2_10.out` |
| 2.11 | Promotion letters and promotion edge cases | test2_11.in | 929 lines | `test2_11.out` |
| 2.12 | Mate and stalemate reached by special moves | test2_12.in | 12 blocks, 525 lines | `test2_12.out` |
| 2.13 | Setups where a side has no (or only one) legal move | test2_13.in | 15 blocks, 646 lines | `test2_13.out` |
| 2.14 | Degenerate moves (same square, adjacent kings, pins) | test2_14.in | 284 lines | `test2_14.out` |
| 2.15 | Other draw rules (material, threefold repetition, fifty-move) | test2_15.in | 1073 lines | `test2_15.out` |
| 2.16 | Bots where the reply is forced | test2_16.in | 16 blocks, 665 lines | skipped: bot moves are random |
| 2.17 | Bot level 2 and 3 behaviour | test2_17.in | 16 blocks, 706 lines | skipped: bot moves are random |

### Test 2.1: Out of bounds

| Case | Examples |
|---|---|
| Only `to` off the board | `a1 a9`, `g8 i7`, `a8 a0`, `h2 h10`, `a8 a-1`, `h8 k8` |
| Only `from` off the board | `i1 h1`, `j9 a1` |
| Both off the board | `j1 j2`, `a9 a10`, `z0 z0`, `i9 j10` |
| Bad columns / rows | columns i, j, k, z; rows 0, 9, 10, `-1` |
| Edge and corner points | `a0`, `a9`, `h0`, `h9`, `i1`, `i8` |
| Retry that is also invalid | `g8 i7` then `i9 j9` then `b8 c6`; `i1 h1` then `h0 h2` then `b1 c3` |

Off-board moves come from rooks, knights, bishops, kings and queens, for both colours. There is no pawn on row 7 heading to row 9.

### Test 2.2: Malformed points

| Kind | Examples |
|---|---|
| Row before column | `6e`, `4e`, `2a`, `5h` |
| Digits only | `19`, `44`, `11`, `77` |
| Letters only | `ab`, `ee` |
| A single character | `e`, `4` |
| Symbols | `#3`, `e#`, `e-`, `**` |
| Uppercase column | `E2`, `C8`, `H6` |

Each kind appears as `from`, as `to` and as both, for both colours. Two retries are themselves invalid (`d1 E2`, `h7 6h`).

### Test 2.3: Escaping check

One continuous game of 62 moves.

| Case | Expected | Count |
|---|---|---|
| Ignore the check with an unrelated move | Illegal | 8 |
| Block, capture the checker, king step | Legal | about 11 |
| King onto an attacked square | Illegal | 7 |
| King captures a protected checker | Illegal | 1 |
| A move that doesn't block | Illegal | 6 |
| Capture a different piece instead of the checker | Illegal | 4 |
| Pinned piece moves off the pin line | Illegal | 3 pins; one legal move along the line |
| Double check: only a king move is legal | Legal (`Ke2`) / 5 illegal replies | 1 |
| King moves into check with no check present | Illegal | 2 (white only) |

Checks come from a bishop (3), pawn (1), knight (2), queen (2) and rook (1).

### Test 2.4: Checkmate

Each block is `setup` (a small position), `done`, `game human human`, then 1 to 3 moves ending in the mating move. No full games are played. The black king is never in check at `done`. Final score: White 7, Black 4.

| Block | Winner | Mating move | Feature | Score after (W:B) |
|---|---|---|---|---|
| 1 | White | Queen `c1 c8` | Queen + king vs king, corner mate | 1:0 |
| 2 | White | Rook `a1 a8` | Back-rank mate behind f7/g7/h7 pawns | 2:0 |
| 3 | Black | Queen `c8 c1` | Black moves first (`= black`) | 2:1 |
| 4 | Black | Rook `b8 b1` | Near-miss: `a8 a1+` is captured by the bishop on d4, then the second rook mates | 2:2 |
| 5 | White | Bishop `e3 d4` | Supported by a knight on h6, king boxed in by its own h7 pawn | 3:2 |
| 6 | Black | Knight `e4 f2` | Smothered mate: king boxed in by `Rg1`, g2, h2 | 3:3 |
| 7 | White | Pawn `g6 g7` | King not in check at the start and has no escape squares | 4:3 |
| 8 | White | `e7 e8 Q` | Promotion mate, with `e7 f8 Q` rejected just before it | 5:3 |
| 9 | White | Queen `h1 a8` | Near-miss: `Qh1+` is not mate, the king steps `h8 g8` | 6:3 |
| 10 | Black | Rook `a1 c1` | Near-miss: `Ra8-a1+` is blocked by a knight on c1, then the rook takes the blocker with mate | 6:4 |
| 11 | White | Knight `e4 d6` | Double-check mate, the knight discovers the rook on e1 | 7:4 |

### Test 2.5: Stalemate

| Game | Who is stalemated | Notes |
|---|---|---|
| 1 | Black | Sam Loyd's 10-move stalemate, 19 plies |
| 2 | White | A mirrored Loyd game with tempo moves so Black moves last, 22 plies |
| 3 | Black | Loyd's game with three rejected White moves right before the last move |
| 4 | Black | A near-miss: a check leaves Black exactly one legal move, and the game ends in stalemate on a later move |

### Test 2.6: Resign

| Game | Who resigns | Situation | Score after (W:B) |
|---|---|---|---|
| 1 | White | First move of the game | 0:1 |
| 2 | Black | Right after White's first move | 1:1 |
| 3 | White | After four moves, on a fresh board | 1:2 |
| 4 | Black | Mid-game | 2:2 |
| 5 | White | Right after a rejected move | 2:3 |
| 6 | Black | Right after a rejected move | 3:3 |
| 7 | Black | While in check | 4:3 |
| 8 | White | After four moves, on a fresh board | 4:4 |

The file ends with a `resign` while no game is running (expected behaviour unspecified).

### Test 2.7: `move` for a player vs a bot

| Game | Setup | What it checks |
|---|---|---|
| A | human vs computer [1] | human `move e2 e4`, bare `move` for the bot |
| B | human vs computer [1] | `move e7 e5` typed on the bot's turn: the bot should disregard the points |
| C | human vs computer [1] | a bare `move` on a human's turn, points on the next line |
| C2 | human vs human | the same bare `move` for both colours |
| D | computer [1] vs human | the bot moves first; points on a bot's turn are disregarded |
| E | computer [2] vs computer [1] | four bare `move` lines |
| F | human vs computer [3] | two exchanges |

Every game has at most 3 bot moves (4 in E) and ends with `resign //end game`.

### Test 2.8: Controlling the other colour

| Case | Examples |
|---|---|
| White tries to move a black piece, all six types | `e7 e5`, `d7 d5`, `g8 f6`, `a8 b8`, `f6 f3`, `e8 f8` |
| Black tries to move a white piece, all six types | `e2 e4`, `d2 d4`, `g1 f3`, `a1 b1`, `d1 d2`, `e1 d1` |
| Capture that would be legal for the other side | `c6 e4`, `c5 f2`, `f3 e5`, `c4 f7` |
| Move from an empty square | `e7 e6` (white's turn), `e2 e3` (black's turn) |
| First move of the game by a black piece | `e7 e5`, `d7 d5`, `g8 f6` |
| Black piece moved right after white moved | `e2 e3`, `d2 d4`, `g1 f3` |

Every rejected attempt is followed by a legal move from the side that was to play, so the turn does not change.

### Test 2.9: Castling

18 blocks: 4 reached by real moves, 14 built with `setup` (king and rook on their home squares). Every rejected castle is followed by a legal move by the same colour, and every block ends with `resign`.

| Lines | What it tests |
|---|---|
| 1 to 60 | Real games: both colours castle on both sides, the castled rook then moves; king already moved (rejected); king in check (rejected) |
| 61 to 184 | Queen-side castle with `b1` attacked (legal); a castle that gives check; king-side castle with the rook attacked (legal) |
| 185 to 274 | A two-square king move that isn't castling (rejected); rook moved away and back (king side rejected, queen side still legal) |
| 275 to 361 | A piece between king and rook (own bishop, enemy knight); king in check (rejected) |
| 362 to 484 | King passes through an attacked square; king lands on an attacked square |
| 485 to 565 | Rook captured, rook missing |
| 566 to 656 | King not on `e1` trying `d1 f1`/`d1 b1`; a king that has moved loses its rights; no second castle after castling |

### Test 2.10: En passant

22 blocks, mostly built with `setup`. A setup board has no history, so the double step is played after `done`.

| Lines | What it tests |
|---|---|
| 1 to 215 | Legal: white toward the a-side, the h-side and the a-file edge; black on the kingside and the h-file edge. A rook slide afterwards proves the captured pawn is gone. |
| 216 to 301 | Illegal: one move too late; after two single steps instead of a double step |
| 302 to 427 | Illegal: pawn not on its capturing rank; a pawn that never double-stepped (and a sideways capture); a non-adjacent double step |
| 428 to 563 | The capture would expose the king (rejected); it is the only escape from check (legal); it gives a discovered check |
| 564 to 651 | Two pawns could capture, taken with either |
| 652 to 679 | Three real games from the standard start, including losing the chance after an extra move pair |
| 680 to 765 | White en passant on the h-file edge; black en passant on the a-file edge |
| 766 to 806 | The black version of "wrong rank": a black pawn on its 3rd rank tries the diagonal after a white double step (rejected) |
| 807 to 861 | Black en passant as the only escape from check: eight alternatives rejected, only `e4 f3` legal |

### Test 2.11: Promotion letters and edge cases

Every block is built with `setup`. A letter always follows the move on the same line, or on a later line after blank lines.

| Lines | What it tests |
|---|---|
| 1 to 208 | All four letters for both colours, by plain promotion and by capture on both wings |
| 209 to 366 | Bad letters then a retry on the next line: `X`, `K`, `P`, `Z`, lowercase `q` and `n`, `5`, `#`, two or more in a row |
| 367 to 463 | The letter on a later line after blank or whitespace-only lines |
| 464 to 551 | Promotion that captures the checking rook to escape check, for each colour |
| 552 to 679 | Promotion that gives check (a-file, h-file, a knight check a queen wouldn't give) |
| 680 to 786 | Pawn moves that don't reach the last row never ask for a letter; promoted pieces then move as their new type |
| 787 to 838 | Rejected promotions: onto a friendly piece, blocked forward, diagonal to an empty square |
| 839 to 929 | A pinned pawn promoting is rejected, both colours |

### Test 2.12: Endings reached by special moves

12 blocks, each built with `setup`; each block's last move ends the game.

| Lines | Ending | Result |
|---|---|---|
| 1 to 44 | White castles queen side, the rook gives mate | White wins |
| 45 to 88 | Black castles king side, the rook gives mate | Black wins |
| 89 to 135 | En passant gives a discovered-check mate | White wins |
| 136 to 178 | Promotion to a rook, back-rank mate | White wins |
| 179 to 222 | Capture-promotion to a rook, mate | White wins |
| 223 to 262 | Promotion to a queen stalemates | Draw |
| 263 to 308 | Same position, under-promotion to a rook avoids stalemate; ends with `resign` | no result |
| 309 to 351 | Stalemate with a pinned knight and a blocked pawn | Draw |
| 352 to 392 | Stalemate by a capture | Draw |
| 393 to 435 | Check with one escape (`b4 d4`, reply `a1 a2`), then stalemate (`d4 c3`) | Draw |
| 436 to 480 | Mate where the mated side's en passant doesn't help | White wins |
| 481 to 525 | Smothered mate by a promoted knight | White wins |

### Test 2.13: Setups where a side has no (or only one) legal move

`done` is rejected only with `Current setup is invalid` (kings, back-rank pawns or a king in check). A board where either colour has no legal move is accepted, and the draw is announced on the first `move` line, even a rejected one, or after the first accepted move if that move stalemates the other side.

Blocks 1 to 5 each come as two sessions with the same board:
- **a (accepted as it stands):** the stalemated board, `done`, `game human human`, one `move`.
- **b (repaired before `done`):** the same board, then the repair edits in setup mode, `done`, the game and its moves. This keeps the repair coverage from the old `Stalemate` rejection.

| Lines | Block | What it tests | Result |
|---|---|---|---|
| 1 to 41 | 1a | White stalemated (K h1 vs black K g3 + Q f2), accepted as it stands | `Stalemate!` on the first `move` (line 40) |
| 42 to 84 | 1b | The same board repaired (`- f2`, `+ q b5`) before `done`, then played | none |
| 85 to 125 | 2a | The mirror with black stalemated (`= black`) | `Stalemate!` on the first `move` (line 124) |
| 126 to 168 | 2b | The mirror repaired before `done` | none |
| 169 to 213 | 3a | White stalemated by a pinned knight and a blocked pawn | `Stalemate!` on the first `move` (line 212) |
| 214 to 259 | 3b | `- h3` before `done`, so the pawn can move | none |
| 260 to 300 | 4a | The non-moving side (black) stalemated while White (to move) has moves: `f7 e7` is accepted | `Stalemate!` on that accepted move (line 299) |
| 301 to 343 | 4b | The queen move that gives the other side a move, before `done` | none |
| 344 to 389 | 5a | A king in check and the other side stalemated: the first `done` is rejected (`Current setup is invalid`), the check is removed, then `done` is accepted | `Stalemate!` on the first `move` (line 388) |
| 390 to 437 | 5b | The same, and the stalemate is also repaired before the second `done` | none |
| 438 to 480 | 6 | The side to move has exactly one legal move (`h1 h2`); played, game continues | none |
| 481 to 520 | 7 | The first move stalemates black (`f1 f7`) | `Stalemate!` |
| 521 to 560 | 8 | Mate in one (`a1 a8`) | White wins |
| 561 to 603 | 9 | Only legal moves are the four a7 promotions (`move a7 a8 N`) | none |
| 604 to 646 | 10 | Black mate in one (`e4 f2`, smothered, `= black`) | Black wins |

### Test 2.14: Degenerate moves

| Lines | What it tests |
|---|---|
| 2 to 17 | Same-square moves for a pawn, knight, bishop, rook, queen, king and an empty square, both colours |
| 18 to 45 | Standard game: pinned knights moving off the pin (rejected), pawn rejects (straight capture, diagonal without capture, backward, two squares from a non-start rank) |
| 46 to 109 | Setup 1: queen, rook and bishop jumping over a friendly and over an enemy piece, both colours |
| 110 to 164 | Setup 2: the king capturing a protected piece; the x-ray case (stepping along a rook's line to a square it still attacks) |
| 165 to 230 | Setup 3: the three squares between two kings rejected for each colour; every piece type moving onto its own king rejected |
| 231 to 284 | Setup 4: pinned rook and bishop, moves off the pin line rejected and along it legal; capturing the pinner |

### Test 2.15: Other draw rules

Eleven games end with `Stalemate!`: four by insufficient material (lines 1 to 166), four by threefold repetition and three by the fifty-move rule (lines 252 to 1072). The two insufficient-material blocks that must not draw (lines 167 to 251) and the final `resign` end normally.

The expected output assumes these rules:
- **Automatic draw.** There is no claim command. The draw is announced right after the move that causes it, in the same way as a stalemate: `Stalemate!`, then the standard board. A draw adds 0.5 to each side's score.
- **Insufficient material.** The game is drawn when neither side can ever checkmate: K vs k, K+N vs k, K+B vs k, or K+B vs k+b with both bishops on the same square colour. Any pawn, rook or queen, two knights, or bishops on opposite colours keep the game going.
- **Threefold repetition.** A position is the placement of the pieces, the side to move, the castling rights and the en passant square. The same position occurring a third time ends the game. The position at the start of the game counts as the first occurrence. Positions from earlier games do not count.
- **Fifty-move rule.** 100 half-moves (50 by each side) with no pawn move and no capture end the game. The count restarts after a pawn move or a capture.
- **Checkmate and stalemate come first.** If the move gives checkmate or stalemate, that result is printed, not a draw.
- After the draw the game is over: the following `move` lines find no game (`command not found` for each of their tokens), and a new `game` starts from the standard board.

| Lines | What | Draw expected? |
|---|---|---|
| 1 to 41 | K vs k only | yes, on the first move |
| 42 to 83 | K+B vs k, reached by `Rxd8+` and `Kxd8` | yes, on `Kxd8` |
| 84 to 125 | K+N vs k, same pattern | yes, on `Kxd8` |
| 126 to 166 | K+B vs k+b, both bishops on dark squares | yes, on the capture `Bxd8` |
| 167 to 210 | Opposite-coloured bishops (not a draw by this rule) | no |
| 211 to 251 | K+N+N vs k (not a forced draw) | no |
| 252 to 262 | Threefold repetition of the start position: knight shuffles, draw on the 8th move; two more `move` lines after the draw find no game | yes, on the 8th move |
| 263 to 274 | A new game after the draw: the earlier positions are not counted (the same shuffle only repeats twice, then a pawn move) | no (counts restart) |
| 275 to 287 | The same position reached three times by different routes (via g1/g8, then via b1/b8): draw on the third arrival | yes, on the 16th move |
| 288 to 350 | Rook walks a2-a3-a4 while the Black king walks e8-d8: boards repeat with the other side to move (no draw) until the true third occurrence at the 24th move | yes, on the 24th move |
| 351 to 398 | The same placement with and without the castling right: the 8th move repeats the start placement for the third time but the right is gone, so the draw comes on the 9th move | yes, on the 9th move |
| 399 to 539 | Fifty-move rule: K+N vs k+n, 100 quiet moves with no position repeated, draw on the 100th; one more `move` line after the draw finds no game | yes, on the 100th move |
| 540 to 831 | A pawn move resets the count, for White (move 99) and for Black (move 150): the draw only comes at move 250 | yes, on move 250 |
| 832 to 1072 | A knight captures a knight on move 99: the count restarts, so the draw only comes on move 199 | yes, on move 199 |
| 1073 | `resign` with no game running | no |

Why these cases:
- **Different routes** (lines 275 to 287): the draw must count the position itself, not the order of moves.
- **Other side to move** (lines 288 to 350): the same placement of pieces recurs several times with the other side to move before any real repetition. A program that ignores the side to move draws too early. The true third occurrence is the 24th move.
- **Castling rights** (lines 351 to 398): the start placement occurs for the third time on the 8th move, but the castling right is gone then, so it is a different position. A program that ignores castling rights draws one move early. The correct draw is on the 9th move.
- **Resets** (lines 540 to 1072): the pawn moves and the capture each push the draw back by 100 moves. A program that never resets the count would draw at move 100.
- **No accidental repetition** (lines 399 to 539 and 540 to 1072): the long games use a self-avoiding walk, so no position occurs twice. The only possible reason for a draw is the fifty-move rule.

### Test 2.16: Bots where the reply is forced

Bot replies are forced by the position, or every human follow-up is legal against all possible replies.

| Lines | Block (level) | What it covers |
|---|---|---|
| 1 to 93 | 1, 1b (level 1 black, level 3 white) | Bot in check with exactly one reply (a king capture, a single block); the human's next move proves where its piece went |
| 94 to 186 | 2a, 2b (levels 2, 3) | Bot in check with two replies; the follow-up is legal after both |
| 187 to 231 | 3 (level 3) | Exactly one legal move although not in check; then a stalemate by capture |
| 232 to 398 | 4a, 4b, 5a, 5b | Human mates the bot (never asked to move); human stalemates the bot (Draw) |
| 399 to 484 | 6a, 6b | The bot's only moves are four promotions, both colours; ends with `resign` |
| 485 to 531 | 7 (level 2) | The bot's only legal move is a capture |
| 532 to 617 | 9a, 9b | The bot's king has exactly one safe square, then mate |
| 618 to 660 | 10 (level 2) | Three legal king moves, all losing to the same mate |
| 661 to 665 | 8 | `resign` on the bot's turn (bot as white at the start; bot as black after one human move) |

### Test 2.17: Bot level behaviour

Levels 2 and 3 choose an immediate checkmate whenever one exists. Otherwise level 2 gives captures and checks equal priority. Level 3 first minimizes the number of its own pieces the opponent can capture, then prefers captures and checks among those moves. Each block has a preferred set with one or two moves, and the human follow-up is legal after all of them.

| Lines | Level / colour | Case | Expected bot reply |
|---|---|---|---|
| 1 to 44 | 2 black | One capture, no checks | `Ne3xg4` |
| 45 to 88 | 2 white | One capture, no checks | `Bh5xf3` |
| 89 to 132 | 2 white | One check, no captures | `Re3-e8+` |
| 133 to 175 | 2 black | One check, no captures | `Bb5-d7+` |
| 176 to 219 | 2 white | A capture that is also a check | `Re8xe4+` |
| 220 to 263 | 2 black | A capture that is also a check | `Ra1xe1+` |
| 264 to 351 | 2 white, 2 black | One capture plus one separate check | either of the two |
| 352 to 440 | 3 white, 3 black | A knight attacked by a pawn with one safe square | `Nh1-g3`, `Na8-c7` |
| 441 to 485 | 3 black | A capture while another piece is attacked (the king has two legal moves) | `Kc5xc4` |
| 486 to 528 | 3 black | The only check also rescues the attacked knight | `Nd1-c3+` |
| 529 to 618 | 3 white, 3 black | Two captures available | either capture |
| 619 to 706 | 1 black, 1 white | The bot has exactly two quiet legal moves | either |

The level 3 blocks (352 to 528) are deterministic only under one reading of "avoids capture": that after the move none of the bot's pieces is attackable. Under a weaker reading, quiet king moves also qualify.

## Test 3: Sustainability

Checks that the program keeps working across several games in one run. Scores accumulate across the run (win or resign-win = 1, draw = 0.5 each); the expected running score is in a comment after each game. Games are `game human human` except in 3.8 and 3.9, which also use bots and setups.

| Test | What it checks | File | Size | Expected output |
|---|---|---|---|---|
| 3.1 | A second and third game after the first, with the score display | test3_1.in | 3 games | `test3_1.out` |
| 3.2 | Five normal games | test3_2.in | 5 games | `test3_2.out` |
| 3.3 | A normal game, then a valid setup, then a second game | test3_3.in | 9 games | `test3_3.out` |
| 3.4 | A game after a valid setup, then a normal game | test3_4.in | 6 games | `test3_4.out` |
| 3.5 | Games after a win, a loss, a draw and a resign | test3_5.in | 6 games | `test3_5.out` |
| 3.6 | Final score when the program is quit | test3_6.in | 53 lines | `test3_6.out` |
| 3.7 | Final score when the input ends (EOF) | test3_7.in | 42 lines | `test3_7.out` |
| 3.8 | Full bot-vs-bot games run to the end | test3_8.in | 2420 lines | skipped: bot moves are random |
| 3.9 | 61 games in one run | test3_9.in | 673 lines | skipped: bot moves are random |

### Test 3.1: Second game and score display

| Game | Result | Expected score (W:B) | Probe |
|---|---|---|---|
| 1 | Fool's mate, Black wins | 0:1 | |
| 2 | Scholar's mate, White wins | 1:1 | `e7 e5` rejected first (weak probe: game 1 ended on a black move) |
| 3 | Scholar's mate, White wins | 2:1 | `e7 e5` rejected first (strong probe: game 2 ended on a white move) |

### Test 3.2: Five normal games

| Game | Mating pattern | Winner | Score after (W:B) |
|---|---|---|---|
| 1 | Scholar's mate (queen) | White | 1:0 |
| 2 | Fool's mate (queen) | Black | 1:1 |
| 3 | Legal's mate (knight) | White | 2:1 |
| 4 | Caro-Kann knight trap (knight) | White | 3:1 |
| 5 | Blackburne-Shilling smothered mate (knight) | Black | 3:2 |

### Test 3.3: Setup after a game

| Game | What it is | Score after (W:B) |
|---|---|---|
| A1 | Fool's mate | 0:1 |
| A2 | Custom board K+R vs k+r, white first, black resigns | 1:1 |
| A3 | Short normal game, white resigns | 1:2 |
| B1 | Short normal game, white resigns | 1:3 |
| B2 | Custom board with `= black`, black mates with `d8 d1#` | 1:4 |
| B3 | Short normal game | 1:5 |
| C1 | Scholar's mate | 2:5 |
| C2 | Setup first rejected twice (two white kings, then a pawn on row 8), then a valid board, black resigns | 3:5 |
| C3 | Short normal game | 3:6 |

### Test 3.4: Game after a setup, then a normal game

| Game | What it is | Score after (W:B) |
|---|---|---|
| A1 | Setup K+Q vs k, white resigns | 0:1 |
| A2 | Normal game, Scholar's mate | 1:1 |
| B1 | Setup with `= black`, white's first move rejected, white resigns | 1:2 |
| B2 | Normal game: black's first move rejected, then a White mate | 2:2 |
| C1 | Setup with a pawn about to promote: `a7 a8 Q`, then the queen moves, black resigns | 3:2 |
| C2 | Normal game: the promoted queen is gone, Fool's mate | 3:3 |

### Test 3.5: Games after each kind of ending

| Game | Ends by | Score after (W:B) | Next game's probe |
|---|---|---|---|
| 1 | White checkmate (Scholar's mate) | 1:0 | `e7 e5` rejected, then `e2 e4` |
| 2 | Black checkmate (Fool's mate) | 1:1 | same |
| 3 | Stalemate (Loyd, Black stalemated) | 1.5:1.5 | same |
| 4 | White resigns | 1.5:2.5 | same |
| 5 | Black resigns | 2.5:2.5 | same |
| 6 | Black checkmate (Fool's mate) | 2.5:3.5 | |

### Test 3.6: Final score when the program is quit

The unfinished last game does not count. The three lines after `quit` must never be read.

| Lines | Game | Running score (W:B) |
|---|---|---|
| 1 to 8 | Scholar's mate, White wins | 1:0 |
| 9 to 13 | Fool's mate, Black wins | 1:1 |
| 14 to 33 | Sam Loyd's stalemate | 1.5:1.5 |
| 34 to 37 | `e2 e4`, `e7 e5`, White resigns | 1.5:2.5 |
| 38 to 40 | `e2 e4`, Black resigns | 2.5:2.5 |
| 41 to 43 | `e2 e4`, Black resigns | 3.5:2.5 |
| 44 to 49 | Unfinished game (`d2 d4`, `d7 d5`, `c1 f4`, `g8 f6`, `e2 e3`) | 3.5:2.5 |
| 50 | `quit` while that game is running | final 3.5:2.5 |
| 51 to 53 | `move e2 e4`, `game human human`, `quit`: never read | |

### Test 3.7: Final score at end of input

No `quit`: the input ends in the middle of a running game, which must not count.

| Lines | Game | Running score (W:B) |
|---|---|---|
| 1 to 8 | Scholar's mate, White wins | 1:0 |
| 9 to 12 | `e2 e4`, `e7 e5`, White resigns | 1:1 |
| 13 to 32 | Sam Loyd's stalemate | 1.5:1.5 |
| 33 to 35 | `d2 d4`, Black resigns | 2.5:1.5 |
| 36 to 42 | Unfinished game (six moves, White to move), then end of input | final 2.5:1.5 |

### Test 3.8: Bot-vs-bot games run to the end

Eight games, each `game computer [A] computer [B]` followed by 300 bare `move` lines and a `resign`. A game that ends early ignores the leftover lines. A game still running after 300 moves is ended by the `resign`. Bot results are random, so the `.out` must come from a real run.

| Lines | Game |
|---|---|
| 1 to 302 | [1] vs [1] |
| 303 to 604 | [2] vs [2] |
| 605 to 906 | [3] vs [3] |
| 907 to 1208 | [2] vs [3] |
| 1209 to 1510 | [3] vs [1] |
| 1511 to 1812 | [1] vs [2] |
| 1813 to 2114 | [3] vs [2] |
| 2115 to 2416 | [1] vs [1] |
| 2417 to 2420 | `game human human`, `e2 e4`, `e7 e5`, `resign` (a health check) |

### Test 3.9: 61 games in one run

Used to look for memory growth and state leaking across games (for example under `valgrind`). Expected final score: White 35.5, Black 25.5.

| Game numbers | What |
|---|---|
| Every 12th (12, 24, 36, 48, 60) | Sam Loyd's stalemate (0.5 each) |
| 6, 18, 30, 42, 54 | A setup game ended by `resign` (6, 30, 54: Black resigns; 18, 42: White resigns) |
| 5, 10, 15, 20, 25, 35, 40, 45, 50, 55 | A bot game, at most 3 bot moves, ended by `resign` (human vs bot [1], bot [2] vs human, bot [3] vs bot [1]) |
| 10, 20, 30, 40, 50, 60 | A failed `game computer [9] human` line right before the real game |
| All others | Cycle of Fool's mate, Scholar's mate, Legal's mate, White resigns after 4 plies, Black resigns after 3 plies |
| 61 | `e2 e4`, `e7 e5`, White resigns, then `quit` |

## Test 4: Break attempts (commands only)

These files try to break the program using only its own commands (`game`, `move`, `setup`, `+`, `-`, `=`, `done`, `resign`). Every game is human vs human, so every file has a `.out`.

The expected output of 4.1 to 4.7 comes from an independent model of the program (python-chess for the rules, plus the program's print format), not from the program itself. The model and the program were first compared on 1,660 random sessions (about 640,000 command lines) and agreed byte for byte. The outputs of 4.8 and 4.9 are the program's current output, because the behaviour there is a design choice, not a chess rule.

| Test | What it tries to break | File | Lines | Result on the current program |
|---|---|---|---|---|
| 4.1 | A stale en passant square after a stalemate setup | test4_1.in | 196 | passes |
| 4.2 | State carried from one game or setup to the next | test4_2.in | 282 | passes |
| 4.3 | Random session | test4_3.in | 610 | passes |
| 4.4 | Random session | test4_4.in | 494 | passes |
| 4.5 | Random session | test4_5.in | 381 | passes |
| 4.6 | Random session | test4_6.in | 626 | passes |
| 4.7 | Promotion letter on pawn moves that can never be legal | test4_7.in | 114 | passes |
| 4.8 | A missing promotion letter | test4_8.in | 11 | documents current behaviour |
| 4.9 | `setup` while a game is running | test4_9.in | 62 | `setup` is ignored |

### Test 4.1: A stale en passant square after a stalemate setup

Each of the two boards has a side to move with no legal move. The stale en passant square (e3 or d6, left by the game before) would give that side a capture, so it must not carry into the new game. Each board is played twice.

| Lines | What it tests |
|---|---|
| 1 to 3 | A game with only `e2 e4`, then `resign`. The en passant square e3 is left behind. |
| 4 to 47 | Board 1 as it stands: Black (to move) has king h8 boxed in by a queen on g6, pawn d4 blocked by a pawn on d3, with a white pawn on e4 beside it. `done` is accepted and the first `move` (`d4 e3`, no en passant) is rejected with `Stalemate!` (line 46). |
| 48 to 97 | The same prelude, then board 1 with `- d3` before `done`. Game: `d4 e3` (en passant, rejected), `d4 d3`, `a1 b1`, `resign`. |
| 98 to 145 | A game `e2 e4`, `d7 d5`, `resign` leaves d6 behind. Board 2 as it stands: White (to move) has king h1 boxed in by a queen on g3 and pawn e5 blocked by e6, with a black pawn on d5. `done` is accepted, and `e5 d6` is rejected with `Stalemate!` (line 144). |
| 146 to 196 | The same prelude, then board 2 with `- e6` before `done`. Game: `e5 d6` (rejected), `e5 e6`, `a8 b8`, `resign`. |

### Test 4.2: State carried from one game or setup to the next

| Lines | What must not carry over |
|---|---|
| 1 to 19 | Castling rights. Game 1 moves both kings and brings them home, so `e1 g1` is rejected. Game 2 is a fresh game where `e1 g1` and `e8 g8` must work. |
| 20 to 65 | The en passant square. A game with only `a2 a4`, then a setup with pawns on a4 and b4 and Black to move: `b4 a3` is rejected. |
| 66 to 110 | The side to move. A setup with `= black` whose game ends by `resign`; the next standard game starts with White (`e7 e5` rejected, `e2 e4` accepted). |
| 111 to 189 | `= black` stays in force across a second setup that has no `=` (`e1 e2` rejected, `e8 e7` accepted) |
| 190 to 229 | The board. After a game from a sparse setup, the next game uses the standard board. |
| 230 to 238 | The winner's turn. After Black wins by Fool's mate, the next game starts with White. |
| 239 to 282 | A setup that is finished and then reopened keeps its pieces (`+ Q d1`, `+ q d8` are added to the first setup). The game ends in a draw when `e8 d8` leaves bare kings (line 281) |

### Tests 4.3 to 4.6: Random sessions

Each file is a seeded random session. A session mixes standard games with games from random setups (castling-ready boards, pawn boards near promotion and en passant, random piece mixes). About 40% of the moves are illegal attempts: moves that leave the king in check, castling tries, the other side's pieces, random squares, bad pawn steps. Legal moves prefer mates, stalemates, castling, en passant, promotion and captures. Some setups call `done` on an invalid board on the way.

| File | Games | Setups | Accepted moves | Rejected moves | Endings |
|---|---|---|---|---|---|
| test4_3.in | 7 | 4 | 280 | 177 | 1 White win, 1 Black win, 1 draw (insufficient material) |
| test4_4.in | 7 | 2 | 196 | 103 | 1 White win, 2 draws (1 by insufficient material) |
| test4_5.in | 9 | 4 | 92 | 57 | 1 White win, 2 draws (both insufficient material) |
| test4_6.in | 5 | 3 | 105 | 67 | 1 White win, 3 draws (1 by insufficient material) |

Games that don't end by mate, stalemate or a draw rule end by `resign`. The expected outputs include the fifty-move, threefold-repetition and insufficient-material draws. 4.3 and 4.5 were regenerated with the draw rules on, so their games end cleanly at a draw and the next `game` starts on a fresh board: 4.3 draws at input line 145 and 4.5 at input lines 119 and 205, all by insufficient material. In 4.4 (input line 244) and 4.6 (input line 144) a game reaches too little material to mate and ends in a draw, and the leftover moves of that game print `command not found`. The `move` lines left in such a game then find no game and print `command not found`. In 4.4 and 4.6 those leftover moves are not counted as accepted or rejected.

### Test 4.7: Promotion letter on pawn moves that can never be legal

The program reads a promotion letter whenever the piece on the from-square is a pawn and the to-square is on row 1 or 8, before it checks the move. Every such move here carries its letter on the same line.

| Lines | What it tests |
|---|---|
| 1 to 12 | From the standard board: a pawn jumping six rows (`e2 e8 Q`), the other side's pawn (`a7 a8 Q`), a pawn moving backwards (`e2 e1 R`, `e7 e8 B`), and the same for Black. All rejected. |
| 13 to 64 | Pawns one step from promotion: a diagonal with nothing to capture (`h7 g8 Q`, rejected), a capture-promotion to a knight (`a7 b8 N`), a blocked straight step (`g2 g1 Q`, rejected), a promotion to a knight (`b2 b1 N`) |
| 65 to 114 | Pawns blocked by their own rook: straight and both diagonals, for White and Black. All rejected. |

### Test 4.8: A missing promotion letter

`move e2 e8` has no letter. The program asks for one and throws away every following line until one starts with `Q`, `R`, `N` or `B`. Here five commands are lost (lines 3 to 7), including a `resign` and a new `game`. Line 8 (`Q`) ends the prompt, the move is rejected, and lines 9 to 11 run normally.

The `.out` is the current behaviour. If you change how a missing letter is handled, regenerate it.

### Test 4.9: `setup` while a game is running

`setup` is ignored while a game is running: it prints no `select` prompt, and the commands that were meant for setup (`- e7`, `+ P d4`, `= white`, `done`) are read as ordinary commands. Each of their words prints `command not found`, the board is never edited, and the `move` lines that follow are played on the unedited board. No game in this file ends in mate or a draw, so every block ends by `resign`. The table lists what each block was written to do; none of those edits happens now.

| Lines | What it tests |
|---|---|
| 1 to 9 | `= white` gives White a second move in a row |
| 10 to 19 | Removing the black queen mid-game |
| 20 to 29 | Removing the black king: `done` is rejected, the next `move` line is read as a setup command, and the king must be put back |
| 30 to 36 | After `e2 e4`, a black pawn added on d4 may capture en passant on e3 (accepted) |
| 37 to 50 | Castling stays lost after both kings moved, even when the edit clears f1 and g1 (`e1 g1` rejected) |
| 51 to 62 | An edit that sets up a mate in one; `h5 f7` wins and the next game starts from the standard board |

## Test 5: Castling
Castling has five conditions: the king and that rook have never moved, the squares between them are empty, the king is not in check, and the king does not pass over or land on an attacked square. The rook may be attacked, and `b1`/`b8` may be attacked on the queen side. These files try every condition for both colours and both sides, plus the lifecycle of the rights.

Each case is its own block: `setup` (all 32 standard squares cleared with `-`, then the pieces), `done`, `game human human`, moves, `resign`. A rejected castle is followed by a legal move of the same colour, to show the game goes on and the turn did not change. An accepted castle is followed by a Black move.

How the files were made:
- Files 5.1, 5.3, 5.5 and 5.7 are the White versions. Files 5.2, 5.4, 5.6 and 5.8 are the same cases mirrored (every rank flipped, every piece changed colour, White and Black swapped). They have the same line ranges as their White file, and they test Black's castling with Black's own rook, pawn and king squares.
- The expected outputs come from an independent model (python-chess for the rules plus the program's print format). Before each file was saved, every castle attempt was checked against what the case intends (accepted or rejected), so a wrong case can't be saved.
- The model and the program agree byte for byte on all nine files.
- Seven deliberate breaks of the castling code were each caught (see the end of this section).

| Test | What it tries | File | Lines | Cases |
|---|---|---|---|---|
| 5.1 | Blocked squares, check, and attacked squares (White) | test5_1.in | 2217 | 47 |
| 5.2 | The same, mirrored for Black | test5_2.in | 2217 | 47 |
| 5.3 | Rights lost by king or rook moves, rook captures and promotions (White) | test5_3.in | 835 | 16 |
| 5.4 | The same, mirrored for Black | test5_4.in | 835 | 16 |
| 5.5 | Wrong geometry and missing rooks (White) | test5_5.in | 612 | 13 |
| 5.6 | The same, mirrored for Black | test5_6.in | 612 | 13 |
| 5.7 | Castling that gives check, mate or stalemate (White) | test5_7.in | 532 | 12 |
| 5.8 | The same, mirrored for Black | test5_8.in | 532 | 12 |
| 5.9 | Real games: rights come back in the next game, after mate, draw and setup games | test5_9.in | 297 | 17 |

### Test 5.1: Blocked squares, check and attacked squares (White)

| Lines | What it tests |
|---|---|
| 1 to 45 | Nothing in the way: king side |
| 46 to 90 | Nothing in the way: queen side |
| 91 to 137 | Own bishop on f1: king side blocked, queen side legal |
| 138 to 184 | Own knight on g1: king side blocked, queen side legal |
| 185 to 232 | Own bishop f1 and knight g1: king side blocked |
| 233 to 279 | Own knight on b1: queen side blocked, king side legal |
| 280 to 326 | Own bishop on c1: queen side blocked, king side legal |
| 327 to 373 | Own queen on d1: queen side blocked, king side legal |
| 374 to 422 | Own pieces on b1, c1 and d1 |
| 423 to 469 | Enemy knight on f1: king side blocked |
| 470 to 516 | Enemy knight on g1: king side blocked |
| 517 to 563 | Enemy knight on b1: queen side blocked |
| 564 to 610 | Enemy knight on c1: queen side blocked |
| 611 to 657 | Enemy knight on d1: queen side blocked |
| 658 to 706 | King in check from a rook (Black gives the check first): neither side |
| 707 to 755 | King in check from a bishop (Black gives the check first): neither side |
| 756 to 804 | King in check from a knight (Black gives the check first): neither side |
| 805 to 853 | King in check from a pawn (Black gives the check first): neither side |
| 854 to 902 | King in check from a queen (Black gives the check first): neither side |
| 903 to 949 | f1 attacked by a rook: king side rejected, queen side legal |
| 950 to 996 | f1 attacked by a bishop |
| 997 to 1044 | f1 and d1 both attacked by a knight on e3 |
| 1045 to 1092 | f1 and d1 both attacked by a pawn on e2 |
| 1093 to 1139 | f1 attacked by a queen |
| 1140 to 1186 | d1 attacked by a rook: queen side rejected, king side legal |
| 1187 to 1233 | d1 attacked by a bishop (the same bishop also attacks the h1 rook) |
| 1234 to 1280 | d1 attacked by a knight on f2 |
| 1281 to 1327 | d1 attacked by a pawn on c2 |
| 1328 to 1374 | d1 attacked by a queen |
| 1375 to 1421 | g1 attacked by a rook |
| 1422 to 1468 | g1 attacked by a bishop on d4 |
| 1469 to 1515 | g1 attacked by a knight on h3 |
| 1516 to 1562 | g1 attacked by a pawn on h2 |
| 1563 to 1609 | g1 attacked by a queen |
| 1610 to 1656 | c1 attacked by a rook |
| 1657 to 1703 | c1 attacked by a bishop on a3 |
| 1704 to 1750 | c1 attacked by a knight on b3 |
| 1751 to 1797 | c1 attacked by a pawn on b2 |
| 1798 to 1844 | c1 attacked by a queen |
| 1845 to 1890 | b1 attacked by a rook: queen side still legal |
| 1891 to 1936 | b1 attacked by a bishop on h7 |
| 1937 to 1983 | b1 attacked by a knight on d2 (also attacks f1: king side rejected) |
| 1984 to 2029 | b1 attacked by a queen |
| 2030 to 2075 | The h1 rook is attacked: king side still legal |
| 2076 to 2121 | The a1 rook is attacked by a bishop on h8: queen side still legal |
| 2122 to 2169 | f1 attacked by a pinned rook (f5, pinned by a5 against the king on g5) |
| 2170 to 2217 | d1 attacked by a pinned rook (d5, pinned the same way) |

### Test 5.3: Rights lost (White)

| Lines | What it tests |
|---|---|
| 1 to 51 | King steps to e2 and back: both sides lost |
| 52 to 102 | King steps to d1 and back: both sides lost |
| 103 to 153 | King steps to f1 and back: both sides lost |
| 154 to 203 | The h1 rook goes to h2 and back: king side lost, queen side legal |
| 204 to 253 | The a1 rook goes to b1 and back: queen side lost, king side legal |
| 254 to 307 | Both rooks leave and return: both sides lost |
| 308 to 359 | h1 rook captured by a bishop, recaptured by a second rook: new rook has no right |
| 360 to 411 | a1 rook captured by a bishop, recaptured by a second rook: new rook has no right |
| 412 to 460 | h1 rook captured by a promoting pawn (g2 takes h1 and becomes a knight) |
| 461 to 509 | a1 rook captured by a promoting pawn (b2 takes a1 and becomes a knight) |
| 510 to 562 | The other colour keeps its rights when White's king moves: Black castles king side |
| 563 to 615 | The other colour keeps its rights when White's king moves: Black castles queen side |
| 616 to 670 | Castled king cannot castle again: from g1 back to e1 via f2 |
| 671 to 725 | Castled king cannot castle again: queen side, king returns to e1 via d2 |
| 726 to 776 | A second castle right after the first is impossible: the castled king is no longer on e1 |
| 777 to 835 | King and rook both walk back to e1 and h1 after a castle: no right is restored |

### Test 5.5: Geometry and missing rooks (White)

| Lines | What it tests |
|---|---|
| 1 to 47 | King on d1 tries d1 f1 and d1 b1 (two squares, but not from e1) |
| 48 to 94 | King on f1 tries f1 h1 (own rook) and f1 d1 |
| 95 to 140 | King on e2 with rooks on a2 and h2 tries e2 g2 and e2 c2 |
| 141 to 185 | King on e1 and no rooks at all |
| 186 to 232 | Enemy knights on a1 and h1 instead of rooks |
| 233 to 279 | Rook on g1 and rook on b1 instead of the corner rooks |
| 280 to 324 | Only the king-side rook exists: queen side rejected, king side legal |
| 325 to 369 | Only the queen-side rook exists: king side rejected, queen side legal |
| 370 to 417 | The king tries to reach its own rook or three squares: e1 h1, e1 a1, e1 b1, then castles |
| 418 to 468 | The wrong colour tries to castle first; after White castles, Black may not castle king side (f8 is on the rook's file) but may castle queen side |
| 469 to 517 | Castling moves that land on a piece of the same colour: king captures its own rook or pieces |
| 518 to 565 | Castling with the king-side rook missing and the squares attacked: both rejected cleanly |
| 566 to 612 | Castling attempt written with the rook's square (e1 h1) and a three-square queen move (e1 b1) |

### Test 5.7: Castling that gives check, mate or stalemate (White)

| Lines | What it tests |
|---|---|
| 1 to 47 | King-side castle gives check along the f-file; Black must answer it |
| 48 to 94 | Queen-side castle gives check along the d-file; Black must answer it |
| 95 to 138 | King-side castle gives checkmate (queen and bishop cover the escape squares) |
| 139 to 181 | King-side castle gives checkmate (second position) |
| 182 to 224 | Queen-side castle gives checkmate |
| 225 to 267 | Queen-side castle gives checkmate (second position) |
| 268 to 309 | King-side castle gives stalemate |
| 310 to 351 | King-side castle gives stalemate (second position) |
| 352 to 393 | Queen-side castle gives stalemate |
| 394 to 435 | Queen-side castle gives stalemate (second position) |
| 436 to 484 | Both colours castle in the same game, on opposite sides |
| 485 to 532 | A castle while an en passant square is set (the pawn double step does not affect castling) |

Test 5.2, 5.4, 5.6 and 5.8 repeat 5.1, 5.3, 5.5 and 5.7 with colours swapped; use the same line ranges.

In 5.7 the mate and stalemate cases end the game by the castle. The output is `Checkmate! White wins!` or `Stalemate!` (and, in the mirrored file, `Checkmate! Black wins!` or `Stalemate!`), then the standard board. Each file has 4 wins and 4 draws.

### Test 5.9: Real games and carry-over

| Lines | What it tests |
|---|---|
| 1 to 10 | Standard start: both castle king side |
| 11 to 20 | Next game: both castle king side again (rights came back) |
| 21 to 32 | Next game: both castle queen side |
| 33 to 46 | Next game: castling is rejected at the start, then both castle king side |
| 47 to 59 | White castles king side and plays the rook to e1 afterwards; Black develops but does not castle |
| 60 to 73 | Game: White king walks e2 and back, Black castles, White cannot castle |
| 74 to 92 | Game: the h1 rook moves away and back, so White's king-side castle is rejected |
| 93 to 97 | Fool's mate (the game ends without resign) |
| 98 to 107 | After a mate: both castle king side again |
| 108 to 115 | Scholar's mate (the game ends without resign) |
| 116 to 127 | After the second mate: both castle queen side |
| 128 to 167 | A setup stalemate by castling ends a game as a draw |
| 168 to 177 | After the draw: both castle king side from the standard board |
| 178 to 225 | A setup game where White castles king side, Black queen side, then both play on |
| 226 to 235 | After that setup game: castling is available again from the standard board |
| 236 to 283 | A setup with Black to move after a game where both sides had castled: Black castles king side, White queen side |
| 284 to 297 | A game where both castles are attempted with the pieces still home, then played out to castle |

Each game here is played from the standard board with `game human human`, or from a setup, and the castling rights of the earlier game must not affect the later one.

### Checking that the tests catch castling bugs

Seven deliberate breaks were put into a copy of `Validate4.cc` and `System.cc`, and all test5 files were run on each one:

| Break | Caught by |
|---|---|
| The rule state is never reset between games | all nine files |
| The square the king passes over is not checked | 5.1, 5.2, 5.5, 5.6 |
| Castling out of check is allowed | 5.1, 5.2 |
| A captured rook keeps its castling right | 5.3, 5.4 |
| A king move keeps the rights | 5.3, 5.4 |
| A moved rook keeps its castling right | 5.3, 5.4 |
| The squares between king and rook need not be empty | 5.1, 5.2 |

### Notes on the model
- python-chess accepts `e1 h1` ("king takes its own rook") as castling. The program rejects it, and so does the suite: the model treats any move onto a square holding a piece of the mover's colour as illegal.
- Setups cannot start with a king in check (`done` rejects them). So the "king in check" cases let the opponent give the check with a real move first.

## Test 6: Level 4 bot

The level 4 bot searches three plies (its move, the reply, its next move) with alpha-beta pruning and scores material plus small bonuses for advanced pawns and developed minor pieces (see `ComputerMove.cc`). Ties between equal best moves are broken by a random shuffle, so a `.out` is only stable when **every bot turn has exactly one best move**. All eight files below were built that way: each bot turn was checked with an independent copy of the search written in Python, and positions with a tie were rejected.

| Test | What it tries | File | Lines |
|---|---|---|---|
| 6.1 | Mate in one, White bot (14 positions) | test6_1.in | 608 |
| 6.2 | The same 14 positions mirrored, Black bot | test6_2.in | 608 |
| 6.3 | Mate in two, White bot: bot move, a scripted human reply, bot mates (10 positions) | test6_3.in | 457 |
| 6.4 | Mate in two, Black bot (10 positions) | test6_4.in | 447 |
| 6.5 | Material and promotion positions: up to three bot moves with scripted human replies (12 positions) | test6_5.in | 582 |
| 6.6 | Longer games against a scripted human, from the standard board with pieces removed | test6_6.in | 399 |
| 6.7 | Bot against bot (`game computer [4] computer [4]`) played to checkmate or stalemate (5 games) | test6_7.in | 247 |
| 6.8 | Input handling around bot turns, scores across games | test6_8.in | 197 |

How the files were made:
- Setup blocks clear the 32 standard squares with `-`, then place pieces with `+`, then `done`. A game is `game computer [4] human` (or `game human computer [4]`, or both bots), and a bot turn is a bare `move`.
- The positions were picked from about 29,500 random ones. A position is kept only when the Python search finds one best move, and the other moves score lower.
- The expected output comes from the same independent model used for Tests 4 and 5: each bare `move` is replaced by the human move the search chose, and the model gives the byte-exact board output. Each file was then run 25 times on the program with no difference, because the program's tie-break is random but never reached.
- Mirroring (6.2, 6.4 and the Black games) flips every rank, swaps piece colours and swaps the side to move.
- Each file ends with `resign`, which ends the last game (or does nothing if no game is running).

### Test 6.1 and 6.2: Mate in one

Each block is `setup`, `done`, `game`, one bot `move`, and the game ends at once (`Checkmate! White wins!` or `Checkmate! Black wins!`). 6.2 has the same line ranges. The positions mix three kinds: pieces placed near an edge king, free-form piece soups, and positions with a pawn on the seventh rank where the winning move is a promotion.

| Lines | What it tests |
|---|---|
| 1 to 44 | Edge-king position, bot plays b8h8 |
| 45 to 89 | Edge-king position, bot plays d3b5 |
| 90 to 131 | Edge-king position, bot plays b4f8 |
| 132 to 175 | Edge-king position, bot plays d2g2 |
| 176 to 216 | Edge-king position, bot plays c8c1 |
| 217 to 258 | Edge-king position, bot plays g4h4 |
| 259 to 302 | Free-form position, bot plays g4a4 |
| 303 to 349 | Free-form position, bot plays d4e6 |
| 350 to 393 | Free-form position, bot plays d2a5 |
| 394 to 436 | Free-form position, bot plays b5b8 |
| 437 to 480 | Pawn on the seventh rank, bot plays c7c8q |
| 481 to 524 | Pawn on the seventh rank, bot plays d5h1 |
| 525 to 565 | Pawn on the seventh rank, bot plays f2d2 |
| 566 to 607 | Pawn on the seventh rank, bot plays e6e4 |

### Test 6.3 and 6.4: Mate in two

The bot sees mate in two (its move, any reply, its mate) and must choose the one first move that forces it. The human reply is scripted and chosen so the bot's second move is also unique.

| Lines | What it tests |
|---|---|
| 1 to 44 | promo mate in 2 (c3f6, human f4g4) |
| 45 to 86 | mate mate in 2 (d7e6, human f8e8) |
| 87 to 132 | mate mate in 2 (d5e3, human h1h2) |
| 133 to 176 | mate mate in 2 (e5f6, human h5h6) |
| 177 to 224 | free mate in 2 (h5h8, human g8g7) |
| 225 to 270 | free mate in 2 (h8f6, human h4h5) |
| 271 to 316 | free mate in 2 (b6e6, human e4f4) |
| 317 to 361 | mate mate in 2 (f1f6, human h6h5) |
| 362 to 410 | free mate in 2 (g4g7, human d3d2) |
| 411 to 456 | promo mate in 2 (h3a3, human a1b1) |

6.4 has the same kind of blocks for Black (10 positions, lines in `test6_4.in`).

### Test 6.5: Material and promotion

| Lines | What it tests |
|---|---|
| 1 to 48 | promo, bot White, 3 bot move(s) |
| 49 to 98 | promo, bot Black, 3 bot move(s) |
| 99 to 145 | free, bot White, 3 bot move(s) |
| 146 to 198 | free, bot Black, 3 bot move(s) |
| 199 to 242 | promo, bot White, 1 bot move(s) |
| 243 to 295 | free, bot Black, 3 bot move(s) |
| 296 to 346 | free, bot White, 3 bot move(s) |
| 347 to 388 | promo, bot Black, 1 bot move(s) |
| 389 to 434 | promo, bot White, 2 bot move(s) |
| 435 to 486 | free, bot Black, 3 bot move(s) |
| 487 to 534 | free, bot White, 2 bot move(s) |
| 535 to 582 | free, bot Black, 2 bot move(s) |

### Test 6.6: Longer games

Each game starts from the standard board with 1 to 3 pieces of one side removed (so the bot has no tie on its first move), the human is scripted with random legal moves, and the bot answers with its unique best move. Games alternate between a White bot and a Black bot.

| Lines | What it tests |
|---|---|
| 1 to 97 | bot White, 16 bot moves, game ended |
| 98 to 200 | bot Black, 19 bot moves, game ended |
| 201 to 306 | bot White, 20 bot moves, human resigns |
| 307 to 399 | bot Black, 14 bot moves, human resigns |

### Test 6.7: Bot against bot

Both sides are level 4, so every turn is a bare `move`. After every seventh bot move the line also carries ` e2 e4`: a bot ignores up to two squares after `move`.

| Lines | What it tests |
|---|---|
| 1 to 50 | kc8 nf7 Pc6 ra6 Bg5 Ke4 Qc4 Rd3 qb3 (White to move), 5 plies to the end |
| 51 to 100 | Kg7 pf7 Ra6 Nc5 kh3 pa3 Rg2 pd2 pb2 (Black to move), 5 plies to the end |
| 101 to 148 | Bd7 Qf6 bc4 pa4 Na3 kh2 Ka1 (White to move), 5 plies to the end |
| 149 to 199 | qh8 kh6 qb5 Nh4 pd4 Pa4 pe2 Ke1 Ba1 (Black to move), 6 plies to the end |
| 200 to 246 | Qa8 Nh7 rf6 pf5 kh4 Ka3 (White to move), 5 plies to the end |

### Test 6.8: Input handling around bot turns

| Lines | What it tests |
|---|---|
| 1 to 82 | Bot White: extras after the bot's `move` are ignored; illegal human attempts; `game` while playing; human resigns |
| 83 to 154 | Bot Black: after a human move the Black bot is to move and `resign` counts for White |
| 155 to 196 | Bot Black mates at once, summary shows the scores gained in the earlier games |

### Checking that the tests catch bot bugs

Five deliberate changes were made in a copy of `ComputerMove.cc`; every test6 file was run on each:

| Change | Caught by |
|---|---|
| Search depth 2 instead of 3 | 6.3 to 6.8 |
| Search depth 1 instead of 3 | 6.3 to 6.8 |
| Mate score no longer depends on depth (a slower mate scores the same) | all eight files |
| No advanced-pawn bonus in the evaluation | 6.6, 6.7, 6.8 |
| Move ordering ignores promotions | not caught, and cannot be: ordering only changes how many branches are pruned, not the result |

### Notes on the model
- The bot ignores optional squares after a bare `move`, but they are read before the next command. A `move a1 h8` placed as the very last bot line would swallow the following command, so the last bot move in a file has none.
- A `game ...` line while a game is running is ignored, and each of its three words (`computer`, `[4]`, `human`) is then read as an unknown command.

## Test 7: Malformed commands

These files feed the four top-level commands (`game`, `move`, `setup`, `resign`) and the setup commands (`+`, `-`, `=`, `done`) with wrong, missing or extra tokens. Every game is human vs human, so every file has a `.out`.

The `.out` files are the **current behaviour** of the program, not an independent model: there is no spec for how malformed input should be answered. They catch any change in that behaviour. If you change how a case is handled, regenerate that `.out`.

Before the files were written, about 70 hand-made inputs and 1,200 random sessions of malformed tokens were run on a normal build and on a debug build (`-D_GLIBCXX_DEBUG -D_GLIBCXX_ASSERTIONS -fstack-protector-all`). There were no crashes, no hangs and no differences between the two builds. What the files show instead is **input that gets swallowed**: a later command is read as part of an earlier one and lost.

Each block starts its own game or setup and ends with `resign`, so a swallowed line cannot spill into the next block. Running each block alone and joining the outputs gives the same `.out`.

| Test | What it tries | File | Lines |
|---|---|---|---|
| 7.1 | Bad squares in `move` | test7_1.in | 54 |
| 7.2 | An incomplete `move` followed by each kind of command | test7_2.in | 46 |
| 7.3 | Bad promotion letters | test7_3.in | 293 |
| 7.4 | `game` with bad players | test7_4.in | 65 |
| 7.5 | Setup commands with bad tokens | test7_5.in | 67 |
| 7.6 | `resign`, unknown words, whitespace, `quit` | test7_6.in | 29 |

### What the files show

| Problem | Where | Effect |
|---|---|---|
| A bad square starts the `from:`/`to:` prompts, which read whole lines until they get two good squares | 7.1, 7.2 | The next `move` command is lost. Any line that does not start with two squares is thrown away. |
| After a bare `move`, only a line starting with `m`, `r`, `s` or `q` is kept as a command (`nextIsCommand`) | 7.2 | `game`, `done`, `+ ...` and unknown words are swallowed. |
| After `move e2` (one square), the next token is read as the to-square without the `nextIsCommand` check | 7.2 | `resign` and `move e2 e4` are swallowed. |
| A bad promotion letter is answered by `promote to(QRNB): `, and the next line is thrown away | 7.3 | A retry like `move a7 a8 Q` is lost. Only a line that starts with `Q`, `R`, `N` or `B` is used. |
| Only the first character of the promotion token is read | 7.3 | `Queen` promotes to a queen, and `ueen` becomes `command not found`. |
| After a bad `game`, the program keeps reading player names until it gets a valid pair | 7.4 | `setup`, `move` and `resign` are each rejected as player names. |
| `+ k` or `- e` with no square reads the next line as the square | 7.5 | The `done` on the next line is lost. |
| `=` with an unknown colour prints nothing | 7.5 | The turn silently stays the same. |
| Lenient parsing | 7.1, 7.5 | `move e2e4`, `move e 2 e 4` and `+ Qd4` are accepted. A letter glued after a square (`e5x`) becomes its own command. |

### Test 7.1: Bad squares in `move`

Each block is `game human human`, the bad `move`, then `move d2 d4`, then a bare `e2 e4`, then `resign`.

| Lines | Input | What happens now |
|---|---|---|
| 1 to 5 | `move e9 e4` (row 9), then `move d2 d4`, then a bare `e2 e4` | `from:`/`to:` prompts; `move d2 d4` is swallowed; the bare `e2 e4` is played |
| 6 to 10 | `move a0 a1` (row 0), then `move d2 d4`, then a bare `e2 e4` | `from:`/`to:` prompts; `move d2 d4` is swallowed; the bare `e2 e4` is played |
| 11 to 15 | `move z2 z4` (column z), then `move d2 d4`, then a bare `e2 e4` | `from:`/`to:` prompts; `move d2 d4` is swallowed; the bare `e2 e4` is played |
| 16 to 20 | `move E2 E4` (capital letters), then `move d2 d4`, then a bare `e2 e4` | `from:`/`to:` prompts; `move d2 d4` is swallowed; the bare `e2 e4` is played |
| 21 to 25 | `move 22 44` (digits only), then `move d2 d4`, then a bare `e2 e4` | `from:`/`to:` prompts; `move d2 d4` is swallowed; the bare `e2 e4` is played |
| 26 to 30 | `move e99999999999999999999 e4` (a row too big for an int), then `move d2 d4`, then a bare `e2 e4` | `from:`/`to:` prompts; `move d2 d4` is swallowed; the bare `e2 e4` is played |
| 31 to 35 | `move e-1 e4` (a negative row), then `move d2 d4`, then a bare `e2 e4` | `from:`/`to:` prompts; `move d2 d4` is swallowed; the bare `e2 e4` is played |
| 36 to 40 | `move e2 e9` (a bad to-square), then `move d2 d4`, then a bare `e2 e4` | `from:`/`to:` prompts; `move d2 d4` is swallowed; the bare `e2 e4` is played |
| 41 to 45 | `move é2 e4` (a non-ASCII letter), then `move d2 d4`, then a bare `e2 e4` | `from:`/`to:` prompts; `move d2 d4` is swallowed; the bare `e2 e4` is played |
| 46 to 50 | `move e 2 e 4` (column and row split by spaces), then `move d2 d4`, then a bare `e2 e4` | Read as `e2` and `e4`: the move is played, `move d2 d4` is then Black's turn and rejected, and `e2`, `e4` are each `command not found` |
| 51 to 54 | Lenient forms that are accepted: `move e2e4` (glued), then `move e7 e5x` (trailing letter read as a command) | Both moves are played; the `x` is `command not found` |

### Test 7.2: An incomplete `move`, then another command

Each block is `game human human`, an incomplete `move`, the next command, then a bare `e2 e4` (to answer the `from:`/`to:` prompts if they appear), then `resign`.

| Lines | Input | What happens now |
|---|---|---|
| 1 to 5 | Bare `move`, then `resign` (starts with r) | `resign` runs; `e2`, `e4` are `command not found` |
| 6 to 11 | Bare `move`, then `setup` (starts with s) | `setup` is ignored during the game, `done` prints `command not found`, then `move e2 e4` is played |
| 12 to 16 | Bare `move`, then `move e2 e4` (starts with m) | `move e2 e4` is played; the bare `e2`, `e4` are `command not found` |
| 17 to 21 | Bare `move`, then `game human human` (starts with g) | `game human human` is swallowed by the `from:` prompt; the bare `e2 e4` is played |
| 22 to 26 | Bare `move`, then `hello` (an unknown word) | `hello` is swallowed; the bare `e2 e4` is played |
| 27 to 31 | Bare `move`, then `+ Q d4` (a setup command) | `+ Q d4` is swallowed; the bare `e2 e4` is played |
| 32 to 36 | Bare `move`, then `done` (starts with d) | `done` is swallowed; the bare `e2 e4` is played |
| 37 to 41 | `move e2` (one square), then `resign` | `resign` is swallowed (read as the to-square); the bare `e2 e4` is played, then the second `resign` runs |
| 42 to 46 | `move e2` (one square), then `move e2 e4` | `move e2 e4` is swallowed; the bare `e2 e4` is played |

### Test 7.3: Bad promotion letters

Each block sets up White king e1, Black king h8 and a White pawn on a7, then plays `game human human`.

| Lines | Input | What happens now |
|---|---|---|
| 1 to 42 | `move a7 a8 q` (lower case), then `move a7 a8 Q`, then `N` alone | `promote to(QRNB): ` twice; `move a7 a8 Q` is swallowed; `N` promotes to a knight |
| 43 to 84 | `move a7 a8 K` (a king), then `move a7 a8 Q`, then `N` alone | `promote to(QRNB): ` twice; `move a7 a8 Q` is swallowed; `N` promotes to a knight |
| 85 to 126 | `move a7 a8 P` (a pawn), then `move a7 a8 Q`, then `N` alone | `promote to(QRNB): ` twice; `move a7 a8 Q` is swallowed; `N` promotes to a knight |
| 127 to 168 | `move a7 a8 1` (a digit), then `move a7 a8 Q`, then `N` alone | `promote to(QRNB): ` twice; `move a7 a8 Q` is swallowed; `N` promotes to a knight |
| 169 to 210 | `move a7 a8 Queen` (a whole word), then `move a7 a8 Q`, then `N` alone | `Q` is read, the pawn becomes a queen; `ueen` is `command not found`; `move a7 a8 Q` then has no pawn on a7, is rejected, and its `Q` becomes `command not found`; so does `N` |
| 211 to 252 | `move a7 a8 RN` (two letters), then `move a7 a8 Q`, then `N` alone | `R` is read, the pawn becomes a rook; `N` is `command not found`; then as in the row above |
| 253 to 293 | `move a7 a8` with the letter on the next line | The letter on the next line is read: the pawn becomes a rook |

In the first four blocks the knight promotion leaves K+N vs k, so each of those games ends in `Stalemate!` right after the promotion (insufficient material). The draw points are checked against python-chess. Everything else in the file records the current behaviour.

### Test 7.4: `game` with bad players

| Lines | Input | What happens now |
|---|---|---|
| 1 to 7 | `game human` (one player), then `setup`, `move e2 e4`, `resign`, then `game human human` | The first error comes when `setup` is read as Black's player; then `move e2 e4` and `resign` are each answered with the player error and `White Black:`; only `game human human` starts a game |
| 8 to 14 | `game human robot` (unknown player), then `setup`, `move e2 e4`, `resign`, then `game human human` | `setup`, `move e2 e4` and `resign` are each answered with the player error and `White Black:`; only `game human human` starts a game |
| 15 to 21 | `game computer [0] human` (level 0), then `setup`, `move e2 e4`, `resign`, then `game human human` | `setup`, `move e2 e4` and `resign` are each answered with the player error and `White Black:`; only `game human human` starts a game |
| 22 to 28 | `game computer [5] human` (level 5), then `setup`, `move e2 e4`, `resign`, then `game human human` | `setup`, `move e2 e4` and `resign` are each answered with the player error and `White Black:`; only `game human human` starts a game |
| 29 to 35 | `game computer 4 human` (level without brackets), then `setup`, `move e2 e4`, `resign`, then `game human human` | `setup`, `move e2 e4` and `resign` are each answered with the player error and `White Black:`; only `game human human` starts a game |
| 36 to 42 | `game Human Human` (capital letters), then `setup`, `move e2 e4`, `resign`, then `game human human` | `setup`, `move e2 e4` and `resign` are each answered with the player error and `White Black:`; only `game human human` starts a game |
| 43 to 49 | `game resign` (a command as a player), then `setup`, `move e2 e4`, `resign`, then `game human human` | `setup`, `move e2 e4` and `resign` are each answered with the player error and `White Black:`; only `game human human` starts a game |
| 50 to 56 | `game computer` (computer with no level), then `setup`, `move e2 e4`, `resign`, then `game human human` | `setup` is read as the level; then `move e2 e4` and `resign` are each rejected the same way; `game human human` starts a game |
| 57 to 59 | `game game game human human` | The extra `game` words are skipped: the game starts and `move e2 e4` is played |
| 60 to 65 | `game` and `game human human` while a game runs | Both `game` lines are ignored while the game runs: the second one's `human` and `human` are each `command not found`; `move e7 e5` is played |

### Test 7.5: Setup commands with bad tokens

Each block opens `setup` on the standard board and ends with `game human human`, `move e2 e4` and `resign`.

| Lines | Input | What happens now |
|---|---|---|
| 1 to 10 | `+ X e4` (bad piece), `+ K e9`, `+ KK e1`, `+ Qd4` (glued), `+ q E4` | `Invalid piece`, `Invalid point` twice; `+ Qd4` is accepted (queen on d4); `+ q E4` is `Invalid point`; `done` accepts the board with the extra queen |
| 11 to 18 | `- z9`, `- e9`, `- e4` (empty square) | `Invalid point` twice; `- e4` on an empty square prints the board unchanged |
| 19 to 25 | `+ k` with no square, then `done` | `Invalid point`, and the first `done` is swallowed; the second `done` ends setup |
| 26 to 32 | `- e` with no row, then `done` | Same as the row above: the first `done` is swallowed |
| 33 to 41 | `= purple`, `= WHITE`, `= Black` | `= purple` and `= WHITE` print the prompt and change nothing (no error message); `= Black` makes Black move first: `move e2 e4` is rejected and `move e7 e5` is played |
| 42 to 50 | `resign`, `move e2 e4`, `game human human` and `setup` inside setup | Each of `resign`, `move e2 e4`, `game human human`, `setup` is one `command not found` (the rest of the line is thrown away) |
| 51 to 56 | `done` twice | The second `done` is outside setup: `command not found` |
| 57 to 67 | Kings removed and replaced by a queen: `done` rejected until a king is back | `done` is rejected twice (no white king, then no black king), then accepted when both kings are back |

### Test 7.6: Top-level commands

| Lines | Input | What happens now |
|---|---|---|
| 1 to 2 | `resign` with no game, twice | Nothing is printed except the prompts |
| 3 to 7 | `resign now` (extra word) | `resign` ends the game, `now` is `command not found` |
| 8 to 13 | `move e2 e4` after `resign` | `move e2 e4` after the game ended: `e2`, `e4` are each `command not found` |
| 14 to 18 | Unknown words between commands | `hello` and `world` are each `command not found`; the game is unaffected |
| 19 to 24 | Blank lines and tabs | Blank lines are skipped and tabs separate tokens: the move is played |
| 25 to 29 | `quit` in the middle of a game: later lines are never read | The program stops at `quit`: `move e7 e5` and `resign` are never read |

## Test 8: Level 5 bot (Monte Carlo tree search)

These files are for the level 5 bot, which is not written yet, so `computer [5]` is rejected by the current program. They live in `test/level5/`, not in `test/`, because `run.sh` only reads the files directly in the folder it is given, and these tests play hundreds of games. Bot moves are random, so scores change from run to run and most files have no `.out`. The script `check_level5.sh` decides pass or fail from the scores, the output and the run time.

```
test/level5/check_level5.sh ./chess              # strength, speed, legal, cases, leak
test/level5/check_level5.sh ./chess strength
test/level5/check_level5.sh ./chess speed 1.5    # fail above 1.5 seconds per bot move
test/level5/check_level5.sh ./chess cases
RUNS=10 test/level5/check_level5.sh ./chess cases   # repeat each case 10 times (default 5)
test/level5/check_level5.sh ./chess info         # score against level 4, never fails
```

| Test | Mode | What it tries | Files | Pass condition |
|---|---|---|---|---|
| 8.1 | strength | 50 games in total: 16 against level 1, 16 against level 2 and 18 against level 3 (half with level 5 as White, half as Black) | `strength_l1_white.in`, `strength_l1_black.in`, and the same for `l2`, `l3` | Against each opponent level, level 5 scores strictly more points than that opponent (win = 1, draw = 0.5 each) |
| 8.2 | speed | 10 games of level 5 against level 5 | `speed.in` | Average time per bot move is at most the limit (default 2 seconds; the limit is my default, not a requirement) |
| 8.3 | legal | 8 whole games: level 5 against level 1 (both colours) and level 5 against level 5 | `legal.in` | Exit status 0, no error message, and no board printed twice in a row (a rejected bot move prints the same board again) |
| 8.4 | cases | Mate in one: the 14 positions of Tests 6.1 and 6.2 with `computer [5]` (White bot and the mirrored Black bot) | `cases/mate1_w01` to `mate1_b14` | The game ends in the right win in every run (100%). A failure on the mirrored file only is a sign of a perspective bug in backpropagation |
| 8.5 | cases | Mate in two: the 10 positions of Tests 6.3 and 6.4 (bot move, scripted reply, bot move) | `cases/mate2_w01` to `mate2_b10` | The win appears in at least 60% of runs |
| 8.6 | cases | Exactly one legal move (8 positions, both colours) | `cases/forced_01` to `forced_08` | The output equals the `.out` file in every run. The output cannot vary because only one move exists, so these cases have exact expected outputs |
| 8.7 | cases | Special moves: positions where every mating move is a castle (2 kingside, 2 queenside), an en passant capture (2) or a promotion (2) | `cases/special_castle*`, `special_ep*`, `special_promo*` | The win appears in every run |
| 8.8 | cases | Stalemate traps with K+Q vs k: 3 positions where a mate in one exists next to a stalemating move, 3 where a stalemating move exists and no mate in one | `cases/trap_mate*`, `trap_nodraw*` | `trap_mate`: the win in every run. `trap_nodraw`: no `Stalemate!` line in every run |
| 8.9 | cases | Tactics: a hanging black queen that White can capture for free (4), and a White queen attacked by a pawn that a scripted reply captures if the bot leaves it there (4) | `cases/free_*`, `cases/save_*` | `free`: the last board has no black queen in at least 90% of runs. `save`: the last board still has the white queen in at least 90% of runs |
| 8.10 | cases | Endgame conversion: K+Q vs k and K+R vs k (2 positions each), level 5 against a random level 1 bot, 300 `move` lines | `cases/endgame_kq1` to `endgame_kr2` | The win appears in at least 80% of 3 runs (so in all 3) before the fifty-move rule draws |
| 8.11 | leak | `valgrind --leak-check=full` on two short games (the tree must be freed after each move) | `leak.in` | No leak and no memory error. Skipped when valgrind is not installed (it usually is not on macOS) |
| 8.12 | info | 20 games with level 5 as White and 20 as Black against the level 4 bot | `info_vs_l4_white.in`, `info_vs_l4_black.in` | None. It prints the scores. Plain MCTS often loses to alpha-beta, so this shows how far level 5 is behind or ahead |

How the files work:
- **Whole games (8.1, 8.2, 8.3, 8.12):** each game is `game computer [5] computer [k]` (or the colours swapped), 300 bare `move` lines (150 per side) and `resign`. A game that ends by mate or a draw rule needs fewer moves, and the leftover `move` lines print `command not found`, which costs no time. The `resign` only matters for a game that is still running after 300 moves.
- **Scores:** the checker reads the `Final Score:` lines printed when the program ends, so games ended by `resign` are counted too. The two files of one opponent must add up to its number of games, or the checker reports an error and no result (for example when `computer [5]` was rejected). It counts the `Checkmate!` and `Stalemate!` lines to report how many games ended by `resign`.
- **Speed measure:** the checker runs `speed.in` once, counts the boards printed (one per game start and one per bot move), subtracts one per game, and divides the run time by the number of bot moves. At most 3,000 bot moves are played, and a real run is shorter because games end earlier.
- **Case files (8.4 to 8.10):** a case is `NAME.in` plus `NAME.check`, which holds one line `KIND|ARGUMENT|MIN` (and an optional number of runs). `contains` and `absent` test whole output lines (for example `Checkmate! White wins!`), `equals` compares the whole output with `NAME.out`, and `has` and `nothas` look for a piece letter on the last board printed. MIN is the percentage of runs that must meet the condition. A run also fails on a non-zero exit status or after 300 seconds, which catches a hang. Edit the `.check` file of a case to change its rate.
- **Where the positions come from:** mate in one and two are the existing level 4 positions with `[4]` changed to `[5]`. All other positions were found by a random search with python-chess and checked before saving: for the special-move cases every mating move had to be the castle, the en passant capture or a promotion, so no other move can win; for the forced cases exactly one legal move exists; for the traps the position contains a stalemating move; for `free` the queen is undefended and the capture is the only way to take it and leaves no recapture; for `save` only the pawn attacks the queen and the scripted capture is legal. Setups must also pass `done` (no side in check), so no position starts in check. Expected outputs of the forced cases come from the independent model.
- **Dry run:** with the level 4 bot standing in for level 5, every case category passed except 8.10. Level 4 mated in 3 of 6 runs of one endgame position and drew by the fifty-move rule in the others, which is the kind of failure that test is meant to catch.
- **Not included:** unit tests of the tree internals (child visit counts, backpropagation, the most-visited choice) and a test that a larger iteration budget beats a smaller one. The second needs a budget setting in the bot, such as a command-line argument, which does not exist yet.
