#ifndef SAVED_GAMES_H
#define SAVED_GAMES_H

#include <string>
#include <vector>

#include "../../common/messages/lobby.h"
#include "../character/character.h"

// Lo que se muestra de cada personaje guardado en la pantalla de retomar
// partida (lo que pide el enunciado: nombre de la partida, nombre e imagen del
// personaje, y si es multijugador), y el código para retomarlo.
struct SavedGame {
    std::string codigo;
    std::string nombre_partida;
    Character personaje;
    bool multijugador;
};

// Pasa la lista que mandó el server (SAVED_GAMES) a lo que muestra la pantalla.
std::vector<SavedGame> to_saved_games(const std::vector<SavedGameInfo>& guardadas);

#endif
