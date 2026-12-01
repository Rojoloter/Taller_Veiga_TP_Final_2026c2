#ifndef ITEM_INVENTORY_H
#define ITEM_INVENTORY_H
#include <optional>
#include <vector>

#include "item_stack.h"


class ItemInventory {
    std::vector<std::optional<ItemStack>>
            slots;  // Nullopt representa que no hay objeto en ese slot del inventario

public:
    // Crea un inventario vacío de la capacidad especificada
    explicit ItemInventory(int capacity);

    // Restaura un inventario conservando las posiciones de todos sus slots
    explicit ItemInventory(const std::vector<std::optional<ItemStack>>& saved_slots);

    // Agrega un item al inventario
    void add_item(const Item& item, int quantity);

    // Borra una cantidad de items del slot determinado, y los devuelve. Si el slot estaba vacío,
    // lanza error
    ItemStack remove_item(int slot, int quantity);

    // Devuelve los items que ocupan determinado slot del inventario. Si el slot estaba vacio,
    // devuelve nullopt
    const std::optional<ItemStack>& get_slot(int slot) const;

    // Devuelve la capacidad del inventario
    int get_capacity() const;

    // Transfiere una cantidad de items de un determinado slot a otro inventario.
    // No permite transferir al mismo inventario
    void transfer_to(ItemInventory& destination, int slot, int quantity);

    // Indica si el inventario está vacío
    bool is_empty() const;

    // Agrega todos los items, o conserva el inventario original si falla
    void add_items(const std::vector<ItemStack>& items);

    // Comprueba que toda la cantiad de cierto item entre en el inventario.
    // Si no hay espacio suficiente en el inventario para agregar la cantidad pedida,
    // se lanza error y no se modifica ningun slot
    void check_available_space(const Item& item, int quantity) const;
};


#endif
