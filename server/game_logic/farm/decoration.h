#ifndef DECORATION_H
#define DECORATION_H

#include "../../../common/message.h"

#include "furniture.h"

class Decoration: public Furniture {
    ItemType type;

public:
    Decoration(ItemType type, WorldPosition position, int width, int height);

    ItemType get_type() const;
};

#endif
