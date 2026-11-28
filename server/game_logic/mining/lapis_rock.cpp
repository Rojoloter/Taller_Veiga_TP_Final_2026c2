#include "lapis_rock.h"

#include "../../../common/game/mineral_type.h"
#include "../../server_error.h"

LapisRock::LapisRock(): MineralRock(MineralType::LAPIS_LAZULI, MINING_TIME_MS, COIN_SELL_PRICE) {}

MiningResult LapisRock::extract(std::mt19937& generator) {
    if (!is_mined()) {
        throw RockNotMinedError();
    }
    std::uniform_real_distribution<double> distribution(0.0, 1.0);
    const double random_prob = distribution(generator);
    if (random_prob < BREAKING_PROB) {
        return MiningResult{std::nullopt, false, 0};
    }
    return MiningResult{MineralType::LAPIS_LAZULI, false, COIN_SELL_PRICE};
}
