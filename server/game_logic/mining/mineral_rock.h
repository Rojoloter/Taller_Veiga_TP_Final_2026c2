#ifndef MINERAL_ROCK_H
#define MINERAL_ROCK_H
#include <optional>
#include <random>

#include "../../../common/game/mineral_type.h"

struct MiningResult {
    std::optional<MineralType> mineral;
    bool spawn_orcs;
    int coins_sell_price;
};

class MineralRock {
    MineralType type;
    int mining_progress;
    int required_mining_time;
    int coins_sell_price;

protected:
    MineralRock(MineralType type, int required_mining_time, int coins_sell_price);

    // Habilito movimiento desde las clases hijas
    MineralRock(MineralRock&&) noexcept = default;
    MineralRock& operator=(MineralRock&&) noexcept = default;

public:
    // Suma tiempo de minado a la roca
    void mine(int mine_duration);

    // Permite extraer el material de la roca
    virtual MiningResult extract(std::mt19937& generator);

    // Indica si el mineral ya fue minado de la roca
    bool is_mined() const;

    // Devuelve el tipo de mineral que contiene la roca
    MineralType get_type() const;

    // Deshabilito copia
    MineralRock(const MineralRock&) = delete;
    MineralRock& operator=(const MineralRock&) = delete;

    // Destructor
    virtual ~MineralRock() = default;
};


#endif
