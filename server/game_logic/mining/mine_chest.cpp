#include "mine_chest.h"

#include "../../server_error.h"

MineChest::MineChest(const WorldPosition position, const int gold_coins):
        Chest(position), gold_coins(gold_coins), gold_collected(false) {
    if (gold_coins < 0) {
        throw InvalidGoldError();
    }
}

int MineChest::collect_gold_coins() {
    if (gold_collected) {
        return 0;
    }
    gold_collected = true;
    return gold_coins;
}

bool MineChest::was_opened() const { return gold_collected; }
