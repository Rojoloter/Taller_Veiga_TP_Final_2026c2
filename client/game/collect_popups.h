#ifndef COLLECT_POPUPS_H
#define COLLECT_POPUPS_H

#include <cstdint>
#include <map>
#include <vector>

#include "../../common/messages/types.h"
#include "../../common/messages/world_events.h"

// Un producto recién recolectado: su ícono sube desde el animal y desaparece.
struct CollectPopup {
    Position pos;   // La baldosa del animal.
    ItemType item;  // MILK o EGG.
    int cantidad;   // Cuánto ganó mi inventario; 0 si recolectó otro jugador.
    uint32_t inicio;
};

// Decide cuándo aparece un ícono de leche o de huevo sobre un animal: cuando el
// animal deja de tener producto (alguien lo recolectó). No usa SDL, para poder
// testearla: los tiempos son ms de SDL_GetTicks.
//
// El server no dice cuántos huevos había: la cantidad sale de lo que ganó mi
// inventario justo antes (el inventario llega antes que los animales). Si lo
// recolectó otro jugador, el ícono aparece sin cantidad.
class CollectPopups {
    // Lo que ganó mi inventario y todavía no se asoció a ningún animal.
    std::map<ItemType, int> ganado;
    uint32_t ganado_en = 0;
    std::vector<CollectPopup> activos;

public:
    static constexpr uint32_t DURACION_MS = 900;

    // Antes de aplicar un INVENTORY_UPDATED: anota cuánta leche y cuántos
    // huevos ganó mi inventario.
    void on_inventory(const Inventory& antes, const Inventory& despues, uint32_t ahora);

    // Antes de aplicar un ANIMALS: un ícono por cada animal que dejó de tener producto.
    void on_animals(const std::vector<AnimalInfo>& antes, const std::vector<AnimalInfo>& despues,
                    uint32_t ahora);

    // Los que se ven en `ahora` (saca los que ya terminaron).
    const std::vector<CollectPopup>& active(uint32_t ahora);
};

#endif
