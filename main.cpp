#include "include/core/square.hpp"
#include "include/core/board.hpp"
#include "include/core/position.hpp"
#include "include/movegen/move_generator.hpp"

int main(int argc, char const *argv[])
{
    // SquareIndex squareIndex;
    // squareIndex.square = 0;
    // std::string chessNotation = "21";
    // auto t = getSquareIndex('a', 10);
    // auto res = convertChessNotation(chessNotation);
    // printf("%u\n", t.square);
    // if (res.has_value()) {
    //     printf("%u\n", res.value().square);
    // } else {
    //     printf("input is not a valid chess notation\n");
    // }
    // Board board;
    // board.setupInitialBoard();
    // board.printBoard();
    Position position;
    std::cout << static_cast<int>(position.getEnPassantSquare().square) << "\n";
    position.reset();
    position.getBoard().printBoard();
    MoveGenerator moveGenerator;
    std::vector<Move> moves = MoveGenerator::generatePseudoLegalMoves(position);
    std::cout << "size of the generated moves' vector: "<<moves.size() << "\n"; 
    return 0;
}
