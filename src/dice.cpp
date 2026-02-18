#include "ludo/dice.hpp"

namespace ludo {

Dice::Dice(std::mt19937::result_type seed) : engine_(seed) {}

int Dice::roll() {
    return distribution_(engine_);
}

}  // namespace ludo
