#ifndef CHEST_HANDLER_H
#define CHEST_HANDLER_H

#include <map>
#include <optional>
#include <utility>
#include <vector>

#include "common/map/map.h"
#include "common/messages/commands.h"
#include "common/messages/types.h"
#include "common/messages/world_events.h"
#include "server/game_logic/game.h"
#include "server/game_logic/inventory/chest.h"

#include "server/match/targeted_event.h"

/*
 * Los cofres colocados en la granja o en la cabaña: abrirlos (click derecho
 * sobre el cofre), pasar objetos entre el inventario y el cofre, y cerrarlos.
 * Guardar y retirar son de Chest; acá se decide quién tiene qué cofre abierto
 * y a quién se le avisa.
 *
 * Reglas: para abrirlo y usarlo hay que estar al lado (a lo sumo una baldosa,
 * como cualquier acción). Si el jugador se aleja o cambia de zona, el cofre se
 * cierra. Varios jugadores pueden tener el mismo cofre abierto: todos ven los
 * cambios.
 */
class ChestHandler {
    // Un cofre colocado: en qué zona está y su lugar en la lista de esa zona
    // (los cofres no se sacan, así que el índice no cambia).
    struct ChestRef {
        ZoneKind zone;
        int index;
    };

    Game& game;
    // El cofre que tiene abierto cada jugador.
    std::map<PlayerId, ChestRef> abiertos;

    // El cofre en esa baldosa de la zona, si hay uno.
    std::optional<ChestRef> chest_at(ZoneKind zona, Position baldosa) const;
    const Chest& chest_of(ChestRef ref) const;
    Chest& chest_of(ChestRef ref);
    // Si el jugador está al lado del cofre, en su zona.
    bool can_reach(PlayerId id, ChestRef ref) const;
    ChestContentsEvent contents_of(ChestRef ref) const;
    // El contenido nuevo, para todos los que tienen ese cofre abierto.
    std::vector<TargetedEvent> notify_viewers(ChestRef ref) const;

public:
    explicit ChestHandler(Game& game);

    // Click derecho sobre una baldosa: si hay un cofre, lo abre (o avisa por
    // qué no) y devuelve los eventos. nullopt si ahí no hay ningún cofre.
    std::optional<std::vector<TargetedEvent>> open(PlayerId id, Position baldosa);

    // Pasa un objeto entre el inventario del jugador y el cofre que tiene abierto.
    std::vector<TargetedEvent> move(PlayerId id, const ChestMoveCommand& command);

    // El jugador cerró el cofre.
    void close(PlayerId id);

    // El jugador se movió: si se alejó del cofre o cambió de zona, se cierra.
    std::vector<TargetedEvent> on_player_moved(PlayerId id);

    void remove_player(PlayerId id);

    ChestHandler(const ChestHandler&) = delete;
    ChestHandler& operator=(const ChestHandler&) = delete;
};

#endif
