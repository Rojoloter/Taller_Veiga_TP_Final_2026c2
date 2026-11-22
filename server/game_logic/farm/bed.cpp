#include "bed.h"

Bed::Bed(const PlayerId owner_id, const WorldPosition position, const int width, const int height):
        Furniture(position, width, height), owner_id(owner_id) {}

PlayerId Bed::get_owner_id() const { return owner_id; }
