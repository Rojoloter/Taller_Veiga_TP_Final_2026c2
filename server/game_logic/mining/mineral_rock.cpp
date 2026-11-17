#include "mineral_rock.h"

#include "../../server_error.h"

MineralRock::MineralRock(const MineralType type, const int required_mining_time,
                         int coins_sell_price):
        type(type),
        mining_progress(0),
        required_mining_time(required_mining_time),
        coins_sell_price(coins_sell_price) {}

void MineralRock::mine(int mine_duration) {
    if (mine_duration < 0) {
        throw InvalidTimeError();
    }
    if (mining_progress + mine_duration > required_mining_time) {
        mining_progress = required_mining_time;
    } else {
        mining_progress += mine_duration;
    }
}

MiningResult MineralRock::extract(std::mt19937&) {
    if (!is_mined()) {
        throw RockNotMinedError();
    }
    return MiningResult{type, false, coins_sell_price};
}

bool MineralRock::is_mined() const { return mining_progress >= required_mining_time; }

MineralType MineralRock::get_type() const { return type; }
