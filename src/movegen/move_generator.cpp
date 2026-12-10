#include "../../include/movegen/move_generator.hpp"
#include "../../include/core/square.hpp"
#include "../../include/core/types.hpp"


std::vector<Move> MoveGenerator::generatePseudoLegalMoves(Position& position) {
    const Board& board = position.getBoard();
    std::vector<Move> moves;
    for (uint8_t i = 0; i < 64; i++)
    {
        SquareIndex squareIndex ;
        squareIndex.square = i;
        // getting the piece on the ith index
        Piece piece = board.retrievePiece(squareIndex);
        // we just want to generate moves for our pieces, not for the opponent's pieces
        // we will also skip if the square is empty
        if (!isFriendlyPiece(position, squareIndex) || isSquareEmpty(position, squareIndex)) {
            continue;
        }
        switch (piece.type)
        {
        case PieceType::BISHOP:
            generateBishopMoves(position, squareIndex, moves);
            break;
        case PieceType::PAWN:
            generatePawnMoves(position, squareIndex, moves);
            break;
        case PieceType::KNIGHT:
            generateKnightMoves(position, squareIndex, moves);
            break;
        case PieceType::QUEEN:
            generateQueenMoves(position, squareIndex, moves);
            break;
        case PieceType::KING:
            generateKingMoves(position, squareIndex, moves);
            break;
        case PieceType::ROOK:
            generateRookMoves(position, squareIndex, moves);
            break;
        default:
            break;
        }
    }
    return moves;
}

// Note: Castling is illegal if any of these is true
// 1. The king is in check right now (it can't castle out of check).
// 2. The king passes over an attacked square: f1/f8 kingside, d1/d8 queenside.
// 3. The king lands on an attacked square: g1/g8 kingside, c1/c8 queenside.
bool MoveGenerator::castlingIllegal(const Position& position, Move move) {
    Color enemyColor = (position.getSideToMove() == Color::WHITE) ? Color::BLACK : Color::WHITE;
    if (position.isSquareAttacked(move.from, enemyColor)) return true; // the king's original position is in check (1st rule holds)
    SquareIndex inBetweenSquare; // the square between move.from and move.to
    if (position.getSideToMove() == Color::WHITE) { // white to move
        if (move.from.square < move.to.square) { // king side castle
            inBetweenSquare.square = move.from.square + 1;
        } else {
            inBetweenSquare.square = move.from.square - 1; // queen side castle

        }
    } else { // black to move
        if (move.from.square < move.to.square) { // queen side castle
            inBetweenSquare.square = move.from.square + 1;
        } else {
            inBetweenSquare.square = move.from.square - 1; // king side castle

        }
    }
    if (position.isSquareAttacked(inBetweenSquare, enemyColor)) return true; // 2nd rule holds
    return false;
}

