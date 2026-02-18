#pragma once

#include "ludo/dice.hpp"
#include "ludo/player.hpp"
#include "ludo/types.hpp"

#include <array>
#include <memory>
#include <optional>
#include <vector>

namespace ludo {

class Game {
public:
    explicit Game(const GameRules& rules = GameRules{}, std::mt19937::result_type rngSeed = std::random_device{}());

    void addPlayer(std::unique_ptr<Player> player);
    void run();

    int rollDice();
    std::vector<Move> legalMovesForPlayer(int playerId, int dice) const;
    bool applyMove(const Move& move);
    bool hasWinner() const;
    std::optional<int> winnerId() const;
    GameState snapshot() const;
    int currentPlayerId() const;
    void advanceToNextPlayer();
    bool playerHasAllFinished(int playerId) const;
        void setTokenStateForTesting(int playerId, int tokenId, TokenState state, int trackIndex = -1, int homeIndex = -1);

    void displayBoard() const;

private:
    struct PlayerState {
        std::array<Token, kTokensPerPlayer> tokens;
    };

    struct Candidate {
        TokenState targetState{TokenState::InNest};
        int targetTrack{-1};
        int targetHome{-1};
        bool reachesFinish{false};
    };

    Candidate computeDestination(int playerId, const Token& token, int dice) const;
    bool isTrackSquareBlockedForEntry(int playerId, int trackIndex) const;
    int countOpponentsAtTrackSquare(int playerId, int trackIndex) const;
    int captureAtTrackSquare(int playerId, int trackIndex);

    GameRules rules_;
    Dice dice_;
    std::vector<std::unique_ptr<Player>> players_;
    std::vector<PlayerState> states_;
    int currentPlayer_{0};
    std::optional<int> winner_;
};

}  // namespace ludo
