#include "saved_games.h"

#include <algorithm>
#include <iterator>

std::vector<SavedGame> to_saved_games(const std::vector<SavedGameInfo>& guardadas) {
    std::vector<SavedGame> partidas;
    std::transform(guardadas.begin(), guardadas.end(), std::back_inserter(partidas),
                   [](const SavedGameInfo& guardada) {
                       return SavedGame{guardada.inv_code, guardada.game_name,
                                        Character{guardada.player_name,
                                                  hairstyle_from_id(guardada.hairstyle)},
                                        guardada.multiplayer};
                   });
    return partidas;
}
