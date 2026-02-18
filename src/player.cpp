#include "ludo/player.hpp"

#include <iostream>
#include <limits>
#include <stdexcept>

namespace ludo {

Player::Player(int id, std::string name, bool isAI) : id_(id), name_(std::move(name)), isAI_(isAI) {}

int Player::id() const { return id_; }
const std::string& Player::name() const { return name_; }
bool Player::isAIPlayer() const { return isAI_; }

HumanPlayer::HumanPlayer(int id, std::string name) : Player(id, std::move(name), false) {}

Move HumanPlayer::chooseMove(const GameState&, const std::vector<Move>& legalMoves, int dice) {
    std::cout << "Rolled " << dice << ". Legal moves:\n";
    for (std::size_t i = 0; i < legalMoves.size(); ++i) {
        const auto& move = legalMoves[i];
        std::cout << "  [" << i << "] token " << move.tokenId << " -> ";
        if (move.toState == TokenState::OnTrack) {
            std::cout << "track " << move.toTrackIndex;
        } else if (move.toState == TokenState::InHome) {
            std::cout << "home " << move.toHomeIndex;
        } else {
            std::cout << "finished";
        }
        if (move.capturedCount > 0) {
            std::cout << " (captures " << move.capturedCount << ")";
        }
        std::cout << '\n';
    }

    while (true) {
        std::cout << "Choose move index (or q to quit): ";
        std::string input;
        std::getline(std::cin, input);
        if (input == "q" || input == "quit") {
            throw std::runtime_error("quit requested");
        }
        try {
            const std::size_t choice = static_cast<std::size_t>(std::stoul(input));
            if (choice < legalMoves.size()) {
                return legalMoves[choice];
            }
        } catch (...) {
        }
        std::cout << "Invalid choice. Try again.\n";
    }
}

AIPlayer::AIPlayer(int id, std::string name) : Player(id, std::move(name), true) {}

int AIPlayer::scoreMove(const Move& move, int dice) const {
    int score = 0;
    score += move.capturedCount * 1'000;
    if (move.reachesFinish) {
        score += 700;
    }
    if (move.toState == TokenState::InHome) {
        score += 400 + move.toHomeIndex * 20;
    }
    if (dice == 6 && move.entersFromNest) {
        score += 250;
    }
    if (move.toState == TokenState::OnTrack) {
        score += move.toTrackIndex;
    }
    return score;
}

Move AIPlayer::chooseMove(const GameState&, const std::vector<Move>& legalMoves, int dice) {
    if (legalMoves.empty()) {
        throw std::runtime_error("AI requested move with no legal moves");
    }

    const Move* best = &legalMoves.front();
    int bestScore = scoreMove(*best, dice);
    for (const auto& move : legalMoves) {
        const int score = scoreMove(move, dice);
        if (score > bestScore) {
            bestScore = score;
            best = &move;
        }
    }
    return *best;
}

}  // namespace ludo
