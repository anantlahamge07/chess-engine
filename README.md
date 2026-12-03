# Chess Engine

A chess engine written in **C++**. The project is being developed incrementally, starting with the core board and position representation before moving on to move generation and chess rules.

## Goals

- **Build a powerful engine** — the long-term goal is an engine that plays strong chess, not just legal chess. That means fast and correct move generation, a deep and efficient search, and a strong evaluation.
- **Explore deep reinforcement learning** — later on, the engine may be extended with deep RL: a neural network that evaluates positions (and suggests moves), trained through self-play, in the spirit of AlphaZero / Leela Chess Zero.

## Project status

The core layer and most of pseudo-legal move generation are done and covered by tests. Next up: FEN, then the remaining special moves.

### Implemented

- **Core types** — `Color`, `PieceType`, `Piece`, `SquareIndex`, `Offset`, `Move`, `MoveFlags`, and castling-right bit flags.
- **Square utilities** — conversion between board indices, files/ranks and algebraic square notation (`"e4"`), plus square validation.
- **Board representation** — a 64-square mailbox board backed by `std::array`: retrieve, place, move, remove and clear pieces, set up the starting position, and print the board.
- **Position representation** — the board plus game state (side to move, castling rights, en passant square, move counters), with getters/setters, `reset()` to the starting position, and `clearBoard()` / `placePiece()` for building test positions.
- **Pseudo-legal move generation** — `MoveGenerator::generatePseudoLegalMoves(const Position&)`:
  - knight and king (jumpers) and bishop, rook and queen (sliders), sharing one offset-based helper with file/rank bounds checks, so moves never wrap around the board edges;
  - pawns: single push, double push from the start rank (flagged `DOUBLE_PAWN_PUSH`), diagonal captures, and promotion to queen, rook, bishop or knight (flagged `PROMOTION`), both as pushes and as captures.
- **Tests** — `main.cpp` runs 31 move generator tests (starting position, every piece type, edge and corner wrap checks, blocking, captures, promotions, side to move). All pass.

### In progress / next

1. **FEN** — load a position from a FEN string (and write it back), so positions with castling rights and en passant squares can be set up for tests.
2. **En passant** move generation (uses the position's en passant square).
3. **Castling** move generation (needs a getter for castling rights; squares between king and rook must be empty — the "not through check" rule follows once attack detection exists).
4. Cleanup: remove the narrowing warnings in the move generator and the duplicated promotion code.

### Planned

1. Make / unmake moves.
2. Attack detection (`isSquareAttacked`) and legal-move filtering, including check and king safety.
3. Perft to verify move generation against reference numbers.
4. Evaluation and search.
5. UCI interface for playing in chess GUIs.
6. *Later:* explore deep reinforcement learning — a neural-network evaluation trained through self-play.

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
| **core/position** | Board plus game state: side to move, castling rights, en passant square, move counters | board | Done (castling-rights getter missing) |
| **fen** | Load a `Position` from a FEN string and write it back out; also used for the starting position | position, square | Next |
| **movegen** | Generate pseudo-legal moves for the side to move (moves that follow piece rules but may leave the king in check) | position | All pieces and promotion done; en passant and castling missing |
| **make / unmake** | `makeMove` applies a move to a `Position`; `unmakeMove` restores it exactly using saved state (captured piece, old castling rights, en passant square, halfmove clock) | position, types | Planned |
| **attacks** | `isSquareAttacked(square, byColor)`, used for check detection and castling legality | position | Planned |
| **legal moves** | Filter pseudo-legal moves: make the move, reject it if the own king is attacked, unmake it | movegen, make/unmake, attacks | Planned |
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
                                               │    → eval / recurse → unmakeMove
GUI ◄──"bestmove e2e4"──────────────── UCI ◄───┘
```

### Design decisions

Settled:

- **Board edges in move generation:** moves are generated as `(file, rank)` offsets, and every step is bounds-checked on file and rank before it is turned into a square index, so nothing wraps around the board (a knight on h1 cannot land on the a-file).
- **Move generator interface:** a stateless `static std::vector<Move> MoveGenerator::generatePseudoLegalMoves(const Position&)`, with per-piece helpers taking `(position, fromSquare, moves&)`.
- **"No en passant square" value:** the sentinel `NO_SQUARE` (index `64`).

Still to settle, before the layer that depends on them is written:

- **Undo information** (before make/unmake): what `unmakeMove` needs to restore, stored in a small `UndoInfo` struct or on a stack inside `Position`.
- **Bitboards** (after perft passes): a possible later optimisation; the mailbox board is kept until correctness is verified.
- **Deep RL** (after search works): a neural network could replace or complement the hand-written `eval` module, and its move suggestions could guide the search. Because `eval` sits behind a clear interface and the engine already has legal move generation and make/unmake, a self-play training loop can reuse those layers. Keeping move generation fast matters here, since self-play needs millions of positions.

### Testing strategy

- **Move generator tests** (in `main.cpp`, working now): each test builds a small position, generates moves and compares them with the expected list, printing missing and extra moves on failure. Every test runs in its own child process with a 2-second limit, so a crash or endless loop is reported as `CRASH` / `HANG` without stopping the others. This uses `fork`, so it runs on Linux and macOS only.
- Unit tests for square conversion and FEN round-trips (parse → write → compare).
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
├── CMakeLists.txt
└── main.cpp          # currently the move generator test runner
```

## Build

The project needs **C++20** (it uses `std::span` and designated initializers).

With CMake:

```bash
cmake -S . -B build
cmake --build build
./build/chess
```

Or directly with g++:

```bash
g++ -std=c++20 -Wall -Wextra -Iinclude main.cpp src/core/*.cpp src/movegen/*.cpp -o chess-engine
./chess-engine
```

Running the program runs the test suite and prints `[PASS]` / `[FAIL]` per test plus a summary.

## Design direction

The code is organised around a few core responsibilities:

- `Board` manages the pieces occupying the 64 squares.
- `Position` stores the board together with the game state.
- `SquareIndex` provides a compact index for each square.

The board indexing convention is **a1 = 0**, **b1 = 1**, continuing across the first rank, with **h8 = 63**.

The implementation is still evolving; features listed under *Planned* are not yet implemented.
