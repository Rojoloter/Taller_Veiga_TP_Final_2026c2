#ifndef MAP_OBJECTS_H
#define MAP_OBJECTS_H

#include <cstddef>
#include <cstdint>

// Lo que puede haber en una casilla del mapa (el suelo y los objetos) y las
// reglas de cada tipo: cuánto ocupa, en qué zona va, si se camina encima.

// Capa de suelo: qué hay en cada casilla.
enum class GroundType : uint8_t { GRASS, DIRT, WATER, STONE, PATH, WALL };

// Capa de objetos: lo que se coloca encima del suelo.
// TODO: agregar todos los objetos
enum class ObjectType : uint8_t {
    CABIN,
    MARKET,
    COMMUNITY_CENTER,
    PIERRE,
    MARNIE,
    CLINT,
    ROBIN,
    STAIRS,
    TREE,
    ROCK,
    FARM_GATE,      // granja -> pueblo
    TOWN_GATE,      // pueblo -> granja
    MINE_ENTRANCE,  // pueblo -> nivel 1 de la mazmorra
    CAVE_EXIT,      // cualquier nivel -> pueblo
    SPIKES,
    FLAMETHROWER,
    ENEMY_SPAWN,
    ORE_SPAWN,
    CABIN_EXIT,
};

// Qué parte del mundo es una zona.
enum class ZoneKind : uint8_t { FARM, TOWN, CAVE, CABIN };

// Suelo con el que arranca una zona
GroundType default_ground(ZoneKind kind);

// Casillas que ocupa un objeto.
struct ObjectSize {
    uint8_t width;
    uint8_t height;
};

// Reglas de cada tipo de objeto.
ObjectSize object_size(ObjectType type);
bool allowed_in(ObjectType type, ZoneKind kind);
size_t max_count(ObjectType type);
bool is_walkable(GroundType ground);
bool blocks_movement(ObjectType type);

// Un objeto colocado en la grilla. La posición es la esquina superior izquierda.
struct MapObject {
    ObjectType type;
    int16_t x;
    int16_t y;
};

#endif
