#ifndef GIFT_OFFER_H
#define GIFT_OFFER_H

#include "../../../common/messages/types.h"
#include "../player.h"

#include "item_stack.h"

class GiftOffer {
    PlayerId sender_id;
    PlayerId receiver_id;
    int source_slot;
    ItemStack gift;
    bool pending;

    // Lee y valida el item y la cantidad que se quieren ofrecer
    static ItemStack read_gift(const Player& sender, int slot, int quantity);

public:
    GiftOffer(const Player& sender, const Player& receiver, int slot, int quantity);

    // Acepta la oferta y transfiere el regalo
    void accept(Player& sender, Player& receiver);

    // Rechaza la oferta sin modificar inventarios
    void reject(const Player& receiver);

    // Indica si el regalo está pendiente de ser aceptado/rechazado
    bool is_pending() const;

    // Devuelve el ID del jugador mandando el regalo
    PlayerId get_sender_id() const;

    // Devuelve el ID del jugador recibiendo el regalo
    PlayerId get_receiver_id() const;

    // Devuelve el item que se quiere regalar
    const ItemStack& get_gift() const;

    // Deshabilita copia
    GiftOffer(const GiftOffer&) = delete;
    GiftOffer& operator=(const GiftOffer&) = delete;
};

#endif
