#include "server/handlers/gift_handler.h"

#include <algorithm>
#include <cstdlib>
#include <utility>

#include "common/game/item_names.h"
#include "common/messages/player_events.h"

#include "server/server_error.h"

namespace {

// Distancia máxima (en baldosas, también en diagonal) para dar un regalo: la
// misma que para cualquier acción (MAX_REACH de ActionHandler).
constexpr int ALCANCE = 1;

TargetedEvent notice(PlayerId id, const std::string& texto) {
    return to_player(id, ChatMessageEvent{ChatKind::SYSTEM, "", texto});
}

}  // namespace

GiftHandler::GiftHandler(Game& game): game(game) {}

void GiftHandler::add_player(PlayerId id, const std::string& name) {
    names[id] = name.empty() ? "Jugador " + std::to_string(id) : name;
}

const std::string& GiftHandler::name_of(PlayerId id) const { return names.at(id); }

bool GiftHandler::is_giving(PlayerId sender) const {
    return std::any_of(pending.begin(), pending.end(), [sender](const auto& par) {
        return par.second.oferta->get_sender_id() == sender;
    });
}

std::vector<TargetedEvent> GiftHandler::remove_player(PlayerId id) {
    std::vector<TargetedEvent> eventos;
    const auto recibido = pending.find(id);
    if (recibido != pending.end()) {
        const PlayerId sender = recibido->second.oferta->get_sender_id();
        eventos.push_back(notice(sender, name_of(id) + " se fue: tu regalo se canceló."));
        pending.erase(recibido);
    }
    for (auto it = pending.begin(); it != pending.end();) {
        if (it->second.oferta->get_sender_id() == id) {
            eventos.push_back(to_player(it->first, GiftClosedEvent{}));
            eventos.push_back(notice(it->first, name_of(id) + " se fue: su regalo se canceló."));
            it = pending.erase(it);
        } else {
            ++it;
        }
    }
    names.erase(id);
    return eventos;
}

std::vector<TargetedEvent> GiftHandler::offer(PlayerId sender, const OfferGiftCommand& command) {
    if (!game.can_act(sender)) {
        return {};
    }
    const PlayerId receiver = command.receiver;
    if (receiver == sender || names.count(receiver) == 0) {
        return {notice(sender, "No hay nadie ahí para darle el regalo.")};
    }
    const Position yo = game.get_player_position(sender);
    const Position otro = game.get_player_position(receiver);
    const bool al_lado = std::abs(yo.x - otro.x) <= ALCANCE && std::abs(yo.y - otro.y) <= ALCANCE;
    if (!(game.get_player_zone_id(sender) == game.get_player_zone_id(receiver)) || !al_lado) {
        return {notice(sender, "Acercate a " + name_of(receiver) + " para darle el regalo.")};
    }
    if (pending.count(receiver) > 0) {
        return {notice(sender, name_of(receiver) + " ya tiene un regalo esperando respuesta.")};
    }
    if (is_giving(sender)) {
        return {notice(sender, "Ya ofreciste un regalo: esperá a que te respondan.")};
    }

    std::unique_ptr<GiftOffer> oferta;
    try {
        oferta = std::make_unique<GiftOffer>(game.get_player(sender), game.get_player(receiver),
                                             command.slot, command.quantity);
    } catch (const InvalidItemError&) {
        return {notice(sender, "Las herramientas y la cama no se pueden regalar.")};
    } catch (const EmptySlotError&) {
        return {notice(sender, "Elegí en la barra lo que querés regalar.")};
    } catch (const GameLogicError&) {
        return {notice(sender, "No tenés esa cantidad para regalar.")};
    }

    const InventorySlot slot = game.get_inventory(sender).at(command.slot);
    std::string descripcion = describe_items(slot.item, command.quantity, slot.quality);
    std::vector<TargetedEvent> eventos{
            to_player(receiver, GiftOfferedEvent{sender, name_of(sender), slot.item,
                                                 command.quantity, slot.quality}),
            notice(sender, "Le ofreciste " + descripcion + " a " + name_of(receiver) +
                                   ". Esperando su respuesta...")};
    pending[receiver] = Pending{std::move(oferta), std::move(descripcion)};
    return eventos;
}

std::vector<TargetedEvent> GiftHandler::answer(PlayerId receiver,
                                               const AnswerGiftCommand& command) {
    const auto it = pending.find(receiver);
    if (it == pending.end()) {
        return {notice(receiver, "No tenés ningún regalo esperando respuesta.")};
    }
    // Con cualquier respuesta (o error) el regalo deja de estar pendiente.
    Pending regalo = std::move(it->second);
    pending.erase(it);
    const PlayerId sender = regalo.oferta->get_sender_id();
    const std::string& de = name_of(sender);
    const std::string& para = name_of(receiver);

    if (!command.accept) {
        regalo.oferta->reject(game.get_player(receiver));
        return {notice(sender, para + " rechazó tu regalo."),
                notice(receiver, "Rechazaste el regalo de " + de + ".")};
    }
    try {
        regalo.oferta->accept(game.get_player(sender), game.get_player(receiver));
    } catch (const FullInventoryError&) {
        return {notice(receiver, "No tenés lugar en el inventario para el regalo de " + de + "."),
                notice(sender, para + " no tenía lugar para tu regalo.")};
    } catch (const GameLogicError&) {
        // Mientras esperaba, el que regalaba usó, vendió o movió lo que regalaba.
        return {notice(receiver, de + " ya no tiene lo que te quería regalar."),
                notice(sender, "Tu regalo a " + para + " se canceló: ya no tenías " +
                                       regalo.descripcion + ".")};
    }
    return {to_player(receiver, InventoryUpdatedEvent{game.get_inventory(receiver)}),
            to_player(sender, InventoryUpdatedEvent{game.get_inventory(sender)}),
            notice(receiver, "Recibiste " + regalo.descripcion + " de " + de + "."),
            notice(sender, para + " aceptó tu regalo: " + regalo.descripcion + ".")};
}
