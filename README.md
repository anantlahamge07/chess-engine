# Hercules: a chess engine in C++

Hercules is a chess engine written from scratch in **C++20**. It speaks the **UCI** protocol, so it runs in any chess GUI, and it plays real games on Lichess as a BOT account through [lichess-bot](https://github.com/lichess-bot-devs/lichess-bot).

The project is built step by step: every layer (board, move generation, evaluation, search) is implemented, tested and measured before the next one is built on top of it. Since the first playable version, every change to the engine has been measured in games against the previous version, so the Elo gain of each idea is known instead of guessed.

## Goals

- **A strong engine, not just a legal one.** The target is 2500+ Elo on engine rating lists: fast and correct move generation, a deep and efficient search, and a good evaluation.
- **Learn by measuring.** Every improvement is tested against the previous version in automated matches.
- **Later: machine learning.** First an NNUE-style neural-network evaluation trained on the engine's own games, and possibly a separate deep reinforcement learning (AlphaZero-style) experiment.

## How the engine works

### 1. Board and moves

- **Board representation:** a 64-square array ("mailbox"), indexed a1 = 0, b1 = 1, ..., h8 = 63, plus the game state (side to move, castling rights as a 4-bit mask, en passant square, move counters).
- **Move generation:** first all *pseudo-legal* moves are generated (moves that follow the piece rules but may leave the own king in check), using file/rank offsets with bounds checks so no move can wrap around the board edge. Then every move is made, the own king is checked for attacks, and the move is undone. Moves that leave the king in check are dropped. This make / check / undo approach handles pins, discovered checks and en passant pins automatically.
- **Make / undo:** `makeMove` returns a small `UndoInfo` (captured piece, old castling rights, en passant square, halfmove clock, Zobrist hash), and `undoMove` uses it to restore the exact previous position. The search walks the tree with one `Position` object instead of copying positions.
- **Verified with perft:** perft counts every legal move sequence to a given depth. The counts match the published reference numbers for the starting position and the standard test positions (Kiwipete and positions 3–6), which is the standard proof that move generation is correct.

- **Zobrist hashing:** every position has a 64-bit key. At startup, a fixed-seed `std::mt19937_64` fills tables with random numbers for every piece on every square, for black to move, for each of the 16 castling-rights combinations and for each en passant file. The key is the XOR of the numbers for everything in the position. Because XOR undoes itself, `makeMove` updates the key incrementally with a few XORs (piece out of `from`, into `to`, captured piece out, castling rook, castling rights, en passant file, side to move), and `undoMove` simply restores the saved key. The same position reached by different move orders gets the same key. Verified by comparing the incremental key with one computed from scratch after every make and undo in about 122,000 moves from the perft test positions.

### 2. Evaluation

A score in centipawns from the side to move's point of view (positive = good for the side to move).

- **Material** was the first version: P = 100, N = 320, B = 330, R = 500, Q = 900.
- **PeSTO piece-square tables with a tapered eval** (current): every piece gets a bonus or penalty depending on its square, with separate tables for the middlegame and the endgame. A game phase value (based on the remaining pieces) blends smoothly between the two, so for example the king stays safe in the middlegame but walks to the center in the endgame. The values come from the well-known PeSTO tables.

### 3. Search

The search decides which move to play. It is built in layers, each one adding strength on top of the previous one:

- **Negamax:** looks a fixed number of half-moves ahead. "My score = minus the opponent's best score after my move", so one function works for both sides. With no legal moves, checkmate scores `-(MATE - distance)` (so faster mates score higher) and stalemate scores 0.
- **Alpha-beta:** the same result as negamax, but with a window (alpha, beta). As soon as a move proves the opponent would never allow a position, the remaining moves there are skipped (a *cutoff*). In the best case this searches roughly the square root of the nodes negamax needs.
- **Iterative deepening with time management:** the engine searches depth 1, 2, 3, ... until its time budget runs out and plays the move from the last completed depth. The budget is about 1/30 of the remaining clock plus half the increment, minus a safety margin. The node counter checks the clock every 2048 nodes.
- **Quiescence search:** at the end of the normal search, the engine doesn't evaluate a position in the middle of a capture sequence. It keeps searching captures until the position is quiet, with "stand pat" (not capturing) as the lower bound. This removes the *horizon effect*, where the engine thinks it won a piece because it can't see the recapture.
- **Move ordering:** alpha-beta only cuts off quickly when good moves are searched first. Captures are ordered by **MVV-LVA** (Most Valuable Victim, Least Valuable Attacker: take the queen before the pawn, and with the pawn before the queen) in both the main search and quiescence. At the root, the **best move from the previous iteration** is searched first.
- **Transposition table:** a hash table of search results indexed by the Zobrist key. Each 32-byte entry stores the full key (to detect two positions sharing a slot), the best move, the score, the search depth, a bound flag (exact, lower bound after a beta cutoff, upper bound when no move beat alpha) and the search generation. The size is set in megabytes and rounded down to a power of two, so the slot is just `key & (size - 1)`. An entry is replaced when the slot holds a different position, comes from an older search, or the new result is at least as deep. The table is cleared on `ucinewgame` and its generation advances on every `go`.
  - *In the search:* every alpha-beta node probes the table first. If the stored result was searched at least as deep, it is used directly: an exact score is returned, a lower bound returns if it is already ≥ beta, an upper bound if it is already ≤ alpha. After searching, the node stores its result as a lower bound (beta cutoff), an upper bound (no move beat the original alpha) or an exact score. Nothing is stored when the search was stopped by the clock. Mate scores are stored relative to the node instead of the root (and converted back when read), because the same position can occur at different distances from the root.
  - *Hash move ordering:* the stored best move is searched first at every node and at the root, before the MVV-LVA order. This is where most of the gain comes from: in iterative-deepening searches to depth 6, the TT cut the nodes searched by 36–78% depending on the position (for example the start position 498k → 108k, a Queen's Gambit middlegame 3.53M → 1.25M), with the same chosen moves.
- **Repetition detection:** `Position` keeps a history of the Zobrist keys of all positions in the game and on the current search line (`makeMove` pushes, `undoMove` pops, `reset`/`fen` start it with the initial position). If a node's key already appears earlier in the history, the search scores it as a draw (0). Like most engines, the search already treats the first repetition as a draw instead of waiting for the third. The winning side now avoids repeating, and the losing side steers into repetitions to save the game.

### 4. UCI and Lichess

`main.cpp` runs the UCI loop: `uci`, `isready`, `ucinewgame` (also clears the transposition table), `position startpos [moves ...]`, `go wtime ... btime ... winc ... binc ...` and `quit`. Every reply is flushed immediately, because through a pipe (as with lichess-bot) the GUI would otherwise wait forever. lichess-bot starts the engine and passes the moves between Lichess and the engine.

## Strength progress

Every version is kept as a binary and played against the previous one with [fastchess](https://github.com/Disservin/fastchess): 10+0.1 time control, openings from the `8moves_v3.pgn` book, every opening played with both colors. The Elo numbers are estimates from the match score; the smaller the match, the larger the error.

| Version | What changed | Match | Games | W / L / D | Elo gain (approx.) |
|---|---|---|---|---|---|
| v1 | Negamax, material eval, iterative deepening with time management | — | — | — | baseline |
| v2 | Alpha-beta | v2 vs v1 | 363 | 77 / 14 / 272 | +61 |
| v3 | PeSTO piece-square tables, tapered eval | v3 vs v2 | 200 | 93 / 19 / 88 | +135 |
| v4 | Quiescence search (with MVV-LVA ordering inside it) | v4 vs v3 | 128 | 47 / 42 / 39 | +14 (small sample) |
| v5 | MVV-LVA move ordering in the main alpha-beta search | v5 vs v4 | 60 | 26 / 8 / 26 | +108 ± 58 |
| v6 | Previous best move first at the root | v6 vs v5 | in progress | | |
| v8 | Transposition table (Zobrist hashing, hash move ordering) and repetition detection | v8 vs v6 | 264 | 130 / 37 / 97 | +128 ± 31 |

Some context for these numbers:

- **v4 vs Stockfish 1500:** v4 played Stockfish limited with `UCI_LimitStrength` / `UCI_Elo 1500` at 60+0.6 and scored 53 wins, 39 losses and 8 draws (57%), roughly +50 Elo against that opponent.
- **Why move ordering gained so much:** at a fixed depth, MVV-LVA ordering cut the nodes searched from 2,036,772 to about 40,000 on Kiwipete (depth 4, about 50× fewer), with exactly the same scores. The engine reaches about two plies deeper in the same time in tactical positions.
- **Root ordering (v6)** reduced the total nodes of an iterative-deepening search to depth 6 by 19–70% depending on the position (for example Kiwipete 1.90M → 1.14M, position 4 706k → 211k).
- **Many draws** in the v2 vs v1 match and later ones come from 3-fold repetition: up to v6 the engine doesn't detect repetitions, so it can repeat moves even in a winning position. v8 adds repetition detection.

## Roadmap

The order follows the expected Elo gain per amount of work:

1. ~~**Transposition table** with Zobrist hashing~~ (done in v8).
2. ~~**Repetition detection**~~ (done in v8). Still to add: the **50-move rule**, and limiting the repetition check to the positions since the last capture or pawn move.
3. **More move ordering:** killer moves and the history heuristic for quiet moves.
4. **Pruning and reductions:** principal variation search (PVS), null-move pruning, late move reductions (LMR), aspiration windows, futility pruning, SEE.
5. **Speed:** bitboards with magic bitboards for sliding pieces, and no vector allocations in move generation.
6. **NNUE:** a small neural-network evaluation trained on positions from the engine's own games.

Known issues to fix before then:

- `position fen ...` is not supported yet (only `startpos`), so opening books for testing must be PGN, not EPD.
- If time runs out before depth 1 finishes, the engine answers `bestmove 0000`, which a GUI treats as an illegal move. Depth 1 should always finish, or the first legal move should be played as a fallback.

## Testing

- **Unit tests** (`tests/`, built as the `tests` executable): move generation, FEN parsing, make/undo, attack detection, legal moves, perft, evaluation, search and the UCI move helpers. Expected values come from reference numbers and python-chess. Every test runs in its own child process with a time limit, so a crash or endless loop is reported as `CRASH` / `HANG` without stopping the other tests (uses `fork`, so Linux and macOS only).
- **Strength tests:** fastchess matches between engine versions (see *Strength progress*), and against Stockfish at limited strength.

## Build

Needs **C++20** and CMake. `CMakeLists.txt` builds in **Release** mode by default, because the engine is several times slower without optimisation.

```bash
cmake -S . -B build
cmake --build build
./build/chess      # the engine, speaking UCI on stdin/stdout
./build/tests      # the test suite
```

Quick check by hand:

```bash
printf 'uci\nposition startpos moves e2e4 e7e5\ngo wtime 10000 btime 10000 winc 100 binc 100\nquit\n' | ./build/chess
```

### Running a match between two versions

```bash
fastchess \
  -engine cmd=./bins/engine_new name=new \
  -engine cmd=./bins/engine_old name=old \
  -each proto=uci tc=10+0.1 \
  -openings file=8moves_v3.pgn format=pgn order=random \
  -rounds 500 -games 2 -repeat \
  -sprt elo0=0 elo1=10 alpha=0.05 beta=0.05 \
  -concurrency 2 -recover \
  -pgnout file=new_vs_old.pgn
```

## Playing on Lichess

The engine plays as a BOT account through [lichess-bot](https://github.com/lichess-bot-devs/lichess-bot), a Python bridge that starts the engine and talks UCI to it.

1. Create a **new** Lichess account that has never played a game (the upgrade to BOT is permanent).
2. Create an API token for it with only **"Play games with the bot API"** (`bot:play`).
3. Install lichess-bot (clone, `python3 -m venv .venv`, `pip install -r requirements.txt`, `cp config.yml.default config.yml`).
4. In `config.yml`: set `token`, `engine: dir` to the **absolute** path of the `build` folder, `engine: name` to `chess` and `protocol` to `uci`. Comment out everything under `engine: uci_options`: the engine announces no UCI options yet, so lichess-bot stops when it tries to set them.
5. `python3 lichess-bot.py -u` upgrades the account, `python3 lichess-bot.py` runs the bot.

Never commit `config.yml`: it contains the token. While the bot is running, `engine: dir` points at the live build output, so rebuild only between games.

## Project structure

```text
include/ and src/
  core/      types, squares, board (64-square array), position (board + game state, FEN, make/undo, attacks, key history), Zobrist keys
  movegen/   pseudo-legal and legal move generation
  perft/     perft for verifying move generation
  eval/      material and PeSTO tapered evaluation
  search/    negamax (reference), alpha-beta with quiescence, move ordering, transposition table and repetition detection
  uci/       move <-> text conversion for UCI
main.cpp     UCI loop with iterative deepening and time management
tests/       unit tests and the test runner
```