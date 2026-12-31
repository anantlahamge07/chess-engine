# Hercules: a chess engine in C++

Hercules is a chess engine written from scratch in **C++20**. It speaks the **UCI** protocol, so it runs in any chess GUI, and it plays real games on Lichess as a BOT account through [lichess-bot](https://github.com/lichess-bot-devs/lichess-bot).

The project is built step by step: every layer (board, move generation, evaluation, search) is implemented, tested and measured before the next one is built on top of it. Since the first playable version, every change to the engine has been measured in games against the previous version, so the Elo gain of each idea is known instead of guessed.

## Goals

- **A strong engine, not just a legal one.** The target is 2500+ Elo on engine rating lists: fast and correct move generation, a deep and efficient search, and a good evaluation.
- **Learn by measuring.** Every improvement is tested against the previous version in automated matches.
- **Machine learning.** Since v13 the engine evaluates positions with its own neural network (NNUE). Later possibly a separate deep reinforcement learning (AlphaZero-style) experiment.

## How the engine works

### 1. Board and moves

- **Board representation:** a 64-square array ("mailbox"), indexed a1 = 0, b1 = 1, ..., h8 = 63, plus the game state (side to move, castling rights as a 4-bit mask, en passant square, move counters).
- **Move generation:** first all *pseudo-legal* moves are generated (moves that follow the piece rules but may leave the own king in check), using file/rank offsets with bounds checks so no move can wrap around the board edge. Then every move is made, the own king is checked for attacks, and the move is undone. Moves that leave the king in check are dropped. This make / check / undo approach handles pins, discovered checks and en passant pins automatically.
- **Make / undo:** `makeMove` returns a small `UndoInfo` (captured piece, old castling rights, en passant square, halfmove clock, Zobrist hash), and `undoMove` uses it to restore the exact previous position. The search walks the tree with one `Position` object instead of copying positions.
- **Null move:** `makeNullMove` passes the turn without moving a piece (side to move flips, en passant square cleared, hash and key history updated), and `undoNullMove` restores the position exactly. It is only used by null-move pruning in the search.
- **Verified with perft:** perft counts every legal move sequence to a given depth. The counts match the published reference numbers for the starting position and the standard test positions (Kiwipete and positions 3–6), which is the standard proof that move generation is correct.

- **Zobrist hashing:** every position has a 64-bit key. At startup, a fixed-seed `std::mt19937_64` fills tables with random numbers for every piece on every square, for black to move, for each of the 16 castling-rights combinations and for each en passant file. The key is the XOR of the numbers for everything in the position. Because XOR undoes itself, `makeMove` updates the key incrementally with a few XORs (piece out of `from`, into `to`, captured piece out, castling rook, castling rights, en passant file, side to move), and `undoMove` simply restores the saved key. The same position reached by different move orders gets the same key. Verified by comparing the incremental key with one computed from scratch after every make and undo in about 122,000 moves from the perft test positions.

### 2. Evaluation

A score in centipawns from the side to move's point of view (positive = good for the side to move).

- **Material** was the first version: P = 100, N = 320, B = 330, R = 500, Q = 900.
- **PeSTO piece-square tables with a tapered eval** (v3 to v12, still used by the negamax reference search): every piece gets a bonus or penalty depending on its square, with separate tables for the middlegame and the endgame. A game phase value (based on the remaining pieces) blends smoothly between the two, so for example the king stays safe in the middlegame but walks to the center in the endgame. The values come from the well-known PeSTO tables.
- **NNUE** (current, since v13): a small neural network that is fast enough to run at every leaf of the search.
  - *Architecture:* `(768 → 1024) × 2 → 1`. The 768 inputs are one per combination of piece color, piece type and square. The position is seen from both sides: each perspective has its own 1024-value hidden layer (the *accumulator*), with the same weights for both. For Black's view, the colors are swapped and the board is flipped vertically. The output layer takes the side to move's accumulator first and the opponent's second.
  - *Integer arithmetic:* weights and accumulators are 16-bit integers. The hidden values go through a clipped ReLU (0 to 255), and the output is scaled to centipawns: `sum × 400 / (255 × 64)`.
  - *Incremental updates:* a move changes only a few inputs, so the accumulators are not recalculated. `update` copies the previous pair and adds or subtracts the weight rows of the pieces that moved, were captured, castled or promoted. The search keeps one accumulator pair per ply on a stack, so undoing a move needs no work in the network. Only the root is calculated from scratch.
  - *SIMD:* `forward_avx` calculates the output with AVX2, 16 values at a time. The plain `forward` gives exactly the same result and is kept as the reference for the tests.
  - *Training:* the network was trained with [bullet](https://github.com/jw1912/bullet) on data from the Leela Chess Zero project. The weights are in `nets/v13.bin` (about 1.6 MB) and are loaded when the engine starts.

### 3. Search

The search decides which move to play. It is built in layers, each one adding strength on top of the previous one:

- **Negamax:** looks a fixed number of half-moves ahead. "My score = minus the opponent's best score after my move", so one function works for both sides. With no legal moves, checkmate scores `-(MATE - distance)` (so faster mates score higher) and stalemate scores 0.
- **Alpha-beta:** the same result as negamax, but with a window (alpha, beta). As soon as a move proves the opponent would never allow a position, the remaining moves there are skipped (a *cutoff*). In the best case this searches roughly the square root of the nodes negamax needs.
- **Iterative deepening with time management:** the engine searches depth 1, 2, 3, ... and plays the move from the last completed depth. It uses two limits:
  - a **soft limit** of about 1/30 of the remaining clock plus half the increment, minus a safety margin. It is checked *between* depths: once it is used up, no new depth is started, because it would almost certainly not finish.
  - a **hard limit** of 3× the soft limit, but at most 1/5 of the remaining clock (and never less than the soft limit). The node counter checks it every 2048 nodes and stops the search there in an emergency.

  Before v12 there was only one limit, which aborted the search in the middle of a depth, so the time spent on the last (and most expensive) depth was always thrown away. With two limits, the engine finishes the depth it starts and searches about one ply deeper per move.
- **Quiescence search:** at the end of the normal search, the engine doesn't evaluate a position in the middle of a capture sequence. It keeps searching captures until the position is quiet, with "stand pat" (not capturing) as the lower bound. This removes the *horizon effect*, where the engine thinks it won a piece because it can't see the recapture.
- **Move ordering:** alpha-beta only cuts off quickly when good moves are searched first. The order at every node is:
  1. the **hash move** from the transposition table (see below),
  2. captures by **MVV-LVA** (Most Valuable Victim, Least Valuable Attacker: take the queen before the pawn, and with the pawn before the queen),
  3. the two **killer moves** for this ply: quiet moves that recently caused a beta cutoff at the same distance from the root, because a move that refutes one position often refutes its siblings too,
  4. the remaining quiet moves by their **history score**: every quiet move that causes a beta cutoff earns `depth × depth` points in a table indexed by side, from-square and to-square, so moves that keep working anywhere in the tree are tried earlier.

  The scores are kept in separate bands (captures above killers above history), so a category can never overtake the one above it. Quiescence search orders its captures by MVV-LVA only. At the root, the best move from the previous iteration is also searched first.
- **Transposition table:** a hash table of search results indexed by the Zobrist key. Each 32-byte entry stores the full key (to detect two positions sharing a slot), the best move, the score, the search depth, a bound flag (exact, lower bound after a beta cutoff, upper bound when no move beat alpha) and the search generation. The size is set in megabytes and rounded down to a power of two, so the slot is just `key & (size - 1)`. An entry is replaced when the slot holds a different position, comes from an older search, or the new result is at least as deep. The table is cleared on `ucinewgame` and its generation advances on every `go`.
  - *In the search:* every alpha-beta node probes the table first. If the stored result was searched at least as deep, it is used directly: an exact score is returned, a lower bound returns if it is already ≥ beta, an upper bound if it is already ≤ alpha. After searching, the node stores its result as a lower bound (beta cutoff), an upper bound (no move beat the original alpha) or an exact score. Nothing is stored when the search was stopped by the clock. Mate scores are stored relative to the node instead of the root (and converted back when read), because the same position can occur at different distances from the root.
  - *Hash move ordering:* the stored best move is searched first at every node and at the root, before the MVV-LVA order. This is where most of the gain comes from: in iterative-deepening searches to depth 6, the TT cut the nodes searched by 36–78% depending on the position (for example the start position 498k → 108k, a Queen's Gambit middlegame 3.53M → 1.25M), with the same chosen moves.
- **Principal variation search (PVS):** with good move ordering, the first move searched is usually the best. So only the first move is searched with the full window. Every other move gets a cheap *zero-window* search (alpha, alpha + 1) that only answers "is this move better than alpha?". Only when the answer is yes (alpha < score < beta) is the move searched again with the full window. Because the ordering is good, those re-searches are rare. At a fixed depth, PVS returns exactly the same scores and moves as plain alpha-beta with 4–21% fewer nodes.
- **Null-move pruning:** in a position where the side to move is doing well, the engine first "passes" (`makeNullMove`) and searches the opponent's reply with reduced depth (depth − 1 − 2) and a zero window around beta. If the side to move is still at least beta even after giving the opponent a free move, the real search would almost certainly cut off too, so the node returns beta without searching a single real move. It is skipped when the side to move is in check, in PV nodes (beta − alpha > 1), below depth 3, right after another null move, and when the side to move has only king and pawns, because zugzwang (where passing would really be best) is common there. At depth 6 it cut the nodes searched by 25–48% on the benchmark positions.
- **Late move reductions (LMR):** thanks to the move ordering, the best move is almost always among the first few. So late quiet moves are first searched with *reduced* depth and a zero window, and only searched again at full depth if they surprise (score > alpha); after that, the normal PVS re-search follows if needed. A move is reduced only if it is at least the 4th move searched, the depth is at least 3, the node is not a PV node, the side to move is not in check, and the move is quiet (no capture, no promotion), not a killer and doesn't give check. The reduction comes from a table computed at startup, `R = 0.75 + ln(depth) × ln(move number) / 2.25`, clamped so that at least 1 ply is reduced and the reduced search keeps at least depth 1. With LMR, the work per extra ply dropped from about 4–5× to about 2–3×.
- **Repetition detection:** `Position` keeps a history of the Zobrist keys of all positions in the game and on the current search line (`makeMove` pushes, `undoMove` pops, `reset`/`fen` start it with the initial position). If a node's key already appears earlier in the history, the search scores it as a draw (0). Like most engines, the search already treats the first repetition as a draw instead of waiting for the third. The winning side now avoids repeating, and the losing side steers into repetitions to save the game.

### 4. UCI and Lichess

`main.cpp` loads the network and then runs the UCI loop: `uci`, `isready`, `ucinewgame` (also clears the transposition table), `position startpos [moves ...]`, `go wtime ... btime ... winc ... binc ...` and `quit`. Every reply is flushed immediately, because through a pipe (as with lichess-bot) the GUI would otherwise wait forever. lichess-bot starts the engine and passes the moves between Lichess and the engine.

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
| v9 | Principal variation search (PVS) and null-move pruning | v9 vs v8 | 220 (SPRT not finished) | 108 / 75 / 37 | +52 ± 36 |
| v10 | Killer moves and history heuristic (on top of v9). **From here on: Release builds** | v10 vs v8 | 204 (SPRT passed) | 142 / 30 / 32 | +214 ± 46 |
| — | LMR with the log formula, old time management (not kept as a version) | vs v10 | 320 (SPRT not finished) | 149 / 107 / 64 | +46 ± 32 |
| v12 | LMR (log-based reduction formula) and soft/hard time limits | v12 vs v10 | 266 (SPRT passed) | 159 / 53 / 54 | +147 ± 40 |
| v13 | NNUE evaluation (own network, AVX2) instead of PeSTO | v13 vs v12 | 268 (SPRT passed) | 70.15% score | +148 ± 42 |

Some context for these numbers:

- **Debug vs Release builds:** versions v1 to v9 were built and tested as **Debug** builds by mistake (the build folder had been configured as Debug). Comparisons between them are still fair, because both engines in each match were equally slow, but the absolute strength was much lower than it could have been. From v10 on, every binary is a Release build. On the test machine Release is about 4× faster (search 69k → 262k nodes per second), which is worth roughly one extra ply in every game.
- **v10 vs v8** therefore measures PVS, null-move pruning, killers and history together, with both engines in Release. These techniques pay off more the deeper the engine searches, which is why the gain is so much larger than v9's +52 measured with Debug builds. Killers and history alone cut the nodes of the depth-6 benchmark by 19% (1,259,670 → 1,016,187), and at depth 7 roughly halved them in typical middlegames.
- **LMR and time management belong together:** LMR alone, with the old time management, was only about +46 against v10. The depth test showed why: LMR reached depth 7 30–40% faster, but the median depth within the time budget stayed the same, because the depth that LMR made reachable was usually started and then aborted. With soft/hard limits the same LMR version gained +147. v12 had no losses on time in its 266 games.
- **Search depth:** at the start of a 10+0.1 game, v10 completed a median depth of 6 per move (5 in many middlegames). v12 completes about one ply more (median 7), plus quiescence search for captures.

- **Why move ordering gained so much:** at a fixed depth, MVV-LVA ordering cut the nodes searched from 2,036,772 to about 40,000 on Kiwipete (depth 4, about 50× fewer), with exactly the same scores. The engine reaches about two plies deeper in the same time in tactical positions.
- **Root ordering (v6)** reduced the total nodes of an iterative-deepening search to depth 6 by 19–70% depending on the position (for example Kiwipete 1.90M → 1.14M, position 4 706k → 211k).
- **Many draws** in the v2 vs v1 match and later ones come from 3-fold repetition: up to v6 the engine doesn't detect repetitions, so it can repeat moves even in a winning position. v8 adds repetition detection.

### Estimated rating

Self-play matches only show how much better a version is than the previous one. To get an absolute number, the engine plays Stockfish with `UCI_LimitStrength` enabled. Stockfish then aims for the strength set in `UCI_Elo`, which is calibrated at 60+0.6 and anchored to the CCRL 40/4 rating list. So these matches are played at 60+0.6 as well, and the engine's rating is roughly the `UCI_Elo` plus the Elo difference from the match.

| Version | Opponent | Games | W / L / D | Score | Elo difference | Estimated rating |
|---|---|---|---|---|---|---|
| v4 (Debug build) | Stockfish, UCI_Elo 1500 | 100 | 53 / 39 / 8 | 57% | about +50 | about 1550 |
| v12 (scouting) | Stockfish, UCI_Elo 2000 | 20 | 15 / 5 / 0 | 75% | +191 ± 162 | (only to find the right level) |
| v12 (scouting) | Stockfish, UCI_Elo 2200 | 20 | 9 / 10 / 1 | 47.5% | −17 ± 105 | (only to find the right level) |
| **v12** | **Stockfish, UCI_Elo 2200** | **200** | **126 / 61 / 13** | **66%** | **+117 ± 51** | **about 2320 CCRL** (roughly 2270–2370) |

How to read this:

- The short scouting runs only find a Stockfish level where the engine scores somewhere between about 35% and 65%. The rating estimate comes from the long run at that level.
- `UCI_Elo` is an approximation. Limited Stockfish weakens itself partly by choosing worse moves on purpose, which an engine can sometimes exploit, so the number is an estimate, not an exact rating.
- It is a CCRL-style engine rating. It is not comparable to human FIDE or Lichess ratings, and a Lichess bot rating only reflects games against other bots.
- All matches run on the same Ubuntu machine. The engine and Stockfish both play stronger on faster hardware (the Mac used for development is about twice as fast), so results from different machines shouldn't be mixed.
- v12 is the reference for NNUE. v13 has not played this match yet, so its absolute rating is still open: the +148 against v12 comes from self-play at a faster time control and can't simply be added to 2320.

## Roadmap

The order follows the expected Elo gain per amount of work:

1. ~~**Transposition table** with Zobrist hashing~~ (done in v8).
2. ~~**Repetition detection**~~ (done in v8). Still to add: the **50-move rule**, and limiting the repetition check to the positions since the last capture or pawn move.
3. ~~**More move ordering:** killer moves and the history heuristic for quiet moves~~ (done in v10).
4. **Pruning and reductions:** ~~principal variation search (PVS)~~ and ~~null-move pruning~~ (done in v9), ~~late move reductions (LMR)~~ and ~~soft/hard time limits~~ (done in v12). Later: aspiration windows, futility pruning, SEE.
5. **Speed:** bitboards with magic bitboards for sliding pieces, and no vector allocations in move generation.
6. ~~**NNUE:** a small neural-network evaluation~~ (done in v13).

Known issues:

- `position fen ...` is not supported yet (only `startpos`), so opening books for testing must be PGN, not EPD.
- If time runs out before depth 1 finishes, the engine answers `bestmove 0000`, which a GUI treats as an illegal move. Depth 1 should always finish, or the first legal move should be played as a fallback.
- Repetitions on the last ply before quiescence search are not detected (quiescence is entered before the repetition check).
- Move ordering uses `std::sort`, which doesn't keep moves with equal scores in a fixed order, and GCC (Linux) and Clang (macOS) order them differently. The search is still correct, but node counts differ slightly between the two platforms (for example 2,520,528 vs 2,534,713 nodes to depth 7 in the depth test). `std::stable_sort` would make the search identical everywhere.
- The killer table has 64 plies and is indexed by the distance from the root, which can exceed 63 in very deep lines. A bounds check is still missing.
- `bench` doesn't load the network, so its search part and the depth test run with all weights at zero (every position evaluates to 0). Their node counts, signature and depths say nothing about v13 until `bench` loads the net. The eval part still measures the old `evalSmarter`.
- If the network file can't be loaded, the engine only prints an error to stderr and plays on with an evaluation of 0.

## Testing

- **Unit tests** (`tests/`, built as the `tests` executable, 708 tests): move generation, FEN parsing, make/undo, null move, attack detection, legal moves, perft, evaluation, NNUE, search and the UCI move helpers. Expected values come from reference numbers and python-chess. Every test runs in its own child process with a time limit, so a crash or endless loop is reported as `CRASH` / `HANG` without stopping the other tests (uses `fork`, so Linux and macOS only).
  - The **negamax** tests compare against reference scores computed with python-chess for the moves and the engine's own `evalSmarter` for the leaves, so they have to be regenerated whenever the evaluation changes.
  - The **alpha-beta** tests compare against a separate reference search with the same rules (quiescence, repetition, mate and stalemate) but no pruning, which calculates the network from scratch for every position. Up to depth 3 the engine must return exactly the same score, because null-move pruning never triggers there and PVS, the TT and move ordering never change the result. Deeper tests (depth 4–5, with null-move pruning active) check that mates and free pieces are still found and that the position, its hash and its key history are unchanged after the search.
  - The **NNUE** tests check the input indices, that the incremental update gives exactly the same accumulators as a calculation from scratch (for every kind of move), that `forward_avx` equals `forward`, that a mirrored position gets the same score, and that the weight loader rejects missing files and files of the wrong size.
  - Tested by putting known bugs back in on purpose: a wrong hash restore in `undoNullMove`, a missing undo in PVS and an inverted PVS re-search condition are each caught by 10 to 64 failing tests.
- **Speed benchmark** (`bench/bench.cpp`, built as the `bench` executable): measures perft speed (and checks the perft counts), search speed (iterative deepening to depth 6 on 8 positions) and evaluation speed. It also prints a **signature**, the total number of search nodes. A pure speedup must not change the signature: if it does, the change also altered what the search does. `--label NAME` appends the result to `bench_results.csv`. Signatures so far (GCC on Linux): v9 1,259,670, v10 1,016,187, v12 609,395 (nothing valid for v13 yet, see *Known issues*). The signature is only comparable on the same platform, because GCC and Clang order moves with equal scores differently (see *Known issues*).
- **Depth test** (`./build/bench --depth-test`): searches 13 positions the way the engine plays (iterative deepening stopped by the clock, 333 ms per position by default) and reports the depth reached plus the time and nodes needed to reach depth 7. The second number is more precise, because depth only moves in whole steps. `--label NAME` appends the result to `depth_results.csv`. For v12: 10.1 s to depth 7 on the Ubuntu machine, 4.9 s on the Mac (average depth in 333 ms: 7.3 vs 8.2).
- The CSV files depend on the machine, so they are best kept out of git (in `.gitignore`), with each machine keeping its own.
- **Strength tests:** fastchess matches between engine versions (see *Strength progress*), and against Stockfish at limited strength.

## Build

Needs **C++20**, CMake and an x86-64 CPU with **AVX2**. `CMakeLists.txt` builds in **Release** mode by default, because the engine is several times slower without optimisation. The engine is compiled with `-march=native`, so a binary may not run on a different CPU.

```bash
cmake -S . -B build
cmake --build build
./build/chess      # the engine, speaking UCI on stdin/stdout
./build/tests      # the test suite
./build/bench      # speed benchmark (--quick for one run, --label v10 to save the result)
./build/bench --depth-test   # how deep the engine gets in a fixed time
```

If the build folder was ever configured as Debug (some editors do that by default), CMake keeps that setting. Check with `grep CMAKE_BUILD_TYPE build/CMakeCache.txt`, and switch back with `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release`. Benchmark binaries for matches must always be Release builds, or the match measures the build type instead of the change.

The path to the `nets` folder is compiled into the engine, so a copied binary (for example in `bins/`) still loads `nets/v13.bin` from this repository. Don't move, rename or overwrite that file while older binaries need it.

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

### Estimating the rating against Stockfish

```bash
fastchess \
  -engine cmd=./bins/engine_v12 name=v12 \
  -engine cmd=stockfish name=sf2200 option.UCI_LimitStrength=true option.UCI_Elo=2200 option.Threads=1 option.Hash=16 \
  -each proto=uci tc=60+0.6 \
  -openings file=8moves_v3.pgn format=pgn order=random \
  -rounds 100 -games 2 -repeat \
  -concurrency 2 -recover \
  -pgnout file=v12_vs_sf2200.pgn
```

Start with a short run (`-rounds 10`, about 25 minutes) to find a `UCI_Elo` where the engine scores between about 35% and 65%, then do the full 200 games at that level (about 4.5 hours).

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
  core/      types, squares, board (64-square array), position (board + game state, FEN, make/undo, null move, attacks, key history), Zobrist keys
  movegen/   pseudo-legal and legal move generation
  perft/     perft for verifying move generation
  eval/      NNUE (accumulators, forward pass, weight loader), plus the older material and PeSTO tapered evaluations
  search/    negamax (reference), alpha-beta with quiescence, PVS, null-move pruning, move ordering (hash move, MVV-LVA, killers, history), transposition table and repetition detection
  uci/       move <-> text conversion for UCI
nets/        network weights (v13.bin is the one the engine loads)
main.cpp     UCI loop with iterative deepening and time management
tests/       unit tests and the test runner
bench/       speed benchmark
```