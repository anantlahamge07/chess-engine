#include <string>
#include <iostream>
#include "include/core/position.hpp"
#include "include/search/negamax.hpp"
#include "include/uci/uci_helpers.hpp"
#include <sstream>
#include <optional>


int main(void)
{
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
            std::string param;
            SearchInfo searchInfo;
            int wtime, btime, winc, binc;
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
            // TODO: remove the hardcoded depth
            std::optional<Move> bestMove = negamax::bestMove(position, 4, searchInfo);
            if (!bestMove.has_value()){ 
                std::cout << "bestmove 0000" << std::endl;
                continue;
            }
            std::cout << "bestmove " << uciHelpers::moveToString(bestMove.value()) << std::endl;
        }
        
    }
    return 0;
}