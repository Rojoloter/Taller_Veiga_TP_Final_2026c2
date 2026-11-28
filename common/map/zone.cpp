#include "zone.h"

#include <algorithm>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {

// True si el objeto ocupa la casilla (x, y).
bool covers(const MapObject& object, int16_t x, int16_t y) {
    const ObjectSize size = object_size(object.type);
    return x >= object.x && x < object.x + size.width && y >= object.y &&
           y < object.y + size.height;
}

// True si los rectángulos de los dos objetos se tocan.
bool overlaps(const MapObject& object_a, const MapObject& object_b) {
    const ObjectSize size_a = object_size(object_a.type);
    const ObjectSize size_b = object_size(object_b.type);
    return object_a.x < object_b.x + size_b.width && object_b.x < object_a.x + size_a.width &&
           object_a.y < object_b.y + size_b.height && object_b.y < object_a.y + size_a.height;
}
}  // namespace

// Zona

Zone::Zone(ZoneKind kind, uint16_t width, uint16_t height):
        kind(kind),
        width(width),
        height(height),
        ground(static_cast<size_t>(width) * height, default_ground(kind)) {}

ZoneKind Zone::get_kind() const { return kind; }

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


// TODO: modularizar validaciones
void Zone::add_object(const MapObject& object) {
    if (!allowed_in(object.type, kind)) {
        throw std::invalid_argument("Ese objeto no va en esta zona");
    }
    if (count(object.type) >= max_count(object.type)) {
        throw std::invalid_argument("Cantidad máxima de ese tipo de objeto alcanzada");
    }
    const ObjectSize size = object_size(object.type);
    const auto last_x = static_cast<int16_t>(object.x + size.width - 1);
    const auto last_y = static_cast<int16_t>(object.y + size.height - 1);
    if (!in_bounds(object.x, object.y) || !in_bounds(last_x, last_y)) {
        throw std::out_of_range("El objeto no entra en la zona");
    }
    // solo para el lanzallamas, chequear si esta bien
    const bool needs_wall = object.type == ObjectType::FLAMETHROWER;
    for (int16_t y = object.y; y <= last_y; ++y) {
        for (int16_t x = object.x; x <= last_x; ++x) {
            const bool is_wall = get_ground(x, y) == GroundType::WALL;
            if (is_wall != needs_wall) {
                throw std::invalid_argument(needs_wall ? "El lanzallamas va sobre una pared" :
                                                         "No se puede poner sobre una pared");
            }
        }
    }

    const bool taken = std::any_of(objects.begin(), objects.end(),
                                   [&](const MapObject& other) { return overlaps(object, other); });
    if (taken) {
        throw std::invalid_argument("La casilla ya tiene un objeto");
    }
    objects.push_back(object);
}

void Zone::remove_object(int16_t x, int16_t y) {
    std::erase_if(objects, [&](const MapObject& object) { return covers(object, x, y); });
}

std::optional<MapObject> Zone::object_at(int16_t x, int16_t y) const {
    const auto it = std::find_if(objects.begin(), objects.end(),
                                 [&](const MapObject& object) { return covers(object, x, y); });
    if (it == objects.end()) {
        return std::nullopt;
    }
    return *it;
}

size_t Zone::count(ObjectType type) const {
    return std::count_if(objects.begin(), objects.end(),
                         [&](const MapObject& object) { return object.type == type; });
}

void Zone::fill(GroundType type) { std::fill(ground.begin(), ground.end(), type); }

void Zone::resize(uint16_t new_width, uint16_t new_height) {
    if (new_width == 0 || new_height == 0) {
        throw std::invalid_argument("La zona tiene que tener al menos una casilla");
    }
    for (const MapObject& object: objects) {
        const ObjectSize size = object_size(object.type);
        if (object.x + size.width > new_width || object.y + size.height > new_height) {
            throw std::invalid_argument("Hay objetos que quedarían fuera de la zona");
        }
    }

    std::vector<GroundType> resized(static_cast<size_t>(new_width) * new_height,
                                    default_ground(kind));
    for (uint16_t y = 0; y < std::min(height, new_height); ++y) {
        for (uint16_t x = 0; x < std::min(width, new_width); ++x) {
            resized[static_cast<size_t>(y) * new_width + x] =
                    ground[static_cast<size_t>(y) * width + x];
        }
    }
    ground = std::move(resized);
    width = new_width;
    height = new_height;
}

bool Zone::can_walk(int16_t x, int16_t y) const {
    if (!in_bounds(x, y) || !is_walkable(get_ground(x, y))) {
        return false;
    }
    const std::optional<MapObject> object = object_at(x, y);
    return !object || !blocks_movement(object->type);
}

bool can_till(const Zone& zone, int16_t x, int16_t y) {
    if (zone.get_kind() != ZoneKind::FARM || !zone.can_walk(x, y)) {
        return false;  // can_walk ya chequea los límites
    }
    const GroundType ground = zone.get_ground(x, y);
    return (ground == GroundType::GRASS || ground == GroundType::DIRT) &&
           !zone.object_at(x, y).has_value();
}

std::optional<MapObject> Zone::find_object(ObjectType type) const {
    const auto it = std::find_if(objects.begin(), objects.end(),
                                 [type](const MapObject& object) { return object.type == type; });
    if (it == objects.end()) {
        return std::nullopt;
    }
    return *it;
}

Zone cabin_interior(uint16_t width, uint16_t height) {
    Zone zone(ZoneKind::CABIN, width, height);
    for (int16_t y = 0; y < height; ++y) {
        for (int16_t x = 0; x < width; ++x) {
            const bool border = x == 0 || y == 0 || x == width - 1 || y == height - 1;
            zone.set_ground(x, y, border ? GroundType::WALL : GroundType::PATH);
        }
    }
    const auto exit_x = static_cast<int16_t>(width / 2);
    const auto exit_y = static_cast<int16_t>(height - 1);
    zone.set_ground(exit_x, exit_y, GroundType::PATH);
    zone.add_object({ObjectType::CABIN_EXIT, exit_x, exit_y});
    return zone;
}
