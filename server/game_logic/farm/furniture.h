#ifndef FURNITURE_H
#define FURNITURE_H

#include "../world_position.h"

class Furniture {
    WorldPosition position;
    int width;
    int height;

protected:
    Furniture(WorldPosition position, int width, int height);

public:
    WorldPosition get_position() const;

    // Devuelve el ancho del mueble
    int get_width() const;

    // Devuelve el alto del mueble
    int get_height() const;

    // Indica si el mueble contiene la posición indicada
    bool contains(WorldPosition target) const;

    // Indica si el mueble comparte superficie con otro
    bool overlaps(const Furniture& other) const;

    // Indica si el mueble ocupa alguna parte de la baldosa indicada
    bool occupies_tile(int x, int y) const;

    // Destructor
    virtual ~Furniture() = default;
};

#endif
