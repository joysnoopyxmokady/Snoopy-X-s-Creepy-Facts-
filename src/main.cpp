#include "ludo/game.hpp"

#include <iostream>
#include <memory>
#include <string>

int main(int argc, char** argv) {
    int playerCount = 2;
    unsigned int seed = std::random_device{}();

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--players" && i + 1 < argc) {
            playerCount = std::stoi(argv[++i]);
        } else if (arg == "--seed" && i + 1 < argc) {
            seed = static_cast<unsigned int>(std::stoul(argv[++i]));
        }
    }

    if (playerCount < 2 || playerCount > 4) {
        std::cerr << "--players must be between 2 and 4\n";
        return 1;
    }

    ludo::GameRules rules;
    ludo::Game game(rules, seed);

    for (int i = 0; i < playerCount; ++i) {
        std::cout << "Configure player " << i << " (h=human, a=ai): ";
        std::string type;
        std::getline(std::cin, type);
        if (!type.empty() && (type[0] == 'a' || type[0] == 'A')) {
            game.addPlayer(std::make_unique<ludo::AIPlayer>(i, "AI-" + std::to_string(i)));
        } else {
            std::cout << "Name for player " << i << ": ";
            std::string name;
            std::getline(std::cin, name);
            if (name.empty()) {
                name = "Player-" + std::to_string(i);
            }
            game.addPlayer(std::make_unique<ludo::HumanPlayer>(i, name));
        }
    }

    game.run();
    return 0;
}
