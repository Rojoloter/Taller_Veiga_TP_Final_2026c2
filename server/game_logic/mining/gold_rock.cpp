#include "gold_rock.h"

#include "../../../common/game/mineral_type.h"

GoldRock::GoldRock(): MineralRock(MineralType::GOLD, MINING_TIME_MS, COIN_SELL_PRICE) {}
