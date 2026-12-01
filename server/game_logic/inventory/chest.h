#ifndef CHEST_H
#define CHEST_H

#include "../../../common/messages/types.h"
#include "../../persistance/chest_save_data.h"
#include "../farm/furniture.h"
#include "../world_position.h"

#include "item_inventory.h"

class Chest: public Furniture {
    ItemInventory inventory;

public:
    explicit Chest(WorldPosition position, int width = 1, int height = 1);

    // Restaura el cofre conservando el contenido y la posición de sus slots
    explicit Chest(const ChestSaveData& data);

    ChestSaveData get_save_data() const;

    // Guarda un item de un inventario al cofre
    void store_from(ItemInventory& source, int slot, int quantity);

    // Retira un item del cofre hacia otro inventario
    void withdraw_to(ItemInventory& destination, int slot, int quantity);

    // Devuelve el slot solicitado del cofre, o nullopt si está vacio
    const std::optional<ItemStack>& get_slot(int slot) const;

    // Indica si el cofre está vacío.
    bool is_empty() const;

    // Deshabilito copia
    Chest(const Chest&) = delete;
    Chest& operator=(const Chest&) = delete;

    // Habilito movimiento
    Chest(Chest&&) noexcept = default;
    Chest& operator=(Chest&&) noexcept = default;
};

#endif
