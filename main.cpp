#include <string>
#include <iostream>
#include "include/core/position.hpp"
#include "include/uci/uci_helpers.hpp"


int main(int argc, char const *argv[])
{
    Position position;

    std::string input;
    while (true)
    {
        std::getline(std::cin,  input); // read the GUI's output
        std::istringstream iss(input);
        std::string cmd;
        if (!(iss >> cmd)) { // read the command (first word)
            break; // empty string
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
                position.makeMove(move.value()); // play the move
            }
            
        }else if (cmd == "go"){
            std::string param;
            int wtime, btime, winc, binc = 0;
            while(iss >> param) { // read until the end
                if (param == "wtime") iss >> wtime;
                if (param == "btim") iss >> btime;
                if (param == "winc") iss >> winc;
                if (param == "binc") iss >> binc;
            }
            int timePerMove = ;
        }
        
    }
    return 0;
}