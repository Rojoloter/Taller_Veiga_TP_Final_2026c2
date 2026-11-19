#include "saved_games.h"

std::vector<SavedGame> sample_saved_games() {
    return {
            SavedGame{"Granja Los Álamos", Character{"personaje1", Hairstyle::SHORT}, false},
            SavedGame{"Valle compartido", Character{"personaje2", Hairstyle::LONG}, true},
            SavedGame{"La cosecha", Character{"personaje3", Hairstyle::SPIKEY}, true},
    };
}
