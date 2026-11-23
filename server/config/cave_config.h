#ifndef CAVE_CONFIG_H
#define CAVE_CONFIG_H

#include "../game_logic/enemies/enemy.h"

// Los pinches del piso: un ciclo de inactivos y activos (lastiman solo activos).
struct SpikesConfig {
    int inactive_ms;
    int active_ms;
    int damage;
};

// El lanzallamas de la pared: un ciclo de inactivo y activo; activo, dispara
// llamas cada shot_interval_ms. La dirección la da su pared (no es config).
struct FlamethrowerConfig {
    int inactive_ms;
    int active_ms;
    double flame_speed;  // Baldosas por segundo.
    int damage;
    int shot_interval_ms;
};

// Lo que la mina necesita de server.toml para poblar sus niveles. Lo arma
// GameConfig::cave(): así la mina no depende de toda la configuración (que
// incluye al jugador, y el jugador a la mina).
struct CaveConfig {
    EnemyStats skeleton;
    int skeleton_resurrection_ms;
    EnemyStats orc;
    EnemyStats vampire;
    EnemyStats skull;
    double skull_flame_speed;
    SpikesConfig spikes;
    FlamethrowerConfig flamethrower;
};

#endif
