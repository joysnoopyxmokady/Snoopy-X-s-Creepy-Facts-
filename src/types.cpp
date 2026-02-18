#include "ludo/types.hpp"

#include <stdexcept>

namespace ludo {

int playerStartIndex(int playerId) {
    static constexpr std::array<int, 4> starts{0, 13, 26, 39};
    if (playerId < 0 || playerId >= static_cast<int>(starts.size())) {
        throw std::out_of_range("player id must be in range [0,3]");
    }
    return starts[playerId];
}

int playerHomeEntranceIndex(int playerId) {
    return advanceTrack(playerStartIndex(playerId), kOuterTrackSize - 1);
}

int advanceTrack(int index, int steps) {
    int advanced = (index + steps) % kOuterTrackSize;
    if (advanced < 0) {
        advanced += kOuterTrackSize;
    }
    return advanced;
}

int stepsFromStartToTrackIndex(int playerId, int trackIndex) {
    const int start = playerStartIndex(playerId);
    int delta = trackIndex - start;
    if (delta < 0) {
        delta += kOuterTrackSize;
    }
    return delta;
}

}  // namespace ludo
