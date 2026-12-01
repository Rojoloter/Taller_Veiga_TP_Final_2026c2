#ifndef WALKING_H
#define WALKING_H

#include <cstdint>

#include "../messages/player_events.h"

// Cuánto tarda un jugador en dar un paso (una baldosa). Agotado (10% de
// energía o menos) camina a la mitad de velocidad: el paso tarda el doble
// (enunciado). El cliente manda los pasos a este ritmo y desliza a cada
// jugador en este tiempo; el server no acepta pasos más rápidos.
constexpr uint32_t STEP_MS = 150;
constexpr uint32_t EXHAUSTED_STEP_MS = STEP_MS * 2;

constexpr uint32_t step_duration_ms(PlayerCondition condicion) {
    return condicion == PlayerCondition::EXHAUSTED ? EXHAUSTED_STEP_MS : STEP_MS;
}

#endif
