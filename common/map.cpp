#include "map.h"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <vector>

Zone::Zone(uint16_t width, uint16_t height):
        width(width), height(height), ground(static_cast<size_t>(width) * height, GroundType::GRASS) {}

uint16_t Zone::get_width() const { return width; }

uint16_t Zone::get_height() const { return height; }

bool Zone::in_bounds(int16_t x, int16_t y) const {
    return x >= 0 && y >= 0 && x < width && y < height;
}

size_t Zone::index(int16_t x, int16_t y) const {
    if (!in_bounds(x, y)) {
        throw std::out_of_range("Posición fuera de la zona");
    }
    return static_cast<size_t>(y) * width + x;
}

GroundType Zone::get_ground(int16_t x, int16_t y) const { return ground[index(x, y)]; }

void Zone::set_ground(int16_t x, int16_t y, GroundType type) { ground[index(x, y)] = type; }

const std::vector<MapObject>& Zone::get_objects() const { return objects; }

void Zone::add_object(const MapObject& object) {
    if (!in_bounds(object.x, object.y)) {
        throw std::out_of_range("Objeto fuera de la zona");
    }
    const bool taken = std::any_of(objects.begin(), objects.end(), [&](const MapObject& o) {
        return o.x == object.x && o.y == object.y;
    });
    if (taken) {
        throw std::invalid_argument("La casilla ya tiene un objeto");
    }
    objects.push_back(object);
}

void Zone::remove_object(int16_t x, int16_t y) {
    std::erase_if(objects, [&](const MapObject& object) { return object.x == x && object.y == y; });
}

size_t Zone::count(ObjectType type) const {
    return std::count_if(objects.begin(), objects.end(),
                         [&](const MapObject& object) { return object.type == type; });
}

namespace {
// Chequea que un tipo de objeto aparezca exactamente una vez en una zona
void require_one(const Zone& zone, ObjectType type, const std::string& where,
                 const std::string& what, std::vector<std::string>& errors) {
    const size_t n = zone.count(type);
    if (n == 0) {
        errors.push_back(where + ": falta " + what);
    } else if (n > 1) {
        errors.push_back(where + ": hay más de un/a " + what);
    }
}

}

std::vector<std::string> validate(const Map& map) {
    std::vector<std::string> errors;

    if (map.name.empty()) {
        errors.push_back("El mundo no tiene nombre");
    }

    require_one(map.farm, ObjectType::CABIN, "Granja", "la cabaña", errors);

    require_one(map.town, ObjectType::MARKET, "Pueblo", "el mercado", errors);
    require_one(map.town, ObjectType::COMMUNITY_CENTER, "Pueblo", "el centro comunitario", errors);
    require_one(map.town, ObjectType::PIERRE, "Pueblo", "Pierre", errors);
    require_one(map.town, ObjectType::MARNIE, "Pueblo", "Marnie", errors);
    require_one(map.town, ObjectType::CLINT, "Pueblo", "Clint", errors);
    require_one(map.town, ObjectType::ROBIN, "Pueblo", "Robin", errors);

    if (map.cave.empty()) {
        errors.push_back("Caverna: no tiene niveles");
    }
    for (size_t i = 0; i < map.cave.size(); ++i) {
        if (map.cave[i].count(ObjectType::STAIRS) == 0) {
            errors.push_back("Caverna, nivel " + std::to_string(i + 1) + ": falta la escalera");
        }
    }

    return errors;
}
