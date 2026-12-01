#ifndef MESSAGES_TYPES_H
#define MESSAGES_TYPES_H

#include <array>
#include <cstddef>
#include <cstdint>

// Los tipos básicos que usan los mensajes entre cliente y servidor (y buena
// parte del juego): ids, direcciones, objetos y su calidad, el inventario y las
// posiciones en baldosas.

using PlayerId = uint8_t;
using HairstyleId = uint8_t;
enum class Direction : uint8_t {
    UP = 0,
    DOWN = 1,
    LEFT = 2,
    RIGHT = 3,
};
enum class ItemType : uint8_t {
    NONE,
    PICKAXE,
    WATERING_CAN,
    SHOVEL,
    SWORD,

    STRAWBERRY,
    GREEN_ONION,
    POTATO,
    PUMPKIN,

    STRAWBERRY_SEED,
    GREEN_ONION_SEED,
    POTATO_SEED,
    PUMPKIN_SEED,

    COAL,
    LAPIS_LAZULI,
    SILVER,
    GOLD,

    MILK,
    EGG,
    BED,
    CHEST,

    CHAIR,
    TABLE,
    LAMP,
    RUG,
    PLANT,
    BOOKCASE,
    PAINTING
};
// El último ItemType, para validar los que llegan por la red. Si se agrega uno
// al final del enum, hay que cambiarlo acá.
constexpr ItemType LAST_ITEM_TYPE = ItemType::PAINTING;

// Calidad de un objeto. Solo los cultivos cosechados tienen calidad; el resto
// (herramientas, semillas, minerales...) va con NONE.
enum class ItemQuality : uint8_t {
    NONE = 0,
    BASE = 1,        // sin particularidad visual
    GOOD = 2,        // símbolo plateado
    EXCELLENT = 3,   // símbolo dorado
    INCREDIBLE = 4,  // símbolo violeta
    PERFECT = 5,     // contorno blanco
};

struct InventorySlot {
    ItemType item = ItemType::NONE;
    uint8_t quantity = 0;
    ItemQuality quality = ItemQuality::NONE;
};

constexpr size_t INVENTORY_SLOTS = 9;
// Casilleros de un cofre (enunciado: 30 objetos distintos).
constexpr size_t CHEST_SLOTS = 30;

// Posición en baldosas (no en píxeles): el cliente la convierte al dibujar.
struct Position {
    int16_t x;
    int16_t y;
};

using Inventory = std::array<InventorySlot, INVENTORY_SLOTS>;

using ChestContents = std::array<InventorySlot, CHEST_SLOTS>;

#endif
