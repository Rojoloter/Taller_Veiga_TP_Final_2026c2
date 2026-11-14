#ifndef MINE_H
#define MINE_H
#include <vector>
#include <optional>
#include <memory>
#include "mine_room.h"
#include <random>


class Mine {
    static constexpr int MAX_ROOMS = 10;

    std::vector<MineRoom> rooms;

    void check_valid_level(int level) const;
public:

    //Permite agregar una sala de la mina
    void add_room(int width, int height);

    //Permite agregar una roca con mineral a una sala especifica, si no había ya una roca con mineral en ese lugar
    void place_mineral_rock(int level, int x, int y, std::unique_ptr<MineralRock> rock);

    //Permite minar una roca de una sala especifica.
    //Si no hay mineral en dicha roca, o si el mineral aun no se terminó de minar, devuelve nullopt
    std::optional<MiningResult> mine_rock(int level, int x, int y, int duration, std::mt19937& generator);
};


#endif
