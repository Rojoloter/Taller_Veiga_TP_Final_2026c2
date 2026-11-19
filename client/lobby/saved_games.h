#ifndef SAVED_GAMES_H
#define SAVED_GAMES_H

#include <string>
#include <vector>

#include "../character/character.h"

// Lo que se muestra de cada partida guardada en la pantalla de retomar
// partida (lo que pide el enunciado: nombre de la partida, nombre e imagen del
// personaje, y si es multijugador).
struct SavedGame {
    std::string nombre_partida;
    Character personaje;
    bool multijugador;
};

// Partidas de ejemplo para la pantalla de retomar partida.
// TODO: reemplazar por la lista que mande el server cuando exista la
// persistencia de partidas (por ejemplo, con un comando LIST en el lobby).
std::vector<SavedGame> sample_saved_games();

#endif
