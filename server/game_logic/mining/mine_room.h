#ifndef MINE_ROOM_H
#define MINE_ROOM_H
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <vector>

#include "../../../common/game/mineral_type.h"
#include "../../../common/map/map.h"
#include "../../../common/messages/types.h"
#include "../enemies/flame.h"
#include "../enemies/loot_drop.h"
#include "../enemies/orc_group.h"
#include "../enemies/skeleton.h"
#include "../enemies/skull.h"
#include "../enemies/vampire_pair.h"
#include "../inventory/item_inventory.h"
#include "../traps/flamethrower_trap.h"
#include "../traps/spike_trap.h"

#include "mine_chest.h"
#include "mineral_rock.h"

struct RockTile {
    int x;
    int y;
    MineralType type;
};

enum class EnemyKind { SKELETON, ORC, VAMPIRE_WOMAN, VAMPIRE_MAN, SKULL };

// Un enemigo que murió por un golpe: quién era, para el set de pelea del
// centro comunitario.
struct EnemyDefeat {
    EnemyKind kind;
    int id;        // El id del enemigo.
    int group_id;  // El grupo de orcos o la pareja de vampiros; 0 para el esqueleto.
};

// Un enemigo de la sala, para mandarlo al cliente.
struct EnemySpot {
    int id;
    EnemyKind kind;
    WorldPosition position;
    bool alive;
    int health = 0;
    int max_health = 0;
    bool attacking = false;
};

// Un jugador en la sala, para que los enemigos lo persigan.
struct RoomTarget {
    PlayerId player;
    WorldPosition position;
};

// Un golpe de un enemigo a un jugador.
struct EnemyHit {
    PlayerId player;
    int damage;
};

// Lo que pasó en la sala en un tick: los golpes a los jugadores y si algún
// enemigo cambió de baldosa, murió o revivió (para mandar ENEMIES).
struct RoomTickResult {
    std::vector<EnemyHit> hits;
    bool changed = false;
};

// Cuánto dura una mancha de sangre en el piso (lo mismo que tarda el vampiro en revivir)
constexpr int BLOOD_DURATION_MS = 3000;

struct BloodStain {
    WorldPosition position;
    int remaining_ms;
};

class MineRoom {
    int width;
    int height;
    std::vector<std::vector<std::unique_ptr<MineralRock>>> mineral_rocks;
    std::vector<MineChest> chests;
    std::vector<LootDrop> loot_drops;
    std::map<int, OrcGroup> orc_groups;
    std::map<int, VampirePair> vampire_pairs;
    std::vector<Skeleton> skeletons;
    std::optional<Skull> skull;  // 1 por sala
    std::vector<SpikeTrap> spike_traps;
    std::vector<FlamethrowerTrap> flamethrowers;
    std::vector<Flame> flames;
    std::vector<BloodStain> blood_stains;
    int next_enemy_id = 1;

    // Le da al enemigo el próximo id libre de la sala
    void assign_id(Enemy& enemy);

    void check_valid_coordinates(int x, int y) const;
    void check_valid_position(WorldPosition position) const;

    // Devuelve un Item a partir de un MineralType
    static Item get_mineral_item(MineralType type);

    // El enemigo vivo en esa baldosa (con su tipo e id), o nullopt si no hay
    std::optional<EnemySpot> living_enemy_at(int x, int y) const;
    // El esqueleto, el orco o el vampiro con ese id (lanza si no está)
    Skeleton& find_skeleton(int id);
    Orc& find_orc(int id);
    // Le pega al vampiro con ese id a través de su pareja, para que el otro
    // entre en frenesí si muere; si muere, suelta su loot
    // Le pega a un vampiro; devuelve el id de su pareja.
    int hit_vampire(int id, int damage, std::mt19937& generator);
    // El id del grupo del orco.
    int group_of_orc(int id) const;
    // Le saca vida al enemigo y, si muere, guarda su loot
    void damage_enemy(Enemy& enemy, int damage, std::mt19937& generator);

    // Hasta dónde ve un enemigo a un jugador para perseguirlo, en baldosas
    static constexpr double CHASE_RADIUS = 6.0;
    // Los enemigos que se mueven y pegan
    void for_each_walker(const std::function<void(Enemy&)>& action);
    // Si un enemigo puede pararse ahí: caminable y sin roca
    bool is_walkable(const Zone& room_map, WorldPosition position) const;
    // Un paso hacia el objetivo; con una pared adelante, se desliza por ella
    void step_towards(Enemy& enemy, WorldPosition target, int dt_ms, const Zone& room_map);
    // Persigue al jugador más cercano y, si lo alcanza, le pega
    void chase_and_attack(Enemy& enemy, int dt_ms, const std::vector<RoomTarget>& targets,
                          const Zone& room_map, std::vector<EnemyHit>& hits);
    // El jugador de `targets` más cercano a `from`
    static const RoomTarget* nearest_target(WorldPosition from,
                                            const std::vector<RoomTarget>& targets,
                                            double max_distance);

public:
    MineRoom(int width, int height);

