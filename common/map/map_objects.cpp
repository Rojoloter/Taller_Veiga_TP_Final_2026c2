#include "map_objects.h"

#include <limits>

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
