#ifndef COMMUNITY_CENTER_HANDLER_H
#define COMMUNITY_CENTER_HANDLER_H

#include <optional>
#include <set>
#include <string>
#include <vector>

#include "../common/message.h"
#include "game_logic/game.h"

#include "targeted_event.h"

/*
 * El centro comunitario visto por los jugadores: se lo toca (click derecho en
 * el edificio, como a un comerciante) y se dona por chat:
 *
 *   /donar <producto> <cantidad>   cultivos, minerales, leche y huevos
 *   /donar oro <cantidad>          para el set de dinero
 *
 * Los productos se llaman como en el mercado ("papa", "orbe_plata"...). Las
 * reglas de cada set (qué pide y cuánto) son de CommunityCenter; acá se decide
 * de qué casilleros sale lo donado y se arman las respuestas.
 */
class CommunityCenterHandler {
    Game& game;
    // Los jugadores que tocaron el edificio (pueden donar mientras estén al lado).
    std::set<PlayerId> visitantes;

    // Si el jugador está al lado de alguna baldosa del edificio, en el pueblo.
    bool is_near(PlayerId id) const;
    std::vector<TargetedEvent> donate_gold(PlayerId id, int cantidad);
    std::vector<TargetedEvent> donate_items(PlayerId id, ItemType producto,
                                            const std::string& nombre, int cantidad);

public:
    explicit CommunityCenterHandler(Game& game);

    static bool is_center_command(const std::string& command) { return command == "donar"; }

    // Click derecho en una baldosa: si es el centro comunitario, saluda y dice
    // cómo donar. nullopt si ahí no está el centro.
    std::optional<std::vector<TargetedEvent>> greet(PlayerId id, Position baldosa);

    // "/donar <args>" por chat.
    std::vector<TargetedEvent> donate(PlayerId id, const std::string& args);

    void remove_player(PlayerId id) { visitantes.erase(id); }

    CommunityCenterHandler(const CommunityCenterHandler&) = delete;
    CommunityCenterHandler& operator=(const CommunityCenterHandler&) = delete;
};

#endif
