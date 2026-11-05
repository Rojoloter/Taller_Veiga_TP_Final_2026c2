#include "mineral_rock.h"

#include "../../server_error.h"

MineralRock::MineralRock(const MineralType type): type(type), mining_progress(0) {
    configure_type();
}

void MineralRock::configure_type() {
    switch (type) {
        case MineralType::COAL: {
            required_mining_time = COAL_MINING_TIME_MS;
            break;
        }
        case MineralType::LAPIS_LAZULI: {
            required_mining_time = LAPIS_MINING_TIME_MS;
            break;
        }
        case MineralType::SILVER: {
            required_mining_time = SILVER_MINING_TIME_MS;
            break;
        }
        case MineralType::GOLD: {
            required_mining_time = GOLD_MINING_TIME_MS;
            break;
        }
        default: {
            throw InvalidMineralError();
        }
    }
}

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

bool MineralRock::is_mined() const {
    return mining_progress >= required_mining_time;
}

MineralType MineralRock::get_type() const {
    return type;
}