    // Coloca una roca con un mineral en la posición x y
    void place_mineral_rock(int x, int y, std::unique_ptr<MineralRock> rock);

    // Permite minar en una posición x y durante una duración determinada
    //(devuelve nullopt si no hay un mineral en esa posicion)
    std::optional<MiningResult> mine_rock(int x, int y, int duration, std::mt19937& generator,
                                          ItemInventory& destination);

    // Indica si hay un mineral en la roca de la coordenada
    bool has_mineral_rock(int x, int y) const;

    // Elimina los minerales y su progreso de minado de la sala
    void clear_mineral_rocks();

    // Coloca un cofre en una posición de la sala
    void place_chest(int x, int y, int gold_coins);

    // Devuelve un cofre de la sala por su índice
    MineChest& get_chest(int index);

    // Guarda el loot del enemigo si todavía no lo había entregado
    void drop_enemy_loot(Enemy& enemy, std::mt19937& generator);

    // Devuelve un loot de la sala por su índice
    LootDrop& get_loot_drop(int index);

    // Agrega un grupo de orcos a la sala
    void add_orc_group(OrcGroup group);

    // Agrega un par de vampiros a la sala
    void add_vampire_pair(VampirePair pair);

    // Devuelve un grupo de orcos de la sala segun su id
    OrcGroup& get_orc_group(int group_id);

    // Devuelve un par de vampiros de la sala segun su id
    VampirePair& get_vampire_pair(int pair_id);

    // Las rocas con mineral que quedan en la sala
    std::vector<RockTile> get_rocks() const;

    // Los cofres de la sala
    const std::vector<MineChest>& get_chests() const { return chests; }

    // El loot tirado en la sala (incluye el ya agarrado)
    const std::vector<LootDrop>& get_loot_drops() const { return loot_drops; }

    // Agrega un esqueleto a la sala
    void add_skeleton(Skeleton skeleton);

    // Pone la calavera de la sala. Lanza RoomAlreadyHasSkullError si ya hay una
    void set_skull(Skull new_skull);

    // Agrega una trampa de pinches o un lanzallamas
    void add_spike_trap(SpikeTrap trap);
    void add_flamethrower(FlamethrowerTrap trap);

    // Agrega una llama (de una calavera o de un lanzallamas)
    void add_flame(Flame flame);

    // Todos los enemigos de la sala, vivos o muertos
    std::vector<EnemySpot> get_enemies() const;

    // Las trampas y las llamas de la sala
    const std::vector<SpikeTrap>& get_spike_traps() const { return spike_traps; }
    const std::vector<FlamethrowerTrap>& get_flamethrowers() const { return flamethrowers; }
    const std::vector<Flame>& get_flames() const { return flames; }

    // Saca los enemigos, las llamas y el loot, para volver a poblar la sala.
    // Las trampas quedan
    void clear_creatures();

    // Si hay un enemigo vivo en esa baldosa (para pegarle)
    bool has_living_enemy_at(int x, int y) const;

    // Le pega al enemigo vivo de la baldosa
    bool hit_enemy_at(int x, int y, int damage, std::mt19937& generator);

    // Como hit_enemy_at, pero si el golpe lo mató devuelve quién era (para el
    // set de pelea). nullopt si no había enemigo o si sigue vivo.
    std::optional<EnemyDefeat> strike_enemy_at(int x, int y, int damage, std::mt19937& generator);

    // El jugador junta el loot que está en la baldosa (x, y)
    bool collect_loot_at(int x, int y, Player& player);

    // Pasa el tiempo en la sala
    RoomTickResult tick(int dt_ms, const std::vector<RoomTarget>& targets, const Zone& room_map);
    // Pasa el tiempo en las trampas y las llamas
    std::set<PlayerId> tick_hazards(int dt_ms, const std::vector<Player*>& players,
                                    const Zone& room_map);

    // El cofre en esa baldosa (su índice para get_chest), si hay uno
    std::optional<int> chest_index_at(int x, int y) const;
    bool has_chest_at(int x, int y) const;
    // Saca los cofres, para volver a poblar la sala
    void clear_chests();

    // Cayó sangre en esa posición (un jugador murió o quedó muy herido)
    void notify_blood(WorldPosition position);

    // Seca las manchas: les descuenta el tiempo y borra las que se terminaron
    void tick_blood(int dt_ms);
    const std::vector<BloodStain>& get_blood_stains() const;

    // Deshabilita copia
    MineRoom(const MineRoom&) = delete;
    MineRoom& operator=(const MineRoom&) = delete;

    // Habilita movimiento
    MineRoom(MineRoom&&) noexcept = default;
    MineRoom& operator=(MineRoom&&) noexcept = default;
};


#endif
