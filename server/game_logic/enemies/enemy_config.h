#ifndef ENEMY_CONFIG_H
#define ENEMY_CONFIG_H

#include "../traps/flamethrower_trap.h"

#include "enemy.h"

// Estadísticas de los enemigos y las trampas de la mina
// TODO: temporal, despues hay que sacarlas del .toml.
namespace enemy_config {

// daño, vida, velocidad (baldosas/s), rango de ataque (baldosas), intervalo entre ataques (ms)
constexpr EnemyStats SKELETON{8, 30, 1.5, 1.0, 1200};
constexpr EnemyStats ORC{10, 40, 1.8, 1.0, 1000};
constexpr EnemyStats VAMPIRE{12, 50, 2.0, 1.0, 900};
// La calavera no se mueve: el rango es hasta dónde dispara.
constexpr EnemyStats SKULL{10, 1, 1.0, 6.0, 2000};

constexpr int SKELETON_RESURRECTION_MS = 10000;
constexpr double SKULL_FLAME_SPEED = 4.0;

constexpr int SPIKES_INACTIVE_MS = 2000;
constexpr int SPIKES_ACTIVE_MS = 1000;
constexpr int SPIKES_DAMAGE = 10;

constexpr int FLAMETHROWER_INACTIVE_MS = 3000;
constexpr int FLAMETHROWER_ACTIVE_MS = 2000;
constexpr double FLAMETHROWER_FLAME_SPEED = 4.0;
constexpr int FLAMETHROWER_DAMAGE = 8;
constexpr int FLAMETHROWER_SHOT_INTERVAL_MS = 500;

}  // namespace

#endif
