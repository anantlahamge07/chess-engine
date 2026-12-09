# Chess Engine

A chess engine written in **C++**. The project is being developed incrementally, starting with the core board and position representation before moving on to move generation and chess rules.

## Goals

- **Build a powerful engine** — the long-term goal is an engine that plays strong chess, not just legal chess. That means fast and correct move generation, a deep and efficient search, and a strong evaluation.
- **Explore deep reinforcement learning** — later on, the engine may be extended with deep RL: a neural network that evaluates positions (and suggests moves), trained through self-play, in the spirit of AlphaZero / Leela Chess Zero.

## Project status

The core layer, FEN loading, pseudo-legal move generation (including castling and en passant), `makeMove` / `undoMove` and attack detection are done and covered by **209 passing tests**. Next come legal moves and perft.

### Implemented

- **Core types** — `Color`, `PieceType`, `Piece`, `SquareIndex`, `Offset`, `Move`, `MoveFlags`, and castling-right bit flags.
- **Square utilities** — conversion between board indices, files/ranks and algebraic square notation (`"e4"`), plus square validation.
- **Board representation** — a 64-square mailbox board backed by `std::array`: retrieve, place, move, remove and clear pieces, set up the starting position, and print the board.
- **Position representation** — the board plus game state (side to move, castling rights as a 4-bit mask, en passant square, move counters), with getters/setters (including `getCastlingRights()`), `reset()` to the starting position, and `clearBoard()` / `placePiece()` for building test positions.
- **FEN loading** — `Position::fen(const std::string&)` parses all six FEN fields: piece placement, side to move, castling rights (`KQkq` / `-`, stored as bits), en passant square, halfmove clock and fullmove number. It validates the input (rank and square counts, piece letters, digits 1–8, side, castling letters, en passant square) and works on temporaries: the position is only changed if the whole string is valid, otherwise `fen()` returns `false` and the position stays untouched.
- **Pseudo-legal move generation** — `MoveGenerator::generatePseudoLegalMoves(const Position&)`:
  - knight and king (jumpers) and bishop, rook and queen (sliders), sharing one offset-based helper with file/rank bounds checks, so moves never wrap around the board edges;
  - pawns: single push, double push from the start rank (flagged `DOUBLE_PAWN_PUSH`), diagonal captures, and promotion to queen, rook, bishop or knight (flagged `PROMOTION`), both as pushes and as captures;
  - en passant captures (flagged `EN_PASSANT`), using the position's en passant square;
  - castling on both sides (flagged `CASTLE`), if the right exists and the squares between king and rook are empty. The "not out of, through or into check" rule follows with legal moves.
- **Making moves** — `Position::makeMove(Move)` plays a move and updates the whole position: board (including the rook in castling, the captured pawn in en passant and the new piece in promotion), side to move, castling rights, en passant square, halfmove clock and fullmove number. It returns an `UndoInfo` with the state needed to take the move back.
- **Undoing moves** — `Position::undoMove(Move, UndoInfo)` restores the exact position from before the move, including castling, en passant and promotion (with and without a capture).
- **Attack detection** — `Position::isSquareAttacked(SquareIndex, Color)` tells whether any piece of the given (attacking) color attacks a square. It looks outwards from the square for each piece type; sliders stop at the first piece they meet.
- **Tests** — a separate `tests` executable covering:
  - 31 move generator tests (starting position, every piece type, edge and corner wrap checks, blocking, captures, promotions, side to move);
  - 42 FEN tests (board placement, game state, all castling combinations, 17 invalid FENs that must be rejected, "unchanged after a rejected FEN", and full-position checks on six reference positions including Kiwipete);
  - 33 special move tests (castling and en passant generation);
  - 38 `makeMove` tests (the full position and the returned `UndoInfo` after each kind of move);
  - 29 `undoMove` tests (single moves, whole lines, and every generated move 2–3 moves deep);
  - 36 `isSquareAttacked` tests (every piece type, edges, blocking, colors, and full positions).

### Next

1. **Legal moves**: find the king, then keep only the pseudo-legal moves that don't leave the own king in check.
2. **Castling legality**: not out of, through or into check, using `isSquareAttacked`.
3. Fix: `convertChessNotation` accepts invalid squares such as `e33` and throws on `ee`, so `fen()` doesn't reject every invalid en passant square yet.
4. Cleanup: remove the sign-compare warning in the FEN parser, the duplicated promotion code and the duplicated rook squares in `makeMove` / `undoMove`; move the offset tables out of `types.hpp`; drop `isValidChar` in favour of `charToPiece`.
5. Optional: `toFEN()` to write a position back out (useful for debugging and later for UCI output).

### Planned

