// ============================================================================
//  isSquareAttacked tests
//
//  isSquareAttacked(square, color): could a piece of `color` capture on
//  `square`? So `color` is the ATTACKING side.
//
//  Every test asks this for all 64 squares and compares the result with the
//  full list of attacked squares. That finds missing attacks and wrong ones.
//    missing: should be attacked, but the function returned false
//    extra:   should not be attacked, but the function returned true
//
//  The answer must not depend on whose turn it is, so every test runs with
//  white to move and with black to move.
//
//  The expected lists were generated with the python-chess library.
// ============================================================================

#include "test_helpers.hpp"

#include <sstream>

namespace {

// placement: only the first part of a FEN. expected: "d2 f2 c3 ..."
void checkAttacks(const std::string& name, const std::string& placement,
                  Color attacker, const std::string& expected) {
    runIsolated(name, [&]() -> bool {
        bool shouldBeAttacked[64] = {};
        std::istringstream list(expected);
        for (std::string square; list >> square;) shouldBeAttacked[sq(square).square] = true;

        for (const std::string side : { "w", "b" }) {
            Position position;
            if (!position.fen(placement + " " + side + " - - 0 1")) {
                std::cout << "[FAIL] " << name << "\n       fen() rejected the test position\n";
                return false;
            }
            std::string missing, extra;
            for (uint8_t i = 0; i < 64; i++) {
                SquareIndex square{i};
                bool actual = position.isSquareAttacked(square, attacker);
                if (shouldBeAttacked[i] && !actual) missing += " " + squareToString(square);
                if (!shouldBeAttacked[i] && actual) extra += " " + squareToString(square);
            }
            if (!missing.empty() || !extra.empty()) {
                std::cout << "[FAIL] " << name << "\n"
                          << "       attacks by " << (attacker == Color::WHITE ? "white" : "black")
                          << ", " << (side == "w" ? "white" : "black") << " to move\n"
                          << "       missing:" << missing << "\n"
                          << "       extra:  " << extra << "\n";
                position.getBoard().printBoard();
                return false;
            }
        }
        std::cout << "[PASS] " << name << "\n";
        return true;
    });
}

// Knights
void testKnightAttacks() {
    checkAttacks("attack knight: white on e4",
                 "8/8/8/8/4N3/8/8/8", Color::WHITE,
                 "d2 f2 c3 g3 c5 g5 d6 f6");

    checkAttacks("attack knight: black on e4",
                 "8/8/8/8/4n3/8/8/8", Color::BLACK,
                 "d2 f2 c3 g3 c5 g5 d6 f6");

    checkAttacks("attack knight: a1 corner, no wrap",
                 "8/8/8/8/8/8/8/N7", Color::WHITE,
                 "c2 b3");

    checkAttacks("attack knight: h8 corner, no wrap",
                 "7n/8/8/8/8/8/8/8", Color::BLACK,
                 "g6 f7");

    checkAttacks("attack knight: h4 edge, no wrap",
                 "8/8/8/8/7N/8/8/8", Color::WHITE,
                 "g2 f3 f5 g6");

    checkAttacks("attack knight: jumps over pieces",
                 "8/8/8/3ppp2/3pNp2/3ppp2/8/8", Color::WHITE,
                 "d2 f2 c3 g3 c5 g5 d6 f6");
}

// Kings
void testKingAttacks() {
    checkAttacks("attack king: white on e4",
                 "8/8/8/8/4K3/8/8/8", Color::WHITE,
                 "d3 e3 f3 d4 f4 d5 e5 f5");

    checkAttacks("attack king: black on h8 corner, no wrap",
                 "7k/8/8/8/8/8/8/8", Color::BLACK,
                 "g7 h7 g8");

    checkAttacks("attack king: white on a4 edge, no wrap",
                 "8/8/8/8/K7/8/8/8", Color::WHITE,
                 "a3 b3 b4 a5 b5");
}

// Pawns: only the two diagonals in front, never the square straight ahead
void testPawnAttacks() {
    checkAttacks("attack pawn: white on e4 attacks upwards",
                 "8/8/8/8/4P3/8/8/8", Color::WHITE,
                 "d5 f5");

    checkAttacks("attack pawn: black on e4 attacks downwards",
                 "8/8/8/8/4p3/8/8/8", Color::BLACK,
                 "d3 f3");

    checkAttacks("attack pawn: white on a4, no wrap",
                 "8/8/8/8/P7/8/8/8", Color::WHITE,
                 "b5");

    checkAttacks("attack pawn: white on h4, no wrap",
                 "8/8/8/8/7P/8/8/8", Color::WHITE,
                 "g5");

    checkAttacks("attack pawn: black on a5, no wrap",
                 "8/8/8/p7/8/8/8/8", Color::BLACK,
                 "b4");

    checkAttacks("attack pawn: black on h5, no wrap",
                 "8/8/8/7p/8/8/8/8", Color::BLACK,
                 "g4");

    checkAttacks("attack pawn: white on e2, double push is no attack",
                 "8/8/8/8/8/8/4P3/8", Color::WHITE,
                 "d3 f3");

    checkAttacks("attack pawn: white on d7 attacks the last rank",
                 "8/3P4/8/8/8/8/8/8", Color::WHITE,
                 "c8 e8");

    checkAttacks("attack pawn: black on d2 attacks the first rank",
                 "8/8/8/8/8/8/3p4/8", Color::BLACK,
                 "c1 e1");
}

// Sliders: the first piece on a line is attacked, everything behind it is not
void testSliderAttacks() {
    checkAttacks("attack rook: white on d4, open board",
                 "8/8/8/8/3R4/8/8/8", Color::WHITE,
                 "d1 d2 d3 a4 b4 c4 e4 f4 g4 h4 d5 d6 d7 d8");

    checkAttacks("attack rook: black on a8 corner",
                 "r7/8/8/8/8/8/8/8", Color::BLACK,
                 "a1 a2 a3 a4 a5 a6 a7 b8 c8 d8 e8 f8 g8 h8");

    checkAttacks("attack rook: blocked by enemy pieces",
                 "8/8/3p4/8/1p1R1p2/8/3p4/8", Color::WHITE,
                 "d2 d3 b4 c4 e4 f4 d5 d6");

    checkAttacks("attack bishop: white on d4, open board",
                 "8/8/8/8/3B4/8/8/8", Color::WHITE,
                 "a1 g1 b2 f2 c3 e3 c5 e5 b6 f6 a7 g7 h8");

    checkAttacks("attack bishop: black on h1 corner",
                 "8/8/8/8/8/8/8/7b", Color::BLACK,
                 "g2 f3 e4 d5 c6 b7 a8");

    checkAttacks("attack bishop: blocked by enemy pieces",
                 "8/8/1n3n2/8/3B4/8/1n3n2/8", Color::WHITE,
                 "b2 f2 c3 e3 c5 e5 b6 f6");

    checkAttacks("attack queen: white on d4, open board",
                 "8/8/8/8/3Q4/8/8/8", Color::WHITE,
                 "a1 d1 g1 b2 d2 f2 c3 d3 e3 a4 b4 c4 e4 f4 g4 h4 c5 d5 e5 b6 d6 f6 a7 d7 "
                 "g7 d8 h8");

    checkAttacks("attack queen: black, blocked by enemy pieces",
                 "8/8/1N1N1N2/8/1N1q1N2/8/1N1N1N2/8", Color::BLACK,
                 "b2 d2 f2 c3 d3 e3 b4 c4 e4 f4 c5 d5 e5 b6 d6 f6");
}

// Colours: own pieces are protected (= attacked), the other side's pieces don't count
void testColorsAttacks() {
    checkAttacks("attack own piece: rook protects the knight on d6, not d7",
                 "8/8/3N4/8/8/8/8/3R4", Color::WHITE,
                 "a1 b1 c1 e1 f1 g1 h1 d2 d3 c4 d4 e4 b5 d5 f5 d6 b7 f7 c8 e8");

    checkAttacks("attack colours: only white's attacks",
                 "8/8/2n5/8/8/5N2/8/8", Color::WHITE,
                 "e1 g1 d2 h2 d4 h4 e5 g5");

    checkAttacks("attack colours: only black's attacks",
                 "8/8/2n5/8/8/5N2/8/8", Color::BLACK,
                 "b4 d4 a5 e5 a7 e7 b8 d8");

    checkAttacks("attack colours: black has no pieces",
                 "8/8/8/8/3Q4/8/8/8", Color::BLACK,
                 "");
}

// Full positions
void testFullAttacks() {
    checkAttacks("attack start position: white",
                 "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR", Color::WHITE,
                 "b1 c1 d1 e1 f1 g1 a2 b2 c2 d2 e2 f2 g2 h2 a3 b3 c3 d3 e3 f3 g3 h3");

    checkAttacks("attack start position: black",
                 "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR", Color::BLACK,
                 "a6 b6 c6 d6 e6 f6 g6 h6 a7 b7 c7 d7 e7 f7 g7 h7 b8 c8 d8 e8 f8 g8");

    checkAttacks("attack Kiwipete: white",
                 "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R", Color::WHITE,
                 "b1 c1 d1 e1 f1 g1 a2 d2 e2 f2 g2 h2 a3 b3 c3 d3 e3 f3 g3 h3 a4 c4 e4 f4 "
                 "g4 b5 d5 f5 g5 h5 a6 c6 e6 f6 g6 h6 d7 f7");

    checkAttacks("attack Kiwipete: black",
                 "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R", Color::BLACK,
                 "e2 g2 a3 c3 d3 h3 a4 b4 c4 e4 g4 h4 b5 c5 d5 f5 h5 b6 c6 d6 e6 f6 g6 h6 "
                 "a7 b7 d7 e7 f7 h7 a8 b8 c8 d8 e8 f8 g8 h8");

    checkAttacks("attack endgame: white",
                 "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8", Color::WHITE,
                 "b1 b2 b3 d3 f3 h3 a4 b4 c4 d4 e4 f4 b5 a6 b6 c6");

    checkAttacks("attack endgame: black",
                 "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8", Color::BLACK,
                 "e3 g3 h3 g4 h4 b5 c5 d5 e5 f5 g5 h5 b6 d6 h6 h7 h8");
}

} // namespace

void runAttackTests() {
    testKnightAttacks();
    testKingAttacks();
    testPawnAttacks();
    testSliderAttacks();
    testColorsAttacks();
    testFullAttacks();
}