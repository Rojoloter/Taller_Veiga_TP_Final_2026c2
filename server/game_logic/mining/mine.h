#ifndef MINE_H
#define MINE_H
#include <memory>
#include <optional>
#include <random>
#include <vector>
#include "../../../common/map.h"
#include "mine_room.h"


class Mine {
    static constexpr int MAX_ROOMS = 10;
    static constexpr int COAL_WEIGHT = 60;
    static constexpr int LAPIS_WEIGHT = 25;
    static constexpr int SILVER_WEIGHT = 10;
    static constexpr int GOLD_WEIGHT = 5;

    std::vector<MineRoom> rooms;
    int next_group_id = 1;

    void check_valid_level(int level) const;

    //Crea un MineralRock aleatorio
    static std::unique_ptr<MineralRock> create_random_rock(int level, std::mt19937& generator);

    // Permite agregar una roca con mineral a una sala especifica, si no había ya una roca con
    // mineral en ese lugar
    void place_mineral_rock(int level, int x, int y, std::unique_ptr<MineralRock> rock);

public:
    Mine() = default;

    // Permite agregar una sala de la mina
    void add_room(int width, int height);

    MineRoom& get_room(int level);

    // Permite minar una roca de una sala especifica.
    // Si no hay mineral en dicha roca, o si el mineral aun no se terminó de minar, devuelve nullopt
    std::optional<MiningResult> mine_rock(int level, int x, int y, int duration,
                                          std::mt19937& generator, ItemInventory& destination);

    //Crea una nueva generación aleatoria de minerales en una sala especifica
    void regenerate_minerals(int level, const Zone& room_map, std::mt19937& generator);

    //Pone un cofre en una sala determinada
    void place_chest(int level, int x, int y, int gold_coins);

    //Devuelve un cofre de la sala indicada
    MineChest& get_chest(int level, int index);

    //Guarda en la sala el loot del enemigo, si aún no lo había entregado
    void drop_enemy_loot(int level, Enemy& enemy, std::mt19937& generator);

    //Devuelve un loot de la sala por su índice
    LootDrop& get_loot_drop(int level, int index);

    //Crea un nuevo grupo de orcos y devuelve su ID
    int create_orc_group(int level, const EnemyStats& stats, const std::vector<WorldPosition>& positions);

    //Crea un nuevo par de vampiros y devuelve su ID
    int create_vampire_pair(int level, const EnemyStats& stats,
        WorldPosition woman_position,WorldPosition man_position);

    //Devuelve un grupo de orcos según el nivel de la mina y el ID del grupo
    OrcGroup& get_orc_group(int level, int group_id);

    //Devuelve un par de vampiros según el nivel de la mina y el ID del par
    VampirePair& get_vampire_pair(int level, int pair_id);

    // Una sala, para leer su estado (rocas, cofres, loot)
    const MineRoom& get_room(int level) const;

    // Indica si hay una roca con mineral en esa baldosa de la sala
    bool has_mineral_rock(int level, int x, int y) const;

    // Deshabilito copia
    Mine(const Mine&) = delete;
    Mine& operator=(const Mine&) = delete;

    // Habilito movimiento
    Mine(Mine&&) noexcept = default;
    Mine& operator=(Mine&&) noexcept = default;
};


#endif
