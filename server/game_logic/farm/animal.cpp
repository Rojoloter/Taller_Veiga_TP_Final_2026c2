#include "animal.h"

Animal::Animal(uint16_t id, Position posicion): id(id), posicion(posicion) {}

uint16_t Animal::get_id() const { return id; }

Position Animal::get_position() const { return posicion; }

bool Animal::is_at(Position baldosa) const {
    return posicion.x == baldosa.x && posicion.y == baldosa.y;
}
