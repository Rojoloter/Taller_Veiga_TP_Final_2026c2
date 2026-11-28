#ifndef GIFT_HANDLER_H
#define GIFT_HANDLER_H

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "common/messages/commands.h"
#include "common/messages/types.h"
#include "server/game_logic/game.h"
#include "server/game_logic/inventory/gift_offer.h"

#include "server/match/targeted_event.h"

/*
 * Regalos entre jugadores: uno le ofrece a otro el objeto de un slot (click
 * sobre el otro con el objeto elegido) y el otro lo acepta o lo rechaza. La
 * validación y la transferencia son de GiftOffer; acá se decide quién puede
 * regalarle a quién y se arman los avisos.
 *
 * Reglas: hay que estar en la misma zona y al lado del otro (a lo sumo una
 * baldosa, como cualquier acción). Cada jugador tiene a lo sumo un regalo
 * pendiente por recibir y uno por dar. Las herramientas y la cama no se
 * regalan (Item::can_be_given).
 */
class GiftHandler {
    // Un regalo esperando respuesta, con su descripción para los avisos.
    struct Pending {
        std::unique_ptr<GiftOffer> oferta;
        std::string descripcion;  // "papa (excelente) x3"
    };

    Game& game;
    std::map<PlayerId, std::string> names;
    // Por quién lo recibe.
    std::map<PlayerId, Pending> pending;

    const std::string& name_of(PlayerId id) const;
    bool is_giving(PlayerId sender) const;

public:
    explicit GiftHandler(Game& game);

    void add_player(PlayerId id, const std::string& name);
    // Cancela los regalos pendientes del jugador que se fue y avisa al otro.
    std::vector<TargetedEvent> remove_player(PlayerId id);

    // El jugador le ofrece un regalo a otro. Al otro le llega un GIFT_OFFERED;
    // si no se puede, el que lo ofrecía recibe un aviso de por qué.
    std::vector<TargetedEvent> offer(PlayerId sender, const OfferGiftCommand& command);

    // El jugador acepta o rechaza el regalo que le ofrecieron.
    std::vector<TargetedEvent> answer(PlayerId receiver, const AnswerGiftCommand& command);

    GiftHandler(const GiftHandler&) = delete;
    GiftHandler& operator=(const GiftHandler&) = delete;
};

#endif