std::vector<Move> MoveGenerator::pseudoSafeMoves(Position& position) {
    std::vector<Move> safeMoves;
    std::vector<Move> generatedPseudoMoves = MoveGenerator::generatePseudoLegalMoves(position); // generate pseudo legal moves
    std::vector<std::optional<SquareIndex>> kings = position.getBoard().getKingSquares(); // getting the king positions

    SquareIndex blackKing;
    SquareIndex whiteKing;
    for (std::optional<SquareIndex> i: kings) {
        if (!i.has_value()) break; // no kings on the board
        Piece piece = position.getBoard().retrievePiece(i.value());
        if (piece.color == Color::WHITE) {
            whiteKing.square = i.value().square; // white king
        } else {
            blackKing.square = i.value().square; // black king
        }
    }
    for (Move move: generatedPseudoMoves) {
        if (move.moveFlags == MoveFlags::CASTLE) {
            if (MoveGenerator::castlingIllegal(position, move)) continue; // skip the move(castling move here) if the castling is illegal
        }
        Piece piece = position.getBoard().retrievePiece(move.from);
        SquareIndex newKingPosition;
        bool kingMoves = false;
        if (piece.type == PieceType::KING) { // if the king has to be moved
            newKingPosition = move.to;
            kingMoves = true;
        }
        Color sideToMove = position.getSideToMove(); // the side to move
        std::optional<UndoInfo> undoInfo = position.makeMove(move);  // make the move
        UndoInfo undoInfoV;
        if (!undoInfo.has_value()) {
            continue;
        }
        undoInfoV = undoInfo.value();
        bool isAttacked;
        if (sideToMove == Color::BLACK) {
            if (kingMoves) {
                isAttacked = position.isSquareAttacked(newKingPosition, position.getSideToMove());
            } else {
                isAttacked = position.isSquareAttacked(blackKing, position.getSideToMove());
            }
            if (isAttacked) { // is the black king under check?
                position.undoMove(move, undoInfoV); // undo the move
                continue;
            }
            position.undoMove(move, undoInfoV); // undo the move
            safeMoves.push_back(move); // add the safe move
        } else {
            if (kingMoves) {
                isAttacked = position.isSquareAttacked(newKingPosition, position.getSideToMove());
            } else {
                isAttacked = position.isSquareAttacked(whiteKing, position.getSideToMove());
            }
            if (isAttacked) { // is the white king under check?
                position.undoMove(move, undoInfoV); // undo the move
                continue;
            }
            position.undoMove(move, undoInfoV); // undo the move
            safeMoves.push_back(move); // add the safe move
        }
    }
    return safeMoves;


}
bool MoveGenerator::isFriendlyPiece(const Position &position, SquareIndex squareIndex) {
    return position.getBoard().retrievePiece(squareIndex).color == position.getSideToMove();
}
bool MoveGenerator::isSquareEmpty(const Position &position, SquareIndex squareIndex) {
    return !(position.getBoard().is_occupied(squareIndex));
}
void MoveGenerator::generateMovesHelper(const Position& position, SquareIndex from, std::span<const Offset> offsets, uint8_t file, uint8_t rank, std::vector<Move>& moves, bool sliding) {

    for (const Offset& offset: offsets) {
        int newFile = file;
        int newRank = rank;
        while (true) {
            newFile += offset.file;
            newRank += offset.rank;

            bool inBound = (newFile >= 0 && newFile <= 7) && (newRank >= 1 && newRank <= 8);
            if (!inBound) {
                break;
            }
            SquareIndex to{ static_cast<uint8_t> ((8 * (newRank - 1)) + newFile)};
            if (isFriendlyPiece(position, to) && !isSquareEmpty(position, to)) {
                break;
            }
            Move move{
                .from = from,
                .to = to,
                .promotion = PieceType::NONE,
                .moveFlags = MoveFlags::NONE
            };
            moves.push_back(move);
            // if the enemy's piece is on the destination, we would add it and then break
            if (position.getBoard().is_occupied(to) && position.getBoard().retrievePiece(to).color != position.getSideToMove()) {
                break;
            }
            if (!sliding) {
                break;;
            }
        }
    
    }
}
// first the jumpers(Knight and King)
void MoveGenerator::generateKnightMoves(const Position& position, SquareIndex from, std::vector<Move>& moves) {
    uint8_t file = from.square % 8;
    uint8_t rank = getRank(from);
    MoveGenerator::generateMovesHelper(position, from, knightOffsets, file, rank, moves, false);
}
void MoveGenerator::generateCastlingMoves(const Position& position, SquareIndex from, std::vector<Move>& moves) {
    if (position.getSideToMove() == Color::WHITE) { // for the white side
        bool kingSide = (position.getCastlingRights() & static_cast<uint8_t>(CastlingRights::WHITE_KINGSIDE)) != 0;
        bool queenSide = (position.getCastlingRights() & static_cast<uint8_t>(CastlingRights::WHITE_QUEENSIDE)) != 0;
        if (!kingSide && !queenSide) return; // no castling rights
        uint8_t left[] = {1, 2, 3}; // indices, where the positions are expected to be empty on the left side of the board
        uint8_t right[] = {5, 6}; // indices, where the positions are expected to be empty on the right side of the board
        SquareIndex squareIndex;
        if (queenSide) {

            bool isLeftempty = true;
            for (uint8_t e: left) { // for the left side
                squareIndex.square = e;
                if (position.getBoard().is_occupied(squareIndex)) {
                    isLeftempty = false;
                    break; // the square is not empty
                }
                
            }
            if (isLeftempty) {
                squareIndex.square = 2;
                Move leftMove {
                    .from = from,
                    .to = squareIndex,
                    .promotion = PieceType::NONE,
                    .moveFlags = MoveFlags::CASTLE
                };
                moves.push_back(leftMove);
            }
        }
        if (kingSide) {

            bool isRightempty = true;
            for (uint8_t e: right) { // for the right side
                squareIndex.square = e;
                if (position.getBoard().is_occupied(squareIndex)){
                    isRightempty = false;
                    break; // the square is not empty
                }
            }
            if (isRightempty) {
                squareIndex.square = 6;
                Move rightMove {
                    .from = from,
                    .to = squareIndex,
                    .promotion = PieceType::NONE,
                    .moveFlags = MoveFlags::CASTLE
                };
                moves.push_back(rightMove);
            }
        }
        
        
        
    } else { // for the black side
        bool kingSide = (position.getCastlingRights() & static_cast<uint8_t>(CastlingRights::BLACK_KINGSIDE)) != 0;
        bool queenSide = (position.getCastlingRights() & static_cast<uint8_t>(CastlingRights::BLACK_QUEENSIDE)) != 0;
        if (!kingSide && !queenSide) return; // no castling rights
        uint8_t left[] = {57, 58, 59}; // indices, where the positions are expected to be empty on the left side of the board
        uint8_t right[] = {61, 62}; // indices, where the positions are expected to be empty on the right side of the board
        SquareIndex squareIndex;
        if (queenSide) {

            bool isLeftempty = true;
            for (uint8_t e: left) { // for the left side
                squareIndex.square = e;
                if (position.getBoard().is_occupied(squareIndex)) {
                    isLeftempty = false;
                    break; // the square is not empty
                }
                
            }
            if (isLeftempty) {
                squareIndex.square = 58;
                Move leftMove {
                    .from = from,
                    .to = squareIndex,
                    .promotion = PieceType::NONE,
                    .moveFlags = MoveFlags::CASTLE
                };
                moves.push_back(leftMove);
            }
        }
        if (kingSide) {

            bool isRightempty = true;
            for (uint8_t e: right) { // for the right side
                squareIndex.square = e;
                if (position.getBoard().is_occupied(squareIndex)){
                    isRightempty = false;
                    break; // the square is not empty
                }
            }
            if (isRightempty) {
                squareIndex.square = 62;
                Move rightMove {
                    .from = from,
                    .to = squareIndex,
                    .promotion = PieceType::NONE,
                    .moveFlags = MoveFlags::CASTLE
                };
                moves.push_back(rightMove);
            }
        }
    }
}
void MoveGenerator::generateKingMoves(const Position& position, SquareIndex from, std::vector<Move>& moves) {
    uint8_t file = from.square % 8;
    uint8_t rank = getRank(from);
    MoveGenerator::generateMovesHelper(position, from, kingOffsets, file, rank, moves, false);
    MoveGenerator::generateCastlingMoves(position, from, moves);
}

