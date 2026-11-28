#include "chest.h"

#include "../../server_error.h"

Chest::Chest(const WorldPosition position, const int width, const int height):
        Furniture(position, width, height), inventory(static_cast<int>(CHEST_SLOTS)) {}

Chest::Chest(const ChestSaveData& data):
        Furniture(data.position, data.width, data.height), inventory(data.inventory) {
    if (inventory.get_capacity() != static_cast<int>(CHEST_SLOTS)) {
        throw InvalidIndexError();
    }
}

ChestSaveData Chest::get_save_data() const {
    ChestSaveData data{.position = get_position(),
                       .width = get_width(),
                       .height = get_height(),
                       .inventory = {}};

    for (int slot = 0; slot < inventory.get_capacity(); slot++) {
        data.inventory.push_back(inventory.get_slot(slot));
    }

    return data;
}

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
