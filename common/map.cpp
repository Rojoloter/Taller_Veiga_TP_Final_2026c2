#include "map.h"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// REGLAS

ObjectSize object_size(ObjectType type) {
    switch (type) {
        case ObjectType::CABIN:
            return {5, 6};
        case ObjectType::MARKET:
            return {10, 9};
        case ObjectType::COMMUNITY_CENTER:
            return {12, 10};
        case ObjectType::PIERRE:
        case ObjectType::MARNIE:
        case ObjectType::CLINT:
        case ObjectType::ROBIN:
            return {1, 2};
        case ObjectType::TREE:
            return {2, 2};
        case ObjectType::STAIRS:
        case ObjectType::ROCK:
        case ObjectType::FARM_GATE:
        case ObjectType::TOWN_GATE:
        case ObjectType::MINE_ENTRANCE:
        case ObjectType::CAVE_EXIT:
        case ObjectType::SPIKES:
        case ObjectType::FLAMETHROWER:
        case ObjectType::ENEMY_SPAWN:
        case ObjectType::ORE_SPAWN:
        case ObjectType::CABIN_EXIT:
            return {1, 1};
    }
    return {1, 1};
}

bool allowed_in(ObjectType type, ZoneKind kind) {
    switch (type) {
        case ObjectType::CABIN:
        case ObjectType::FARM_GATE:
            return kind == ZoneKind::FARM;
        case ObjectType::MARKET:
        case ObjectType::COMMUNITY_CENTER:
        case ObjectType::PIERRE:
        case ObjectType::MARNIE:
        case ObjectType::CLINT:
        case ObjectType::ROBIN:
        case ObjectType::TOWN_GATE:
        case ObjectType::MINE_ENTRANCE:
            return kind == ZoneKind::TOWN;
        case ObjectType::STAIRS:
        case ObjectType::CAVE_EXIT:
        case ObjectType::SPIKES:
        case ObjectType::FLAMETHROWER:
        case ObjectType::ENEMY_SPAWN:
        case ObjectType::ORE_SPAWN:
            return kind == ZoneKind::CAVE;
        case ObjectType::TREE:
            return kind != ZoneKind::CAVE;
        case ObjectType::CABIN_EXIT:
            return kind == ZoneKind::CABIN;
        case ObjectType::ROCK:
            return true;
    }
    return false;
}

size_t max_count(ObjectType type) {
    switch (type) {
        case ObjectType::TREE:
        case ObjectType::ROCK:
        case ObjectType::SPIKES:
        case ObjectType::FLAMETHROWER:
        case ObjectType::ENEMY_SPAWN:
        case ObjectType::ORE_SPAWN:
            return std::numeric_limits<size_t>::max();  // sin límite
        default:
            return 1;  // edificios, comerciantes y la escalera de cada nivel
    }
}

bool is_walkable(GroundType ground) {
    switch (ground) {
        case GroundType::GRASS:
        case GroundType::DIRT:
        case GroundType::STONE:
        case GroundType::PATH:
            return true;
        case GroundType::WATER:
        case GroundType::WALL:
            return false;
    }
    return false;
}

bool blocks_movement(ObjectType type) {
    switch (type) {
        case ObjectType::CABIN:
        case ObjectType::MARKET:
        case ObjectType::COMMUNITY_CENTER:
        case ObjectType::PIERRE:
        case ObjectType::MARNIE:
        case ObjectType::CLINT:
        case ObjectType::ROBIN:
        case ObjectType::TREE:
        case ObjectType::ROCK:
        case ObjectType::FLAMETHROWER:
            return true;
        case ObjectType::STAIRS:
        case ObjectType::FARM_GATE:
        case ObjectType::TOWN_GATE:
        case ObjectType::MINE_ENTRANCE:
        case ObjectType::CAVE_EXIT:
        case ObjectType::SPIKES:  // se pisan; el daño lo aplica el Game
        case ObjectType::ENEMY_SPAWN:
        case ObjectType::ORE_SPAWN:
        case ObjectType::CABIN_EXIT:
            return false;
    }
    return true;
}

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

GroundType default_ground(ZoneKind kind) {
    switch (kind) {
        case ZoneKind::CAVE:
            return GroundType::STONE;
        case ZoneKind::CABIN:
            return GroundType::PATH;  // el piso de la cabaña
        case ZoneKind::FARM:
        case ZoneKind::TOWN:
            return GroundType::GRASS;
    }
    return GroundType::GRASS;
}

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

const Zone& get_zone(const Map& map, ZoneId id) {
    switch (id.kind) {
        case ZoneKind::FARM:
            return map.farm;
        case ZoneKind::TOWN:
            return map.town;
        case ZoneKind::CAVE:
            return map.cave.at(id.level);
        case ZoneKind::CABIN:
            return map.cabin;
    }
    throw std::invalid_argument("zona inválida");
}

std::optional<MapObject> Zone::find_object(ObjectType type) const {
    const auto it = std::find_if(objects.begin(), objects.end(),
                                 [type](const MapObject& object) { return object.type == type; });
    if (it == objects.end()) {
        return std::nullopt;
    }
    return *it;
}

