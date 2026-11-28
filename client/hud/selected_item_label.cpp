#include "selected_item_label.h"

#include <cctype>

#include "../../common/game/item_names.h"

void SelectedItemLabel::update(size_t slot, const InventorySlot& contenido, uint32_t ahora) {
    if (slot == slot_visto && contenido.item == objeto_visto) {
        return;  // Nada nuevo: si se está mostrando, sigue hasta que se cumpla el tiempo.
    }
    slot_visto = slot;
    objeto_visto = contenido.item;
    desde = ahora;
    texto = describe_items(contenido.item, contenido.quantity, contenido.quality);
    if (!texto.empty()) {
        // Todos los nombres empiezan con una letra sin tilde: alcanza con toupper.
        texto[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(texto[0])));
    }
}

std::string SelectedItemLabel::text(uint32_t ahora) const {
    return ahora - desde < DURACION_MS ? texto : "";
}
