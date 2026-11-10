#include "silver_rock.h"

#include "../../server_error.h"

SilverRock::SilverRock():
MineralRock(MineralType::SILVER, MINING_TIME_MS, COIN_SELL_PRICE),
generator(std::random_device{}()), distribution(0, 1) {}

MiningResult SilverRock::extract() {
    if (!is_mined()) {
        throw RockNotMinedError();
    }
    const double random_prob = distribution(generator);
    return MiningResult{MineralType::SILVER, random_prob < ORC_SPAWN_PROB, COIN_SELL_PRICE};
}
