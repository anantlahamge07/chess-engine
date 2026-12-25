#include <string>
#include <iostream>
#include "include/core/position.hpp"
#include "include/core/zobrist.hpp"
#include "include/search/negamax.hpp"
#include "include/eval/nnue.hpp"
#include "include/search/alphabeta.hpp"
#include "include/search/tt.hpp"
#include "include/uci/uci_helpers.hpp"
#include <sstream>
#include <optional>
#include <algorithm>


int main(void)
{

    NNUE nnue;
    if (!nnue.weightLoader(std::filesystem::path(NET_DIR) / "v13.bin")) {
        std::cerr << "The weights could not be loaded\n";
    }
    // initialise the TT tables
    Zobrist::init();
    tt.resize(64);
    AlphaBeta::computeLogValues(); // fillup the log values
    Position position;
    std::string input;
    while (true)
    {
        std::getline(std::cin,  input); // read the GUI's output
        std::istringstream iss(input);
        std::string cmd;
        if (!(iss >> cmd)) { // read the command (first word)
            continue; // empty string
        }

        if (cmd == "quit") break;
        else if (cmd == "uci") {
            std::cout << "id name Hercules 2.0" << "\n";
            std::cout << "id author Anant" << "\n";
            std::cout << "uciok" << std::endl;
        } else if (cmd == "isready") {
            std::cout << "readyok" << std::endl;
        } else if (cmd == "ucinewgame") {
            position.reset(); // reset the position
            tt.clear(); // clean the tt table
        } else if (cmd == "position") {
            std::string param;
            std::string skip;
            iss >> param;
            if (param == "startpos") {
                position.reset(); // reset the whole position state
                iss >> skip; // skip the "moves" word if available
            }
            while (iss >> param) // read the move
            {
                std::optional<Move> move = uciHelpers::stringToMove(position, param); // parse the move
                if (!move.has_value()) break;
                position.makeMove(move.value()); // play the move
            }
            
        }else if (cmd == "go"){
            tt.newSearch();
            std::string param;
            SearchInfo searchInfo;
            searchInfo.startTime = std::chrono::steady_clock::now();
            int64_t wtime, btime, winc, binc;
            wtime = 0;
            btime = 0;
            winc = 0;
            binc = 0;
            while(iss >> param) { // read until the end
                if (param == "wtime") iss >> wtime;
                if (param == "btime") iss >> btime;
                if (param == "winc") iss >> winc;
                if (param == "binc") iss >> binc;
            }
            int64_t softLimit;
            int64_t hardLimit;
            if (position.getSideToMove() == Color::WHITE) {
                softLimit = (wtime / 30) + (winc / 2) - MOVE_OVERHEAD;
                softLimit = std::min(softLimit, wtime - MOVE_OVERHEAD); // clamping it to wtime - MOVE_OVERHEAD
                softLimit = std::max(softLimit, static_cast<int64_t> (10)); // lower limit 10ms
            } else {
                softLimit = (btime / 30) + (binc / 2) - MOVE_OVERHEAD;
                softLimit = std::min(softLimit, btime - MOVE_OVERHEAD); // clamping it to btime - MOVE_OVERHEAD
                softLimit = std::max(softLimit, static_cast<int64_t> (10)); // lower limit 10ms

            }
            if (position.getSideToMove() == Color::WHITE) {
                hardLimit = std::min(softLimit * 3, (wtime/5) - MOVE_OVERHEAD);
            } else {
                hardLimit = std::min(softLimit * 3, (btime/5) - MOVE_OVERHEAD);
            }
            hardLimit = std::max(hardLimit, softLimit);
            searchInfo.timeBudget = hardLimit;
            int depth = 0;
            std::optional<Move> moveToPlay;
            while (depth++ <= 64)
            {
                std::optional<Move> bestMove = AlphaBeta::bestMove(position, depth, searchInfo, moveToPlay);
                if (!searchInfo.stopped) {
                    moveToPlay = bestMove;
                }
                int64_t timeConsumed = negamax::elapsedTime(searchInfo);
                if (timeConsumed >= softLimit) { // not enough time to start the next depth so stop
                    break;
                }
                if (searchInfo.stopped) { // stop if the flag is set
                    break;
                }
            }
            
            if (!moveToPlay.has_value()){
                std::cout << "bestmove 0000" << std::endl;
                continue;
            }
            std::cout << "bestmove " << uciHelpers::moveToString(moveToPlay.value()) << std::endl;
        }
        
    }
    return 0;
}