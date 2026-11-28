#ifndef COMMUNITY_CENTER_SAVE_DATA_H
#define COMMUNITY_CENTER_SAVE_DATA_H

#include <map>
#include <set>

#include "../../common/messages/types.h"
#include "../game_logic/community_center/community_set_type.h"

#include "combat_progress_save_data.h"
#include "donation_set_save_data.h"

struct CommunityCenterSaveData {
    DonationSetSaveData crops;
    DonationSetSaveData minerals;
    DonationSetSaveData animal_products;

    int donated_gold;
    int money_completion_day;

    std::map<PlayerId, CombatProgressSaveData> combat_progress;
    std::map<CommunitySetType, std::set<PlayerId>> rewarded_players;
};

#endif
