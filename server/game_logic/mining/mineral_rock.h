#ifndef MINERAL_ROCK_H
#define MINERAL_ROCK_H
#include <optional>

#include "../../../common/mineral_type.h"

struct MiningResult {
    std::optional<MineralType> mineral;
    bool spawn_orcs;
};

class MineralRock {
    MineralType type;
    int mining_progress;
    int required_mining_time;

protected:
    MineralRock(MineralType type, int required_mining_time);

public:

    //Suma tiempo de minado a la roca
    void mine(int mine_duration);

    //Permite extraer el material de la roca
    virtual MiningResult extract();

    //Indica si el mineral ya fue minado de la roca
    bool is_mined() const;

    //Devuelve el tipo de mineral que contiene la roca
    MineralType get_type() const;

    //Destructor
    virtual ~MineralRock() = default;
};


#endif
