#include "../../include/core/position.hpp"
#include "../../include/core/board.hpp"



Position::Position() {
    this->reset();
}

const Board& Position::getBoard() const {
    return this->board;
}

SquareIndex Position::getEnPassantSquare() const {
    return this->enPassantSquare;
}


Color Position::getSideToMove() const {
    return this->sideToMove;
}


uint8_t Position::getHalfMoveCount() const {
    return this->halfMoveCount;
}

uint32_t Position::getFullMoveCount() const {
    return this->fullMoveCount;
}

bool Position::getInitialPosition() const {
    return this->initialPosition;
}

// all the setters
void Position::setSideToMove(Color sideToMove) {
    this->sideToMove = sideToMove;
}

void Position::setEnPassantSquare(SquareIndex enPassentSquare) {
    this->enPassantSquare = enPassentSquare;
}

void Position::setHalfMoveCount(uint8_t halfMovecount) {
    this->halfMoveCount = halfMovecount;

}

void Position::setFullMoveCount(uint32_t fullMovecount) {
    this->fullMoveCount = fullMovecount;
}

bool Position::isSquareOccupied(SquareIndex squareIndex) {
    return this->board.is_occupied(squareIndex);
}

void Position::reset() {
    this->initialPosition = true;
    this->castlingRights = 0x0F;
    this->enPassantSquare = NO_SQUARE;
    this->fullMoveCount = 1;
    this->halfMoveCount = 0;
    this->sideToMove = Color::WHITE;
    this->board.setupInitialBoard();
}
void Position::clearBoard() {
    this->board.clearBoard();
}
void Position::placePiece(Piece piece, SquareIndex square) {
    this->board.placePiece(piece, square);
}
// valid char for a chess piece
bool Position::isValidChar(const char c) { 
    switch (c)
    {
    case 'b':
        return true;
    case 'r':
        return true;
    case 'n':
        return true;
    case 'q':
        return true;
    case 'k':
        return true;
    case 'p':
        return true;
    case 'B':
        return true;
    case 'R':
        return true;
    case 'N':
        return true;
    case 'Q':
        return true;
    case 'K':
        return true;
    case 'P':
        return true;
        
    default:
        return false;
    }
}
PieceType Position::charToPiece(const char c) {
    switch (c)
    {
    case 'b':
        return PieceType::BISHOP;
    case 'r':
        return PieceType::ROOK;
    case 'n':
        return PieceType::KNIGHT;
    case 'q':
        return PieceType::QUEEN;
    case 'k':
        return PieceType::KING;
    case 'p':
        return PieceType::PAWN;
    case 'B':
        return PieceType::BISHOP;
    case 'R':
        return PieceType::ROOK;
    case 'N':
        return PieceType::KNIGHT;
    case 'Q':
        return PieceType::QUEEN;
    case 'K':
        return PieceType::KING;
    case 'P':
        return PieceType::PAWN;
        
    default:
        return PieceType::NONE;
    }
}
bool Position::fen(const std::string& position) {
    Board board = this->board; // copy of the current board to save everything on 
    // first  splitting the string into 6 parts
    std::stringstream ss(position);
    std::string pos;
    std::string sideToMove;
    std::string castlingRights;
    std::string enPassant;
    int fullMoveCount;
    int halfMoveCount;
    if (ss >> pos >> sideToMove >> castlingRights >> enPassant >> halfMoveCount >> fullMoveCount) {
        // for debugging
        std::cout << pos << "\n";
        std::cout << sideToMove << "\n";
        std::cout << castlingRights << "\n";
        std::cout << enPassant << "\n";
        std::cout << fullMoveCount << "\n";
        std::cout << halfMoveCount << "\n";
        // 4k3/8/8/8/4P3/8/8/4K3 b - e3 0 1
        // rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1
        int i = 0;
        // parsing the first part of the whole FEN string
        uint8_t rank = 8, file = 0;
        while (i < pos.length()) {
            char c = pos[i]; // reading each character from the first part of the whole fen string
            if (c == '/') { // moving to the next rank
                if (file != 7) {
                    return false;
                }
                file = 0;
                rank--;
                i++;
                continue;
            }
            if (std::isdigit(static_cast<int>(c))) {
                if (c < '1' || c > '8') { // invalid file
                    return false;
                }
                // going further in the file
                file += c - '0';
                if (file >= 8) { // 9 squares in a rank
                    return false;
                }
            } else {
                if (!isValidChar(c)) return false; // invalid character for a chess piece
                Piece piece;
                SquareIndex squareIndex;
                uint8_t fileIndex = file % 8;
                squareIndex = getSquareIndex(files[fileIndex], rank);
                if (c >= 'B' && c <= 'R') { // white piece
                    piece.color = Color::WHITE;
                } else {
                    piece.color = Color::BLACK;
                }
                piece.type = charToPiece(c);
                if (piece.type == PieceType::NONE) return false; // invalid piece type
                // TODO:: place the piece on the copy of the board
                
                file++;
                
            }
            i++;
        }
        Color s;
        if(sideToMove == "w") {
            s = Color::WHITE;
        } else if (sideToMove == "b") {
            s = Color::BLACK;
        } else {
            return false;
        }
        uint8_t cR = 0x0F;
        SquareIndex ePS;
        enPassantSquare = (enPassant == "-") ? NO_SQUARE : convertChessNotation(enPassant).value();
        // this is important for the 50-move rule
        uint8_t hM = halfMoveCount;
        uint8_t fM = fullMoveCount;
        return true;
    } else {
        return false;
    }




}
