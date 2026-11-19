#ifndef ITEM_INVENTORY_H
#define ITEM_INVENTORY_H
#include <optional>
#include <vector>

#include "item_stack.h"


class ItemInventory {
    std::vector<std::optional<ItemStack>> slots; //Nullopt representa que no hay objeto en ese slot del inventario

    //Metodo privado que se usa antes de agregar un item. Si no hay espacio suficiente en el inventario para
    //agregar la cantidad pedida de dicho item, se lanza error y no se modifica ningun slot preexistente
    void check_available_space(const Item& item, int quantity) const;

public:
    explicit ItemInventory(int capacity);

    //Agrega un item al inventario
    void add_item(const Item& item, int quantity);

    //Borra una cantidad de items del slot determinado, y los devuelve. Si el slot estaba vacío, lanza error
    ItemStack remove_item(int slot, int quantity);

    //Devuelve los items que ocupan determinado slot del inventario. Si el slot estaba vacio, devuelve nullopt
    const std::optional<ItemStack>& get_slot(int slot) const;

    //Devuelve la capacidad del inventario
    int get_capacity() const;

    //Transfiere una cantidad de items de un determinado slot a otro inventario.
    //No permite transferir al mismo inventario
    void transfer_to(ItemInventory& destination, int slot, int quantity);

    //Indica si el inventario está vacío
    bool is_empty() const;

    //Agrega todos los items, o conserva el inventario original si falla
    void add_items(const std::vector<ItemStack>& items);
};


#endif