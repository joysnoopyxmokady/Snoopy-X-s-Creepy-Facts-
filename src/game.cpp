#include "ludo/game.hpp"

#include <algorithm>
#include <iostream>
#include <stdexcept>

namespace ludo {

Game::Game(const GameRules& rules, std::mt19937::result_type rngSeed) : rules_(rules), dice_(rngSeed) {}

void Game::addPlayer(std::unique_ptr<Player> player) {
    if (!player) {
        throw std::invalid_argument("player cannot be null");
    }
    if (players_.size() >= 4) {
        throw std::runtime_error("Ludo supports at most 4 players");
    }

    PlayerState state;
    for (int i = 0; i < kTokensPerPlayer; ++i) {
        state.tokens[static_cast<std::size_t>(i)] = Token{i, TokenState::InNest, -1, -1};
    }

    players_.push_back(std::move(player));
    states_.push_back(state);
}

int Game::rollDice() { return dice_.roll(); }

Game::Candidate Game::computeDestination(int playerId, const Token& token, int dice) const {
    Candidate c;
    if (token.state == TokenState::InNest) {
        if (dice != 6) {
            return c;
        }
        c.targetState = TokenState::OnTrack;
        c.targetTrack = playerStartIndex(playerId);
        return c;
    }

    if (token.state == TokenState::Finished) {
        return c;
    }

    if (token.state == TokenState::InHome) {
        const int destination = token.homeIndex + dice;
        if (destination < kHomeLength - 1) {
            c.targetState = TokenState::InHome;
            c.targetHome = destination;
            return c;
        }
        if (destination == kHomeLength - 1) {
            c.targetState = TokenState::Finished;
            c.reachesFinish = true;
            return c;
        }
        return c;
    }

    const int progress = stepsFromStartToTrackIndex(playerId, token.trackIndex);
    const int totalProgress = progress + dice;
    if (totalProgress < kOuterTrackSize) {
        c.targetState = TokenState::OnTrack;
        c.targetTrack = advanceTrack(token.trackIndex, dice);
        return c;
    }

    const int homeProgress = totalProgress - kOuterTrackSize;
    if (homeProgress < kHomeLength - 1) {
        c.targetState = TokenState::InHome;
        c.targetHome = homeProgress;
        return c;
    }
    if (homeProgress == kHomeLength - 1) {
        c.targetState = TokenState::Finished;
        c.reachesFinish = true;
        return c;
    }

    return c;
}

bool Game::isTrackSquareBlockedForEntry(int playerId, int trackIndex) const {
    int ownCount = 0;
    int opponentCount = 0;
    for (std::size_t p = 0; p < states_.size(); ++p) {
        for (const auto& token : states_[p].tokens) {
            if (token.state == TokenState::OnTrack && token.trackIndex == trackIndex) {
                if (static_cast<int>(p) == playerId) {
                    ++ownCount;
                } else {
                    ++opponentCount;
                }
            }
        }
    }

    if (!rules_.allowStacking && ownCount > 0) {
        return true;
    }
    if (opponentCount == 0) {
        return false;
    }
    if (rules_.safeSquares.count(trackIndex) > 0) {
        return !rules_.allowStacking;
    }
    return false;
}

int Game::countOpponentsAtTrackSquare(int playerId, int trackIndex) const {
    int count = 0;
    for (std::size_t p = 0; p < states_.size(); ++p) {
        if (static_cast<int>(p) == playerId) {
            continue;
        }
        for (const auto& token : states_[p].tokens) {
            if (token.state == TokenState::OnTrack && token.trackIndex == trackIndex) {
                ++count;
            }
        }
    }
    return count;
}

std::vector<Move> Game::legalMovesForPlayer(int playerId, int dice) const {
    std::vector<Move> legal;
    if (playerId < 0 || playerId >= static_cast<int>(states_.size())) {
        return legal;
    }

    for (const auto& token : states_[playerId].tokens) {
        Candidate c = computeDestination(playerId, token, dice);
        if (c.targetState == TokenState::InNest && !c.reachesFinish) {
            continue;
        }

        if (c.targetState == TokenState::OnTrack && isTrackSquareBlockedForEntry(playerId, c.targetTrack)) {
            continue;
        }

        Move move;
        move.playerId = playerId;
        move.tokenId = token.tokenId;
        move.fromState = token.state;
        move.fromTrackIndex = token.trackIndex;
        move.fromHomeIndex = token.homeIndex;
        move.toState = c.targetState;
        move.toTrackIndex = c.targetTrack;
        move.toHomeIndex = c.targetHome;
        move.reachesFinish = c.reachesFinish;
        move.entersFromNest = (token.state == TokenState::InNest && c.targetState == TokenState::OnTrack);

        if (move.toState == TokenState::OnTrack && rules_.safeSquares.count(move.toTrackIndex) == 0) {
            move.capturedCount = countOpponentsAtTrackSquare(playerId, move.toTrackIndex);
        }

        legal.push_back(move);
    }
    return legal;
}

int Game::captureAtTrackSquare(int playerId, int trackIndex) {
    if (rules_.safeSquares.count(trackIndex) > 0) {
        return 0;
    }

    int captured = 0;
    for (std::size_t p = 0; p < states_.size(); ++p) {
        if (static_cast<int>(p) == playerId) {
            continue;
        }
        for (auto& token : states_[p].tokens) {
            if (token.state == TokenState::OnTrack && token.trackIndex == trackIndex) {
                token.state = TokenState::InNest;
                token.trackIndex = -1;
                token.homeIndex = -1;
                ++captured;
                if (!rules_.captureEntireStack) {
                    return captured;
                }
            }
        }
    }
    return captured;
}

bool Game::applyMove(const Move& move) {
    if (winner_.has_value()) {
        return false;
    }
    if (move.playerId < 0 || move.playerId >= static_cast<int>(states_.size())) {
        return false;
    }
    auto& token = states_[move.playerId].tokens[static_cast<std::size_t>(move.tokenId)];
    token.state = move.toState;
    token.trackIndex = (move.toState == TokenState::OnTrack) ? move.toTrackIndex : -1;
    token.homeIndex = (move.toState == TokenState::InHome) ? move.toHomeIndex : -1;

    if (move.toState == TokenState::OnTrack) {
        const int captured = captureAtTrackSquare(move.playerId, move.toTrackIndex);
        (void)captured;
    }

    if (playerHasAllFinished(move.playerId)) {
        winner_ = move.playerId;
    }
    return true;
}

bool Game::playerHasAllFinished(int playerId) const {
    return std::all_of(states_[playerId].tokens.begin(), states_[playerId].tokens.end(),
                       [](const Token& t) { return t.state == TokenState::Finished; });
}

void Game::setTokenStateForTesting(int playerId, int tokenId, TokenState state, int trackIndex, int homeIndex) {
    auto& token = states_[static_cast<std::size_t>(playerId)].tokens[static_cast<std::size_t>(tokenId)];
    token.state = state;
    token.trackIndex = trackIndex;
    token.homeIndex = homeIndex;
}

bool Game::hasWinner() const { return winner_.has_value(); }
std::optional<int> Game::winnerId() const { return winner_; }
int Game::currentPlayerId() const { return currentPlayer_; }
void Game::advanceToNextPlayer() { currentPlayer_ = (currentPlayer_ + 1) % static_cast<int>(players_.size()); }

GameState Game::snapshot() const {
    GameState snapshot;
    snapshot.rules = rules_;
    snapshot.currentPlayerId = currentPlayer_;
    snapshot.winnerId = winner_;
    for (std::size_t i = 0; i < players_.size(); ++i) {
        PlayerSnapshot ps;
        ps.id = static_cast<int>(i);
        ps.name = players_[i]->name();
        ps.isAI = players_[i]->isAIPlayer();
        ps.tokens = states_[i].tokens;
        snapshot.players.push_back(ps);
    }
    return snapshot;
}

void Game::displayBoard() const {
    std::cout << "\n=== Board ===\n";
    for (std::size_t p = 0; p < players_.size(); ++p) {
        std::cout << "P" << p << " (" << players_[p]->name() << "): ";
        for (const auto& token : states_[p].tokens) {
            std::cout << "T" << token.tokenId << '=';
            switch (token.state) {
                case TokenState::InNest:
                    std::cout << "Nest";
                    break;
                case TokenState::OnTrack:
                    std::cout << "Track(" << token.trackIndex << ")";
                    break;
                case TokenState::InHome:
                    std::cout << "Home(" << token.homeIndex << ")";
                    break;
                case TokenState::Finished:
                    std::cout << "Finish";
                    break;
            }
            std::cout << ' ';
        }
        std::cout << '\n';
    }
    std::cout << "============\n";
}

void Game::run() {
    if (players_.size() < 2) {
        throw std::runtime_error("Need at least 2 players");
    }

    while (!winner_.has_value()) {
        auto& player = *players_[static_cast<std::size_t>(currentPlayer_)];
        bool repeatTurn = true;
        while (repeatTurn && !winner_.has_value()) {
            displayBoard();
            const int dice = rollDice();
            std::cout << "\nPlayer " << player.name() << " rolled " << dice << '\n';
            auto legal = legalMovesForPlayer(currentPlayer_, dice);
            bool moved = false;
            bool captured = false;
            if (!legal.empty()) {
                try {
                    Move chosen = player.chooseMove(snapshot(), legal, dice);
                    captured = chosen.capturedCount > 0;
                    moved = applyMove(chosen);
                } catch (const std::runtime_error&) {
                    std::cout << "Game terminated by user.\n";
                    return;
                }
            } else {
                std::cout << "No legal moves.\n";
            }

            if (winner_.has_value()) {
                break;
            }

            repeatTurn = false;
            if (rules_.extraTurnOnSix && dice == 6) {
                if (moved || rules_.sixWithoutMovesGrantsExtraTurn) {
                    repeatTurn = true;
                }
            }
            if (rules_.extraTurnOnCapture && captured) {
                repeatTurn = true;
            }
        }

        if (!winner_.has_value()) {
            advanceToNextPlayer();
        }
    }

    std::cout << "\nWinner: " << players_[static_cast<std::size_t>(*winner_)]->name() << "\n";
}

}  // namespace ludo
