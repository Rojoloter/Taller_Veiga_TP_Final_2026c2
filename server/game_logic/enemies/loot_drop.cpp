#include "loot_drop.h"

#include "../../../common/game/mineral_type.h"
#include "../../../common/messages/types.h"
#include "../../server_error.h"
#include "../player.h"

LootDrop::LootDrop(const WorldPosition position, const EnemyLoot& loot):
        position(position), loot(loot), collected(false) {
    if (loot.gold_coins < 0) {
        throw InvalidGoldError();
    }
}

void LootDrop::collect_by(Player& player) {
    if (collected || player.is_unconscious()) {
        return;
    }
    if (loot.mineral.has_value()) {
        ItemType type;
        switch (loot.mineral.value()) {
            case MineralType::COAL: {
                type = ItemType::COAL;
                break;
            }
            case MineralType::LAPIS_LAZULI: {
                type = ItemType::LAPIS_LAZULI;
                break;
            }
            case MineralType::SILVER: {
                type = ItemType::SILVER;
                break;
            }
            case MineralType::GOLD: {
                type = ItemType::GOLD;
                break;
            }
            default:
                throw InvalidMineralError();
        }
        player.receive_items({ItemStack{Item(type), 1}});
    }
    player.add_gold_coins(loot.gold_coins);
    collected = true;
}

bool LootDrop::is_collected() const { return collected; }

WorldPosition LootDrop::get_position() const { return position; }
