#include "collect_popups.h"

#include <algorithm>
#include <numeric>

namespace {

// Cuánto dura lo ganado esperando a su animal: si no llega, era de otra cosa
// (un regalo, una compra) y no tiene que aparecer sobre ningún animal.
constexpr uint32_t ESPERA_ANIMAL_MS = 1000;

int count_of(const Inventory& inventario, ItemType objeto) {
    return std::accumulate(inventario.begin(), inventario.end(), 0,
                           [objeto](int total, const InventorySlot& slot) {
                               return slot.item == objeto ? total + slot.quantity : total;
                           });
}

ItemType product_of(AnimalKind tipo) {
    return tipo == AnimalKind::COW ? ItemType::MILK : ItemType::EGG;
}

}  // namespace

void CollectPopups::on_inventory(const Inventory& antes, const Inventory& despues, uint32_t ahora) {
    for (const ItemType producto: {ItemType::MILK, ItemType::EGG}) {
        const int diferencia = count_of(despues, producto) - count_of(antes, producto);
        if (diferencia > 0) {
            ganado[producto] += diferencia;
            ganado_en = ahora;
        }
    }
}

void CollectPopups::on_animals(const std::vector<AnimalInfo>& antes,
                               const std::vector<AnimalInfo>& despues, uint32_t ahora) {
    if (ahora - ganado_en > ESPERA_ANIMAL_MS) {
        ganado.clear();
    }
    for (const AnimalInfo& animal: despues) {
        const auto previo =
                std::find_if(antes.begin(), antes.end(),
                             [&animal](const AnimalInfo& a) { return a.id == animal.id; });
        if (previo == antes.end() || !previo->has_product || animal.has_product) {
            continue;  // Es nuevo, no tenía producto, o todavía lo tiene.
        }
        const ItemType producto = product_of(animal.kind);
        int cantidad = 0;
        const auto mio = ganado.find(producto);
        if (mio != ganado.end()) {
            cantidad = mio->second;
            ganado.erase(mio);
        }
        activos.push_back(CollectPopup{animal.pos, producto, cantidad, ahora});
    }
}

const std::vector<CollectPopup>& CollectPopups::active(uint32_t ahora) {
    activos.erase(std::remove_if(activos.begin(), activos.end(),
                                 [ahora](const CollectPopup& p) {
                                     return ahora - p.inicio >= DURACION_MS;
                                 }),
                  activos.end());
    return activos;
}
