#pragma once

#include <random>

namespace ludo {

class Dice {
public:
    explicit Dice(std::mt19937::result_type seed = std::random_device{}());

    int roll();

private:
    std::mt19937 engine_;
    std::uniform_int_distribution<int> distribution_{1, 6};
};

}  // namespace ludo
