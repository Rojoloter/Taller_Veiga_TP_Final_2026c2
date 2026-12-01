#include "coal_rock.h"

#include "../../../common/game/mineral_type.h"

CoalRock::CoalRock(): MineralRock(MineralType::COAL, MINING_TIME_MS, COIN_SELL_PRICE) {}
