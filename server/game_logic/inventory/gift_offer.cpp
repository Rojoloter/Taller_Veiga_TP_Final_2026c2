#include "gift_offer.h"

#include "../../server_error.h"

GiftOffer::GiftOffer(const Player& sender, const Player& receiver, const int slot,
                     const int quantity):
        sender_id(sender.get_id()),
        receiver_id(receiver.get_id()),
        source_slot(slot),
        gift(read_gift(sender, slot, quantity)),
        pending(true) {
    if (sender_id == receiver_id) {
        throw InvalidGiftError();
    }
}

ItemStack GiftOffer::read_gift(const Player& sender, const int slot, const int quantity) {
    if (quantity <= 0) {
        throw InvalidQuantityError();
    }
    const std::optional<ItemStack>& selected = sender.get_inventory().get_slot(slot);
    if (!selected.has_value()) {
        throw EmptySlotError();
    }
    if (!selected->item.can_be_given()) {
        throw InvalidItemError();
    }
    if (quantity > selected->quantity) {
        throw InsufficientItemsError();
    }
    return ItemStack{selected->item, quantity};
}

void GiftOffer::accept(Player& sender, Player& receiver) {
    if (!pending || sender.get_id() != sender_id || receiver.get_id() != receiver_id) {
        throw InvalidGiftError();
    }
    const std::optional<ItemStack>& selected = sender.get_inventory().get_slot(source_slot);
    if (!selected.has_value()) {
        throw EmptySlotError();
    }
    if (!selected->item.can_stack_with(gift.item)) {
        throw InvalidGiftError();
    }
    if (selected->quantity < gift.quantity) {
        throw InsufficientItemsError();
    }
    sender.get_inventory().transfer_to(receiver.get_inventory(), source_slot, gift.quantity);
    pending = false;
}

void GiftOffer::reject(const Player& receiver) {
    if (!pending || receiver.get_id() != receiver_id) {
        throw InvalidGiftError();
    }
    pending = false;
}

bool GiftOffer::is_pending() const { return pending; }

PlayerId GiftOffer::get_sender_id() const { return sender_id; }

PlayerId GiftOffer::get_receiver_id() const { return receiver_id; }

const ItemStack& GiftOffer::get_gift() const { return gift; }
