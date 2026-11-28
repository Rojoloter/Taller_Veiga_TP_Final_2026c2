#ifndef LOOT_DROP_H
#define LOOT_DROP_H

#include "enemy.h"

class Player;  // Para evitar dependencias circulares

class LootDrop {
    WorldPosition position;
    EnemyLoot loot;
    bool collected;

public:
    LootDrop(WorldPosition position, const EnemyLoot& loot);

    // Entrega el loot al jugador. Si el inventario no tiene espacio, conserva toda la recompensa
    void collect_by(Player& player);

    // Indica si el loot ya fue agarrado
    bool is_collected() const;

    // Devuelve la posicion del loot en el mundo
    WorldPosition get_position() const;

    // Deshabilito copia
    LootDrop(const LootDrop&) = delete;
    LootDrop& operator=(const LootDrop&) = delete;

    // Habilito movimiento
    LootDrop(LootDrop&&) = default;
    LootDrop& operator=(LootDrop&&) = default;
};

#endif
