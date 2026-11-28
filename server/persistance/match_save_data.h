#ifndef MATCH_SAVE_DATA_H
#define MATCH_SAVE_DATA_H

#include <map>
#include <string>

#include "../../common/messages/types.h"

#include "game_save_data.h"

struct MatchSaveData {
    std::string code;
    GameSaveData game;

    std::map<std::string, PlayerId> player_ids;
    // El peinado de cada personaje (por nombre), para mostrarlo al listar las
    // partidas y que vuelva igual al retomar.
    std::map<std::string, HairstyleId> hairstyles;

    bool multiplayer = false;
};

#endif
