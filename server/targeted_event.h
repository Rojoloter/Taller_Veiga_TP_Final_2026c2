#ifndef TARGETED_EVENT_H
#define TARGETED_EVENT_H

#include <optional>
#include <utility>

#include "../common/messages/events.h"
#include "../common/messages/types.h"

// Un evento del juego y a quién mandárselo.
struct TargetedEvent {
    std::optional<PlayerId> recipient;  // nullopt: a todos los jugadores de la partida
    ServerMessage event;
};

inline TargetedEvent to_all(ServerMessage event) { return {std::nullopt, std::move(event)}; }

inline TargetedEvent to_player(PlayerId id, ServerMessage event) { return {id, std::move(event)}; }

#endif