1. Perft to verify move generation against reference numbers.
2. Evaluation and search.
3. UCI interface for playing in chess GUIs.
4. *Later:* explore deep reinforcement learning — a neural-network evaluation trained through self-play.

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
| **legal moves** | Filter pseudo-legal moves: make the move, reject it if the own king is attacked, unmake it | movegen, make/unmake, attacks | Next |
| **perft** | Count all move sequences to a given depth and compare with known reference numbers to verify move generation | legal moves, fen | Planned |
| **eval** | Score a position from the side to move's point of view (material first, then piece-square tables) | position | Planned |
| **search** | Find the best move: minimax → alpha-beta → move ordering, iterative deepening, transposition table | legal moves, eval | Planned |
| **uci** | Universal Chess Interface, so the engine can be used in GUIs such as Cute Chess or Arena | search, fen | Planned |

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
- **Move generator interface:** a stateless `static std::vector<Move> MoveGenerator::generatePseudoLegalMoves(const Position&)`, with per-piece helpers taking `(position, fromSquare, moves&)`.
- **"No en passant square" value:** the sentinel `NO_SQUARE` (index `64`).
- **Castling rights:** one `uint8_t` bitmask using the `CastlingRights` flags (K = 1, Q = 2, k = 4, q = 8), combined with bitwise OR. `makeMove` clears the matching rights whenever a move starts or ends on a king or rook home square, which also covers a rook captured in its corner.
- **FEN errors:** `fen()` returns `bool` and parses into temporaries first, committing to the `Position` only when the whole string is valid.
- **Undo information:** `makeMove` returns a small `UndoInfo` struct (captured piece, old castling rights, en passant square and halfmove clock), and the caller passes it back to `undoMove`. Side to move and fullmove number are not stored, because they can be worked out backwards.
- **Attack detection:** works backwards from the target square instead of generating all enemy moves. Pawns are the only piece whose direction matters, so an attacking black pawn is found by looking in the direction a white pawn captures, and the other way round.
- **En passant square:** set after every double pawn push, even if no enemy pawn can capture there.

Still to settle, before the layer that depends on them is written:

- **Bitboards** (after perft passes): a possible later optimisation; the mailbox board is kept until correctness is verified.
- **Deep RL** (after search works): a neural network could replace or complement the hand-written `eval` module, and its move suggestions could guide the search. Because `eval` sits behind a clear interface and the engine already has legal move generation and make/unmake, a self-play training loop can reuse those layers. Keeping move generation fast matters here, since self-play needs millions of positions.

### Testing strategy

- **Test runner** (`tests/`, working now): built as its own `tests` executable. Each move generator test builds a small position, generates moves and compares them with the expected list, printing missing and extra moves on failure. Every test runs in its own child process with a 2-second limit, so a crash or endless loop is reported as `CRASH` / `HANG` without stopping the others. This uses `fork`, so it runs on Linux and macOS only.
- **FEN tests** (`tests/fenTests.cpp`, working now): valid positions are checked square by square and field by field against an independent reference decoder in the test file; invalid FENs must return `false` and leave the position unchanged.
- **`makeMove` tests** (`tests/makeMoveTests.cpp`, working now): nearly every test plays one move and compares the result, field by field, with the expected FEN, and checks the returned `UndoInfo`. One more plays a short opening.
- **`undoMove` tests** (`tests/undoMoveTests.cpp`, working now): after making and undoing a move, every field must be the same as before. Covers single moves, whole lines, and every generated move 2–3 moves deep.
- **`isSquareAttacked` tests** (`tests/attackTests.cpp`, working now): each test checks all 64 squares against the full list of attacked squares, with either side to move, and prints missing and extra squares. The expected lists were generated with python-chess.
- **Perft** as the main correctness check for move generation. Reference values from the starting position: depth 1 = 20, depth 2 = 400, depth 3 = 8,902, depth 4 = 197,281. Further reference positions ("Kiwipete" and others) cover castling, en passant and promotion.

## Project structure

```text
.
├── include/
│   ├── core/
│   │   ├── board.hpp
│   │   ├── position.hpp
│   │   ├── square.hpp
│   │   └── types.hpp
│   └── movegen/
│       └── move_generator.hpp
├── src/
│   ├── core/
│   │   ├── board.cpp
│   │   ├── position.cpp
│   │   └── square.cpp
│   └── movegen/
│       └── move_generator.cpp
├── tests/
│   ├── testMain.cpp          # test runner entry point
│   ├── test_helpers.hpp      # shared helpers, isolated test execution (fork + timeout)
│   ├── basicTests.cpp        # move generator tests
│   ├── fenTests.cpp          # FEN tests
│   ├── specialMoveTests.cpp  # castling and en passant generation tests
│   ├── makeMoveTests.cpp     # makeMove tests
│   ├── undoMoveTests.cpp     # undoMove tests
│   └── attackTests.cpp       # isSquareAttacked tests
├── CMakeLists.txt
└── main.cpp                  # engine entry point (empty for now; UCI later)
```

## Build

The project needs **C++20** (it uses `std::span` and designated initializers).

With CMake:

```bash
cmake -S . -B build
cmake --build build
./build/tests      # run the test suite
./build/chess      # engine entry point (does nothing yet)
```

Or the tests directly with g++:

```bash
g++ -std=c++20 -Wall -Wextra -Iinclude tests/*.cpp src/core/*.cpp src/movegen/*.cpp -o tests
./tests
```

The test runner prints `[PASS]` / `[FAIL]` / `[CRASH]` / `[HANG]` per test plus a summary.

## Design direction

The code is organised around a few core responsibilities:

- `Board` manages the pieces occupying the 64 squares.
- `Position` stores the board together with the game state.
- `SquareIndex` provides a compact index for each square.

The board indexing convention is **a1 = 0**, **b1 = 1**, continuing across the first rank, with **h8 = 63**.

The implementation is still evolving; features listed under *Planned* are not yet implemented.