void MoveGenerator::generatePawnMoves(const Position& position, SquareIndex from, std::vector<Move>& moves) {
    int file = from.square % 8, rank = getRank(from);
    Color color = position.getSideToMove();
    int forward = (color == Color::WHITE) ? +1 : -1;
    int startRank = (color == Color::WHITE) ? 2 : 7;
    int promoRank = (color == Color::WHITE) ? 8 : 1;

    // for the simple forward move
    int newFile = file, newRank = rank + forward;
    bool inBound = newFile <= 7 && newRank <= 8;
    if (!inBound) {
        return;
    }
    SquareIndex to{static_cast<uint8_t> ((8 * (newRank - 1)) + newFile)}; // the target square
    Move move{
        .from = from,
        .to = to,
        .promotion = PieceType::NONE,
        .moveFlags = MoveFlags::NONE
    };
    // single push
    if (isSquareEmpty(position, to)) {
        // if we are at a point, where we can promote to something
        if (newRank == promoRank) {
            Move moveq{
                .from = from,
                .to = to,
                .promotion = PieceType::QUEEN,
                .moveFlags = MoveFlags::PROMOTION
                };
            Move mover{
                .from = from,
                .to = to,
                .promotion = PieceType::ROOK,
                .moveFlags = MoveFlags::PROMOTION
                };
            Move moveb{
                .from = from,
                .to = to,
                .promotion = PieceType::BISHOP,
                .moveFlags = MoveFlags::PROMOTION
                };
            Move movek{
                .from = from,
                .to = to,
                .promotion = PieceType::KNIGHT,
                .moveFlags = MoveFlags::PROMOTION
                };
                moves.push_back(moveq);
                moves.push_back(mover);
                moves.push_back(moveb);
                moves.push_back(movek);

        } else {

            moves.push_back(move);
            newRank = rank;
            newRank = rank + forward * 2;
            SquareIndex d1{static_cast<uint8_t> ((8 * (newRank - 1)) + newFile)};
            // double pawn push
            if (rank == startRank) {
                if (isSquareEmpty(position, d1)) {
                    Move move1{
                    .from = from,
                    .to = d1,
                    .promotion = PieceType::NONE,
                    .moveFlags = MoveFlags::DOUBLE_PAWN_PUSH
                    };
                    moves.push_back(move1);
                }
            }
        }
    }
    newFile = file;
    newRank = rank;
    // capturing diagonally
    newFile = file - 1;
    newRank = rank + forward;
    inBound = (newFile >= 0 && newFile <= 7) && (newRank >= 1 && newRank <= 8);
    if (inBound) {
        SquareIndex d{static_cast<uint8_t> ((8 * (newRank - 1)) + newFile)}; // the target square
        if (newRank == promoRank) {
            Move moveq{
                .from = from,
                .to = d,
                .promotion = PieceType::QUEEN,
                .moveFlags = MoveFlags::PROMOTION
                };
            Move mover{
                .from = from,
                .to = d,
                .promotion = PieceType::ROOK,
                .moveFlags = MoveFlags::PROMOTION
                };
            Move moveb{
                .from = from,
                .to = d,
                .promotion = PieceType::BISHOP,
                .moveFlags = MoveFlags::PROMOTION
                };
            Move movek{
                .from = from,
                .to = d,
                .promotion = PieceType::KNIGHT,
                .moveFlags = MoveFlags::PROMOTION
                };
                if (!isFriendlyPiece(position, d) && position.getBoard().is_occupied(d)) {
                    moves.push_back(moveq);
                    moves.push_back(mover);
                    moves.push_back(moveb);
                    moves.push_back(movek);
                }

        } else {
            Move move2{
            .from = from,
            .to = d,
            .promotion = PieceType::NONE,
            .moveFlags = MoveFlags::NONE
            };
            if (!isFriendlyPiece(position, d) && position.getBoard().is_occupied(d)) {
                moves.push_back(move2);
            } else if (position.getEnPassantSquare().square == d.square) {
                Move enPassantMove{
                .from = from,
                .to = d,
                .promotion = PieceType::NONE,
                .moveFlags = MoveFlags::EN_PASSANT
                };
                moves.push_back(enPassantMove);
            }
        }
    }

    newFile = file;
    newRank = rank;
    // capturing diagonally
    newFile = file + 1;
    newRank = rank + forward;
    inBound = (newFile >= 0 && newFile <= 7) && (newRank >= 1 && newRank <= 8);
    if (inBound) {
        SquareIndex d1{static_cast<uint8_t> ((8 * (newRank - 1)) + newFile)}; // the target square
        if (newRank == promoRank) {
            Move moveq{
                .from = from,
                .to = d1,
                .promotion = PieceType::QUEEN,
                .moveFlags = MoveFlags::PROMOTION
                };
            Move mover{
                .from = from,
                .to = d1,
                .promotion = PieceType::ROOK,
                .moveFlags = MoveFlags::PROMOTION
                };
            Move moveb{
                .from = from,
                .to = d1,
                .promotion = PieceType::BISHOP,
                .moveFlags = MoveFlags::PROMOTION
                };
            Move movek{
                .from = from,
                .to = d1,
                .promotion = PieceType::KNIGHT,
                .moveFlags = MoveFlags::PROMOTION
                };
                if (!isFriendlyPiece(position, d1) && position.getBoard().is_occupied(d1)) {
                    moves.push_back(moveq);
                    moves.push_back(mover);
                    moves.push_back(moveb);
                    moves.push_back(movek);
                }

        } else {
            newRank = rank;
            Move move3{
                .from = from,
                .to = d1,
                .promotion = PieceType::NONE,
                .moveFlags = MoveFlags::NONE
            };
            if (!isFriendlyPiece(position, d1) && position.getBoard().is_occupied(d1)) {
                moves.push_back(move3);
            } else if (position.getEnPassantSquare().square == d1.square) {
                Move enPassantMove{
                .from = from,
                .to = d1,
                .promotion = PieceType::NONE,
                .moveFlags = MoveFlags::EN_PASSANT
                };
                moves.push_back(enPassantMove);
            }
        }
    }


}
// now the sliders
void MoveGenerator::generateBishopMoves(const Position& position, SquareIndex from, std::vector<Move>& moves) {
    uint8_t file = from.square % 8;
    uint8_t rank = getRank(from);
    MoveGenerator::generateMovesHelper(position, from, bishopDirections, file, rank, moves, true);
}
void MoveGenerator::generateRookMoves(const Position& position, SquareIndex from, std::vector<Move>& moves) {
    uint8_t file = from.square % 8;
    uint8_t rank = getRank(from);
    MoveGenerator::generateMovesHelper(position, from, rookDirections, file, rank, moves, true);
}
void MoveGenerator::generateQueenMoves(const Position& position, SquareIndex from, std::vector<Move>& moves) {
    uint8_t file = from.square % 8;
    uint8_t rank = getRank(from);
    MoveGenerator::generateMovesHelper(position, from, queenDirections, file, rank, moves, true);
}
        
