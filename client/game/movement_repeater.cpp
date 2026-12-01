#include "movement_repeater.h"

#include <algorithm>

void MovementRepeater::press(Direction direccion) {
    release(direccion);
    apretadas.push_back(direccion);
}

void MovementRepeater::release(Direction direccion) {
    apretadas.erase(std::remove(apretadas.begin(), apretadas.end(), direccion), apretadas.end());
}

void MovementRepeater::clear() { apretadas.clear(); }

std::optional<Direction> MovementRepeater::update(uint32_t ahora_ms, uint32_t duracion_paso_ms) {
    if (apretadas.empty()) {
        return std::nullopt;
    }
    if (ultimo_paso_ms && ahora_ms - *ultimo_paso_ms < duracion_paso_ms) {
        return std::nullopt;
    }
    ultimo_paso_ms = ahora_ms;
    return apretadas.back();
}
