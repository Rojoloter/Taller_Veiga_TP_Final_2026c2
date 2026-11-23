#include "chest.h"

Chest::Chest(const WorldPosition position, const int width, const int height):
        Furniture(position, width, height), inventory(static_cast<int>(CHEST_SLOTS)) {}

void Chest::store_from(ItemInventory& source, const int slot, const int quantity) {
    source.transfer_to(inventory, slot, quantity);
}

void Chest::withdraw_to(ItemInventory& destination, const int slot, const int quantity) {
    inventory.transfer_to(destination, slot, quantity);
}

const std::optional<ItemStack>& Chest::get_slot(const int slot) const {
    return inventory.get_slot(slot);
}

bool Chest::is_empty() const { return inventory.is_empty(); }
