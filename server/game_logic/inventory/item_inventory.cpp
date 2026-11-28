#include "item_inventory.h"

#include <algorithm>
#include <utility>

#include "../../server_error.h"

ItemInventory::ItemInventory(const int capacity) {
    if (capacity <= 0) {
        throw InvalidIndexError();
    }
    slots = std::vector<std::optional<ItemStack>>(capacity, std::nullopt);
}

ItemInventory::ItemInventory(const std::vector<std::optional<ItemStack>>& saved_slots):
        slots(saved_slots) {
    if (slots.empty()) {
        throw InvalidIndexError();
    }
    for (const std::optional<ItemStack>& slot: slots) {
        if (!slot.has_value()) {
            continue;
        }
        if (slot->quantity <= 0 || slot->quantity > slot->item.get_stack_limit()) {
            throw InvalidQuantityError();
        }
    }
}

void ItemInventory::check_available_space(const Item& item, const int quantity) const {
    if (quantity <= 0) {
        throw InvalidQuantityError();
    }
    int remaining = quantity;
    const int stack_limit = item.get_stack_limit();
    for (const std::optional<ItemStack>& slot: slots) {
        int available = 0;
        if (!slot.has_value()) {
            available = stack_limit;
        } else if (slot->item.can_stack_with(item)) {
            available = stack_limit - slot->quantity;
        }
        if (available >= remaining) {
            return;
        }
        remaining -= available;
    }
    throw FullInventoryError();
}

void ItemInventory::add_item(const Item& item, const int quantity) {
    if (quantity <= 0) {
        throw InvalidQuantityError();
    }
    check_available_space(item, quantity);
    int remaining = quantity;
    const int stack_limit = item.get_stack_limit();
    for (std::optional<ItemStack>& slot: slots) {
        if (!slot.has_value() || !slot->item.can_stack_with(item)) {
            continue;
        }
        const int available = stack_limit - slot->quantity;
        const int added = std::min(available, remaining);
        slot->quantity += added;
        remaining -= added;
        if (remaining == 0) {
            return;
        }
    }
    for (std::optional<ItemStack>& slot: slots) {
        if (slot.has_value()) {
            continue;
        }
        const int added = std::min(stack_limit, remaining);
        slot = ItemStack{item, added};
        remaining -= added;
        if (remaining == 0) {
            return;
        }
    }
}
ItemStack ItemInventory::remove_item(const int slot, const int quantity) {
    if (slot < 0 || slot >= get_capacity()) {
        throw InvalidIndexError();
    }
    if (quantity <= 0) {
        throw InvalidQuantityError();
    }
    if (slots[slot] == std::nullopt) {
        throw EmptySlotError();
    }
    if (slots[slot]->quantity < quantity) {
        throw InsufficientItemsError();
    }
    const Item item = slots[slot]->item;
    if (quantity == slots[slot]->quantity) {
        slots[slot] = std::nullopt;
    } else {
        slots[slot]->quantity -= quantity;
    }
    return ItemStack{item, quantity};
}

const std::optional<ItemStack>& ItemInventory::get_slot(const int slot) const {
    if (slot < 0 || slot >= get_capacity()) {
        throw InvalidIndexError();
    }
    return slots[slot];
}

int ItemInventory::get_capacity() const { return static_cast<int>(slots.size()); }

void ItemInventory::transfer_to(ItemInventory& destination, const int slot, const int quantity) {
    if (&destination == this) {
        throw SameInventoryError();
    }
    if (slot < 0 || slot >= get_capacity()) {
        throw InvalidIndexError();
    }
    if (quantity <= 0) {
        throw InvalidQuantityError();
    }
    if (!slots[slot].has_value()) {
        throw EmptySlotError();
    }
    if (quantity > slots[slot]->quantity) {
        throw InsufficientItemsError();
    }
    const Item item = slots[slot]->item;
    destination.add_item(item, quantity);
    remove_item(slot, quantity);
}

bool ItemInventory::is_empty() const {
    for (const std::optional<ItemStack>& slot: slots) {
        if (slot.has_value()) {
            return false;
        }
    }
    return true;
}

void ItemInventory::add_items(const std::vector<ItemStack>& items) {
    ItemInventory updated = *this;
    for (const ItemStack& stack: items) {
        updated.add_item(stack.item, stack.quantity);
    }
    slots = std::move(updated.slots);
}
