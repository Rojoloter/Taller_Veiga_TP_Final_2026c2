#include "community_center.h"

#include "../../server_error.h"

CommunityCenter::CommunityCenter(const DonationSet& crops, const DonationSet& minerals,
                                 const DonationSet& animal_products):
        crops(crops), minerals(minerals), animal_products(animal_products), donated_gold(0) {}

CommunityCenter::CommunityCenter(const CommunityCenterSaveData& data):
        crops(data.crops),
        minerals(data.minerals),
        animal_products(data.animal_products),
        donated_gold(data.donated_gold),
        rewarded_players(data.rewarded_players),
        money_completion_day(data.money_completion_day) {
    if (donated_gold < 0 || donated_gold > REQUIRED_GOLD) {
        throw InvalidQuantityError();
    }
    if (money_completion_day < 0 || (donated_gold == REQUIRED_GOLD && money_completion_day == 0) ||
        (donated_gold < REQUIRED_GOLD && money_completion_day != 0)) {
        throw InvalidTimeError();
    }
    for (const auto& entry: data.combat_progress) {
        combat_progress.emplace(entry.first, CombatProgress(entry.second));
    }
    for (const auto& entry: rewarded_players) {
        const bool complete = is_set_complete(entry.first);
        if (!entry.second.empty() && !complete) {
            throw InvalidCommunitySetError();
        }
    }
}

void CommunityCenter::complete_set(const CommunitySetType type, const PlayerId player_id,
                                   const int current_day) {
    switch (type) {
        case CommunitySetType::CROPS:
            crops.complete();
            break;
        case CommunitySetType::MINERALS:
            minerals.complete();
            break;
        case CommunitySetType::ANIMAL_PRODUCTS:
            animal_products.complete();
            break;
        case CommunitySetType::COMBAT:
            combat_progress[player_id].complete();
            break;
        case CommunitySetType::MONEY:
            if (donated_gold < REQUIRED_GOLD) {
                donated_gold = REQUIRED_GOLD;
                money_completion_day = current_day;
            }
            break;
    }
}

CombatStatus CommunityCenter::get_combat_status() const {
    CombatStatus estado{false, false, false, false};
    for (const auto& pair: combat_progress) {
        const CombatProgress& progress = pair.second;
        estado.skeletons = estado.skeletons || progress.has_completed_skeletons();
        estado.vampires = estado.vampires || progress.has_completed_vampires();
        estado.orcs = estado.orcs || progress.has_completed_orcs();
        estado.skull = estado.skull || progress.has_completed_skull();
    }
    return estado;
}

bool CommunityCenter::is_combat_complete() const {
    const CombatStatus estado = get_combat_status();
    return estado.skeletons && estado.vampires && estado.orcs && estado.skull;
}

void CommunityCenter::donate_items_from(Player& player, const CommunitySetType type, const int slot,
                                        const int quantity) {

    switch (type) {
        case CommunitySetType::CROPS:
            player.donate_to(crops, slot, quantity);
            break;
        case CommunitySetType::MINERALS:
            player.donate_to(minerals, slot, quantity);
            break;
        case CommunitySetType::ANIMAL_PRODUCTS:
            player.donate_to(animal_products, slot, quantity);
            break;
        default:
            throw InvalidCommunitySetError();
    }
}
bool CommunityCenter::is_set_complete(const CommunitySetType type) const {
    switch (type) {
        case CommunitySetType::MONEY: {
            return donated_gold >= REQUIRED_GOLD;
        }
        case CommunitySetType::ANIMAL_PRODUCTS: {
            return animal_products.is_complete();
        }
        case CommunitySetType::MINERALS: {
            return minerals.is_complete();
        }
        case CommunitySetType::CROPS: {
            return crops.is_complete();
        }
        case CommunitySetType::COMBAT: {
            return is_combat_complete();
        }
        default: {
            throw InvalidCommunitySetError();
        }
    }
}

void CommunityCenter::donate_gold_from(Player& player, const int amount, const int current_day) {
    if (current_day < 1) {
        throw InvalidTimeError();
    }
    if (amount <= 0 || amount > REQUIRED_GOLD - donated_gold) {
        throw InvalidQuantityError();
    }
    player.spend_gold_coins(amount);
    donated_gold += amount;
    if (donated_gold == REQUIRED_GOLD) {
        money_completion_day = current_day;
    }
}

void CommunityCenter::register_skeleton_defeat(const PlayerId player_id, const int room) {
    combat_progress[player_id].register_skeleton_defeat(room);
}

void CommunityCenter::register_vampire_defeat(const PlayerId player_id, const int pair_id,
                                              const int vampire_id) {
    combat_progress[player_id].register_vampire_defeat(pair_id, vampire_id);
}

