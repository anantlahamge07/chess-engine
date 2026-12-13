# Chess Engine

A chess engine written in **C++**. The project is being developed incrementally, starting with the core board and position representation before moving on to move generation and chess rules.

## Goals

- **Build a powerful engine** — the long-term goal is an engine that plays strong chess, not just legal chess. That means fast and correct move generation, a deep and efficient search, and a strong evaluation.
- **Explore deep reinforcement learning** — later on, the engine may be extended with deep RL: a neural network that evaluates positions (and suggests moves), trained through self-play, in the spirit of AlphaZero / Leela Chess Zero.

## Project status

**The engine plays on Lichess.** Move generation is complete and verified (perft matches the reference numbers on the starting position and the five standard reference positions). On top of it sit a material evaluation, a negamax search that returns the best move, finds mates and avoids stalemate, and a basic **UCI** interface. Through the lichess-bot bridge the engine plays real games as a BOT account on Lichess, and it has already beaten its author. Everything is covered by **523 passing tests**. Next: finish the UCI loop (FEN positions, time management) and make the engine stronger (alpha-beta, piece-square tables).

### Implemented

- **Core types** — `Color`, `PieceType`, `Piece`, `SquareIndex`, `Offset`, `Move`, `MoveFlags`, and castling-right bit flags.
- **Square utilities** — conversion between board indices, files/ranks and algebraic square notation (`"e4"`), plus square validation.
- **Board representation** — a 64-square mailbox board backed by `std::array`: retrieve, place, move, remove and clear pieces, set up the starting position, print the board, and find both kings (`getKingSquares()`, a scan over all 64 squares).
- **Position representation** — the board plus game state (side to move, castling rights as a 4-bit mask, en passant square, move counters), with getters/setters (including `getCastlingRights()`), `reset()` to the starting position, and `clearBoard()` / `placePiece()` for building test positions.
- **FEN loading** — `Position::fen(const std::string&)` parses all six FEN fields: piece placement, side to move, castling rights (`KQkq` / `-`, stored as bits), en passant square, halfmove clock and fullmove number. It validates the input (rank and square counts, piece letters, digits 1–8, side, castling letters, en passant square) and works on temporaries: the position is only changed if the whole string is valid, otherwise `fen()` returns `false` and the position stays untouched.
- **Pseudo-legal move generation** — `MoveGenerator::generatePseudoLegalMoves(Position&)`:
  - knight and king (jumpers) and bishop, rook and queen (sliders), sharing one offset-based helper with file/rank bounds checks, so moves never wrap around the board edges;
  - pawns: single push, double push from the start rank (flagged `DOUBLE_PAWN_PUSH`), diagonal captures, and promotion to queen, rook, bishop or knight (flagged `PROMOTION`), both as pushes and as captures;
  - en passant captures (flagged `EN_PASSANT`), using the position's en passant square;
  - castling on both sides (flagged `CASTLE`), if the right exists and the squares between king and rook are empty. The "not out of, through or into check" rule is checked by the legal move filter.
