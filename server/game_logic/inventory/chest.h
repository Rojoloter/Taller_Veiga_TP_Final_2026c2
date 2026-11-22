#ifndef CHEST_H
#define CHEST_H

#include "item_inventory.h"
#include "../world_position.h"

class Chest {
    static constexpr int CHEST_CAPACITY = 30;

    WorldPosition position;
    ItemInventory inventory;

public:
    explicit Chest(WorldPosition position);

    //Guarda un item de un inventario al cofre
    void store_from(ItemInventory& source, int slot, int quantity);

    //Retira un item del cofre hacia otro inventario
    void withdraw_to(ItemInventory& destination, int slot, int quantity);

    //Devuelve el slot solicitado del cofre, o nullopt si está vacio
    const std::optional<ItemStack>& get_slot(int slot) const;

    //Devuelve la posición del cofre en el mundo
    WorldPosition get_position() const;

    //Indica si el cofre está vacío.
    bool is_empty() const;

    // Deshabilito copia
    Chest(const Chest&) = delete;
    Chest& operator=(const Chest&) = delete;

    // Habilito movimiento
    Chest(Chest&&) noexcept = default;
    Chest& operator=(Chest&&) noexcept = default;

    //Destructor
    virtual ~Chest() = default;
};

#endif
