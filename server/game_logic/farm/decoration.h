#ifndef DECORATION_H
#define DECORATION_H

#include "../../../common/messages/types.h"
#include "../../persistance/furniture_save_data.h"

#include "furniture.h"

class Decoration: public Furniture {
    ItemType type;

public:
    Decoration(ItemType type, WorldPosition position, int width, int height);

    // Restaura la decoración desde su estado guardado
    explicit Decoration(const DecorationSaveData& data);

    DecorationSaveData get_save_data() const;

    ItemType get_type() const;
};

#endif
