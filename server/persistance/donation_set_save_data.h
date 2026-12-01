#ifndef DONATION_SET_SAVE_DATA_H
#define DONATION_SET_SAVE_DATA_H

#include <map>
#include <optional>

#include "../../common/messages/types.h"
#include "../game_logic/inventory/item.h"

struct DonationSetSaveData {
    std::map<ItemType, int> required_items;
    std::map<ItemType, int> donated_items;
    std::optional<CropQuality> minimum_quality;
};

#endif
