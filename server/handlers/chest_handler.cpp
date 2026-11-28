#include "server/handlers/chest_handler.h"

#include <cstdlib>
#include <string>
#include <utility>

#include "common/messages/player_events.h"

#include "server/server_error.h"

namespace {

// Distancia máxima (en baldosas, también en diagonal) para usar un cofre: la
// misma que para cualquier acción (MAX_REACH de ActionHandler).
constexpr int ALCANCE = 1;

TargetedEvent notice(PlayerId id, const std::string& texto) {
    return to_player(id, ChatMessageEvent{ChatKind::SYSTEM, "", texto});
}

// Los cofres de una zona: los de la granja o los de la cabaña.
const std::vector<Chest>& chests_in(const Game& game, ZoneKind zona) {
    return zona == ZoneKind::CABIN ? game.get_farm().get_cabin().get_chests() :
                                     game.get_farm().get_chests();
}

}  // namespace

ChestHandler::ChestHandler(Game& game): game(game) {}

std::optional<ChestHandler::ChestRef> ChestHandler::chest_at(ZoneKind zona,
                                                             Position baldosa) const {
    if (zona != ZoneKind::FARM && zona != ZoneKind::CABIN) {
        return std::nullopt;
    }
    const std::vector<Chest>& cofres = chests_in(game, zona);
    for (size_t i = 0; i < cofres.size(); ++i) {
        if (cofres[i].occupies_tile(baldosa.x, baldosa.y)) {
            return ChestRef{zona, static_cast<int>(i)};
        }
    }
    return std::nullopt;
}

const Chest& ChestHandler::chest_of(ChestRef ref) const {
    return chests_in(game, ref.zone).at(static_cast<size_t>(ref.index));
}

Chest& ChestHandler::chest_of(ChestRef ref) {
    return ref.zone == ZoneKind::CABIN ? game.get_farm().get_cabin().get_chest(ref.index) :
                                         game.get_farm().get_chest(ref.index);
}

bool ChestHandler::can_reach(PlayerId id, ChestRef ref) const {
    if (game.get_player_zone_id(id).kind != ref.zone) {
        return false;
    }
    const Position yo = game.get_player_position(id);
    const WorldPosition cofre = chest_of(ref).get_position();
    const int x = static_cast<int>(cofre.x);
    const int y = static_cast<int>(cofre.y);
    return std::abs(yo.x - x) <= ALCANCE && std::abs(yo.y - y) <= ALCANCE;
}

ChestContentsEvent ChestHandler::contents_of(ChestRef ref) const {
    ChestContentsEvent evento;
    const Chest& cofre = chest_of(ref);
    for (size_t i = 0; i < evento.contents.size(); ++i) {
        evento.contents[i] = to_inventory_slot(cofre.get_slot(static_cast<int>(i)));
    }
    return evento;
}

std::vector<TargetedEvent> ChestHandler::notify_viewers(ChestRef ref) const {
    std::vector<TargetedEvent> eventos;
    const ChestContentsEvent contenido = contents_of(ref);
    for (const auto& [jugador, abierto]: abiertos) {
        if (abierto.zone == ref.zone && abierto.index == ref.index) {
            eventos.push_back(to_player(jugador, contenido));
        }
    }
    return eventos;
}

std::optional<std::vector<TargetedEvent>> ChestHandler::open(PlayerId id, Position baldosa) {
    const std::optional<ChestRef> cofre = chest_at(game.get_player_zone_id(id).kind, baldosa);
    if (!cofre) {
        return std::nullopt;
    }
    if (!game.can_act(id)) {
        return std::vector<TargetedEvent>{};
    }
    if (!can_reach(id, *cofre)) {
        return std::vector<TargetedEvent>{notice(id, "Acercate al cofre para abrirlo.")};
    }
    abiertos[id] = *cofre;
    return std::vector<TargetedEvent>{to_player(id, contents_of(*cofre))};
}

std::vector<TargetedEvent> ChestHandler::move(PlayerId id, const ChestMoveCommand& command) {
    const auto abierto = abiertos.find(id);
    if (abierto == abiertos.end() || !game.can_act(id)) {
        return {};
    }
    const ChestRef ref = abierto->second;
    if (!can_reach(id, ref)) {
        abiertos.erase(abierto);
        return {to_player(id, ChestClosedEvent{}), notice(id, "Te alejaste del cofre.")};
    }
    Chest& cofre = chest_of(ref);
    ItemInventory& inventario = game.get_player(id).get_inventory();
    try {
        if (command.to_chest) {
            cofre.store_from(inventario, command.slot, command.quantity);
        } else {
            cofre.withdraw_to(inventario, command.slot, command.quantity);
        }
    } catch (const FullInventoryError&) {
        return {notice(id, command.to_chest ? "El cofre está lleno." :
                                              "No tenés lugar en el inventario.")};
    } catch (const GameLogicError&) {
        return {};  // Un casillero vacío o una cantidad que no está: no pasa nada.
    }
    std::vector<TargetedEvent> eventos = notify_viewers(ref);
    eventos.push_back(to_player(id, InventoryUpdatedEvent{game.get_inventory(id)}));
    return eventos;
}

void ChestHandler::close(PlayerId id) { abiertos.erase(id); }

std::vector<TargetedEvent> ChestHandler::on_player_moved(PlayerId id) {
    const auto abierto = abiertos.find(id);
    if (abierto == abiertos.end() || can_reach(id, abierto->second)) {
        return {};
    }
    abiertos.erase(abierto);
    return {to_player(id, ChestClosedEvent{})};
}

void ChestHandler::remove_player(PlayerId id) { abiertos.erase(id); }
