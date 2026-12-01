#ifndef SELECTED_ITEM_LABEL_H
#define SELECTED_ITEM_LABEL_H

#include <cstddef>
#include <cstdint>
#include <string>

#include "../../common/messages/types.h"

// El nombre del objeto elegido en la barra, que aparece un momento arriba de
// la barra al elegirlo ("Carbón x5"): así se sabe qué es cada ícono.
//
// Aparece cuando cambia el casillero elegido o el objeto que hay en él (por
// ejemplo, al levantar un mineral en el casillero elegido). Un casillero
// vacío no muestra nada. No usa SDL, para poder testearla: los tiempos son ms
// de SDL_GetTicks.
class SelectedItemLabel {
    size_t slot_visto = 0;
    ItemType objeto_visto = ItemType::NONE;
    std::string texto;
    uint32_t desde = 0;

public:
    static constexpr uint32_t DURACION_MS = 1000;

    // Se llama en cada frame con el casillero elegido y lo que tiene.
    void update(size_t slot, const InventorySlot& contenido, uint32_t ahora);

    // El texto a mostrar en `ahora`, o vacío si no hay que mostrar nada.
    std::string text(uint32_t ahora) const;
};

#endif
