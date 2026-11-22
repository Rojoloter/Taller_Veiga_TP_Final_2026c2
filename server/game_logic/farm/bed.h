#ifndef BED_H
#define BED_H

#include "../../../common/message.h"
#include "../world_position.h"

#include "furniture.h"

class Bed: public Furniture {
    PlayerId owner_id;

public:
    Bed(PlayerId owner_id, WorldPosition position, int width, int height);

    // Devuelve el jugador al que pertenece la cama
    PlayerId get_owner_id() const;
};

#endif
