#include "core/board.hpp"
#include "core/square.hpp"
#include <cstddef>
#include <cctype>


std::vector<std::optional<SquareIndex>> Board::getKingSquares() const {
    std::vector<std::optional<SquareIndex>> indices;
    std::optional<SquareIndex> king1; 
    std::optional<SquareIndex> king2;
    SquareIndex king1i;
    SquareIndex king2i;
    bool firstFound = false;
    for (size_t i = 0; i < 64; i++)
    {
        Piece piece = this->board[i];
        if (piece.type == PieceType::KING) { // king found
            if (firstFound) {
                king2i.square = i;
                break; // stop after finding both of the kings
            } else {
                king1i.square = i;
                firstFound = true;
            }
        }
    }
    king1 = king1i;
    king2 = king2i;
    indices.push_back(king1); 
    indices.push_back(king2);
    return indices;

    
}
void Board::placePiece(Piece piece, SquareIndex squareIndex) {
    this->board[squareIndex.square] = piece;
}
void Board::movePiece(SquareIndex from, SquareIndex to) {
    // validating the inputs
    if (from.square == to.square) return;
    if (!is_inBound(from.square) || !is_inBound(to.square)) return;
    Piece piece = retrievePiece(from);
    this->board[from.square] = EmptyPiece;
    this->board[to.square] = piece;
}
bool Board::is_inBound(uint8_t x) const {
    return x < 64;
}
void Board::removePiece(SquareIndex squareIndex) {
    this->board[squareIndex.square] = EmptyPiece;
}
// just places an empty piece on every square of the board
void Board::clearBoard() {
    return this->board.fill(EmptyPiece);
}

Piece Board::retrievePiece(SquareIndex squareIndex) const {
    return this->board[squareIndex.square];
}

bool Board::is_occupied(SquareIndex squareIndex) const {
    return this->board[squareIndex.square].type != PieceType::NONE;
}
void Board::setupInitialBoard() {
    // so that it also works on an in game board
    this->clearBoard();
    std::array<PieceType, 8> backRank = {PieceType::ROOK, PieceType::KNIGHT, PieceType::BISHOP, PieceType::QUEEN, PieceType::KING, PieceType::BISHOP, PieceType::KNIGHT, PieceType::ROOK};

    for (size_t file = 0; file < 8; file++)
    {
        SquareIndex sq1 = getSquareIndex(files[file], 1);
        SquareIndex sq2 = getSquareIndex(files[file], 2);
        SquareIndex sq3 = getSquareIndex(files[file], 7);
        SquareIndex sq4 = getSquareIndex(files[file], 8);
        Piece blackPiece;
        Piece whitePiece;
        Piece blackPawn;
        Piece whitePawn;
        blackPiece.color = Color::BLACK;
        blackPiece.type = backRank[file];
        whitePiece.color = Color::WHITE;
        whitePiece.type = backRank[file];
        blackPawn.color = Color::BLACK;
        blackPawn.type = PieceType::PAWN;
        whitePawn.color = Color::WHITE;
        whitePawn.type = PieceType::PAWN;

        this->placePiece(whitePiece, sq1);
        this->placePiece(whitePawn, sq2);
        this->placePiece(blackPawn, sq3);
        this->placePiece(blackPiece, sq4);
    }
    

    return;
}

void Board::printBoard() const {
    for (size_t rank = 8; rank >= 1; rank--)
    {
        std::cout << rank << "| ";
        for (size_t j = 0; j < 8; j++)
        {
            char file = files[j];
            SquareIndex squareIndex = getSquareIndex(file, rank);
            Piece piece = retrievePiece(squareIndex);
            char p = this->pieceToChar(piece);
            if (piece.color == Color::BLACK) {
                char text = std::tolower(p);
                std::cout << text << " ";
            } else {
                std::cout << p << " ";
            }
        }
        std::cout << "\n";

    }
    std::cout << "  ---------------\n";
    std::cout << "  a b c d e f g h\n";
}

char Board::pieceToChar(Piece piece) const {
    switch (piece.type)
        {
        case PieceType::BISHOP:
            return 'B';
        case PieceType::PAWN:
            return 'P';
        case PieceType::KNIGHT:
            return 'N';
        case PieceType::QUEEN:
            return 'Q';
        case PieceType::KING:
            return 'K';
        case PieceType::ROOK:
            return 'R';
        default:
            return '.';
        }
}
