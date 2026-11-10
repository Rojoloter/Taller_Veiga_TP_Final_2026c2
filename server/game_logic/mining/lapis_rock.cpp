#include "lapis_rock.h"

#include "../../server_error.h"

LapisRock::LapisRock():
MineralRock(MineralType::LAPIS_LAZULI, MINING_TIME_MS, COIN_SELL_PRICE),
generator(std::random_device{}()), distribution(0, 1) {}

MiningResult LapisRock::extract() {
    if (!is_mined()) {
        throw RockNotMinedError();
    }
    const double random_prob = distribution(generator);
    if (random_prob < BREAKING_PROB) {
        return MiningResult{std::nullopt, false, 0};
    }
    return MiningResult{MineralType::LAPIS_LAZULI, false, COIN_SELL_PRICE};
}
