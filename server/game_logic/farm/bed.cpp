#include "bed.h"

Bed::Bed(const PlayerId owner_id, const WorldPosition position, const int width, const int height):
        Furniture(position, width, height), owner_id(owner_id) {}

Bed::Bed(const BedSaveData& data): Bed(data.owner_id, data.position, data.width, data.height) {}

BedSaveData Bed::get_save_data() const {
    return BedSaveData{.owner_id = owner_id,
                       .position = get_position(),
                       .width = get_width(),
                       .height = get_height()};
}

PlayerId Bed::get_owner_id() const { return owner_id; }
