#include "cabin.h"

#include <algorithm>
#include <utility>

#include "../../../common/furniture_rules.h"
#include "../../server_error.h"

Cabin::Cabin(const int width, const int height): width(width), height(height) {
    if (width <= 0 || height <= 0) {
        throw InvalidPositionError();
    }
}

Cabin::Cabin(const CabinSaveData& data): Cabin(data.width, data.height) {
    for (const auto& bed : data.beds) {
        place_bed(Bed(bed));
    }

    for (const auto& chest : data.chests) {
        place_chest(Chest(chest));
    }

    for (const auto& decoration : data.decorations) {
        place_decoration(Decoration(decoration));
    }
}

CabinSaveData Cabin::get_save_data() const {
    CabinSaveData data{
        .width = width,
        .height = height,
        .beds = {},
        .chests = {},
        .decorations = {}
    };

    for (const auto& entry : beds) {
        data.beds.push_back(entry.second.get_save_data());
    }

    for (const auto& chest : chests) {
        data.chests.push_back(chest.get_save_data());
    }

    for (const auto& decoration : decorations) {
        data.decorations.push_back(decoration.get_save_data());
    }

    return data;
}

void Cabin::check_available_space(const Furniture& furniture) const {
    const WorldPosition position = furniture.get_position();
    if (position.x < 0 || position.y < 0 || position.x + furniture.get_width() > width ||
        position.y + furniture.get_height() > height) {

        throw InvalidPositionError();
    }
    const auto se_superpone = [&furniture](const Furniture& otro) {
        return furniture.overlaps(otro);
    };
    const bool choca_con_cama = std::any_of(
            beds.begin(), beds.end(), [&](const auto& pair) { return se_superpone(pair.second); });
    if (choca_con_cama || std::any_of(chests.begin(), chests.end(), se_superpone) ||
        std::any_of(decorations.begin(), decorations.end(), se_superpone)) {
        throw OccupiedPositionError();
    }
}

bool Cabin::player_bed_contains(const PlayerId player_id, const WorldPosition position) const {
    if (!beds.count(player_id)) {
        return false;
    }
    return beds.find(player_id)->second.contains(position);
}

void Cabin::place_bed(Bed bed) {
    const PlayerId owner_id = bed.get_owner_id();
    if (beds.count(owner_id) > 0) {
        throw PlayerAlreadyHasBedError();
    }
    check_available_space(bed);
    beds.emplace(owner_id, std::move(bed));
}

void Cabin::place_chest(Chest chest) {
    check_available_space(chest);
    chests.push_back(std::move(chest));
}

Chest& Cabin::get_chest(const int index) {
    if (index < 0 || static_cast<std::size_t>(index) >= chests.size()) {
        throw InvalidIndexError();
    }
    return chests[index];
}

void Cabin::place_decoration(Decoration decoration) {
    check_available_space(decoration);
    decorations.push_back(std::move(decoration));
}

bool Cabin::blocks_movement_at(const int x, const int y) const {
    const auto ocupa = [x, y](const Furniture& mueble) { return mueble.occupies_tile(x, y); };
    if (std::any_of(chests.begin(), chests.end(), ocupa)) {
        return true;
    }
    // La cama no bloquea: hay que pararse encima para dormir.
    return std::any_of(decorations.begin(), decorations.end(), [x, y](const Decoration& deco) {
        return deco.occupies_tile(x, y) && !is_walkable_furniture(deco.get_type());
    });
}
