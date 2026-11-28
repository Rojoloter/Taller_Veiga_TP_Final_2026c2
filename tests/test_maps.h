#ifndef TEST_MAPS_H
#define TEST_MAPS_H

#include "common/map/map.h"

// Donde aparece un jugador en test_map(): debajo de la puerta de la cabaña
// (la cabaña es de 5x6 y está en (1, 1)).
constexpr int16_t SPAWN_X = 4;
constexpr int16_t SPAWN_Y = 7;

// Un mapa chico que cumple todas las reglas de validate(). La granja es de
// 10x10, todo pasto salvo la cabaña.
inline Map test_map() {
    Map map{"Mundo", Zone(ZoneKind::FARM, 10, 10), Zone(ZoneKind::TOWN, 30, 15), {}};
    map.farm.add_object({ObjectType::CABIN, 1, 1});
    map.farm.add_object({ObjectType::FARM_GATE, 9, 9});
    map.town.add_object({ObjectType::MARKET, 0, 0});
    map.town.add_object({ObjectType::COMMUNITY_CENTER, 11, 0});
    map.town.add_object({ObjectType::PIERRE, 0, 11});
    map.town.add_object({ObjectType::MARNIE, 1, 11});
    map.town.add_object({ObjectType::CLINT, 2, 11});
    map.town.add_object({ObjectType::ROBIN, 3, 11});
    map.town.add_object({ObjectType::TOWN_GATE, 29, 14});
    map.town.add_object({ObjectType::MINE_ENTRANCE, 25, 14});
    for (size_t i = 0; i < CAVE_LEVELS; ++i) {
        Zone level(ZoneKind::CAVE, 10, 10);
        if (i + 1 < CAVE_LEVELS) {
            level.add_object({ObjectType::STAIRS, 0, 0});
        }
        level.add_object({ObjectType::CAVE_EXIT, 9, 9});
        level.add_object({ObjectType::ENEMY_SPAWN, 5, 5});
        level.add_object({ObjectType::ORE_SPAWN, 3, 3});
        map.cave.push_back(level);
    }
    return map;
}

#endif
