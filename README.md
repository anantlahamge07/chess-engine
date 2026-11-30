# Chess Engine

A chess engine written in **C++**. The project is being developed incrementally, starting with the core board and position representation before moving on to move generation and chess rules.

## Goals

- **Build a powerful engine** — the long-term goal is an engine that plays strong chess, not just legal chess. That means fast and correct move generation, a deep and efficient search, and a strong evaluation.
- **Explore deep reinforcement learning** — later on, the engine may be extended with deep RL: a neural network that evaluates positions (and suggests moves), trained through self-play, in the spirit of AlphaZero / Leela Chess Zero.

## Project status

The project is currently in its foundational stage.

### Implemented

- **Core types** — `Color`, `PieceType`, `Piece`, `SquareIndex`, `Move`, and castling-right definitions.
- **Square utilities** — conversion between board indices and algebraic square notation, plus square-related validation.
- **Board representation** — a 64-square board backed by `std::array`, with operations to retrieve, place, move, remove, and clear pieces.
- **Position representation** — stores the board and game-state information, including side to move, castling rights, en passant target, and move counters.
- **Position accessors** — getters and setters for the position state.

### In progress

- Initial board setup — placing all 32 pieces in their standard starting squares. The `Board::setupInitialBoard()` method is currently a TODO.
- Position reset — restoring the complete position to the standard starting state.

### Planned

1. Finalise the move representation and special-move flags.
2. Implement pseudo-legal move generation for each piece type.
3. Handle special moves: castling, en passant, and pawn promotion.
4. Implement legal-move filtering, including check and king-safety detection.
5. Add position notation support (FEN) and move execution/undo.
6. Develop move evaluation and search.
7. Add tests and a playing interface.
8. *Later:* explore deep reinforcement learning — a neural-network evaluation trained through self-play.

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
| **core/board** | Which piece stands on each of the 64 squares; place, move, remove, clear | types | Done (initial setup TODO) |
| **core/position** | Board plus game state: side to move, castling rights, en passant square, move counters | board | Partly done |
| **fen** | Load a `Position` from a FEN string and write it back out; also used for the starting position | position, square | Planned |
| **movegen** | Generate pseudo-legal moves for the side to move (moves that follow piece rules but may leave the king in check) | position | In progress |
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

### Design decisions to settle

These choices affect several modules, so they should be decided before the layer that depends on them is written:

- **Board edges in move generation** (before writing piece moves): with `a1 = 0` indexing, adding an offset can wrap around the board (a knight on h1 + 10 lands on b3). Either check file/rank before and after each step, or use a padded board (10×12 or 0x88).
- **Move generator interface** (before writing piece moves): a stateless function such as `std::vector<Move> generatePseudoLegalMoves(const Position&)`, with per-piece helpers taking `(position, fromSquare, moves&)`.
- **"No en passant square" value** (before FEN): a sentinel index such as `64`, or `std::optional<SquareIndex>`.
- **Undo information** (before make/unmake): what `unmakeMove` needs to restore, stored in a small `UndoInfo` struct or on a stack inside `Position`.
- **Bitboards** (after perft passes): a possible later optimisation; the mailbox board is kept until correctness is verified.
- **Deep RL** (after search works): a neural network could replace or complement the hand-written `eval` module, and its move suggestions could guide the search. Because `eval` sits behind a clear interface and the engine already has legal move generation and make/unmake, a self-play training loop can reuse those layers. Keeping move generation fast matters here, since self-play needs millions of positions.

### Testing strategy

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
└── main.cpp
```

## Build

Compile the current source files with a C++ compiler:

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude main.cpp src/core/*.cpp -o chess-engine
```

Run:

```bash
./chess-engine
```

## Design direction

The code is organised around a few core responsibilities:

- `Board` manages the pieces occupying the 64 squares.
- `Position` stores the board together with the game state.
- `SquareIndex` provides a compact index for each square.

The board indexing convention is **a1 = 0**, **b1 = 1**, continuing across the first rank, with **h8 = 63**.

The implementation is still evolving; features listed under *Planned* are not yet implemented.
