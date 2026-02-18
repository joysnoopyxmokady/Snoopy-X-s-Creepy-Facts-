#pragma once

#include <array>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

namespace ludo {

constexpr int kOuterTrackSize = 52;
constexpr int kHomeLength = 6;
constexpr int kTokensPerPlayer = 4;

enum class TokenState { InNest, OnTrack, InHome, Finished };

struct Token {
    int tokenId{};
    TokenState state{TokenState::InNest};
    int trackIndex{-1};
    int homeIndex{-1};
};

struct GameRules {
    bool allowStacking{true};
    bool captureEntireStack{true};
    bool extraTurnOnSix{true};
    bool extraTurnOnCapture{false};
    bool exactEntryToFinish{true};
    bool sixWithoutMovesGrantsExtraTurn{true};
    std::unordered_set<int> safeSquares{0, 8, 13, 21, 26, 34, 39, 47};
};

struct Move {
    int playerId{-1};
    int tokenId{-1};
    TokenState fromState{TokenState::InNest};
    int fromTrackIndex{-1};
    int fromHomeIndex{-1};
    TokenState toState{TokenState::InNest};
    int toTrackIndex{-1};
    int toHomeIndex{-1};
    int capturedCount{0};
    bool entersFromNest{false};
    bool reachesFinish{false};
};

struct PlayerSnapshot {
    int id{};
    std::string name;
    bool isAI{false};
    std::array<Token, kTokensPerPlayer> tokens{};
};

struct GameState {
    GameRules rules;
    int currentPlayerId{0};
    std::vector<PlayerSnapshot> players;
    std::optional<int> winnerId;
};

int playerStartIndex(int playerId);
int playerHomeEntranceIndex(int playerId);
int advanceTrack(int index, int steps);
int stepsFromStartToTrackIndex(int playerId, int trackIndex);

}  // namespace ludo