void CommunityCenter::register_orc_defeat(const PlayerId player_id, const int group_id,
                                          const int orc_id) {
    combat_progress[player_id].register_orc_defeat(group_id, orc_id);
}

void CommunityCenter::enter_room(const PlayerId player_id, const bool has_skull) {
    combat_progress[player_id].enter_room(has_skull);
}

void CommunityCenter::register_enemy_damage(const PlayerId player_id) {
    combat_progress[player_id].register_enemy_damage();
}

void CommunityCenter::leave_room(const PlayerId player_id, const bool survived) {
    combat_progress[player_id].leave_room(survived);
}

void CommunityCenter::reset_skeleton_sequence(const PlayerId player_id) {
    combat_progress[player_id].reset_skeleton_sequence();
}

void CommunityCenter::reset_combat_visits() {
    for (auto& pair: combat_progress) {
        pair.second.leave_room(false);
        pair.second.reset_skeleton_sequence();
    }
}

void CommunityCenter::grant_reward_to(Player& player, const CommunitySetType type, Farm& farm) {
    if (!is_set_complete(type)) {
        throw CommunitySetNotCompleteError();
    }
    std::set<PlayerId>& recipients = rewarded_players[type];
    if (recipients.count(player.get_id()) > 0) {
        throw RewardAlreadyGrantedError();
    }
    switch (type) {
        case CommunitySetType::MINERALS: {
            player.add_gold_coins(MINERALS_GOLD_REWARD);
            break;
        }
        case CommunitySetType::CROPS: {
            player.receive_items({{Item(ItemType::STRAWBERRY_SEED), SEEDS_REWARD_QUANTITY},
                                  {Item(ItemType::GREEN_ONION_SEED), SEEDS_REWARD_QUANTITY},
                                  {Item(ItemType::POTATO_SEED), SEEDS_REWARD_QUANTITY},
                                  {Item(ItemType::PUMPKIN_SEED), SEEDS_REWARD_QUANTITY}});
            break;
        }
        case CommunitySetType::COMBAT: {
            player.increase_max_stats(COMBAT_STATS_REWARD_PERCENTAGE);
            break;
        }
        case CommunitySetType::ANIMAL_PRODUCTS: {
            for (int i = 0; i < COW_REWARD; i++) {
                if (farm.can_add_cow()) {
                    farm.add_cow();
                } else {
                    player.add_gold_coins(Cow::get_sell_price());
                }
            }
            for (int i = 0; i < CHICKEN_REWARD; i++) {
                if (farm.can_add_chicken()) {
                    farm.add_chicken();
                } else {
                    player.add_gold_coins(Chicken::get_sell_price());
                }
            }
            break;
        }
        case CommunitySetType::MONEY: {
            // El beneficio es compartido y se consulta por fecha
            break;
        }
        default:
            throw InvalidCommunitySetError();
    }
    recipients.insert(player.get_id());
}

int CommunityCenter::get_remaining_quantity(const CommunitySetType type,
                                            const ItemType item) const {
    switch (type) {
        case CommunitySetType::CROPS:
            return crops.get_remaining_quantity(item);
        case CommunitySetType::MINERALS:
            return minerals.get_remaining_quantity(item);
        case CommunitySetType::ANIMAL_PRODUCTS:
            return animal_products.get_remaining_quantity(item);
        default:
            throw InvalidCommunitySetError();
    }
}

bool CommunityCenter::was_rewarded(const CommunitySetType type, const PlayerId player_id) const {
    const auto premiados = rewarded_players.find(type);
    return premiados != rewarded_players.end() && premiados->second.count(player_id) > 0;
}

int CommunityCenter::get_remaining_gold() const { return REQUIRED_GOLD - donated_gold; }

bool CommunityCenter::is_complete() const {
    return is_set_complete(CommunitySetType::CROPS) &&
           is_set_complete(CommunitySetType::MINERALS) &&
           is_set_complete(CommunitySetType::ANIMAL_PRODUCTS) &&
           is_set_complete(CommunitySetType::COMBAT) && is_set_complete(CommunitySetType::MONEY);
}

bool CommunityCenter::has_market_bonus(const int day) const {
    return money_completion_day > 0 && day == money_completion_day + 1;
}

CommunityCenterSaveData CommunityCenter::get_save_data() const {
    CommunityCenterSaveData data{.crops = crops.get_save_data(),
                                 .minerals = minerals.get_save_data(),
                                 .animal_products = animal_products.get_save_data(),
                                 .donated_gold = donated_gold,
                                 .money_completion_day = money_completion_day,
                                 .combat_progress = {},
                                 .rewarded_players = rewarded_players};
    for (const auto& pair: combat_progress) {
        data.combat_progress.emplace(pair.first, pair.second.get_save_data());
    }
    return data;
}
