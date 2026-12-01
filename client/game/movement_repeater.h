#ifndef MOVEMENT_REPEATER_H
#define MOVEMENT_REPEATER_H

#include <cstdint>
#include <optional>
#include <vector>

#include "../../common/game/walking.h"
#include "../../common/messages/types.h"

// Decide cuándo mandarle al server un paso del jugador. El server mueve de a
// una baldosa por MoveCommand: para que mantener apretada una tecla haga
// caminar sin parar, mientras haya una dirección apretada se da un paso cada
// lo que dura un paso (el doble si está agotado, ver common/game/walking.h). No usa SDL: recibe el
// tiempo de afuera, así se puede testear.
//
// Si hay varias direcciones apretadas, manda la última que se apretó (al
// soltarla, se vuelve a la anterior).
class MovementRepeater {
    std::vector<Direction> apretadas;  // La última es la que se usa.
    std::optional<uint32_t> ultimo_paso_ms;

public:
    // Lo que tarda un paso normal. PlayerRenderer desliza al personaje en este
    // mismo tiempo, así que un paso termina de dibujarse justo cuando llega el siguiente.
    static constexpr uint32_t DURACION_PASO_MS = STEP_MS;

    void press(Direction direccion);
    void release(Direction direccion);
    // Suelta todas las direcciones (por ejemplo, al abrir el panel de
    // configuración, que se queda con el teclado y no avisaría si se sueltan).
    void clear();

    // La dirección del paso a mandar ahora, o nullopt si no toca ninguno. El
    // primer paso sale apenas se aprieta la tecla, salvo que el anterior haya
    // sido hace menos de DURACION_PASO_MS (así apretar y soltar rápido no
    // permite ir más rápido que caminando).
    // `duracion_paso_ms`: lo que tarda un paso según cómo está el jugador.
    std::optional<Direction> update(uint32_t ahora_ms,
                                    uint32_t duracion_paso_ms = DURACION_PASO_MS);
};

#endif
