#ifndef ANIMAL_H
#define ANIMAL_H

#include <cstdint>

#include "../../../common/messages/types.h"

// Lo que tienen en común las vacas y las gallinas: un id que no cambia (aunque
// se vendan otros animales) y la baldosa de la granja donde están. No se
// mueven ni bloquean el paso.
class Animal {
    uint16_t id;
    Position posicion;

protected:
    Animal(uint16_t id, Position posicion);

public:
    uint16_t get_id() const;
    Position get_position() const;
    bool is_at(Position baldosa) const;
};

#endif