- **Making moves** — `Position::makeMove(Move)` plays a move and updates the whole position: board (including the rook in castling, the captured pawn in en passant and the new piece in promotion), side to move, castling rights, en passant square, halfmove clock and fullmove number. It returns an `UndoInfo` with the state needed to take the move back.
- **Undoing moves** — `Position::undoMove(Move, UndoInfo)` restores the exact position from before the move, including castling, en passant and promotion (with and without a capture).
- **Attack detection** — `Position::isSquareAttacked(SquareIndex, Color)` tells whether any piece of the given (attacking) color attacks a square. It looks outwards from the square for each piece type; sliders stop at the first piece they meet.
- **Legal move generation** — `MoveGenerator::pseudoSafeMoves(Position&)` returns exactly the legal moves. For every pseudo-legal move it:
  - rejects castling first if the king is in check or passes over an attacked square (`castlingIllegal`, checking the king's square and the square between `from` and `to`);
  - makes the move, checks whether the own king is attacked by the opponent (using `move.to` as the king square if the king itself moved), and undoes the move again.

  Pins, discovered checks, double checks and en passant pins are all handled by this make / check / undo approach. The position is unchanged afterwards.
- **Perft** — `perft(Position&, int depth)` (in `include/perft/perft.hpp`) counts all legal move sequences of the given depth with make / recurse / undo and returns the number of leaf positions as `uint64_t`.
- **Evaluation** — `evaluation::eval(const Position&)` scores a position in centipawns from the side to move's point of view: material only, with P = 100, N = 320, B = 330, R = 500, Q = 900 (the king counts 0). Pieces of the side to move are added, the opponent's subtracted.
- **Search** — in `include/search/negamax.hpp`, namespace `negamax`:
  - `negamax(Position&, int depth, int distance)` returns the score for the side to move, looking `depth` half-moves ahead (my score = minus the opponent's best score after my move). At depth 0 it returns the evaluation. With no legal moves it returns `-(MATE - distance)` for checkmate and `0` for stalemate, so faster mates score higher (`MATE` = 100,000, `INF` = 1,000,000).
  - `bestMove(Position&, int depth)` runs the search over the root moves and returns the best one as `std::optional<Move>`, empty when there is no legal move or the depth is below 1.
- **UCI move notation** — in `include/uci/uci_helpers.hpp`, namespace `uciHelpers`:
  - `moveToString(const Move&)` writes a move in long algebraic notation (`e2e4`, `e7e8q`): from square, to square and a lowercase promotion letter. Castling is written as the king's move (`e1g1`) and en passant as the pawn's move.
  - `stringToMove(Position&, const std::string&)` turns such a string back into the full `Move` with the right flags, or returns an empty `std::optional` if it is not a legal move. It generates the legal moves and returns the one whose `moveToString` matches, so malformed text, illegal moves and promotions without a letter are all rejected, and the flags always come from the tested move generator.
- **UCI loop** (`main.cpp`) — reads commands from stdin and answers on stdout (flushed after every reply, so it works through a pipe):
  - `uci` → `id name Hercules 2.0`, `id author Anant`, `uciok`; `isready` → `readyok`; `ucinewgame` resets the position; `quit` ends the engine;
  - `position startpos [moves ...]` rebuilds the position from the start and plays the moves with `stringToMove` + `makeMove`, stopping at the first move it can't play;
  - `go` reads `wtime` / `btime` / `winc` / `binc` (not used yet), searches with `bestMove` at a fixed depth of 4 and answers `bestmove <move>`, or `bestmove 0000` when there is no legal move;
  - unknown commands (for example `setoption`) are ignored.
- **Lichess bot** — the engine runs as a BOT account through [lichess-bot](https://github.com/lichess-bot-devs/lichess-bot) (see *Playing on Lichess* below).
- **Tests** — a separate `tests` executable covering:
  - 31 move generator tests (starting position, every piece type, edge and corner wrap checks, blocking, captures, promotions, side to move);
  - 42 FEN tests (board placement, game state, all castling combinations, 17 invalid FENs that must be rejected, "unchanged after a rejected FEN", and full-position checks on six reference positions including Kiwipete);
  - 33 special move tests (castling and en passant generation);
  - 38 `makeMove` tests (the full position and the returned `UndoInfo` after each kind of move);
  - 29 `undoMove` tests (single moves, whole lines, and every generated move 2–3 moves deep);
  - 36 `isSquareAttacked` tests (every piece type, edges, blocking, colors, and full positions);
  - 58 legal move tests (pins, checks, double check, king safety, checkmate and stalemate, en passant pins, promotion, castling out of / through / into check, reference positions, and every move several moves deep compared with a simple rule check);
  - 46 perft tests (depth 0, mate and stalemate, the position being unchanged, the reference positions, and 14 small positions that each test one tricky rule);
  - 32 evaluation tests (symmetric positions are 0, color-flipped mirrors score the same, the side to move flips the sign, and the exact material values);
  - 51 search tests (depth 0 = evaluation, exact scores compared with a reference negamax, best moves including mates in 1 and 2, mate and stalemate scores, faster mates scoring higher, no move when there is none, and depth 0 or below);
  - 37 `moveToString` tests (hand-built moves, all 64 × 64 from/to pairs, castling / en passant / double push, all promotions for both colors, and every legal move of six positions compared with python-chess);
  - 90 `stringToMove` tests (correct flags for every special move, a round trip of every legal move in ten positions and two moves deep from the start and Kiwipete, illegal moves and malformed text rejected, position unchanged).

### Next

1. **Finish the UCI loop**:
   - `position fen <6 fields> [moves ...]`: collect the words up to `moves`, join them and load them with `fen()`;
   - print a warning to `std::cerr` when a move from the GUI can't be played (currently it is skipped silently);
   - a blank line should be skipped (`continue`), not end the engine; end the loop when `std::getline` fails instead;
   - initialise each of `wtime`, `btime`, `winc`, `binc` (the line `wtime, btime, winc, binc = 0;` only sets `binc`, because of the comma operator);
   - add `#include <sstream>` and `#include <optional>` to `main.cpp`, and drop the unused `argc` / `argv`.
2. **Alpha-beta**: same result as negamax, much faster, so the engine can search 2–3 half-moves deeper in the same time. Depth 4 currently takes up to ~2.6 s in busy middlegames (Kiwipete), and depth 5 would take minutes.
3. **Piece-square tables**: a bonus or penalty per piece and square, so the engine develops its pieces, castles and pushes pawns instead of picking the first of many equal moves.
4. **Time management**: iterative deepening with a time limit, using the side to move's clock (`wtime` or `btime`, about 1/30 of the remaining time plus the increment), instead of the fixed depth 4. Once this exists, the engine can also announce a `Move Overhead` option for lichess-bot.
5. **Draw rules in the search**: repetition and the 50-move rule, so the engine doesn't repeat moves in a won position.
6. **Tests**: re-enable all test groups in `tests/testMain.cpp` (only the two UCI groups currently run; with all of them, 523 tests pass). Possibly add tests for the UCI loop itself by piping commands into the `chess` binary.
7. **Perft divide** and **speed** (perft nodes per second as the benchmark): store the king squares in `Position`, avoid allocating a new `std::vector` for every position, bulk counting at depth 1.
8. Fix: `convertChessNotation` accepts invalid squares such as `e33` and throws on `ee` (it uses `std::stoi`), so `fen()` doesn't reject every invalid en passant square yet.
9. Cleanup (UCI): remove `moveToString` from `tests/test_helpers.hpp` and use `uciHelpers::moveToString` there too; add `#pragma once` to `uci_helpers.hpp`; remove the `PAWN` promotion case in `moveToString`; possibly return the score from `bestMove` too (for UCI `info score`).
10. Cleanup (search and eval): rename the `negamax` module to something like `search` (it now holds more than negamax); merge the repeated `+value` / `-value` branches in `eval` before adding piece-square tables; rename the local variable `bestMove` inside the function `bestMove`.
11. Cleanup (legal moves and perft): rename `pseudoSafeMoves` to something like `generateLegalMoves`; merge the duplicated white / black branches in `pseudoSafeMoves` and `castlingIllegal`; let `getKingSquares` leave the optional empty when a king is missing; make `generatePseudoLegalMoves` take a `const Position&` again (it doesn't change the position); include `move_generator.hpp` in `perft.cpp` instead of `perft.hpp`; possibly put perft in a `perft::` namespace.
12. Cleanup (older): remove the sign-compare warning in the FEN parser, the duplicated promotion code and the duplicated rook squares in `makeMove` / `undoMove`; move the offset tables out of `types.hpp`; drop `isValidChar` in favour of `charToPiece`.
13. Optional: `toFEN()` to write a position back out (useful for debugging and for UCI output).

### Planned

1. **Measuring strength**: automated matches with cutechess-cli against Stockfish at limited strength (`UCI_LimitStrength` / `UCI_Elo`) or weak engines with known ratings, and new versions against old ones, to see how much each change is worth in Elo.
2. Stronger search: move ordering, quiescence search, transposition table (with Zobrist hashing, which repetition detection needs too).
3. *Later:* explore deep reinforcement learning — a neural-network evaluation trained through self-play.

## Architecture

The engine is planned as a set of layers. Each layer depends only on the layers below it, and each one is implemented and tested before the next one is built on top of it. Interfaces for the upper layers (evaluation, search, UCI) are only written once the lower layers have settled.

```text
                ┌──────────────────────────┐
                │           UCI            │  talks to chess GUIs
                └────────────┬─────────────┘
                ┌────────────▼─────────────┐
                │          Search          │  picks the best move
                └──────┬────────────┬──────┘
          ┌────────────▼───┐    ┌───▼────────────┐
          │   Evaluation   │    │  Legal moves   │
          └────────┬───────┘    └───┬────────────┘
                   │      ┌─────────▼──────────┐       ┌─────────┐
                   │      │  Make / unmake     │◄──────│  Perft  │  (testing)
                   │      │  + attack detection│       └─────────┘
                   │      └─────────┬──────────┘
                   │      ┌─────────▼──────────┐
                   │      │ Pseudo-legal moves │
                   │      └─────────┬──────────┘
                ┌──▼────────────────▼──────────┐   ┌───────┐
                │   Core: types, square,        │◄──│  FEN  │
                │   Board, Position             │   └───────┘
                └───────────────────────────────┘
```

### Modules

| Module | Responsibility | Depends on | Status |
|---|---|---|---|
| **core/types** | Basic types: `Color`, `PieceType`, `Piece`, `SquareIndex`, `Move`, `MoveFlags`, castling rights | — | Done |
| **core/square** | Converting between square indices, files/ranks and algebraic notation (`"e4"`) | types | Done |
| **core/board** | Which piece stands on each of the 64 squares; place, move, remove, clear, starting setup, printing | types | Done |
| **core/position** | Board plus game state: side to move, castling rights, en passant square, move counters | board | Done |
| **fen** | Load a `Position` from a FEN string (`Position::fen`) with full validation; writing back (`toFEN`) is optional | position, square | Loading done |
| **movegen** | Generate pseudo-legal moves for the side to move (moves that follow piece rules but may leave the king in check) | position | Done |
| **make / unmake** | `makeMove` applies a move to a `Position`; `undoMove` restores it exactly using saved state (captured piece, old castling rights, en passant square, halfmove clock) | position, types | Done |
| **attacks** | `Position::isSquareAttacked(square, attackingColor)`, needed for check detection and castling legality | board, square | Done |
| **legal moves** | Filter pseudo-legal moves: make the move, reject it if the own king is attacked, unmake it; reject castling out of or through check | movegen, make/unmake, attacks | Done |
| **perft** | Count all move sequences to a given depth and compare with known reference numbers to verify move generation | legal moves, fen | Done (divide later) |
| **eval** | Score a position from the side to move's point of view (material first, then piece-square tables) | position | Material done |
| **search** | Find the best move: minimax → alpha-beta → move ordering, iterative deepening, transposition table | legal moves, eval | Negamax and `bestMove` done; alpha-beta next |
| **uci** | Universal Chess Interface, so the engine can be used in GUIs such as Cute Chess or Arena, and on Lichess through lichess-bot: move text helpers (`uciHelpers`) and the command loop in `main.cpp` | search, legal moves, fen | Basic loop done (`startpos` only, fixed depth 4) |

### Main flow

```text
GUI ──"position fen ... moves ..."──► UCI ──► FEN ──► Position
GUI ──"go"──────────────────────────► UCI ──► Search
                                               │  for each candidate:
                                               │    legal moves → makeMove
                                               │    → eval / recurse → undoMove
GUI ◄──"bestmove e2e4"──────────────── UCI ◄───┘
```

### Design decisions

Settled:

- **Board edges in move generation:** moves are generated as `(file, rank)` offsets, and every step is bounds-checked on file and rank before it is turned into a square index, so nothing wraps around the board (a knight on h1 cannot land on the a-file).
- **Move generator interface:** a stateless class with only `static` functions: `generatePseudoLegalMoves(Position&)` and `pseudoSafeMoves(Position&)` (legal moves), with per-piece helpers taking `(position, fromSquare, moves&)`. The legal move function takes a non-const `Position&` because it makes and undoes moves on it, and promises to leave the position exactly as it was.
- **Legal moves:** filtered by make / check / undo rather than by computing pins and checks up front. This is simple and handles every special case (including the en passant pin) automatically. The king squares are found once per position by scanning the board; for a king move, the square to check is `move.to`. Castling is checked separately before the move is made: the king must not be in check and must not pass over an attacked square (the landing square is covered by the normal check).
- **Perft:** a free function rather than a class, since it has no state. It returns `uint64_t`, because the counts grow beyond what `int` can hold.
- **Evaluation and search as free functions in namespaces** (`evaluation::`, `negamax::`): they have no state (yet), so a class would only be a namespace with extra syntax.
- **Score convention:** every score is in centipawns from the side to move's point of view, which is what negamax needs ("my score = minus your score"). Checkmate and stalemate are detected by the search (no legal moves), not by the evaluation, which never generates moves.
- **Mate scores:** `-(MATE - distance)` for the side that is mated, with `distance` counted in half-moves from the root, so the winning side prefers the fastest mate and the losing side the slowest. `INF` (1,000,000) is used instead of `INT_MIN`, because negating `INT_MIN` overflows.
- **No move:** `bestMove` returns `std::optional<Move>`, empty in checkmate, stalemate or for a depth below 1, so a caller can never play a garbage move.
- **Ties:** `bestMove` keeps the first move with the best score, so with material-only evaluation it often picks the first quiet move in generation order (from the a-file). Piece-square tables will break most of these ties.
- **Text to move:** `stringToMove` doesn't parse the text itself. It compares it with `moveToString` of every legal move, so the flags always come from the move generator and anything that isn't a legal move is rejected for free. This costs one legal move generation per move from the GUI, which doesn't matter outside the search.
- **UCI `position`:** the GUI sends the whole game every time, so `position` always rebuilds from the starting position (or FEN) and replays all moves, instead of adding moves to the current position. `go` doesn't play the move it found; the next `position` command contains it.
- **UCI output:** every reply ends with `std::endl`, so it is flushed immediately. Through a pipe (as with lichess-bot) output is otherwise buffered, and the GUI would wait forever. Debug output goes to `std::cerr` only.
- **Search depth for now:** a fixed depth of 4 in `go`; the clock values are read but not used until iterative deepening exists. Time controls for the bot are limited to rapid and classical, so a slow depth-4 search can't lose on time.
- **"No en passant square" value:** the sentinel `NO_SQUARE` (index `64`).
- **Castling rights:** one `uint8_t` bitmask using the `CastlingRights` flags (K = 1, Q = 2, k = 4, q = 8), combined with bitwise OR. `makeMove` clears the matching rights whenever a move starts or ends on a king or rook home square, which also covers a rook captured in its corner.
- **FEN errors:** `fen()` returns `bool` and parses into temporaries first, committing to the `Position` only when the whole string is valid.
- **Undo information:** `makeMove` returns a small `UndoInfo` struct (captured piece, old castling rights, en passant square and halfmove clock), and the caller passes it back to `undoMove`. Side to move and fullmove number are not stored, because they can be worked out backwards.
- **Attack detection:** works backwards from the target square instead of generating all enemy moves. Pawns are the only piece whose direction matters, so an attacking black pawn is found by looking in the direction a white pawn captures, and the other way round.
- **En passant square:** set after every double pawn push, even if no enemy pawn can capture there.

Still to settle, before the layer that depends on them is written:

- **King squares:** keep scanning the board for now, or store both king squares in `Position` and update them in `makeMove`, `undoMove`, `fen()`, `reset()`, `clearBoard()` and `placePiece()`. Decided when working on speed.
- **Bitboards:** a possible later optimisation, now that perft passes; perft will show whether they are worth it.
- **Time management** (with iterative deepening): how much of the remaining clock to spend per move; a simple start is about 1/30 of the remaining time plus the increment.
- **Deep RL** (after search works): a neural network could replace or complement the hand-written `eval` module, and its move suggestions could guide the search. Because `eval` sits behind a clear interface and the engine already has legal move generation and make/unmake, a self-play training loop can reuse those layers. Keeping move generation fast matters here, since self-play needs millions of positions.

### Testing strategy

- **Test runner** (`tests/`, working now): built as its own `tests` executable. Each move generator test builds a small position, generates moves and compares them with the expected list, printing missing and extra moves on failure. Every test runs in its own child process with a 2-second limit, so a crash or endless loop is reported as `CRASH` / `HANG` without stopping the others. This uses `fork`, so it runs on Linux and macOS only.
- **FEN tests** (`tests/fenTests.cpp`, working now): valid positions are checked square by square and field by field against an independent reference decoder in the test file; invalid FENs must return `false` and leave the position unchanged.
- **`makeMove` tests** (`tests/makeMoveTests.cpp`, working now): nearly every test plays one move and compares the result, field by field, with the expected FEN, and checks the returned `UndoInfo`. One more plays a short opening.
- **`undoMove` tests** (`tests/undoMoveTests.cpp`, working now): after making and undoing a move, every field must be the same as before. Covers single moves, whole lines, and every generated move 2–3 moves deep.
- **`isSquareAttacked` tests** (`tests/attackTests.cpp`, working now): each test checks all 64 squares against the full list of attacked squares, with either side to move, and prints missing and extra squares. The expected lists were generated with python-chess.
- **Legal move tests** (`tests/legalMoveTests.cpp`, working now): fixed positions are compared with the full list of legal moves (generated with python-chess), and every test checks that the position is unchanged afterwards. A second group plays every legal move several moves deep and compares the result at every position with a slow, simple rule check built on `makeMove`, `undoMove` and `isSquareAttacked`.
- **Perft tests** (`tests/perftTests.cpp`, working now): the main correctness check for move generation. The counts are compared with the reference values (starting position: 20, 400, 8,902, 197,281; Kiwipete and positions 3–6) and with python-chess for 14 small positions that each test one rule. Depths are kept small to fit the 2-second limit; deeper runs (starting position depth 5 = 4,865,609) are done from `main.cpp`.
- **Evaluation tests** (`tests/evalTests.cpp`, working now): rules that hold for any evaluation (symmetric positions are 0, a color-flipped mirror scores the same, swapping the side to move flips the sign) and the exact material values. When piece-square tables come in, only the material group needs new numbers.
- **Search tests** (`tests/searchTests.cpp`, working now): exact negamax scores at small depths compared with a reference negamax in python-chess (same values, positions without mates), best moves from `bestMove` (free pieces, a defended pawn, mates in 1 and 2), mate and stalemate scores, and the edge cases (no legal moves, depth 0 and below). A mate in 1 needs depth 2, because positions at depth 0 are only evaluated.
- **UCI tests** (`tests/moveToStringTests.cpp`, `tests/stringToMoveTests.cpp`, working now): `moveToString` is checked on hand-built moves (no position needed), on all 4096 from/to pairs and on every legal move of six positions against python-chess. `stringToMove` must return exactly the generator's move (all four fields) for every legal move in ten positions and in every position two moves deep from the start and Kiwipete, must reject illegal and malformed input, and must leave the position unchanged. The round trip uses the `moveToString` from `test_helpers.hpp`, so these tests don't depend on the engine's own `moveToString`. The two-moves-deep Kiwipete test needs an optimised build (it times out at `-O0`).
- **UCI loop** (by hand for now): pipe commands into the engine, e.g. `printf 'position startpos moves e2e4 e7e5\ngo\nquit\n' | ./build/chess` should print one `bestmove` line, and the fool's mate `position startpos moves f2f3 e7e5 g2g4 d8h4` followed by `go` should print `bestmove 0000`.
- **Strength** (later): measured in games, not unit tests — automated matches against engines of known strength, and new versions against old ones.

## Project structure

```text
.
├── include/
│   ├── core/
│   │   ├── board.hpp
│   │   ├── position.hpp
│   │   ├── square.hpp
│   │   └── types.hpp
│   ├── eval/
│   │   └── evaluate.hpp
│   ├── movegen/
│   │   └── move_generator.hpp
│   ├── perft/
│   │   └── perft.hpp
│   ├── search/
│   │   └── negamax.hpp
│   └── uci/
│       └── uci_helpers.hpp
├── src/
│   ├── core/
│   │   ├── board.cpp
│   │   ├── position.cpp
│   │   └── square.cpp
│   ├── eval/
│   │   └── evaluate.cpp
│   ├── movegen/
│   │   └── move_generator.cpp
│   ├── perft/
│   │   └── perft.cpp
│   ├── search/
│   │   └── negamax.cpp
│   └── uci/
│       └── uci_helpers.cpp
├── tests/
│   ├── testMain.cpp          # test runner entry point
│   ├── test_helpers.hpp      # shared helpers, isolated test execution (fork + timeout)
│   ├── basicTests.cpp        # move generator tests
│   ├── fenTests.cpp          # FEN tests
│   ├── specialMoveTests.cpp  # castling and en passant generation tests
│   ├── makeMoveTests.cpp     # makeMove tests
│   ├── undoMoveTests.cpp     # undoMove tests
│   ├── attackTests.cpp       # isSquareAttacked tests
│   ├── legalMoveTests.cpp    # legal move tests
│   ├── perftTests.cpp        # perft tests
│   ├── evalTests.cpp         # evaluation tests
│   ├── searchTests.cpp       # search (negamax, bestMove) tests
│   ├── moveToStringTests.cpp # UCI move text tests
│   └── stringToMoveTests.cpp # UCI text-to-move tests
├── CMakeLists.txt
└── main.cpp                  # engine entry point: the UCI loop
```

## Build

The project needs **C++20** (it uses `std::span` and designated initializers). `CMakeLists.txt` builds in **Release** mode by default, because without optimisation the engine is several times slower (shallower search in the same time) and one of the UCI tests runs past its time limit. Use a separate `-DCMAKE_BUILD_TYPE=Debug` build folder for debugging. The full test suite takes a few seconds; most of it is perft.

With CMake:

```bash
cmake -S . -B build
cmake --build build
./build/tests      # run the test suite
./build/chess      # the engine, speaking UCI on stdin/stdout
```

Or the tests directly with g++:

```bash
g++ -std=c++20 -O2 -Wall -Wextra -Iinclude tests/*.cpp src/*/*.cpp -o tests
./tests
```

The test runner prints `[PASS]` / `[FAIL]` / `[CRASH]` / `[HANG]` per test plus a summary.

## Playing on Lichess

The engine plays as a BOT account through [lichess-bot](https://github.com/lichess-bot-devs/lichess-bot), a Python bridge that starts the engine and talks UCI to it.

1. Create a **new** Lichess account that has never played a game (the upgrade to BOT is permanent, and a BOT account can't play through the website).
2. Create an API token for it with only **"Play games with the bot API"** (`bot:play`).
3. Install lichess-bot (clone, `python3 -m venv .venv`, `pip install -r requirements.txt`, `cp config.yml.default config.yml`).
4. In `config.yml`: set `token`, `engine: dir` to the **absolute** path of the `build` folder, `engine: name` to `chess` and `protocol` to `uci`. Comment out everything under `engine: uci_options` (`Move Overhead`, `Threads`, `Hash`, ...): the engine announces no options yet, so lichess-bot stops when it tries to set them. Limit the accepted time controls to rapid and classical.
5. `python3 lichess-bot.py -u` upgrades the account, `python3 lichess-bot.py` runs the bot.
6. From a normal account, challenge the bot to a **Real time** game (for example 10+5, casual). Unlimited games are not accepted.

Never commit `config.yml`: it contains the token. While the bot is running, `engine: dir` points at the live build output, so rebuild only between games.

## Design direction

The code is organised around a few core responsibilities:

- `Board` manages the pieces occupying the 64 squares.
- `Position` stores the board together with the game state.
- `SquareIndex` provides a compact index for each square.

The board indexing convention is **a1 = 0**, **b1 = 1**, continuing across the first rank, with **h8 = 63**.

The implementation is still evolving; features listed under *Planned* are not yet implemented.