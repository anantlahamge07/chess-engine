#include "../../include/core/position.hpp"
#include "../../include/eval/nnue.hpp"
#include "../../include/core/board.hpp"
#include "../../include/core/zobrist.hpp"
#include "../../include/movegen/move_generator.hpp"



Position::Position() {
    this->reset();
}

const std::vector<uint64_t>& Position::getHashHistory() const {
    return this->hashHistory;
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
uint8_t Position::getCastlingRights() const {
    return this->castlingRights;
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
    this->castlingRights = 0x0F; // represents KQkq
    this->enPassantSquare = NO_SQUARE;
    this->fullMoveCount = 1;
    this->halfMoveCount = 0;
    this->sideToMove = Color::WHITE;
    this->board.setupInitialBoard();
    this->hash = this->computeHash();
    this->hashHistory.clear();
    this->hashHistory.push_back(this->hash); // push the hash of the starting position
}
void Position::clearBoard() {
    this->enPassantSquare = NO_SQUARE;
    this->castlingRights = 0x00;
    this->board.clearBoard();
    this->hash = this->computeHash();
}
void Position::placePiece(Piece piece, SquareIndex square) {
    this->board.placePiece(piece, square);
}
uint64_t Position::computeHash() {
    uint64_t hash = 0;
    for (size_t i = 0; i < 64; i++)
    {
        SquareIndex sq;
        sq.square = i;
        if (this->enPassantSquare.square == sq.square) {
            hash ^= Zobrist::enPassantTT[(sq.square % 8)]; // XOR only the file number
        }
        Piece piece = this->board.retrievePiece(sq);
        if (this->board.is_occupied(sq)) {
            hash ^= Zobrist::pieceTT[static_cast<int>(piece.color)][static_cast<int>(piece.type) - 1][sq.square];
        }
    }
    if (this->sideToMove == Color::BLACK) {
        hash ^= Zobrist::colorTT;
    }
    hash ^= Zobrist::castleTT[this->castlingRights]; // XOR the castling number
    return hash;
}

uint64_t Position::getHash() const {
    return this->hash;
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
    Board tempBoard;
    tempBoard.clearBoard();
    // first  splitting the string into 6 parts
    std::stringstream ss(position);
    std::string pos;
    std::string sTM;
    std::string cR;
    std::string enPassant;
    int fMC;
    int hMC;
    if (ss >> pos >> sTM >> cR >> enPassant >> hMC >> fMC) {
        // 4k3/8/8/8/4P3/8/8/4K3 b - e3 0 1
        // rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1
        int i = 0;
        // parsing the first part of the whole FEN string
        uint8_t rank = 8, file = 0;
        while (i < pos.length()) {
            char c = pos[i]; // reading each character from the first part of the whole fen string
            if (c == '/') { // moving to the next rank
                if (file != 8) { // file has to be the last index when we are moving to a new rank
                    return false;
                }
                file = 0;
                rank--;
                if (rank < 1) return false; // rank cannot be less than 1
                i++;
                continue;
            }
            if (std::isdigit(static_cast<int>(c))) {
                if (c < '1' || c > '8') { // invalid file
                    return false;
                }
                // going further in the file
                file += c - '0';
                if (file > 8) { // 9 squares in a rank
                    return false;
                }
            } else {
                if (!isValidChar(c)) return false; // invalid character for a chess piece
                Piece piece;
                SquareIndex squareIndex;
                if (file >= 8) { // the rank is full
                    return false;
                }
                squareIndex = getSquareIndex(files[file], rank);
                if (c >= 'B' && c <= 'R') { // white piece
                    piece.color = Color::WHITE;
                } else {
                    piece.color = Color::BLACK;
                }
                piece.type = charToPiece(c);
                if (piece.type == PieceType::NONE) return false; // invalid piece type
                // place the piece on the copy of the board
                tempBoard.placePiece(piece, squareIndex);
                file++;
                
            }
            i++;
        }
        if (rank != 1 || file != 8) return false; // all of the files and ranks should be parsed
        // the castlingRights parser
        uint8_t castlingR = 0x00;
        if (!(cR == "-")) {
            for (size_t i = 0; i < cR.length(); i++)
            {
                char c = cR[i];
                switch (c)
                {
                case 'K':
                    castlingR = castlingR | static_cast<uint8_t>((CastlingRights::WHITE_KINGSIDE));
                    break;
                case 'Q':
                    castlingR = castlingR | static_cast<uint8_t>((CastlingRights::WHITE_QUEENSIDE));
                    break;
                case 'k':
                    castlingR = castlingR | static_cast<uint8_t>((CastlingRights::BLACK_KINGSIDE));
                    break;
                case 'q':
                    castlingR = castlingR | static_cast<uint8_t>((CastlingRights::BLACK_QUEENSIDE));
                    break;
                default:
                    return false; // invalid character
                }
            }
            
        }
        // the sideToMove parser
        Color s;
        if(sTM == "w") {
            s = Color::WHITE;
        } else if (sTM == "b") {
            s = Color::BLACK;
        } else {
            return false;
        }
        SquareIndex ePS;
        if (enPassant == "-") {
            ePS = NO_SQUARE;
        } else {
            std::optional<SquareIndex> v = convertChessNotation(enPassant);
            if (v.has_value()) {
                ePS = v.value();
            } else {
                return false;
            }
        }
        this->board = tempBoard;
        this->enPassantSquare = ePS;
        this->fullMoveCount = fMC;
        this->halfMoveCount = hMC;
        this->sideToMove = s;
        this->initialPosition = false;
        this->castlingRights = castlingR;
        this->hash = this->computeHash();
        this->hashHistory.clear(); // clear the has history
        this->hashHistory.push_back(this->hash); // push the hash of the starting position
    
        return true;
    } else {
        return false;
    }

}
void Position::removeRights(SquareIndex squareIndex) {
    switch (squareIndex.square)
    {
    case 0:
        this->castlingRights &= ~(static_cast<uint8_t> (CastlingRights::WHITE_QUEENSIDE)); // flipping the bits of the flag and then doing bitwise and with the current castling rights
        break;
    case 4:
        this->castlingRights &= ~(static_cast<uint8_t> (CastlingRights::WHITE_KINGSIDE)); // for K
        this->castlingRights &= ~(static_cast<uint8_t> (CastlingRights::WHITE_QUEENSIDE)); // for Q
        break;
    case 7:
        this->castlingRights &= ~(static_cast<uint8_t> (CastlingRights::WHITE_KINGSIDE)); // for K
        break;
    case 56:
        this->castlingRights &= ~(static_cast<uint8_t> (CastlingRights::BLACK_QUEENSIDE)); // for q
        break;
        case 60:
        this->castlingRights &= ~(static_cast<uint8_t> (CastlingRights::BLACK_KINGSIDE)); // for k
        this->castlingRights &= ~(static_cast<uint8_t> (CastlingRights::BLACK_QUEENSIDE)); // for q
        break;
    case 63:    
        this->castlingRights &= ~(static_cast<uint8_t> (CastlingRights::BLACK_KINGSIDE)); // for k
        break;
    default:
        break;
    }
}
std::optional<UndoInfo> Position::makeMove(Move move) {

    UndoInfo undoInfo;
    Piece piece = this->board.retrievePiece(move.from);
    Piece capturedPiece = this->board.retrievePiece(move.to); // the piece to be captured
    SquareIndex besidePawn;
    if (move.moveFlags == MoveFlags::EN_PASSANT) { // if en passant
        if (this->sideToMove == Color::WHITE) {
            besidePawn.square = move.to.square - 8;
        } else {
            besidePawn.square = move.to.square + 8;
        }
        capturedPiece = this->board.retrievePiece(besidePawn); // the pawn on the side of it
    }
    // storing all the old value
    undoInfo.piece = capturedPiece;
    undoInfo.castlingRights = this->castlingRights;
    undoInfo.enPassantSquare = this->enPassantSquare;
    undoInfo.halfMoveCount = this->halfMoveCount;
    undoInfo.hash = this->hash;
    
    bool isFriendPiece = capturedPiece.color == this->getSideToMove();
    if (this->board.is_occupied(move.to) && isFriendPiece) { // we cannot make move, if there's a friendly piece on the destination
        return std::nullopt;
    }
    if (capturedPiece.type != PieceType::NONE) {
        if (move.moveFlags == MoveFlags::EN_PASSANT) {
            this->hash ^= Zobrist::pieceTT[static_cast<int>(capturedPiece.color)][static_cast<int>(capturedPiece.type) - 1][besidePawn.square];
        } else {
            this->hash ^= Zobrist::pieceTT[static_cast<int>(capturedPiece.color)][static_cast<int>(capturedPiece.type) - 1][move.to.square];
        }
    }
    
    this->board.removePiece(move.from); // removing the piece from the previous position
    MoveFlags moveFlag = move.moveFlags;
    this->hash ^= Zobrist::pieceTT[static_cast<int>(this->sideToMove)][static_cast<int>(piece.type) - 1][move.from.square];
    if (this->enPassantSquare.square != NO_SQUARE.square) {
        this->hash ^= Zobrist::enPassantTT[this->enPassantSquare.square % 8];
    }
    this->enPassantSquare = NO_SQUARE;
    uint8_t square = move.to.square;
    SquareIndex rookIndexFrom;
    SquareIndex rookIndexTo;
    switch (moveFlag)
    {
        case MoveFlags::CASTLE:
            this->board.placePiece(piece, move.to); // move the king to the destination
            // TODO:: create a helper for this
            switch (square)
            {
                case 6: // right white rook
                rookIndexFrom.square = square + 1; // rook from
                rookIndexTo.square = square - 1; // rook destination
                break;
                case 2: // left white rook
                rookIndexFrom.square = square - 2; // rook from
                rookIndexTo.square = square + 1; // rook destination
                break;
                case 62: // right black rook
                rookIndexFrom.square = square + 1; // rook from
                rookIndexTo.square = square - 1; // rook destination
                break;
                case 58: // left black rook
                rookIndexFrom.square = square - 2; // rook from
                rookIndexTo.square = square + 1; // rook destination
                    break;
                    default:
                    break;
            }
                // incremental updates for castle
                this->hash ^= Zobrist::pieceTT[static_cast<int>(piece.color)][static_cast<int>(PieceType::KING) - 1][move.to.square]; // the king
                this->hash ^= Zobrist::pieceTT[static_cast<int>(piece.color)][static_cast<int>(PieceType::ROOK) - 1][rookIndexFrom.square]; // the rook from
                this->hash ^= Zobrist::pieceTT[static_cast<int>(piece.color)][static_cast<int>(PieceType::ROOK) - 1][rookIndexTo.square]; // the rook to
                this->board.movePiece(rookIndexFrom, rookIndexTo); // move the rook 
                break;
            case MoveFlags::DOUBLE_PAWN_PUSH:
                this->hash ^= Zobrist::pieceTT[static_cast<int>(this->sideToMove)][static_cast<int>(PieceType::PAWN) - 1][move.to.square];
                this->board.placePiece(piece, move.to);
                if (this->sideToMove == Color::WHITE) {
                    this->enPassantSquare.square = move.from.square + 8; // for the white side
                } else {
                    this->enPassantSquare.square = move.from.square - 8; // for the black side
                }
                this->hash ^= Zobrist::enPassantTT[(move.from.square % 8)]; // XOR only the file
                break;
            
            case MoveFlags::EN_PASSANT:
                this->hash ^= Zobrist::pieceTT[static_cast<int>(this->sideToMove)][static_cast<int>(piece.type) - 1][move.to.square];
                this->board.placePiece(piece, move.to); // capture the piece
                this->board.removePiece(besidePawn); // also remove the pawn beside it
                break;
            case MoveFlags::PROMOTION:
        Piece promotion;
        promotion.color = this->sideToMove;
        promotion.type = move.promotion;
        this->hash ^= Zobrist::pieceTT[static_cast<int>(this->sideToMove)][static_cast<int>(promotion.type) - 1][move.to.square];
        this->board.placePiece(promotion, move.to); // promoting the pawn to the desired piece
        break;
        default: // normal move
        this->hash ^= Zobrist::pieceTT[static_cast<int>(this->sideToMove)][static_cast<int>(piece.type) - 1][move.to.square];
        this->board.placePiece(piece, move.to);
        break;
    }
    
    this->hash ^= Zobrist::castleTT[this->castlingRights]; // remove the old rights
    // removing the rights for from and to both
    this->removeRights(move.from);
    this->removeRights(move.to);
    this->hash ^= Zobrist::castleTT[this->castlingRights]; // add the new rights
    // updating the halfMoveCount
    if (piece.type == PieceType::PAWN || !(capturedPiece.type == EmptyPiece.type)) {
        this->halfMoveCount = 0;
    } else {
        this->halfMoveCount++;
    }
    // flipping the side to move
    if (this->sideToMove == Color::WHITE) {
        this->sideToMove = Color::BLACK;
    } else {
        this->fullMoveCount++; // incrementing fullMovecount if black played
        this->sideToMove = Color::WHITE;
    }
    this->hash ^= Zobrist::colorTT;
    this->hashHistory.push_back(this->hash); // put the current position's hash in the history
    std::optional<UndoInfo> res = undoInfo;
    return res;
}
void Position::undoMove(Move move, UndoInfo undoInfo) {
    this->hashHistory.pop_back(); // pop the hash of the new position
    this->hash = undoInfo.hash; // undo the hash
    // flipping the side to move first
    if (this->sideToMove == Color::WHITE) {
        this->sideToMove = Color::BLACK;
    } else {
        this->sideToMove = Color::WHITE;
    }
    if (this->sideToMove == Color::BLACK) {
        this->fullMoveCount--; // only if the move was made by the black side
    }
    // restoring the values
    this->castlingRights = undoInfo.castlingRights;
    this->enPassantSquare = undoInfo.enPassantSquare;
    this->halfMoveCount = undoInfo.halfMoveCount;
    
    // put the board back
    Piece piece = this->board.retrievePiece(move.to);
    this->board.removePiece(move.to); // removing it from the to position
    Piece capturedPiece = undoInfo.piece;
    MoveFlags moveFlag = move.moveFlags;
    SquareIndex besidePawn;
    SquareIndex rookIndexFrom;
    SquareIndex rookIndexTo;
    uint8_t square = move.to.square;
    if (move.moveFlags == MoveFlags::EN_PASSANT) { // if en passant
        if (this->sideToMove == Color::WHITE) {
            besidePawn.square = move.to.square - 8;
        } else {
            besidePawn.square = move.to.square + 8;
        }
    }
    switch (moveFlag)
    {
    case MoveFlags::PROMOTION:
        Piece pawn;
        pawn.color = this->sideToMove;
        pawn.type = PieceType::PAWN;
        this->board.placePiece(capturedPiece, move.to); // placing the captured piece back to the destination
        this->placePiece(pawn, move.from); // placing the pawn back to the from square
        break;
    case MoveFlags::CASTLE:
        this->board.placePiece(piece, move.from); // placing the main piece on it's previous position
        // TODO:: create a helper for this
        switch (square)
        {
        case 6: // right white rook
            rookIndexFrom.square = square + 1; // rook from
            rookIndexTo.square = square - 1; // rook destination
            break;
        case 2: // left white rook
            rookIndexFrom.square = square - 2; // rook from
            rookIndexTo.square = square + 1; // rook destination
            break;
        case 62: // right black rook
            rookIndexFrom.square = square + 1; // rook from
            rookIndexTo.square = square - 1; // rook destination
            break;
        case 58: // left black rook
            rookIndexFrom.square = square - 2; // rook from
            rookIndexTo.square = square + 1; // rook destination
            break;
        default:
            break;
        }
        this->board.movePiece(rookIndexTo, rookIndexFrom); // move the rook 
        break;
    case MoveFlags::EN_PASSANT:
        this->board.placePiece(piece, move.from); // placing the main piece on it's previous position
        this->board.placePiece(undoInfo.piece, besidePawn);
        break;
    default: // normal move    
        this->board.placePiece(capturedPiece, move.to); // placing the captured piece back to the destination
        this->board.placePiece(piece, move.from); // placing the main piece on it's previous position
        break;
    }
}

std::optional<UndoInfo> Position::makeNullMove(void) {
    std::optional<UndoInfo> result;
    UndoInfo undoInfo;

    // store what will change
    undoInfo.enPassantSquare = this->enPassantSquare; // the old enPassant square
    undoInfo.hash = this->getHash(); // the old hash
    
    if (this->enPassantSquare.square != NO_SQUARE.square) {
        this->hash ^= Zobrist::enPassantTT[this->enPassantSquare.square % 8]; // XOR the file if en passant square
        this->enPassantSquare = NO_SQUARE; // set it to NO_SQUARE
    }
     // flip the side to move
    if (this->sideToMove == Color::WHITE) {
        this->sideToMove = Color::BLACK;
    } else {
        this->sideToMove = Color::WHITE;
    }
    this->hash ^= Zobrist::colorTT; // XOR the side to move
    this->hashHistory.push_back(this->hash);
    result = undoInfo;
    return result;
}
void Position::undoNullMove(UndoInfo undoInfo) {
    this->hashHistory.pop_back(); // pop the hash
    this->hash = undoInfo.hash; // restore the hash

    // flip the side back
    if (this->sideToMove == Color::WHITE) {
        this->sideToMove = Color::BLACK;
    } else {
        this->sideToMove = Color::WHITE;
    }
    this->enPassantSquare = undoInfo.enPassantSquare; // restore the enPassant square
}
// helper for checkThreat
bool Position::checkThreatHelper(SquareIndex square, std::span<const Offset> offsets, PieceType type, Color color, bool sliding) const {
    for (const Offset offset: offsets)
    {
        
        uint8_t file = square.square % 8;
        uint8_t rank = getRank(square);
        int newFile = file;
        int newRank = rank;
        while (true)
        {
            newFile += offset.file;
            newRank += offset.rank;
            bool inBound = (newFile >= 0 && newFile <= 7) && (newRank >= 1 && newRank <= 8);
            if (!inBound) {
                break;
            }
            SquareIndex target = getSquareIndex(files[newFile], newRank); // enemy's predicted position
            Piece piece = this->board.retrievePiece(target);
            if (this->board.is_occupied(target)) {
                if (piece.type == type && piece.color == color) { // found a enemy's piece of the same type
                    return true;
                }
                break; // stopping sliding in this direction
            }
            if (!sliding) {
                break;
            }
            
        }
        
    }
    return false;
}

bool Position::isInCheck() {
    std::vector<std::optional<SquareIndex>> kingSquares = this->getBoard().getKingSquares(); // get the squares of the king
    Color sideToMove = this->getSideToMove();
    Color enemyColor = this->getSideToMove() == Color::WHITE ? Color::BLACK : Color::WHITE;
    for (std::optional<SquareIndex> square: kingSquares) {
        if (!square.has_value()) continue;
        Piece piece = this->getBoard().retrievePiece(square.value());
        if (piece.color == sideToMove) { // the side to move's king
            if (this->isSquareAttacked(square.value(), enemyColor)) { // side to move has lost
                return true;
            }
        }
    }
    return false;
}
// helper for isSquareAttacked
bool Position::checkThreat(SquareIndex square, PieceType pieceType, Color color) const {
    bool threat = false;
    switch (pieceType)
    {
    case PieceType::PAWN:
        if (color == Color::BLACK) {
            threat = this->checkThreatHelper(square, pawnOffsetsWhite, PieceType::PAWN, color, false);
        } else {
            threat = this->checkThreatHelper(square, pawnOffsetsBlack, PieceType::PAWN, color, false);
        }
        break;
    case PieceType::BISHOP:
        threat = this->checkThreatHelper(square, bishopDirections, PieceType::BISHOP, color, true);
        break;
    case PieceType::KING:
        threat = this->checkThreatHelper(square, kingOffsets, PieceType::KING, color, false);
        break;
    case PieceType::KNIGHT:
        threat = this->checkThreatHelper(square, knightOffsets, PieceType::KNIGHT, color, false);
        break;
    case PieceType::QUEEN:
        threat = this->checkThreatHelper(square, queenDirections, PieceType::QUEEN, color, true);
        break;
    case PieceType::ROOK:
        threat = this->checkThreatHelper(square, rookDirections, PieceType::ROOK, color, true);
        break;
    default:
        break;
    }
    return threat;
}
// checks, whether the given square can be attacked by the opponenet
bool Position::isSquareAttacked(SquareIndex square, Color color) const {
    bool underThreat = false;
    underThreat = checkThreat(square, PieceType::BISHOP, color);
    if (underThreat) return true;
    underThreat = checkThreat(square, PieceType::PAWN, color);
    if (underThreat) return true;
    underThreat = checkThreat(square, PieceType::KING,   color);
    if (underThreat) return true;
    underThreat = checkThreat(square, PieceType::KNIGHT, color);
    if (underThreat) return true;
    underThreat = checkThreat(square, PieceType::QUEEN, color);
    if (underThreat) return true;
    underThreat = checkThreat(square, PieceType::ROOK, color);
    if (underThreat) return true;
    return underThreat;
}