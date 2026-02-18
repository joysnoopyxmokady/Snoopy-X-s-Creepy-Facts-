#pragma once

#include "ludo/types.hpp"

#include <string>
#include <vector>

namespace ludo {

class Player {
public:
    Player(int id, std::string name, bool isAI);
    virtual ~Player() = default;

    virtual Move chooseMove(const GameState& state, const std::vector<Move>& legalMoves, int dice) = 0;

    int id() const;
    const std::string& name() const;
    bool isAIPlayer() const;

private:
    int id_;
    std::string name_;
    bool isAI_;
};

class HumanPlayer : public Player {
public:
    HumanPlayer(int id, std::string name);
    Move chooseMove(const GameState& state, const std::vector<Move>& legalMoves, int dice) override;
};

class AIPlayer : public Player {
public:
    AIPlayer(int id, std::string name);
    Move chooseMove(const GameState& state, const std::vector<Move>& legalMoves, int dice) override;

private:
    int scoreMove(const Move& move, int dice) const;
};

}  // namespace ludo
