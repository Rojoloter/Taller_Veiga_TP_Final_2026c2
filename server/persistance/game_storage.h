#ifndef GAME_STORAGE_H
#define GAME_STORAGE_H

#include <string>

#include "match_save_data.h"

class GameStorage {
public:
    // Guarda la partida reemplazando el contenido anterior del archivo
    static void save(const MatchSaveData& data, const std::string& path);

    // Lee los datos de un archivo con una partida guardada
    static MatchSaveData load(const std::string& path);
};

#endif
