#ifndef MINERAL_ROCK_H
#define MINERAL_ROCK_H
#include "../../../common/mineral_type.h"


class MineralRock {
    //Tiempo en MS que se tarda en minar cada mineral
    static constexpr int COAL_MINING_TIME_MS = 500;
    static constexpr int LAPIS_MINING_TIME_MS = 1500;
    static constexpr int SILVER_MINING_TIME_MS = 3000;
    static constexpr int GOLD_MINING_TIME_MS = 6000;

    MineralType type;
    int mining_progress;
    int required_mining_time;

    //Metodo privado para asignar los valores del mineral segun el tipo
    void configure_type();

public:
    explicit MineralRock(MineralType type);

    //Permite minar el mineral de la roca
    void mine(int mine_duration);

    //Indica si el mineral ya fue minado de la roca
    bool is_mined() const;

    //Devuelve el tipo de mineral que contiene la roca
    MineralType get_type() const;
};


#endif
