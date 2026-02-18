#include "ludo/dice.hpp"
#include "ludo/game.hpp"
#include "ludo/player.hpp"
#include "ludo/types.hpp"

#include <functional>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

class ScriptedPlayer : public ludo::Player {
public:
    explicit ScriptedPlayer(int id) : Player(id, "Scripted" + std::to_string(id), false) {}

    ludo::Move chooseMove(const ludo::GameState&, const std::vector<ludo::Move>& legalMoves, int) override {
        if (legalMoves.empty()) {
            throw std::runtime_error("no legal moves");
        }
        return legalMoves.front();
    }
};

struct TestRunner {
    int passed{0};
    int failed{0};

    void run(const std::string& name, const std::function<void()>& test) {
        try {
            test();
            ++passed;
            std::cout << "[PASS] " << name << '\n';
        } catch (const std::exception& ex) {
            ++failed;
            std::cout << "[FAIL] " << name << ": " << ex.what() << '\n';
        }
    }

    static void expect(bool condition, const std::string& message) {
        if (!condition) {
            throw std::runtime_error(message);
        }
    }
};

ludo::Game buildTwoPlayerGame(const ludo::GameRules& rules = ludo::GameRules{}) {
    ludo::Game game(rules, 1234);
    game.addPlayer(std::make_unique<ScriptedPlayer>(0));
    game.addPlayer(std::make_unique<ScriptedPlayer>(1));
    return game;
}

}  // namespace

int main() {
    TestRunner runner;

    runner.run("TestDiceDeterminism", [] {
        ludo::Dice a(99);
        ludo::Dice b(99);
        for (int i = 0; i < 20; ++i) {
            TestRunner::expect(a.roll() == b.roll(), "dice rolls diverged for same seed");
        }
    });

    runner.run("TestMoveOutOfNestOnSix", [] {
        auto game = buildTwoPlayerGame();
        auto legalFive = game.legalMovesForPlayer(0, 5);
        TestRunner::expect(legalFive.empty(), "roll of 5 should not allow leaving nest");

        auto legalSix = game.legalMovesForPlayer(0, 6);
        TestRunner::expect(!legalSix.empty(), "roll of 6 should allow leaving nest");
        const auto& move = legalSix.front();
        TestRunner::expect(move.toState == ludo::TokenState::OnTrack, "move should land on track");
        TestRunner::expect(move.toTrackIndex == ludo::playerStartIndex(0), "move should land at player start");
    });

    runner.run("TestCaptureSendsToNest", [] {
        auto game = buildTwoPlayerGame();
        game.setTokenStateForTesting(0, 0, ludo::TokenState::OnTrack, 1, -1);
        game.setTokenStateForTesting(1, 0, ludo::TokenState::OnTrack, 3, -1);

        auto legal = game.legalMovesForPlayer(0, 2);
        TestRunner::expect(!legal.empty(), "expected capture move");
        TestRunner::expect(legal.front().capturedCount == 1, "capture count should be one");
        game.applyMove(legal.front());

        const auto snap = game.snapshot();
        const auto& opponent = snap.players[1].tokens[0];
        TestRunner::expect(opponent.state == ludo::TokenState::InNest, "captured token should return to nest");
    });

    runner.run("TestEnterHomeRequiresExactRoll", [] {
        auto game = buildTwoPlayerGame();
        game.setTokenStateForTesting(0, 0, ludo::TokenState::InHome, -1, 4);

        auto legal1 = game.legalMovesForPlayer(0, 1);
        TestRunner::expect(!legal1.empty(), "exact roll should finish token");
        TestRunner::expect(legal1.front().toState == ludo::TokenState::Finished, "token should finish");

        auto legal2 = game.legalMovesForPlayer(0, 2);
        TestRunner::expect(legal2.empty(), "overshoot roll should be illegal");
    });

    runner.run("TestWinConditionAllTokensFinished", [] {
        auto game = buildTwoPlayerGame();
        for (int tokenId = 0; tokenId < ludo::kTokensPerPlayer - 1; ++tokenId) {
            game.setTokenStateForTesting(0, tokenId, ludo::TokenState::Finished, -1, -1);
        }
        game.setTokenStateForTesting(0, 3, ludo::TokenState::InHome, -1, 4);

        auto legal = game.legalMovesForPlayer(0, 1);
        TestRunner::expect(!legal.empty(), "expected finishing move");
        game.applyMove(legal.front());
        TestRunner::expect(game.hasWinner(), "game should have winner");
        TestRunner::expect(game.winnerId().value() == 0, "winner should be player 0");
    });

    runner.run("TestSafeSquaresPreventCapture", [] {
        auto game = buildTwoPlayerGame();
        game.setTokenStateForTesting(0, 0, ludo::TokenState::OnTrack, 7, -1);
        game.setTokenStateForTesting(1, 0, ludo::TokenState::OnTrack, 8, -1);

        auto legal = game.legalMovesForPlayer(0, 1);
        TestRunner::expect(!legal.empty(), "expected legal move onto safe square");
        TestRunner::expect(legal.front().capturedCount == 0, "safe square should not produce capture");
        game.applyMove(legal.front());

        const auto snap = game.snapshot();
        TestRunner::expect(snap.players[1].tokens[0].state == ludo::TokenState::OnTrack,
                           "opponent should remain on safe square");
    });

    runner.run("TestAIChoosesCapture", [] {
        ludo::AIPlayer ai(0, "AI");
        ludo::GameState state;
        std::vector<ludo::Move> moves;
        ludo::Move progress;
        progress.tokenId = 0;
        progress.toState = ludo::TokenState::OnTrack;
        progress.toTrackIndex = 10;
        moves.push_back(progress);

        ludo::Move capture = progress;
        capture.tokenId = 1;
        capture.capturedCount = 2;
        moves.push_back(capture);

        const auto choice = ai.chooseMove(state, moves, 4);
        TestRunner::expect(choice.tokenId == 1, "AI should prefer capturing move");
    });

    std::cout << "\nPassed: " << runner.passed << ", Failed: " << runner.failed << '\n';
    return runner.failed == 0 ? 0 : 1;
}
