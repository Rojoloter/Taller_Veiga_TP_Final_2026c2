#ifndef MESSAGES_MINE_EVENTS_H
#define MESSAGES_MINE_EVENTS_H

#include <cstdint>
#include <vector>

#include "../game/mineral_type.h"

#include "types.h"

// Servidor -> Cliente: lo que hay en cada nivel de la mina (rocas, enemigos,
// botín, llamas, cofres abandonados y sangre). Cada evento trae el nivel y la
// lista entera, y se manda cuando algo cambia.

struct RockInfo {
    Position pos;
    MineralType mineral;
};

struct RocksEvent {
    uint8_t level;
    std::vector<RockInfo> rocks;
};

enum class EnemyType : uint8_t {
    SKELETON = 0,
    ORC = 1,
    VAMPIRE_WOMAN = 2,
    VAMPIRE_MAN = 3,
    SKULL = 4,
};

struct EnemyInfo {
    uint16_t id;
    EnemyType type;
    Position pos;
    bool alive;
    // Para la barra de vida que se dibuja sobre cada enemigo.
    uint16_t health = 0;
    uint16_t max_health = 0;
    // Está en rango de ataque cuerpo a cuerpo de algún jugador ahora mismo:
    // el cliente lo anima atacando en vez de parado quieto. La calavera (que
    // ataca a distancia) no usa este campo.
    bool attacking = false;
};

struct EnemiesEvent {
    uint8_t level;
    std::vector<EnemyInfo> enemies;
};

struct LootEvent {
    uint8_t level;
    std::vector<Position> drops;
};

enum class FlameColor : uint8_t { BLUE = 0, GREEN = 1 };

struct FlameInfo {
    Position pos;
    FlameColor color;
};

struct FlamesEvent {
    uint8_t level;
    std::vector<FlameInfo> flames;
};

struct MineChestInfo {
    Position pos;
    bool opened;
};

struct MineChestsEvent {
    uint8_t level;
    std::vector<MineChestInfo> chests;
};

struct BloodEvent {
    uint8_t level;
    std::vector<Position> stains;
};

#endif
