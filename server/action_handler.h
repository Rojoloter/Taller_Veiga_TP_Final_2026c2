#ifndef ACTION_HANDLER_H
#define ACTION_HANDLER_H

#include <vector>

#include "../common/message.h"
#include "game_logic/game.h"

/*
 * Traduce las acciones de los jugadores (usar un objeto, interactuar...) en
 * llamadas a los sistemas del Game, y devuelve los eventos que resultan.
 *
 * Game es el estado del mundo y sus reglas; ActionHandler decide qué sistema
 * atiende cada acción, según el objeto que se usa, la zona y la baldosa.
 * */
class ActionHandler {
    Game& game;

    // Pala: trata la tierra de la granja.
    std::vector<ServerMessage> till(PlayerId id, Position target);
    // Regadera: riega el cultivo de la baldosa.
    std::vector<ServerMessage> water(PlayerId id, Position target);
    // El estado actual de una baldosa de la granja, para mandarlo al cliente.
    SoilUpdatedEvent soil_state(Position target) const;

public:
    explicit ActionHandler(Game& game);

    // Usa el objeto del slot sobre la baldosa. Devuelve los eventos para los
    // jugadores; vacío si la acción no tuvo efecto
    std::vector<ServerMessage> use_item(PlayerId id, const UseItemCommand& command);

    ActionHandler(const ActionHandler&) = delete;
    ActionHandler& operator=(const ActionHandler&) = delete;
};

#endif