std::optional<ExitDestination> exit_destination(ObjectType type, ZoneId from) {
    switch (type) {
        case ObjectType::FARM_GATE:
            return ExitDestination{{ZoneKind::TOWN}, ObjectType::TOWN_GATE};
        case ObjectType::TOWN_GATE:
            return ExitDestination{{ZoneKind::FARM}, ObjectType::FARM_GATE};
        case ObjectType::MINE_ENTRANCE:
            return ExitDestination{{ZoneKind::CAVE, 0}, ObjectType::CAVE_EXIT};
        case ObjectType::CAVE_EXIT:
            return ExitDestination{{ZoneKind::TOWN}, ObjectType::MINE_ENTRANCE};
        case ObjectType::STAIRS:
            if (from.level + 1u >= CAVE_LEVELS) {
                return std::nullopt;
            }
            return ExitDestination{{ZoneKind::CAVE, static_cast<uint8_t>(from.level + 1)},
                                   ObjectType::CAVE_EXIT};
        case ObjectType::CABIN:
        case ObjectType::MARKET:
        case ObjectType::COMMUNITY_CENTER:
        case ObjectType::PIERRE:
        case ObjectType::MARNIE:
        case ObjectType::CLINT:
        case ObjectType::ROBIN:
        case ObjectType::TREE:
        case ObjectType::ROCK:
        case ObjectType::SPIKES:
        case ObjectType::FLAMETHROWER:
        case ObjectType::ENEMY_SPAWN:
        case ObjectType::ORE_SPAWN:
        case ObjectType::CABIN_EXIT:
            return std::nullopt;
    }
    return std::nullopt;
}

namespace {

// Regla: `type` tiene que aparecer exactamente una vez en la zona.
ValidationCheck require_one(const Zone& zone, ObjectType type, const std::string& where,
                            const std::string& what) {
    const size_t n = zone.count(type);
    std::string error;
    if (n == 0) {
        error = where + ": falta " + what;
    } else if (n > 1) {
        error = where + ": hay más de un/a " + what;
    }
    return {where + ": " + what, error};
}

// Regla: tiene que haber al menos un `type` en la zona.
ValidationCheck require_some(const Zone& zone, ObjectType type, const std::string& where,
                             const std::string& what) {
    const bool ok = zone.count(type) > 0;
    return {where + ": " + what, ok ? "" : where + ": falta " + what};
}

}  // namespace

std::vector<ValidationCheck> check_map(const Map& map) {
    std::vector<ValidationCheck> checks;

    checks.push_back({"Nombre del mundo", map.name.empty() ? "El mundo no tiene nombre" : ""});

    checks.push_back(require_one(map.farm, ObjectType::CABIN, "Granja", "la cabaña"));
    checks.push_back(require_one(map.farm, ObjectType::FARM_GATE, "Granja", "la salida al pueblo"));

    checks.push_back(require_one(map.town, ObjectType::MARKET, "Pueblo", "el mercado"));
    checks.push_back(
            require_one(map.town, ObjectType::COMMUNITY_CENTER, "Pueblo", "el centro comunitario"));
    checks.push_back(require_one(map.town, ObjectType::PIERRE, "Pueblo", "Pierre"));
    checks.push_back(require_one(map.town, ObjectType::MARNIE, "Pueblo", "Marnie"));
    checks.push_back(require_one(map.town, ObjectType::CLINT, "Pueblo", "Clint"));
    checks.push_back(require_one(map.town, ObjectType::ROBIN, "Pueblo", "Robin"));
    checks.push_back(
            require_one(map.town, ObjectType::TOWN_GATE, "Pueblo", "la salida a la granja"));
    checks.push_back(
            require_one(map.town, ObjectType::MINE_ENTRANCE, "Pueblo", "la entrada a la mina"));

    const bool right_levels = map.cave.size() == CAVE_LEVELS;
    checks.push_back({"Caverna: " + std::to_string(CAVE_LEVELS) + " niveles",
                      right_levels ?
                              "" :
                              "Caverna: tiene " + std::to_string(map.cave.size()) +
                                      " niveles y tienen que ser " + std::to_string(CAVE_LEVELS)});

    for (size_t i = 0; i < map.cave.size(); ++i) {
        const std::string level = "Caverna, nivel " + std::to_string(i + 1);
        // El último nivel no tiene siguiente: no necesita escalera.
        if (i + 1 < CAVE_LEVELS) {
            checks.push_back(require_one(map.cave[i], ObjectType::STAIRS, level, "la escalera"));
        }
        checks.push_back(
                require_one(map.cave[i], ObjectType::CAVE_EXIT, level, "la salida de la mazmorra"));
        checks.push_back(
                require_some(map.cave[i], ObjectType::ENEMY_SPAWN, level, "un spawn de enemigos"));
        checks.push_back(
                require_some(map.cave[i], ObjectType::ORE_SPAWN, level, "un spawn de minerales"));
    }

    return checks;
}

std::vector<std::string> validate(const Map& map) {
    std::vector<std::string> errors;
    for (const ValidationCheck& check: check_map(map)) {
        if (!check.ok()) {
            errors.push_back(check.error);
        }
    }
    return errors;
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
