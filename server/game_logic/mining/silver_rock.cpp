#include "silver_rock.h"

#include "../../../common/game/mineral_type.h"
#include "../../server_error.h"

SilverRock::SilverRock(): MineralRock(MineralType::SILVER, MINING_TIME_MS, COIN_SELL_PRICE) {}

MiningResult SilverRock::extract(std::mt19937& generator) {
    if (!is_mined()) {
        throw RockNotMinedError();
    }
    std::uniform_real_distribution<double> distribution(0.0, 1.0);
    const double random_prob = distribution(generator);
    return MiningResult{MineralType::SILVER, random_prob < ORC_SPAWN_PROB, COIN_SELL_PRICE};
}
