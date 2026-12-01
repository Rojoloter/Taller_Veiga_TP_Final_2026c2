#ifndef BED_H
#define BED_H

#include "../../../common/messages/types.h"
#include "../../persistance/furniture_save_data.h"
#include "../world_position.h"

#include "furniture.h"

class Bed: public Furniture {
    PlayerId owner_id;

public:
    Bed(PlayerId owner_id, WorldPosition position, int width, int height);

    // Restaura la cama desde su estado guardado
    explicit Bed(const BedSaveData& data);

    BedSaveData get_save_data() const;

    // Devuelve el jugador al que pertenece la cama
    PlayerId get_owner_id() const;
};

#endif
