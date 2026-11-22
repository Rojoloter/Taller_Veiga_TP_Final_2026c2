#include "furniture.h"

#include "../../server_error.h"

Furniture::Furniture(const WorldPosition position, const int width, const int height):
        position(position), width(width), height(height) {
    if (width <= 0 || height <= 0) {
        throw InvalidPositionError();
    }
}

WorldPosition Furniture::get_position() const { return position; }

int Furniture::get_width() const { return width; }

int Furniture::get_height() const { return height; }

bool Furniture::contains(const WorldPosition target) const {
    return target.x >= position.x && target.x < position.x + width && target.y >= position.y &&
           target.y < position.y + height;
}

bool Furniture::overlaps(const Furniture& other) const {
    return position.x < other.position.x + other.width && position.x + width > other.position.x &&
           position.y < other.position.y + other.height && position.y + height > other.position.y;
}

bool Furniture::occupies_tile(const int x, const int y) const {
    return position.x < x + 1.0 && position.x + width > x && position.y < y + 1.0 &&
           position.y + height > y;
}
