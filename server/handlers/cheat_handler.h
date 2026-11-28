#ifndef CHEAT_HANDLER_H
#define CHEAT_HANDLER_H

#include <string>
#include <vector>

#include "common/messages/types.h"
#include "server/game_logic/game.h"

#include "server/match/targeted_event.h"

/*
 * Cheats para probar el juego: /cheat <comando> <valor>.
 * Funcionan aunque el jugador esté desmayado
 * */
class CheatHandler {
    Game& game;

    std::vector<TargetedEvent> set_health(PlayerId id, int value);
    std::vector<TargetedEvent> set_energy(PlayerId id, int value);
    // Suma oro (o lo resta, si es negativo; no baja de 0).
    std::vector<TargetedEvent> change_gold(PlayerId id, int amount);
    // Riega todos los cultivos de la granja que piden agua.
    std::vector<TargetedEvent> water_crops(PlayerId id);
    // Junta la leche y los huevos que estén listos (sin gastar energía) y los
    // pone en su inventario, hasta que se llene.
    std::vector<TargetedEvent> collect_animals(PlayerId id);
    // Lo baja al nivel siguiente de la mina (o al 1, si no está en la mina). La
    // zona nueva y lo que hay en ella los manda Match (ve que cambió de zona).
    std::vector<TargetedEvent> descend(PlayerId id);
    // Completa un set del centro comunitario, o todos. El aviso a todos y los
    // premios los da CommunityCenterHandler (ChatHandler lo llama después).
    std::vector<TargetedEvent> complete_set(PlayerId id, const std::string& nombre);

public:
    explicit CheatHandler(Game& game);

    std::vector<TargetedEvent> handle(PlayerId id, const std::string& args);

    CheatHandler(const CheatHandler&) = delete;
    CheatHandler& operator=(const CheatHandler&) = delete;
};

#endif
