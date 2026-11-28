#ifndef MINE_H
#define MINE_H
#include <memory>
#include <optional>
#include <random>
#include <set>
#include <utility>
#include <vector>

#include "../../../common/map/map.h"
#include "../../config/cave_config.h"

#include "mine_room.h"


class Mine {
    static constexpr int MAX_ROOMS = 10;
    static constexpr int COAL_WEIGHT = 60;
    static constexpr int LAPIS_WEIGHT = 25;
    static constexpr int SILVER_WEIGHT = 10;
    static constexpr int GOLD_WEIGHT = 5;

    // Los valores de los enemigos y las trampas (server.toml).
    CaveConfig config;

    std::vector<MineRoom> rooms;
    int next_group_id = 1;

    void check_valid_level(int level) const;

    // Crea un MineralRock aleatorio
    static std::unique_ptr<MineralRock> create_random_rock(int level, std::mt19937& generator);

    // Permite agregar una roca con mineral a una sala especifica, si no había ya una roca con
    // mineral en ese lugar
    void place_mineral_rock(int level, int x, int y, std::unique_ptr<MineralRock> rock);

    static constexpr int SKULL_FROM_LEVEL = 2;
    static constexpr int MIN_ORCS = 3;
    static constexpr int MAX_ORCS = 6;
    // Hasta cuántas baldosas del spawn pueden aparecer los integrantes de un grupo
    static constexpr int SPAWN_RADIUS = 2;
    static constexpr double GREEN_FLAME_PROBABILITY = 0.5;

    // Qué aparece en un ENEMY_SPAWN
    enum class SpawnKind { SKELETON, ORCS, VAMPIRES };

    // Elige al azar qué aparece, con más esqueletos al principio y más vampiros al final
    static SpawnKind random_spawn_kind(int level, std::mt19937& generator);

    // Hasta "amount" de baldosas libres caminables
    static std::vector<WorldPosition> free_tiles_around(const Zone& room_map, const MineRoom& room,
                                                        int x, int y, size_t amount,
                                                        std::set<std::pair<int, int>>& taken);

    // Hace aparecer en un spawn un esqueleto, un grupo de orcos o una pareja de vampiros
    void spawn_enemies_at(int level, const MapObject& spawn, const Zone& room_map,
                          std::mt19937& generator, std::set<std::pair<int, int>>& taken);

    // Cofres abandonados: uno por nivel con esta probabilidad, con más oro más abajo.
    static constexpr double CHEST_PROBABILITY = 0.5;
    static constexpr int MIN_CHEST_GOLD_PER_LEVEL = 10;
    static constexpr int MAX_CHEST_GOLD_PER_LEVEL = 25;

    // A veces pone un cofre abandonado en una baldosa libre, lejos de la
    // entrada y de la escalera. Marca su baldosa en `taken`.
    void place_random_chest(int level, const Zone& room_map, std::mt19937& generator,
                            std::set<std::pair<int, int>>& taken);

public:
    explicit Mine(const CaveConfig& config, int initial_group_id = 1);

    // Devuelve el ID que recibirá el próximo grupo de enemigos
    int get_next_group_id() const;

    // Permite agregar una sala de la mina
    void add_room(int width, int height);

    // Permite minar una roca de una sala especifica.
    // Si no hay mineral en dicha roca, o si el mineral aun no se terminó de minar, devuelve nullopt
    std::optional<MiningResult> mine_rock(int level, int x, int y, int duration,
                                          std::mt19937& generator, ItemInventory& destination);

    // Crea una nueva generación aleatoria de minerales en una sala especifica
    void regenerate_minerals(int level, const Zone& room_map, std::mt19937& generator);

    // Pone un cofre en una sala determinada
    void place_chest(int level, int x, int y, int gold_coins);

    // Devuelve un cofre de la sala indicada
    MineChest& get_chest(int level, int index);

    // Guarda en la sala el loot del enemigo, si aún no lo había entregado
    void drop_enemy_loot(int level, Enemy& enemy, std::mt19937& generator);

    // Devuelve un loot de la sala por su índice
    LootDrop& get_loot_drop(int level, int index);

    // Crea un nuevo grupo de orcos y devuelve su ID
    int create_orc_group(int level, const EnemyStats& stats,
                         const std::vector<WorldPosition>& positions);

    // Crea un nuevo par de vampiros y devuelve su ID
    int create_vampire_pair(int level, const EnemyStats& stats, WorldPosition woman_position,
                            WorldPosition man_position);

    // Devuelve un grupo de orcos según el nivel de la mina y el ID del grupo
    OrcGroup& get_orc_group(int level, int group_id);

    // Devuelve un par de vampiros según el nivel de la mina y el ID del par
    VampirePair& get_vampire_pair(int level, int pair_id);

    // Una sala, para leer su estado (rocas, cofres, loot)
    const MineRoom& get_room(int level) const;
    MineRoom& get_room(int level);

    // Indica si hay una roca con mineral en esa baldosa de la sala
    bool has_mineral_rock(int level, int x, int y) const;

    // Coloca las trampas del nivel en los SPIKES y FLAMETHROWER del mapa
    void place_traps(int level, const Zone& room_map);

    // Vuelve a poblar un nivel: rocas nuevas y enemigos nuevos en los ENEMY_SPAWN
    void populate_level(int level, const Zone& room_map, std::mt19937& generator);

    // Aparece una manada de orcos (3 a 6) alrededor de la baldosa (x, y)
    bool spawn_orc_pack(int level, const Zone& room_map, int x, int y, std::mt19937& generator,
                        std::set<std::pair<int, int>> taken);

    // Deshabilito copia
    Mine(const Mine&) = delete;
    Mine& operator=(const Mine&) = delete;

    // Habilito movimiento
    Mine(Mine&&) noexcept = default;
    Mine& operator=(Mine&&) noexcept = default;
};


#endif
